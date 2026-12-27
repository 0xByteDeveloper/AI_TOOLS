#!/usr/bin/env python3
"""etap789_v3.py — Etap 7/8/9: derleme + aşama SS taraması + watch olayları +
Confirmation SS + yanıt. HelperDebug izleyicisi KABUKTAN ayrı çalıştırılır.
Kullanım: python3 etap789_v3.py <VMP_LINUX_PID>"""
import json, os, signal, subprocess, sys, time
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess

LINUX_PID = int(sys.argv[1])
SSD = "/home/z/my-project/vmprotect/ss"
WORK = "/home/z/my-project/vmprotect/wineprefix/drive_c/work"
LOG = "/home/z/my-project/vmprotect/etapZ789_surucu.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(m + "\n"); log.flush()

def xwins():
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True,
                       text=True, env=dict(os.environ, DISPLAY=":95"))
    return r.stdout

def xclick(x, y):
    subprocess.run(["/home/z/my-project/scripts/xclick", str(x), str(y)],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))

# eski ciktiyi sil
old = os.path.join(WORK, "KonsolHelloworld_x64.vmp.exe")
if os.path.exists(old):
    os.remove(old); L("eski cikti silindi")

# ajan baslangic
s = AgentSess(LINUX_PID, "/home/z/my-project/vmprotect/etapZ789_agent.jsonl")
s.cmd({"cmd": "attach", "pid": LINUX_PID})
s.cmd({"cmd": "analyze"}, timeout=150)

# ---- ETAP 7: Compile dugmesi bellekte + XTEST tik (333,67) ----
L("--- ETAP 7: Compile tiklamasi (333,67) ---")
r = s.cmd({"cmd": "find", "text": "Compile"}, timeout=90)
ms = (r.get("data") or {}).get("matches") or []
if ms:
    L(f"Compile dugmesi bellekte: {ms[0].get('class')} rect={ms[0].get('rect')} (araç çubuğu: ekran=geo+26)")
xclick(333, 67)
L("XTEST tiklandi")

# ---- ETAP 8: watch (olay akisi) + SS taramasi es zamanli ----
L("--- ETAP 8: derleme izleme (watch + SS taraması) ---")
import threading
watch_events = []
def run_watch():
    r = s.cmd({"cmd": "watch", "seconds": 20}, timeout=120)
    d = (r.get("data") or {})
    watch_events.extend(d.get("events") or [])
    watch_events.append({"__done": True})
th = threading.Thread(target=run_watch); th.start()

timeline = []
t0 = time.time()
i = 0
confirmed_at = None
while time.time() - t0 < 30:
    i += 1
    # SS canli (XGetImage anliktir; SIGSTOP derlemeyi bozuyor — v3.1)
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/etap8_sweep_{i:02d}.ppm"],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))
    from PIL import Image
    try:
        im = Image.open(f"{SSD}/etap8_sweep_{i:02d}.ppm"); im.save(f"{SSD}/etap8_sweep_{i:02d}.png")
        os.remove(f"{SSD}/etap8_sweep_{i:02d}.ppm")
    except Exception as e:
        L(f"SS hatası {e}")
    w = xwins()
    state = []
    for l in w.splitlines():
        if "MAP" in l:
            nm = l.split("name=")[-1]
            state.append(nm if nm else "(anon)")
    t = time.time() - t0
    timeline.append((t, state))
    L(f"t+{t:5.1f}  SS_{i:02d}  pencereler={state}")
    if confirmed_at is None and any("Confirmation" in x for x in state):
        confirmed_at = t
        L(f"t+{t:.1f} CONFIRMATION görüldü")
    time.sleep(1.6)

th.join(timeout=140)
L("--- watch olayları ---")
for e in watch_events:
    L("  " + str(e)[:160])

# ---- Confirmation SS + yanit ----
if confirmed_at is not None:
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/etap8_confirmation.ppm"],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))
    from PIL import Image
    im = Image.open(f"{SSD}/etap8_confirmation.ppm"); im.save(f"{SSD}/etap8_confirmation.png")
    os.remove(f"{SSD}/etap8_confirmation.ppm")
    L("[SS] etap8_confirmation.png kaydedildi (7. kanıt SS)")
    # dugme metinleri bellekten
    r = s.cmd({"cmd": "forms", "deep": True}, timeout=120)
    conf_buttons = []
    for f in (r.get("data") or {}).get("forms", []):
        t = str(f.get("title", ""))
        if "confirmation" in t.lower():
            L(f"Confirmation formu: title={t!r} rect={f.get('rect')} wc={f.get('widgetCount')}")
            for w in (f.get("widgets") or []):
                L(f"    {w.get('class')} text={w.get('text')!r} rect={w.get('rect')}")
                if "Button" in str(w.get("class", "")) and w.get("text") in ("Yes", "No", "&Yes", "&No"):
                    conf_buttons.append(w)
    if conf_buttons:
        yes = [b for b in conf_buttons if "Yes" in str(b.get("text"))]
        b = yes[0] if yes else conf_buttons[0]
        rect = b.get("rect") or {}
        gx, gy = rect.get("gx", 0) or 0, rect.get("gy", 0) or 0
        w, h = rect.get("w", 60) or 60, rect.get("h", 23) or 23
        cx, cy = int(gx + w / 2), int(gy + h / 2)
        L(f"Yes dugmesi ekranda ({cx},{cy}) — tiklaniyor")
        xclick(cx, cy)
    else:
        s.cmd({"cmd": "xkey", "keysym": "Return"}, timeout=30)
        L("Yes bulunamadi — Enter gonderildi")
    time.sleep(3.0)
else:
    L("UYARI: Confirmation gorulmedi")

s.cmd({"cmd": "quit"}); s.close()
out = os.path.join(WORK, "KonsolHelloworld_x64.vmp.exe")
if os.path.exists(out):
    L(f"KORUMALI EXE: {out} ({os.path.getsize(out):,} bayt)")
L("=== SURUCU BITTI ===")
