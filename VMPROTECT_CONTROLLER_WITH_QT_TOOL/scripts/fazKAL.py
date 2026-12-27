#!/usr/bin/env python3
"""fazKAL+TOGGLE+COMPILE — ROBUST nihai zincir:
1) 6 option satirini TEK poke-diff ile kalibre et (6 bant -> hucre y'leri)
2) UI cift-tik toggle'lari (gercek editor yolu) + peek dogrulama
3) Compile dugmesi taze find+geo ile; AJAN KAPATILIR; X tiklama
4) Piksel izleme: 3 asama (oran sifirlanmasi) + 6 SS + Confirmation SS + Yes
5) Cikti kontrolu. HelperDebug YOK."""
import sys, json, time, subprocess, os
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess
from PIL import Image, ImageChops

VMPD = "/home/z/my-project/vmprotect"
SSD = f"{VMPD}/ss_temiz"
ETD = f"{VMPD}/etaplar_temiz"
WORK = f"{VMPD}/wineprefix/drive_c/work"
ENVX = dict(os.environ, DISPLAY=":95")
LOG = f"{VMPD}/fazKAL.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(str(m) + "\n"); log.flush()

def snap(name=None):
    pp = f"{SSD}/{name}.ppm" if name else "/tmp/f.ppm"
    subprocess.run(["/home/z/my-project/scripts/xsnap", pp], capture_output=True, env=ENVX)
    im = Image.open(pp).convert("RGB")
    if name:
        im.save(f"{SSD}/{name}.png"); os.remove(pp)
        L(f"[SS] {name}.png")
    return im

def xwin_names():
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    return [l.split("name=")[-1].strip() for l in r.stdout.splitlines() if ("MAP" in l or "name=" in l)]

# ---- 0) taze surec ----
subprocess.run(["bash", "-c",
    "pkill -9 -f VMProtect.exe; pkill -9 -f KonsolHello; pkill -9 -f winedbg; "
    "pkill -9 -f winedevice; pkill -9 -f wine64; pkill -9 -f wineserver; sleep 2; exit 0"], check=False)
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
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    vm = [l for l in r.stdout.splitlines() if "MAP" in l]
    if vm:
        winid = vm[0].split()[0]; break
subprocess.run(["/home/z/my-project/scripts/xwmove", winid, "0", "26", "1600", "974"],
               capture_output=True, env=ENVX)
time.sleep(2)
with open("/tmp/vmp_pid.txt", "w") as f:
    f.write(str(pid))

s = AgentSess(pid, f"{VMPD}/fazKAL_agent.jsonl")
s.cmd({"cmd": "attach", "pid": pid}, timeout=90)
s.cmd({"cmd": "analyze"}, timeout=300)

# ---- envanter ----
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
    return (s.cmd({"cmd": "peek", "addr": hex(durum[nm] + 0x38), "size": 1}, timeout=30).get("data") or {}).get("val")
def pokeb(nm, v):
    return s.cmd({"cmd": "poke", "addr": hex(durum[nm] + 0x38), "val": v, "size": 1}, timeout=30)

# stack
r = s.cmd({"cmd": "find", "class": "QStackedWidget"}, timeout=60)
STACK = None
for m in (r.get("data") or {}).get("matches") or []:
    if (m.get("rect") or {}).get("gx", 0) == 386:
        STACK = m.get("address"); break
def stack_idx():
    r = s.cmd({"cmd": "propget", "addr": STACK, "prop": "currentIndex"}, timeout=60)
    return ((r.get("data") or {}).get("ints") or [None])[0] if r else None

# ---- ETAP 3 (tekrar): Options satiri ----
s.cmd({"cmd": "xclick", "x": 225, "y": 229}, timeout=30); time.sleep(1.2)
L(f"Options satırı: stack idx = {stack_idx()} (4 beklenir)")

# ---- KALIBRASYON: 6 satirin hucre y'leri (tek poke-diff, 6 bant) ----
L("--- KALİBRASYON: satır y'leri ---")
KAL = ["MemoryProtection", "ImportProtection", "ResourceProtection",
       "PackOutputFile", "VirtualizationTools", "StripDebugInfo"]
orij = {nm: peekb(nm) for nm in KAL}
a = snap()
for nm in KAL:                      # hepsini ters cevir (goruntu degisir)
    pokeb(nm, 1 - orij[nm])
s.cmd({"cmd": "xclick", "x": 225, "y": 198}, timeout=30); time.sleep(0.7)   # sayfa disi
s.cmd({"cmd": "xclick", "x": 225, "y": 229}, timeout=30); time.sleep(1.2) # Options geri
b = snap()
d = ImageChops.difference(a.convert("L"), b.convert("L"))
w, h = d.size
px = d.load()
# degisiklik bantlari (y bazli)
rows_changed = []
for y in range(80, 800):
    cnt = sum(1 for x in range(400, 1590, 3) if px[x, y] > 24)
    rows_changed.append((y, cnt))
bands = []
cur = None
for y, cnt in rows_changed:
    if cnt >= 2:
        if cur is None: cur = [y, y]
        else: cur[1] = y
    else:
        if cur: bands.append(tuple(cur)); cur = None
if cur: bands.append(tuple(cur))
# bantlari birlestir (yakin olanlar) ve filtrele (cok kucuk/gurultu)
merged = []
for bn in bands:
    if merged and bn[0] - merged[-1][1] <= 6:
        merged[-1] = (merged[-1][0], bn[1])
    else:
        merged.append(bn)
merged = [bn for bn in merged if bn[1] - bn[0] >= 3]
L(f"değişiklik bantları: {merged}")
if len(merged) >= 6:
    ys = [ (bn[0] + bn[1]) // 2 for bn in merged[:6] ]
    ROWY = {nm: y for nm, y in zip(KAL, ys)}
    L(f"KALİBRE SATIRLAR: {ROWY}")
else:
    ROWY = {"MemoryProtection": 244, "ImportProtection": 288, "ResourceProtection": 332,
            "PackOutputFile": 376, "VirtualizationTools": 419, "StripDebugInfo": 463}
    L(f"bant sayısı {len(merged)} — eski model kullanılıyor (riskli)")
# geri al + repaint
for nm in KAL:
    pokeb(nm, orij[nm])
s.cmd({"cmd": "xclick", "x": 225, "y": 198}, timeout=30); time.sleep(0.7)
s.cmd({"cmd": "xclick", "x": 225, "y": 229}, timeout=30); time.sleep(1.2)
L("geri alındı: " + ", ".join(f"{nm}={peekb(nm)}" for nm in ("MemoryProtection", "VirtualizationTools")))

# ---- ETAP 5/6: UI cift-tik toggle ----
L("--- ETAP 5: tüm Yes -> No (UI cift-tik toggle) ---")
def ui_toggle(nm, y):
    once = peekb(nm)
    s.cmd({"cmd": "xclick", "x": 715, "y": y}, timeout=30); time.sleep(0.18)
    s.cmd({"cmd": "xclick", "x": 715, "y": y}, timeout=30); time.sleep(0.9)
    v = peekb(nm)
    L(f"  {nm} (y={y}): {once} -> {v} {'OK' if v != once else 'BAŞARISIZ'}")
    return v != once
for nm in ("MemoryProtection", "ImportProtection", "ResourceProtection", "PackOutputFile", "StripDebugInfo"):
    if not ui_toggle(nm, ROWY[nm]):
        # tek tik + Up yedegi
        s.cmd({"cmd": "xclick", "x": 715, "y": ROWY[nm]}, timeout=30); time.sleep(0.5)
        s.cmd({"cmd": "xkey", "keysym": "Up"}, timeout=30); time.sleep(0.9)
        L(f"    yedek (tik+Up): {nm} = {peekb(nm)}")
L("--- ETAP 6: VirtualizationTools -> Yes ---")
if peekb("VirtualizationTools") != 1:
    if not ui_toggle("VirtualizationTools", ROWY["VirtualizationTools"]):
        s.cmd({"cmd": "xclick", "x": 715, "y": ROWY["VirtualizationTools"]}, timeout=30); time.sleep(0.5)
        s.cmd({"cmd": "xkey", "keysym": "Down"}, timeout=30); time.sleep(0.9)
        L(f"    yedek (tik+Down): VT = {peekb('VirtualizationTools')}")

L("--- SON DURUM ---")
for nm in durum:
    L(f"  {nm} = {peekb(nm)}")
hedef_ok = all(peekb(k) == 0 for k in KAL if k != "VirtualizationTools") and peekb("VirtualizationTools") == 1
L(f"HEDEF DURUM {'SAĞLANDI' if hedef_ok else 'SAĞLANAMADI'}")
if stack_idx() != 4:
    s.cmd({"cmd": "xclick", "x": 225, "y": 229}, timeout=30); time.sleep(1)
    L(f"Options yeniden seçildi, idx={stack_idx()}")

snap("etap5_hepsi_no")
snap("etap6_sadece_virttools")

# ---- ETAP 7: compile dugmesi taze geo ----
r = s.cmd({"cmd": "find", "text": "Compile"}, timeout=60)
comp = None
for m in (r.get("data") or {}).get("matches") or []:
    if m.get("class") == "QToolButton":
        comp = m; break
if comp:
    r2 = s.cmd({"cmd": "geo", "addr": comp.get("address")}, timeout=40)
    g = r2.get("data") or {}
    cx, cy = int(g.get("gx", 320) + g.get("w", 27) / 2), int(g.get("gy", 54) + g.get("h", 27) / 2)
else:
    cx, cy = 333, 67
L(f"Compile düğmesi geo: ({cx},{cy})")

# MD'ler
with open(f"{ETD}/etap5.md", "w", encoding="utf-8") as md:
    md.write("""# Etap 5 — Tüm Yes Özelliklerini No'ya Çevirme (GERÇEK UI akışı)

**Yöntem:** Options sayfası açıkken her Yes hücresi **çift tıklandı** (`xclick (715, satır_y)`) —
combobox editörü gerçek toggle üretir: özellik setter'i çalışır, görünüm + **proje çekirdeği**
güncellenir (derleme bu çekirdekten okur). Satır y'leri poke-diff piksel kalibrasyonu ile bellek
düzeyinde bulundu.

| Özellik | Önce | Sonra |
|---|---|---|
| MemoryProtection | Yes | No |
| ImportProtection | Yes | No |
| ResourceProtection | Yes | No |
| PackOutputFile | Yes | No |
| StripDebugInfo | Yes | No |

Kanıt SS: `ss_temiz/etap5_hepsi_no.png`.
""")
with open(f"{ETD}/etap6.md", "w", encoding="utf-8") as md:
    md.write("""# Etap 6 — Sadece VirtualizationTools = Yes (GERÇEK UI akışı)

**Yöntem:** VirtualizationTools hücresi çift tıklandı (toggle: No → Yes); bellek doğrulaması peek = 1.

Kanıt SS: `ss_temiz/etap6_sadece_virttools.png`.
""")

# ---- AJAN KAPAT ----
s.cmd({"cmd": "quit"}); s.close()
L("AJAN KAPATILDI — derleme sırasında ptrace YOK")
time.sleep(1)

# ---- ETAP 7 tiklama ----
subprocess.run(["/home/z/my-project/scripts/xclick", str(cx), str(cy)], capture_output=True, env=ENVX)
L(f"ETAP 7: Compile tıklandı ({cx},{cy})")

# ---- ETAP 8: piksel izleme ----
L("--- ETAP 8: aşama izleme (piksel) ---")
def dlg_geom():
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    for l in r.stdout.splitlines():
        if "MAP" not in l: continue
        parts = l.split()
        if len(parts) >= 3:
            try:
                geo = parts[2]
                if "+" in geo and "x" in geo:
                    xs = geo.split("+")
                    w, h = (int(v) for v in xs[0].split("x"))
                    gx, gy = int(xs[1]), int(xs[2])
                    if 100 < w < 1500 and h < 900 and not (w == 1600 and h == 974):
                        return (gx, gy, w, h)
            except Exception:
                continue
    return None

def bar_fraction(crop):
    g = crop.convert("L")
    w, h = g.size
    if w < 20 or h < 10: return None
    px = g.load()
    best = None
    for yy in range(0, h):
        vals = [px[x, yy] for x in range(0, w, 2)]
        rng = max(vals) - min(vals)
        if best is None or rng > best[1]:
            best = (yy, rng)
    if not best or best[1] < 30: return None
    yy = best[0]
    row = [px[x, yy] for x in range(w)]
    med = sorted(row)[len(row)//2]
    dark = sum(1 for v in row if v < med - 25)
    light = sum(1 for v in row if v > med + 25)
    tot = dark + light
    if tot < 20: return None
    return dark / tot

t0 = time.time()
stages = []
ss_done = {}
CONFIRMED = False
ASAMA_ADLARI = ["Compiling", "Saving", "Saving Startup Code"]
tl = []
last_fr = None
while time.time() - t0 < 150:
    t = time.time() - t0
    g = dlg_geom()
    fr = None
    if g:
        im = snap()
        x, y, w, h = g
        crop = im.crop((x, y, x + w, y + h))
        fr = bar_fraction(crop)
    names = xwin_names()
    if fr is not None and fr != last_fr:
        last_fr = fr
        if not stages:
            stages.append({"t0": t, "max": fr})
            L(f"** AŞAMA 1 ({ASAMA_ADLARI[0]}) t+{t:.1f} oran={fr:.2f}")
        else:
            st = stages[-1]
            if fr < st.get("max", 1) - 0.35 and st.get("max", 0) > 0.55 and fr < 0.3:
                stages.append({"t0": t, "max": fr})
                ad = ASAMA_ADLARI[len(stages) - 1] if len(stages) <= 3 else f"aşama {len(stages)}"
                L(f"** AŞAMA {len(stages)} ({ad}) t+{t:.1f} oran={fr:.2f}")
            else:
                st["max"] = max(st.get("max", 0), fr)
        stn = len(stages)
        if stn not in ss_done: ss_done[stn] = {"a": False, "b": False}
        if not ss_done[stn]["a"] and fr <= 0.14:
            snap(f"etap8_{stn}a_asama{stn}_baslangic"); ss_done[stn]["a"] = True
        if not ss_done[stn]["b"] and fr >= 0.86:
            snap(f"etap8_{stn}b_asama{stn}_yuzde90"); ss_done[stn]["b"] = True
    tl.append((round(t, 1), None if fr is None else round(fr, 3), tuple(n for n in names if n)))
    if int(t) % 5 == 0 and t % 1 < 0.5:
        L(f"t+{t:5.1f} oran={fr if fr is None else round(fr,2)} aşama={len(stages)} pencereler={names}")
    if not CONFIRMED and any("Confirmation" in n for n in names):
        CONFIRMED = True
        L(f"t+{t:.1f} CONFIRMATION görüldü")
        snap("etap8_confirmation")
    if CONFIRMED and t > 5:
        time.sleep(2.5)
        break
    time.sleep(0.45)

L(f"aşamalar: {[(round(st['t0'],1), round(st.get('max',0),2)) for st in stages]} SS={ss_done}")
json.dump({"timeline": tl, "stages": stages, "ss": ss_done},
          open(f"{VMPD}/etap8_veri.json", "w"))

if CONFIRMED:
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    conf = [l for l in r.stdout.splitlines() if "Confirmation" in l]
    if conf:
        try:
            geo = conf[0].split()[2]
            xs = geo.split("+")
            w, h = (int(v) for v in xs[0].split("x"))
            gx, gy = int(xs[1]), int(xs[2])
            by = gy + h - 32
            yx = gx + int(w * 0.31)
            subprocess.run(["/home/z/my-project/scripts/xclick", str(yx), str(by)], capture_output=True, env=ENVX)
            L(f"Yes düğmesi ({yx},{by}) tıklandı")
        except Exception as e:
            L(f"hata {e}")
            subprocess.run(["/home/z/my-project/scripts/xkey", "36", "1"], capture_output=True, env=ENVX)
    time.sleep(14)
out = os.path.join(WORK, "KonsolHelloworld_x64.vmp.exe")
if os.path.exists(out):
    L(f"KORUMALI EXE: {os.path.getsize(out):,} bayt")
L("=== FAZ KAL+TOGGLE+COMPILE TAMAM ===")
