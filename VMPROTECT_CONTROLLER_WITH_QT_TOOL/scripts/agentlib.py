#!/usr/bin/env python3
"""agentlib.py — uqt_agent JSON-lines oturum sürücüsü (ortak kütüphane)."""
import json, os, subprocess, sys, time

AGENT = "/home/z/my-project/umvp_v34/uqt_agent"
ENV = dict(os.environ, DISPLAY=":95")
ENV["LD_LIBRARY_PATH"] = "/home/z/my-project/toolchain/xlibs:" + ENV.get("LD_LIBRARY_PATH", "")

class AgentSess:
    def __init__(self, pid, log_path=None, extra_env=None):
        self.env = dict(ENV)
        if extra_env: self.env.update(extra_env)
        self.proc = subprocess.Popen(
            [AGENT, "--pid", str(pid)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL, env=self.env)  # binary modda
        self.seq = 0
        self.log = open(log_path, "a", encoding="utf-8") if log_path else None

    def cmd(self, j, timeout=120):
        """Bir komut gönder, aynı 'cmd' adlı yanıtı bekle. Yanıtsız kalırsa None.
        Not: seq'i ajan kendisi atar; eşleşmeyi 'cmd' alanıyla yaparız."""
        j = dict(j)
        j.pop("seq", None)          # ajan kendi seq'ini yönetir — karışmasın
        line = json.dumps(j, ensure_ascii=False)
        if self.log:
            self.log.write(line + "\n"); self.log.flush()
        self.proc.stdin.write((line + "\n").encode("utf-8"))
        self.proc.stdin.flush()
        want = j.get("cmd")
        deadline = time.time() + timeout
        import select
        while True:
            remaining = deadline - time.time()
            if remaining <= 0:
                return None
            r, _, _ = select.select([self.proc.stdout], [], [], remaining)
            if not r:
                continue
            line = self.proc.stdout.readline()   # bayt satır
            if not line:
                return None
            s = line.strip().decode("utf-8", "replace")
            if not s.startswith("{"):
                continue
            try:
                d = json.loads(s)
            except Exception:
                continue
            # kendi komutumuzun yanıtını bekle (ajan bazen önceki komutun
            # yanıtını/tekrarını basabilir)
            if d.get("cmd") != want:
                continue
            if self.log:
                self.log.write(s + "\n"); self.log.flush()
            return d

    def cmd_first(self, j):
        """attach sonrasi ilk yanit (banner) atlanir."""
        return self.cmd(j)

    def close(self):
        try:
            self.cmd({"cmd": "quit"})
        except Exception:
            pass
        try:
            self.proc.stdin.close()
        except Exception:
            pass
        try:
            self.proc.wait(timeout=5)
        except Exception:
            self.proc.kill()
        if self.log:
            self.log.close()
