/* inject.js — WebRTC Shield ana yaması (MAIN world, document_start).
 *
 * NE YAPAR
 *   RTCPeerConnection'ı sarar: srflx (sunucu refleks = GERÇEK/PUBLIC IP)
 *   ve relay candidate'ları HİÇ YAYMAZ; host candidate'lardan mDNS (.local)
 *   olmayanları da yutar. WebRTC AÇIK kalır (kanal kurulur, medya çalışır)
 *   → 'WebRTC disabled' bot sinyali vermez; iphey/browserleaks
 *   'WebRTC IP: null' görür.
 *
 * KANIT (tur-4/5 ölçümleri)
 *   - v3 JS filtresi: 'WebRTC IP: null' (patchright-ultra+LVP koşusu)
 *   - filtresiz: 47.57.242.119 sızdırdı (gerçek Alibaba IP)
 *   - Chrome 158 --force-webrtc-ip-handling-policy bayrağı ÖLDÜ (4 kombinasyon
 *     testi) → tek yol JS candidate filtresi VEYA udpguard/webrtc_shield.so
 *
 * NOT: Bu dosya Chrome 111+ 'world: MAIN' yoluyla ÇALIŞIR; Firefox'ta
 * tag-fallback.js bu kodu <script> etiketiyle enjekte eder (aynı kod).
 */
(() => {
  if (window.__WRTC_SHIELD__) return;
  window.__WRTC_SHIELD__ = true;

  const isPublicCand = (c) => !!(c && (
    c.includes(' typ srflx') ||
    c.includes(' typ relay') ||
    (c.includes(' typ host') && !c.includes('.local '))
  ));

  const wrapCb = (cb) => (ev) => {
    if (ev && ev.candidate && isPublicCand(ev.candidate.candidate))
      return;                       // gerçek IP taşıyan candidate: sessizce yut
    return cb(ev);
  };

  const OrigPC = window.RTCPeerConnection ||
                 window.webkitRTCPeerConnection;
  if (!OrigPC) return;

  const wrapped = function (cfg, ...rest) {
    const pc = new OrigPC(cfg, ...rest);

    // 1) addEventListener('icecandidate', ...) sarması
    const origAdd = pc.addEventListener.bind(pc);
    pc.addEventListener = function (type, cb, ...r) {
      if (type === 'icecandidate' && typeof cb === 'function')
        return origAdd(type, wrapCb(cb), ...r);
      return origAdd(type, cb, ...r);
    };

    // 2) pc.onicecandidate = cb ataması sarması (öz descriptor)
    try {
      const desc = Object.getOwnPropertyDescriptor(
        Object.getPrototypeOf(pc), 'onicecandidate');
      let _cb = null;
      Object.defineProperty(pc, 'onicecandidate', {
        get: () => _cb,
        set: (cb) => {
          _cb = cb;
          if (desc && desc.set)
            desc.set.call(pc, cb ? wrapCb(cb) : cb);
        },
        configurable: true,
        enumerable: true,
      });
    } catch (e) {}

    // 3) stat API'den de srflx sızmasın (getStats)
    try {
      const origStats = pc.getStats.bind(pc);
      pc.getStats = function (...a) {
        return origStats(...a).then(report => {
          for (const row of report.values ? report.values() : []) {
            if (row && row.type === 'srflx' && 'ip' in row && row.ip) {
              try { report.delete ? report.delete(row) : null; } catch (e) {}
            }
          }
          return report;
        });
      };
    } catch (e) {}

    return pc;
  };

  wrapped.prototype = OrigPC.prototype;
  try {
    Object.defineProperty(wrapped, 'name',
      { value: 'RTCPeerConnection' });
  } catch (e) {}

  const pcStr = 'function RTCPeerConnection() { [native code] }';
  wrapped.toString = function toString() { return pcStr; };

  window.RTCPeerConnection = wrapped;
  if (window.webkitRTCPeerConnection)
    window.webkitRTCPeerConnection = wrapped;
})();
