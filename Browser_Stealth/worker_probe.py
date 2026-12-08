#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""worker_probe.py — TUR-7: ana iş parçacığı vs Worker uyuşmazlığını ölçer.
devbrowser'in 'hasInconsistentWorkerValues' sinyalinin kaynağını bulur."""
import json
import sys

sys.path.insert(0, "/home/z/my-project/AI_TOOLS/Browser_Stealth")
import stealth_combo as sc          # noqa: E402
import lvp_persona                  # noqa: E402

JS = r"""
() => {
  return new Promise(resolve => {
    const keys = ['hardwareConcurrency', 'deviceMemory', 'platform', 'userAgent'];
    const main = {};
    for (const k of keys) {
      try { main[k] = navigator[k]; } catch (e) { main[k] = 'ERR:' + e.name; }
    }
    try { main.userAgentData = navigator.userAgentData
        ? navigator.userAgentData.brands.map(b => b.brand + '@' + b.version).join(',')
        : null; } catch (e) { main.userAgentData = 'ERR'; }
    const src = "onmessage = e => {" +
      "const o = {};" +
      "for (const k of ['hardwareConcurrency','deviceMemory','platform','userAgent'])" +
      "  try { o[k] = navigator[k]; } catch (err) { o[k] = 'ERR:' + err.name; }" +
      "try { o.userAgentData = navigator.userAgentData" +
      "  ? navigator.userAgentData.brands.map(b=>b.brand+'@'+b.version).join(',') : null; } catch (err) { o.userAgentData='ERR'; }" +
      "postMessage(o); };";
    const w = new Worker(URL.createObjectURL(new Blob([src], {type: 'application/javascript'})));
    const t = setTimeout(() => { resolve({main, worker: 'TIMEOUT'}); }, 6000);
    w.onmessage = (ev) => {
      clearTimeout(t);
      resolve({main, worker: ev.data});
    };
    w.postMessage('go');
  });
}
"""


def main():
    proxy = "http://127.0.0.1:18081"
    eng = sc.resolve_engine("patchright-god")
    sess = eng(proxy, "windows")
    try:
        sess.goto("https://bot.sannysoft.com/", settle=3)
        res = sess.page.evaluate(JS)
        print(json.dumps(res, indent=1))
        m, w = res.get("main", {}), res.get("worker", {})
        if isinstance(w, dict):
            print("\n=== UYUMSUZLUKLAR:")
            n = 0
            for k in set(list(m) + list(w)):
                if m.get(k) != w.get(k):
                    print(f"  ✗ {k}: ana={m.get(k)!r}  worker={w.get(k)!r}")
                    n += 1
            if not n:
                print("  (yok — worker tutarlı)")
    finally:
        sess.close()


if __name__ == "__main__":
    main()
