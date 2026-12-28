#!/usr/bin/env python3
"""fx6d_ayar.py — Compilation Type=Ultra + Complexity=40 (VLM dogrulamali, dinamik).
1) deneme dugumu sec (property grid acik)
2) cift-tik (715,145): Virtualization->Mutation->Ultra (VLM ile kontrol)
3) cift-tik (715,171) + '40' yaz + Return (LD_LIBRARY_PATH dogru!)
SS: etap9, etap10"""
import sys, json, time, subprocess, os, signal
sys.path.insert(0, "/home/z/my-project/scripts")
from agentlib import AgentSess
from PIL import Image

VMPD = "/home/z/my-project/vmprotect"
SSD = f"{VMPD}/ss_fonksiyon"
ENVX = dict(os.environ, DISPLAY=":95", LD_LIBRARY_PATH="/home/z/my-project/toolchain/xlibs")
XKEY = "/home/z/my-project/scripts/xkey"
LOG = f"{VMPD}/fx6d.log"
log = open(LOG, "w")
def L(m):
    print(m, flush=True); log.write(str(m) + "\n"); log.flush()

def snap(name, stop=True):
    if stop:
        try: os.kill(pid, signal.SIGSTOP); time.sleep(0.25)
        except Exception: pass
    subprocess.run(["/home/z/my-project/scripts/xsnap", f"{SSD}/{name}.ppm"],
                   capture_output=True, env=ENVX)
    if stop:
        try: os.kill(pid, signal.SIGCONT)
        except Exception: pass
    im = Image.open(f"{SSD}/{name}.ppm"); im.save(f"{SSD}/{name}.png")
    os.remove(f"{SSD}/{name}.ppm")
    L(f"[SS] {name}.png")

def fresh():
    subprocess.run(["/home/z/my-project/scripts/xsnap", "/tmp/f6d.ppm"], capture_output=True, env=ENVX)
    im = Image.open("/tmp/f6d.ppm"); im.save("/tmp/f6d.png")
    os.remove("/tmp/f6d.ppm")

def vlm(prompt, path, tmo=100):
    r = subprocess.run(["timeout", str(tmo), "z-ai", "vision", "-p", prompt, "-i", path],
                       capture_output=True, text=True)
    out = r.stdout
    i = out.find('"content"')
    return out[i+11:i+250] if i >= 0 else "VLM_ERR"

st = json.load(open(f"{VMPD}/fxZINCIR_state.json"))
pid = st["pid"]
L(f"PID={pid}")

def newsess(tag):
    s = AgentSess(pid, f"{VMPD}/fx6d_{tag}_agent.jsonl")
    s.cmd({"cmd": "attach", "pid": pid}, timeout=90)
    s.cmd({"cmd": "analyze"}, timeout=300)
    return s

def stopsess(s):
    try:
        s.cmd({"cmd": "quit"}); s.close()
    except Exception: pass
    time.sleep(1.5)

# deneme dugumu sec -> property grid
s = newsess("e0")
s.cmd({"cmd": "xclick", "x": 225, "y": 154}, timeout=30)
stopsess(s)
time.sleep(3)
fresh()
v = vlm("Is the right pane a property grid with CompilationType and Complexity rows? What are their current values? Answer very briefly.", "/tmp/f6d.png")
L(f"grid kontrol: {v[:120]}")

# ---- Compilation Type -> Ultra ----
for i in range(5):
    s = newsess("ct")
    s.cmd({"cmd": "xclick", "x": 715, "y": 145}, timeout=30); time.sleep(0.3)
    s.cmd({"cmd": "xclick", "x": 715, "y": 145}, timeout=30)
    stopsess(s)
    time.sleep(3.0)
    fresh()
    v = vlm("What is the CompilationType value? Answer with only the value.", "/tmp/f6d.png")
    L(f"  cift-tik #{i+1}: CT = {v[:80]}")
    if "Ultra" in v:
        break
assert "Ultra" in v, "Ultra ayarlanamadi"
snap("etap9_compilation_type_ultra")
L("Compilation Type = Ultra ✓")

# ---- Complexity -> 40 ----
s = newsess("cx")
s.cmd({"cmd": "xclick", "x": 715, "y": 171}, timeout=30); time.sleep(0.3)
s.cmd({"cmd": "xclick", "x": 715, "y": 171}, timeout=30)
stopsess(s)
time.sleep(2.5)   # editor acilsin (ajans yokken isler!)
subprocess.run([XKEY, "13"], capture_output=True, env=ENVX); time.sleep(0.2)
subprocess.run([XKEY, "19"], capture_output=True, env=ENVX); time.sleep(0.4)
subprocess.run([XKEY, "36"], capture_output=True, env=ENVX)
time.sleep(3.0)
fresh()
v = vlm("What is the Complexity value? Answer with only the value.", "/tmp/f6d.png")
L(f"Complexity = {v[:80]}")
if "40" not in v:
    # editor hala acik olabilir — tekrar yaz
    subprocess.run([XKEY, "13"], capture_output=True, env=ENVX); time.sleep(0.2)
    subprocess.run([XKEY, "19"], capture_output=True, env=ENVX); time.sleep(0.4)
    subprocess.run([XKEY, "36"], capture_output=True, env=ENVX)
    time.sleep(3.0)
    fresh()
    v = vlm("What is the Complexity value? Answer with only the value.", "/tmp/f6d.png")
    L(f"  2. deneme: Complexity = {v[:80]}")
snap("etap10_complexity_40")
L("=== FX6D TAMAM ===")
