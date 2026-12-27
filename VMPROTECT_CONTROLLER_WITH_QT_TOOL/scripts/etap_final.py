#!/usr/bin/env python3
"""etap_final.py — TAM FINAL AKIŞ: (3) Options seçimi kanıtı + (5/6) poke'lar
+ (7) derleme tıkı + (8) aşama izleme (propget %'ler + SS taraması) + (9) HelperDebug.
VMP taze süreç, HelperDebug izleyicisi KABUKTAN başlatılmış olmalı.
Kullanım: python3 etap_final.py <VMP_LINUX_PID>"""
import json, os, signal, subprocess, sys, time
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess

PID = int(sys.argv[1])
SSD = "/home/z/my-project/vmprotect/ss"
LOG = "/home/z/my-project/vmprotect/etapFINAL.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(str(m) + "\n"); log.flush()

def xclick(x, y):
    subprocess.run(["/home/z/my-project/scripts/xclick", str(x), str(y)],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))

s = AgentSess(PID, "/home/z/my-project/vmprotect/etapFINAL_agent.jsonl")
s.cmd({"cmd": "attach", "pid": PID})
s.cmd({"cmd": "analyze"}, timeout=150)
r = s.cmd({"cmd": "forms"}, timeout=60)
for f in (r.get("data") or {}).get("forms", []):
    if f.get("class") == "MainWindow":
        L(f"Başlık: {f.get('title')}")

# --- (3) Options seçimi (kanıt yenileme) ---
xclick(150, 217); time.sleep(1.2)   # project ağacı Options satırı
r = s.cmd({"cmd": "propget", "addr": "0x2c8bf0", "prop": "currentIndex"}, timeout=60)
L(f"merkez sayfa (Options=4): {((r.get('data') or {}).get('ints') or [None])[0]}")
r = s.cmd({"cmd": "propget", "addr": "0xb8e50", "prop": "checked"}, timeout=60)
L(f"radio project checked: {(r.get('data') or {}).get('bool')}")

# --- (5/6) poke'lar ---
L("--- ETAP 5/6: poke'lar ---")
YES5 = [("MemoryProtection", "0x7ffffe89ae58"), ("ImportProtection", "0x7ffffe89afe8"),
        ("ResourceProtection", "0x7ffffe8a4598"), ("PackOutputFile", "0x7ffffe8a4728"),
        ("StripDebugInfo", "0x7ffffe8a6548")]
for nm, a in YES5:
    r = s.cmd({"cmd": "poke", "addr": a, "val": 0, "size": 1}, timeout=60)
    L(f"poke {nm} -> 0: {r and r.get('ok')}")
r = s.cmd({"cmd": "poke", "addr": "0x7ffffe8a4c78", "val": 1, "size": 1}, timeout=60)
L(f"poke VirtualizationTools -> 1: {r and r.get('ok')}")
for nm, a in YES5 + [("VirtualizationTools", "0x7ffffe8a4c78")]:
    r = s.cmd({"cmd": "peek", "addr": a, "size": 1}, timeout=60)
    L(f"peek {nm} = {(r.get('data') or {}).get('val')}")

# --- (7) derleme tıkı ---
L("--- ETAP 7: Compile (333,67) ---")
xclick(333, 67)
L("XTEST tıklandı")

# --- (8) aşama takibi: watch + SS taraması + QProgressBar propget ---
L("--- ETAP 8: izleme ---")
import threading
watch_events = []
def run_watch():
    r = s.cmd({"cmd": "watch", "seconds": 70}, timeout=200)
    d = (r.get("data") or {})
    watch_events.extend(d.get("events") or [])
th = threading.Thread(target=run_watch); th.start()

t0 = time.time()
timeline = []
i = 0
confirmed_at = None
BAR = "0x457dc9e0"   # önceki derlemede QProgressBar buradaydı (deterministik adresler)
while time.time() - t0 < 100:
    i += 1
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/etap8_sweep_{i:02d}.ppm"],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))
    from PIL import Image
    try:
        im = Image.open(f"{SSD}/etap8_sweep_{i:02d}.ppm"); im.save(f"{SSD}/etap8_sweep_{i:02d}.png")
        os.remove(f"{SSD}/etap8_sweep_{i:02d}.ppm")
    except Exception as e:
        L(f"SS hata {e}")
    # QProgressBar değeri (bellekten)
    val = None
    r = s.cmd({"cmd": "propget", "addr": BAR, "prop": "value"}, timeout=8)
    if r and r.get("ok"):
        val = ((r.get("data") or {}).get("ints") or [None])[0]
    rr = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True,
                        text=True, env=dict(os.environ, DISPLAY=":95"))
    names = [l.split("name=")[-1] for l in rr.stdout.splitlines() if "MAP" in l]
    t = time.time() - t0
    timeline.append((t, val, names))
    L(f"t+{t:5.1f} SS_{i:02d} bar={val} pencereler={names}")
    if confirmed_at is None and any("Confirmation" in n for n in names):
        confirmed_at = t
        L(f"t+{t:.1f} CONFIRMATION görüldü")
    if confirmed_at is not None and time.time() - t0 > confirmed_at + 3:
        break
    time.sleep(1.8)

th.join(timeout=180)
L("--- watch olayları ---")
for e in watch_events:
    L("  " + str(e)[:160])
L("--- zaman çizelgesi özeti ---")
for t, val, names in timeline:
    L(f"  t+{t:5.1f} bar={val} {names}")

# --- Confirmation ---
if confirmed_at is not None:
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/etap8_confirmation.ppm"],
                   capture_output=True, env=dict(os.environ, DISPLAY=":95"))
    from PIL import Image
    im = Image.open(f"{SSD}/etap8_confirmation.ppm"); im.save(f"{SSD}/etap8_confirmation.png")
    os.remove(f"{SSD}/etap8_confirmation.ppm")
    L("[SS] etap8_confirmation.png")
    s.cmd({"cmd": "xkey", "keysym": "Return"}, timeout=30)
    L("Confirmation'a Enter (Yes) gönderildi")
    time.sleep(3.0)

s.cmd({"cmd": "quit"}); s.close()
out = "/home/z/my-project/vmprotect/wineprefix/drive_c/work/KonsolHelloworld_x64.vmp.exe"
if os.path.exists(out):
    L(f"KORUMALI EXE: {os.path.getsize(out):,} bayt")
L("=== BİTTİ ===")
