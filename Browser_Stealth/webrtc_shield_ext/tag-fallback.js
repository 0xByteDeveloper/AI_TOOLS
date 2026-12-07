/* tag-fallback.js — Firefox / eski Chromium için MAIN-world enjeksiyonu.
 * "world": "MAIN" desteklemeyen motorlarda bu içerik script'i inject.js'i
 * <script> etiketi olarak sayfaya enjekte eder (Chrome'da inject.js zaten
 * MAIN world'de çalıştığından etiket YOK sayılır — çift yükleme güvenli,
 * __WRTC_SHIELD__ kilidi idempotent).
 */
(() => {
  if (window.__WRTC_SHIELD_LOADED__) return;   // etiketi bir kez ekle
  window.__WRTC_SHIELD_LOADED__ = true;
  if (window.__WRTC_SHIELD__) return;          // MAIN world zaten yüklü mü?
  try {
    const s = document.createElement('script');
    s.src = chrome.runtime.getURL('inject.js');
    s.onload = () => s.remove();
    (document.head || document.documentElement).appendChild(s);
  } catch (e) {
    // chrome.runtime yoksa (aynı dünyada zaten) — bir şey yapma
  }
})();
