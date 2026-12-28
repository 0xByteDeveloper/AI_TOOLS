#!/usr/bin/env python3
"""fx9_derle.py — COMPILE + ASAMA SS'leri:
1) Compile tikla (konsol onunde degil — temiz ekran)
2) hizli kare yakalama (ajansiz, ~0.15sn)
3) VLM ile karelerden asama + % okuma
4) asama SS'leri: compiling/saving/saving startup code (baslangic + %90)
5) Confirmation SS + Return (Yes) + konsolu PID ile kapat
6) korumali exe dogrulama
"""
import sys, json, time, subprocess, os, signal
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess
from PIL import Image, ImageChops

VMPD = "/home/z/my-project/vmprotect"
SSD = f"{VMPD}/ss_fonksiyon"
WORK = f"{VMPD}/wineprefix/drive_c/work"
FRD = f"{SSD}/frames"
ENVX = dict(os.environ, DISPLAY=":95", LD_LIBRARY_PATH="/home/z/my-project/toolchain/xlibs")
XKEY = "/home/z/my-project/scripts/xkey"
os.makedirs(FRD, exist_ok=True)
for f in os.listdir(FRD):
    os.remove(os.path.join(FRD, f))
LOG = f"{VMPD}/fx9.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(str(m) + "\n"); log.flush()

def xwinlist():
    r = subprocess.run(["/home/z/my-project/scripts/xwinlist"], capture_output=True, text=True, env=ENVX)
    return [l for l in r.stdout.splitlines() if "MAP" in l]

st = json.load(open(f"{VMPD}/fxZINCIR_state.json"))
pid = st["pid"]
out = os.path.join(WORK, "KonsolHelloworld_x64.vmp.exe")
if os.path.exists(out): os.remove(out)

# ---- Compile dugmesi ----
s = AgentSess(pid, f"{VMPD}/fx9_agent.jsonl")
s.cmd({"cmd": "attach", "pid": pid}, timeout=90)
s.cmd({"cmd": "analyze"}, timeout=300)
r = s.cmd({"cmd": "find", "text": "Compile"}, timeout=60)
comp = next((m for m in (r.get("data") or {}).get("matches") or [] if m.get("class") == "QToolButton"), None)
assert comp, "Compile dugmesi yok"
r = s.cmd({"cmd": "geo", "addr": comp.get("address")}, timeout=40)
g = (r.get("data") or {})
cx, cy = int(g.get("gx", 320)) + int(g.get("w", 27)) // 2, int(g.get("gy", 54)) + int(g.get("h", 27)) // 2
s.cmd({"cmd": "xclick", "x": cx, "y": cy}, timeout=30)
s.cmd({"cmd": "quit"}); s.close()
L(f"Compile tiklandi ({cx},{cy})")

# ---- hizli kare yakalama ----
frames = []       # (num, t)
conf_t = None
t0 = time.time()
i = 0
while time.time() - t0 < 60:
    t = time.time() - t0
    i += 1
    fp = f"{FRD}/f{i:03d}.ppm"
    subprocess.run(["/home/z/my-project/scripts/xsnap", fp], capture_output=True, env=ENVX)
    try:
        im = Image.open(fp); im.save(f"{FRD}/f{i:03d}.png"); os.remove(fp)
        frames.append((i, round(t, 2)))
    except Exception:
        pass
    wl = xwinlist()
    if conf_t is None and any("Confirmation" in w for w in wl):
        conf_t = round(time.time() - t0, 2)
        L(f"t+{conf_t}: Confirmation gorundu — SS + kare durduruluyor")
        subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/etap14_confirmation.ppm"],
                       capture_output=True, env=ENVX)
        im = Image.open(f"{SSD}/etap14_confirmation.ppm"); im.save(f"{SSD}/etap14_confirmation.png")
        os.remove(f"{SSD}/etap14_confirmation.ppm")
        L("[SS] etap14_confirmation")
        break
    time.sleep(0.12)
L(f"toplam kare: {len(frames)}, derleme suresi ~{conf_t or 60}s")

# ---- VLM ile asama tespiti (tum degisimli kareler degil, secilmis ornekler) ----
def vlm_frame(num, prompt):
    p = f"{FRD}/f{num:03d}.png"
    r = subprocess.run(["timeout", "90", "z-ai", "vision", "-p", prompt, "-i", p],
                       capture_output=True, text=True)
    out = r.stdout
    i = out.find('"content"')
    return out[i+11:i+250] if i >= 0 else "VLM_ERR"

# once hangi kareler degisimli? (ilerleme diyalogu pikselleri degisiyor)
info = {}
prev = None
changed_frames = []
for num, t in frames:
    p = f"{FRD}/f{num:03d}.png"
    try:
        im = Image.open(p).convert("L")
    except Exception:
        continue
    if prev is not None:
        d = ImageChops.difference(prev, im)
        h = d.histogram(); total = sum(h)
        ratio = sum(h[18:]) / total if total else 0
        info[num] = ratio
        if ratio > 0.0004:
            changed_frames.append(num)
    prev = im
L(f"degisimli kareler: {changed_frames[:40]}")

# VLM: degisimli karelerden orneklem (ilk 3, orta, son 3) + ilk/son kare
if changed_frames:
    picks = []
    for j in (0, 1, 2):
        if j < len(changed_frames): picks.append(changed_frames[j])
    mid = len(changed_frames) // 2
    if mid < len(changed_frames): picks.append(changed_frames[mid])
    for j in (len(changed_frames)-3, len(changed_frames)-2, len(changed_frames)-1):
        if j >= 0 and j < len(changed_frames): picks.append(changed_frames[j])
else:
    picks = [f for f, t in frames[:3]]
results = {}
for num in picks:
    v = vlm_frame(num, "VMProtect derleme ilerleme diyalogu. Asama metnini (Compiling.../Saving.../Saving Startup Code...) VE yuzdeyi/yuzde yoksa progress bar dolulugunu kisaca soyle. Ornek: 'Compiling... 45%'. Diyalog gorunmuyorsa 'diyalog yok' de.")
    results[num] = v
    L(f"  f{num:03d}: {v[:110]}")
json.dump({"frames": frames, "changed": changed_frames, "vlm": {str(k): v for k, v in results.items()}},
          open(f"{VMPD}/fx9_frames.json", "w"))
L("=== FX9 KARE KISMI TAMAM ===")
