#!/usr/bin/env python3
"""fxZINCIR.py — TAM ZINCIR v2 (ajan-ptrace gecikmesi cozumu: her aksiyon
grubundan sonra AJAN KAPATILIR, uygulama serbest isler, sonra dogrulanir).
Etaplar: 1 exe yuklu | 2 Options | 3 liste | 4 hepsi No | 5 Functions
| 6 dialog | 7 deneme (ILK SATIR = 0x140001000 = 'deneme') secimi
| 8 AddFunction -> fonksiyon eklendi"""
import sys, json, time, subprocess, os, signal
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess
from PIL import Image, ImageChops

VMPD = "/home/z/my-project/vmprotect"
SSD = f"{VMPD}/ss_fonksiyon"
WORK = f"{VMPD}/wineprefix/drive_c/work"
ENVX = dict(os.environ, DISPLAY=":95")
os.makedirs(SSD, exist_ok=True)
LOG = f"{VMPD}/fxZINCIR.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(str(m) + "\n"); log.flush()

def snap(name, pid=None, stop=True):
    if pid and stop:
        try: os.kill(pid, signal.SIGSTOP); time.sleep(0.25)
        except Exception: pass
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/{name}.ppm"],
                   capture_output=True, env=ENVX)
    if pid and stop:
        try: os.kill(pid, signal.SIGCONT)
        except Exception: pass
    im = Image.open(f"{SSD}/{name}.ppm"); im.save(f"{SSD}/{name}.png")
    os.remove(f"{SSD}/{name}.ppm")
    L(f"[SS] {name}.png")

def xwinlist():
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    return [l for l in r.stdout.splitlines() if "MAP" in l]

def dlg_win_id():
    for w in xwinlist():
        if "AddFunction" in w:
            return w.split()[0]
    return None

def newsess(tag):
    s = AgentSess(pid, f"{VMPD}/fxZ_{tag}_agent.jsonl")
    s.cmd({"cmd": "attach", "pid": pid}, timeout=90)
    s.cmd({"cmd": "analyze"}, timeout=300)
    return s

def stopsess(s):
    try:
        s.cmd({"cmd": "quit"}); s.close()
    except Exception:
        pass
    time.sleep(1.5)

# =====================================================================
# 0) TAZE SUREC
# =====================================================================
subprocess.run(["bash", "-c",
    "pkill -9 -f VMProtect.exe; pkill -9 -f KonsolHello; pkill -9 -f winedbg; "
    "pkill -9 -f winedevice; pkill -9 -f wine64; pkill -9 -f wineserver; sleep 2; exit 0"],
    check=False)
time.sleep(3)
for f in ("KonsolHelloworld_x64.exe.vmp", "KonsolHelloworld_x64.vmp.exe"):
    p = os.path.join(WORK, f)
    if os.path.exists(p): os.remove(p)
env = dict(os.environ)
env.update({
    "WINEPREFIX": f"{VMPD}/wineprefix", "DISPLAY": ":95",
    "LD_PRELOAD": "/home/z/my-project/toolchain/wine/wineshim.so",
    "WINEDEBUG": "-all",
    "WINEDLLPATH": "/home/z/my-project/toolchain/wine/ext/usr/lib/x86_64-linux-gnu/wine",
})
subprocess.Popen(["/home/z/my-project/toolchain/wine/ext/usr/lib/wine/wine64",
                  "VMProtect.exe", "C:\\work\\KonsolHelloworld_x64.exe"],
                 cwd=f"{WORK}/VMP", env=env,
                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
pid = None
for i in range(40):
    time.sleep(2)
    r = subprocess.run("ps -eo pid,comm | awk '$2 ~ /^VMProtect/{print $1}' | head -1",
                       shell=True, capture_output=True, text=True)
    if r.stdout.strip():
        pid = int(r.stdout.strip()); break
L(f"PID={pid}")
winid = None
for i in range(50):
    time.sleep(2)
    vm = xwinlist()
    if vm:
        winid = vm[0].split()[0]; break
subprocess.run(["/home/z/my-project/scripts/xwmove", winid, "0", "26", "1600", "974"],
               capture_output=True, env=ENVX)
time.sleep(3)

# =====================================================================
# ETAP 1: exe yuklu
# =====================================================================
s = newsess("e1")
r = s.cmd({"cmd": "forms"}, timeout=90)
title = ""
for f in (r.get("data") or {}).get("forms") or []:
    if f.get("class") == "MainWindow":
        title = f.get("title") or ""
L(f"ETAP1 baslik: {title!r}")
assert "KonsolHelloworld_x64.exe.vmp" in title
r = s.cmd({"cmd": "find", "class": "QStackedWidget"}, timeout=60)
STACK = None
for m in (r.get("data") or {}).get("matches") or []:
    if (m.get("rect") or {}).get("gx", 0) == 386:
        STACK = m.get("address"); break
snap("etap1_exe_yuklu", pid)
stopsess(s)

# =====================================================================
# ETAP 2-3: Options secimi + liste
# =====================================================================
s = newsess("e2")
s.cmd({"cmd": "xclick", "x": 225, "y": 229}, timeout=30)
stopsess(s)
time.sleep(3)
s = newsess("e2v")
def stack_idx():
    r = s.cmd({"cmd": "propget", "addr": STACK, "prop": "currentIndex"}, timeout=60)
    ints = (r.get("data") or {}).get("ints") or []
    try: return int(ints[0])
    except Exception: return None
idx = stack_idx()
L(f"ETAP2 Options idx={idx}")
assert idx == 4
snap("etap2_options_secili", pid)
r = s.cmd({"cmd": "objects", "class": "BoolProperty"}, timeout=90)
objs = (r.get("data") or {}).get("objects") or []
durum = {}
for o in objs:
    nm = ""
    for f in (o.get("fields") or []):
        v = str(f.get("value") or "")
        if v and not v.endswith("Help") and len(v) > 3:
            nm = v; break
    if nm:
        durum[nm] = int(o.get("address"), 16)
def peekb(nm):
    r = s.cmd({"cmd": "peek", "addr": hex(durum[nm] + 0x38), "size": 1}, timeout=30)
    return (r.get("data") or {}).get("val")
KAL = ["MemoryProtection", "ImportProtection", "ResourceProtection",
       "PackOutputFile", "VirtualizationTools", "StripDebugInfo"]
L("ETAP3 degerler: " + json.dumps({k: peekb(k) for k in KAL if k in durum}))
snap("etap3_options_listesi", pid)
ROWY = {"MemoryProtection": 243, "ImportProtection": 268, "ResourceProtection": 293,
        "PackOutputFile": 318, "VirtualizationTools": 418, "StripDebugInfo": 493}
stopsess(s)

# =====================================================================
# ETAP 4: tum ozellikleri kapat (ajan yok + bekle + dogrula dongusu)
# =====================================================================
def peekb_sess(sess, nm):
    r = sess.cmd({"cmd": "peek", "addr": hex(durum[nm] + 0x38), "size": 1}, timeout=30)
    return (r.get("data") or {}).get("val")

def toggle_all_off():
    """tum Yes ozellikleri cift-tik ile kapat; ajan olmadan islesin diye
    tikleri ayri oturumda gonderip kapat"""
    sa = newsess("e4a")
    for nm in KAL:
        if nm in durum and peekb_sess(sa, nm) == 1:
            y = ROWY[nm]
            sa.cmd({"cmd": "xclick", "x": 715, "y": y}, timeout=30); time.sleep(0.2)
            sa.cmd({"cmd": "xclick", "x": 715, "y": y}, timeout=30); time.sleep(0.6)
    stopsess(sa)
    time.sleep(5)

toggle_all_off()
s = newsess("e4v")
hepsi = {k: peekb_sess(s, k) for k in KAL if k in durum}
L(f"ETAP4 tur 1: {hepsi}")
tries = 0
while any(v == 1 for v in hepsi.values()) and tries < 4:
    L(f"  eksik ozellikler: {[k for k, v in hepsi.items() if v == 1]} — tekrar")
    toggle_all_off()
    s2 = newsess("e4v2")
    hepsi = {k: peekb_sess(s2, k) for k in KAL if k in durum}
    stopsess(s2)
    tries += 1
L(f"ETAP4 SONUC: {hepsi}")
assert all(v == 0 for v in hepsi.values()), "ozellikler kapanmadi!"
snap("etap4_tum_ozellikler_kapali", pid)
stopsess(s)

# =====================================================================
# ETAP 5: Functions for Protection
# =====================================================================
s = newsess("e5")
s.cmd({"cmd": "xclick", "x": 225, "y": 117}, timeout=30)
stopsess(s)
time.sleep(3)
s = newsess("e5v")
idx = stack_idx()
L(f"ETAP5 Functions idx={idx}")
assert idx == 1, "Functions sayfasi secilemedi"
r = s.cmd({"cmd": "find", "text": "AddFunction"}, timeout=60)
ms = (r.get("data") or {}).get("matches") or []
btn = next((m for m in ms if m.get("class") == "QToolButton"), None)
L(f"AddFunction dugmesi vis={btn.get('visible') if btn else None}")
assert btn and btn.get("visible")
snap("etap5_functions_for_protection", pid)
r = s.cmd({"cmd": "geo", "addr": btn.get("address")}, timeout=40)
g = (r.get("data") or {})
gx, gy, w, h = int(g.get("gx", 389)), int(g.get("gy", 47)), int(g.get("w", 117)), int(g.get("h", 27))
cx, cy = gx + w // 2, gy + h // 2
L(f"AddFunction geo: ({cx},{cy})")
stopsess(s)

# =====================================================================
# ETAP 6: AddFunction -> dialog
# =====================================================================
s = newsess("e6")
s.cmd({"cmd": "xclick", "x": cx, "y": cy}, timeout=30)
stopsess(s)
time.sleep(5)
dlgw = dlg_win_id()
L(f"dialog pencere: {dlgw}")
assert dlgw, "dialog acilmadi!"
snap("etap6_add_function_dialog", pid)

# =====================================================================
# ETAP 7: ILK SATIR = deneme (0x140001000) secimi
# =====================================================================
s = newsess("e7")
s.cmd({"cmd": "xclick", "x": 530, "y": 464}, timeout=30)
stopsess(s)
time.sleep(3)
s = newsess("e7v")
r = s.cmd({"cmd": "find", "class": "QLineEdit"}, timeout=60)
addr_edit = None
for m in (r.get("data") or {}).get("matches") or []:
    rr = m.get("rect") or {}
    if 530 <= rr.get("gx", 0) <= 560 and 310 <= rr.get("gy", 0) <= 325:
        addr_edit = m; break
addr_text = None
if addr_edit:
    r = s.cmd({"cmd": "propget", "addr": addr_edit.get("address"), "prop": "text"}, timeout=30)
    d = (r.get("data") or {})
    addr_text = d.get("value") if d.get("type") == "string" else None
L(f"ETAP7 Address metni: {addr_text!r} (0000000140001000 = deneme adresi)")
assert addr_text == "0000000140001000", "deneme satiri secilemedi!"
snap("etap7_deneme_secili", pid)
stopsess(s)

# =====================================================================
# ETAP 8: dialog AddFunction dugmesi -> fonksiyon ekle
# =====================================================================
s = newsess("e8")
s.cmd({"cmd": "xclick", "x": 945, "y": 683}, timeout=30)
stopsess(s)
kapandi = False
for w in range(15):
    time.sleep(1.0)
    if not dlg_win_id():
        L(f"dialog KAPANDI (~{w+1} sn)")
        kapandi = True
        break
if not kapandi:
    subprocess.run(["/home/z/my-project/scripts/xclick", "945", "683"], capture_output=True, env=ENVX)
    for w in range(10):
        time.sleep(1.0)
        if not dlg_win_id():
            L(f"2. tik: dialog KAPANDI (~{w+1} sn)")
            kapandi = True
            break
L(f"ETAP8 dialog kapandi mi: {kapandi}")
assert kapandi, "dialog kapanmadi — fonksiyon eklenemedi!"
time.sleep(2.0)
snap("etap8_fonksiyon_eklendi", pid)

# =====================================================================
# dogrulama + durum kaydet
# =====================================================================
s = newsess("e8v")
r = s.cmd({"cmd": "forms"}, timeout=90)
for f in (r.get("data") or {}).get("forms") or []:
    if f.get("class") == "MainWindow":
        L(f"ana form basligi: {f.get('title')!r}")
json.dump({"pid": pid, "stack": STACK, "durum": {k: hex(v) for k, v in durum.items()}},
          open(f"{VMPD}/fxZINCIR_state.json", "w"))
stopsess(s)
L("=== FXZINCIR TAMAM ===")
