/* Panel Lab — ortak yardımcılar (vanilla JS, bağımlılık yok)
 * Her lab sayfası <script src="/lab.js"> ile bağlar, sonra `L.*` kullanır.
 * Sunucu bu dosyayı ASSET_LAB_JS olarak EXE'nin içine gömer. */
"use strict";
window.L = (function () {

  /* ---------------------------------------------------------- sabitler */
  const LABS = [
    [1, "Senkron Oynatıcı", "▶", "Video + zamanlı transkript: cümleye tıkla-atla, hız kontrolü"],
    [2, "Çift Dil", "🅰🅱", "EN|TR yan yana transkript, senkron kaydırma, çift SRT"],
    [3, "Arama & Analiz", "🔍", "Transkript içinde arama, kelime sıklığı, zaman haritası"],
    [4, "Sinematik Mod", "🎬", "Özel altyazı bindirmesi + karaoke modu"],
    [5, "Dublaj Lab", "🗣️", "Canlı Türkçe dublaj önizlemesi (tarayıcı sesiyle)"],
    [6, "AI Atölyesi", "🧠", "Özet, bölüm, anahtar kelime, SEO, sosyal, quiz"],
    [7, "Yorum Zekası", "💬", "Canlı yorum çekme + duygu/kişi/kelime analizi"],
    [8, "Video Radar", "📊", "Çoklu künye karşılaştırma + beğeni sondajı"],
    [9, "Klip Fabrikası", "✂️", "A-B döngü, alıntı koleksiyonu, klip SRT"],
    [10, "Komuta Merkezi", "⌘", "Her şey bir arada + Ctrl+K komut paleti"],
  ];

  /* ---------------------------------------------------------- yardımcılar */
  const $ = (s, r) => (r || document).querySelector(s);
  const esc = (s) => String(s == null ? "" : s).replace(/[&<>"']/g,
    c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  const fmtN = (n) => { try { return (Number(n) || 0).toLocaleString("tr-TR"); } catch { return String(n); } };
  const fmtK = (n) => {
    n = Number(n) || 0;
    if (n >= 1e9) return (n / 1e9).toFixed(1).replace(".", ",") + " Mr";
    if (n >= 1e6) return (n / 1e6).toFixed(1).replace(".", ",") + " Mn";
    if (n >= 1e3) return (n / 1e3).toFixed(1).replace(".", ",") + " B";
    return String(n);
  };
  const fmtClock = (ms) => {   // 1:02:03 / 02:03
    ms = Math.max(0, Math.floor(Number(ms) || 0));
    const s = Math.floor(ms / 1000), h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = s % 60;
    const mm = String(m).padStart(2, "0"), xx = String(x).padStart(2, "0");
    return h ? `${h}:${mm}:${xx}` : `${mm}:${xx}`;
  };
  const parseClock = (str) => {   // "1:02:03" | "02:03" | "83" (sn) → saniye
    const t = String(str || "").trim();
    if (!t) return NaN;
    const parts = t.split(":").map(p => p.trim());
    if (parts.some(p => p === "" || isNaN(Number(p)))) return NaN;
    const n = parts.map(Number);
    if (n.length === 3) return n[0] * 3600 + n[1] * 60 + n[2];
    if (n.length === 2) return n[0] * 60 + n[1];
    return n[0];
  };
  function videoId(s) {   // URL / ID → 11 karakter
    const marks = ["v=", "youtu.be/", "shorts/", "/embed/", "/live/"];
    s = String(s || "");
    for (const mk of marks) {
      let p = s.indexOf(mk);
      while (p !== -1) {
        const cand = s.substr(p + mk.length, 11);
        if (/^[A-Za-z0-9_-]{11}$/.test(cand)) return cand;
        p = s.indexOf(mk, p + 1);
      }
    }
    const t = s.trim();
    return /^[A-Za-z0-9_-]{11}$/.test(t) ? t : "";
  }
  const debounce = (fn, ms) => { let h; return (...a) => { clearTimeout(h); h = setTimeout(() => fn(...a), ms); }; };

  /* ---------------------------------------------------------- API katmanı */
  async function api(path, body) {
    const opt = body != null
      ? { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) }
      : undefined;
    let r;
    try { r = await fetch(path, opt); }
    catch (e) { throw new Error("panel sunucusuna ulaşılamadı (çalışıyor mu?)"); }
    const txt = await r.text();
    try { return JSON.parse(txt); }
    catch { throw new Error("yanıt çözümlenemedi: " + txt.slice(0, 160)); }
  }

  /* --------- tek atımlık uçlar --------- */
  async function loadTranscript(video, opts) {
    opts = opts || {};
    const body = {
      video: video,
      format: "json",                 // events[]: start_ms / dur_ms / text
      backend: opts.backend || "auto",
      timeout: opts.timeout || 30,
    };
    if (opts.lang) body.lang = opts.lang;
    if (opts.translate) body.translate = opts.translate;
    const r = await api("/api/video/transcript", body);
    if (!r.ok) {
      const hint = r.error_hint ? "\n\nÇözüm: " + r.error_hint : "";
      throw new Error(r.error_message || r.error || "transkript alınamadı" + hint);
    }
    let d = null;
    try { d = JSON.parse(r.content); }
    catch { throw new Error("transkript içeriği çözümlenemedi (backend değiştirmeyi deneyin)"); }
    const events = (d.events || []).filter(e => e && e.text && e.text.trim());
    return {
      events,
      title: d.title || "",
      lang: d.lang || (r.meta && r.meta.lang) || "?",
      translatedTo: d.translated_to || "",
      source: d.source || (r.meta && r.meta.source) || "?",
      lengthSeconds: d.length_seconds || 0,
      author: d.author || "",
    };
  }
  async function listTranscripts(video) {
    const r = await api("/api/video/transcript", { video, list: true, timeout: 30 });
    if (!r.ok) throw new Error(r.error_message || r.error || "altyazı listesi alınamadı");
    return { tracks: r.tracks || [], title: r.title || "", source: r.source || "" };
  }
  async function loadKunye(video) {
    const r = await api("/api/video/data", { video, thumb: false });
    if (!r.ok) throw new Error(r.error || "künye alınamadı");
    return { vid: r.video_id, meta: r.meta || {}, thumb: r.thumbnail_url || "" };
  }
  async function likesProbe(videos) {
    return await api("/api/video/likes", { videos });
  }

  /* --------- iş (job) katmanı --------- */
  const startJob = (params) => api("/api/job/start", params);
  const jobStatus = (id, since) => api(`/api/job/status?id=${encodeURIComponent(id)}&since=${since || 0}&limit=800`);
  const jobControl = (id, action) => api("/api/job/control", { id, action });

  /* ---------------------------------------------------------- oynatıcı */
  let ytLoading = null;
  function ytApi() {   // iframe API'yi bir kez yükler
    if (window.YT && window.YT.Player) return Promise.resolve(window.YT);
    if (ytLoading) return ytLoading;
    ytLoading = new Promise((res, rej) => {
      window.onYouTubeIframeAPIReady = () => res(window.YT);
      const s = document.createElement("script");
      s.src = "https://www.youtube.com/iframe_api";
      s.onerror = () => rej(new Error("YouTube oynatıcı API yüklenemedi (internet bağlantısı?)"));
      document.head.appendChild(s);
      setTimeout(() => { if (!(window.YT && window.YT.Player)) rej(new Error("YouTube oynatıcı API zaman aşımı")); }, 9000);
    });
    return ytLoading;
  }
  // makePlayer(el, videoId, {onReady, onState, onRate?}) → Promise<player>
  // Sayfa kendi zamanlayıcısıyla player.getCurrentTime() okur (ör. 200ms).
  function makePlayer(el, videoId, opts) {
    opts = opts || {};
    return new Promise(async (resolve, reject) => {
      let YT;
      try { YT = await ytApi(); }
      catch (e) {
        el.innerHTML = `<div class="poffline"><div style="font-size:34px">📡</div>
          <div><b>YouTube oynatıcı yüklenemedi</b></div>
          <div class="side">${esc(e.message)} — transkript/analiz özellikleri yine çalışır.</div></div>`;
        reject(e); return;
      }
      const p = new YT.Player(el, {
        videoId,
        playerVars: {
          playsinline: 1, rel: 0, modestbranding: 1,
          cc_load_policy: opts.cc ? 1 : 0,
          cc_lang_pref: opts.ccLang || "tr",
        },
        events: {
          onReady: (ev) => {
            resolve(ev.target);                        // önce çöz: çağıran ataması gecikmesin
            try { if (opts.onReady) opts.onReady(ev.target); }
            catch (e) { console.warn("onReady hatası:", e); }
          },
          onStateChange: (ev) => { try { if (opts.onState) opts.onState(ev); } catch (e) {} },
          onError: () => { toast("Oynatıcı hatası: video oynatılabilir olmayabilir", "err"); },
        },
      });
    });
  }

  /* ---------------------------------------------------------- dosya üretimi */
  function srtFrom(events) {
    const ts = (ms) => {
      ms = Math.max(0, Math.floor(ms));
      const h = Math.floor(ms / 3600000), m = Math.floor((ms % 3600000) / 60000),
        s = Math.floor((ms % 60000) / 1000), ml = ms % 1000;
      return `${String(h).padStart(2, "0")}:${String(m).padStart(2, "0")}:${String(s).padStart(2, "0")},${String(ml).padStart(3, "0")}`;
    };
    return events.map((e, i) =>
      `${i + 1}\n${ts(e.start_ms)} --> ${ts(e.start_ms + (e.dur_ms || 2000))}\n${e.text}\n`).join("\n");
  }
  function vttFrom(events) {
    return "WEBVTT\n\n" + srtFrom(events).replace(/(\d\d:\d\d:\d\d),(\d\d\d)/g, "$1.$2");
  }
  function download(name, text, mime) {
    const blob = new Blob([text], { type: (mime || "text/plain") + ";charset=utf-8" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = name;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 4000);
  }
  async function copy(text) {
    try { await navigator.clipboard.writeText(text); toast("kopyalandı ✓", "ok"); }
    catch {
      const ta = document.createElement("textarea");
      ta.value = text; ta.style.position = "fixed"; ta.style.opacity = "0";
      document.body.appendChild(ta); ta.select();
      try { document.execCommand("copy"); toast("kopyalandı ✓", "ok"); }
      catch { toast("kopyalanamadı — elle seçin", "err"); }
      ta.remove();
    }
  }
  const ytLink = (vid, sec) =>
    `https://www.youtube.com/watch?v=${vid}` + (sec > 0 ? `&t=${Math.floor(sec)}s` : "");

  /* ---------------------------------------------------------- kalıcılık */
  const store = {
    get(k, d) { try { const v = localStorage.getItem("lab." + k); return v == null ? d : JSON.parse(v); } catch { return d; } },
    set(k, v) { try { localStorage.setItem("lab." + k, JSON.stringify(v)); } catch {} },
  };

  /* ---------------------------------------------------------- toast */
  function toast(msg, cls) {
    let box = document.getElementById("toast-box");
    if (!box) { box = document.createElement("div"); box.id = "toast-box"; document.body.appendChild(box); }
    const t = document.createElement("div");
    t.className = "toast " + (cls || "");
    t.innerHTML = msg;
    box.appendChild(t);
    setTimeout(() => { t.style.opacity = "0"; t.style.transition = "opacity .4s"; setTimeout(() => t.remove(), 400); }, 4000);
  }

  /* ---------------------------------------------------------- ortak UI parçaları */
  // üst gezinme şeridi — active: 1..10 (0/undefined = vurgusuz)
  function nav(active) {
    const mount = document.getElementById("labnav");
    if (!mount) return;
    const links = LABS.map(([n, title]) =>
      `<a class="nl ${n === active ? "active" : ""}" href="/${n}/" title="${esc(title)}"><span class="n">${n}</span>${esc(title)}</a>`).join("");
    mount.innerHTML = `
      <div class="labbrand" href="/" onclick="location.href='/';return false" title="Lab kök sayfası">
        <div class="lg">⚡</div>
        <div><div class="lt">PANEL LAB</div><div class="ls">userpanel v1.4.0 · 10 deney + GODMOD</div></div>
      </div>
      <div class="navlinks">${links}</div>
      <div class="spacer"></div>
      <a class="home" href="/">🏠 Ana Panel</a>`;
  }

  // video giriş çubuğu: hatırlar, Enter'ı destekler
  // videoBar(mount, {onGo, label, auto}) — onGo(videoRaw)
  function videoBar(mount, opts) {
    opts = opts || {};
    if (typeof mount === "string") mount = $(mount);
    if (!mount) return;
    const saved = store.get("video", "");
    mount.innerHTML = `
      <input type="text" id="lvideo" placeholder="video linki veya ID — ör. https://youtu.be/jNQXAC9IVRw"
             value="${esc(saved)}" autocomplete="off" spellcheck="false">
      <button class="lbtn accent big" id="lgo">${opts.label || "Yükle"}</button>`;
    const input = mount.querySelector("#lvideo");
    const fire = () => {
      const v = input.value.trim();
      if (!v) { toast("video linki veya ID gir", "err"); return; }
      store.set("video", v);
      opts.onGo && opts.onGo(v);
    };
    mount.querySelector("#lgo").onclick = fire;
    input.addEventListener("keydown", e => { if (e.key === "Enter") fire(); });
    return { input, fire };
  }

  // dil/çeviri seçici çifti doldurur (listTranscripts'tan)
  async function fillLangSelectors(video, langSel, translateSel) {
    try {
      const { tracks } = await listTranscripts(video);
      const opts = tracks.map(t =>
        `<option value="${esc(t.lang)}">${esc(t.lang)} — ${esc(t.label || t.kind)}${t.kind === "asr" ? " (otomatik)" : ""}</option>`).join("");
      if (langSel) {
        langSel.innerHTML = `<option value="">otomatik (ilk manuel parça)</option>` + opts;
      }
      if (translateSel) {
        translateSel.innerHTML = `<option value="">çevirme (orijinal dil)</option>
          ${["tr", "en", "de", "es", "fr", "ar", "ru", "az"].map(l =>
            `<option value="${l}" ${l === "tr" ? "selected" : ""}>${({ tr: "Türkçe", en: "İngilizce", de: "Almanca", es: "İspanyolca", fr: "Fransızca", ar: "Arapça", ru: "Rusça", az: "Azerbaycanca" })[l]}</option>`).join("")}`;
      }
      return tracks;
    } catch (e) {
      if (langSel) langSel.innerHTML = `<option value="">otomatik</option>`;
      if (translateSel) translateSel.innerHTML = `<option value="">çevirme</option>`;
      return [];
    }
  }

  /* ---------------------------------------------------------- metin madenciliği */
  const STOPWORDS = new Set((
    "the a an and or but if of to in on at for with by from as is are was were be been being this that these those it its" +
    " i you he she we they me him her them my your his their our us who whom which what when where why how not no yes" +
    " do does did done have has had will would shall should can could may might must about into over under again then" +
    " there here all any both each few more most other some such only own same so than too very just also now" +
    " bir bu şu o da de ki mi mı mu mü ve ile için ama fakat ancak çünkü her hiç çok daha en gibi gibi" +
    " ben sen biz siz onlar bana sana bize size ona onlara benim senin bizim sizin onun onların" +
    " var yok oldu olur olmak şey kadar sonra önce hem ya ne nasıl neden niçin işte" +
    " like yeah okay know going got get really right just want thing things gonna kinda sort maybe" +
    " yeahh um uh hmm ah eh hey okay okayy please thank thanks welcome hello hi"
  ).split(/\s+/).filter(Boolean));

  function tokenize(text) {
    return String(text || "")
      .toLocaleLowerCase("tr-TR")
      .replace(/[^\p{L}\p{N}\s'’-]/gu, " ")
      .split(/\s+/)
      .map(w => w.replace(/^['’-]+|['’-]+$/g, ""))
      .filter(w => w.length > 2);
  }
  function wordFreq(tokens, minLen) {
    const f = new Map();
    for (const w of tokens) {
      if (w.length < (minLen || 3) || STOPWORDS.has(w)) continue;
      f.set(w, (f.get(w) || 0) + 1);
    }
    return f;
  }
  // zamanlı olaylardan olay başına kelime sayısı olan "yoğunluk" haritası üretir
  function densityMap(events, bucketMs) {
    bucketMs = bucketMs || 10000;
    const last = events.length ? events[events.length - 1].start_ms + (events[events.length - 1].dur_ms || 0) : 0;
    const n = Math.max(1, Math.ceil(last / bucketMs));
    const arr = new Array(n).fill(0);
    for (const e of events) {
      const b = Math.min(n - 1, Math.floor(e.start_ms / bucketMs));
      arr[b]++;
    }
    return arr;
  }

  return {
    LABS, $, esc, fmtN, fmtK, fmtClock, parseClock, videoId, debounce,
    api, loadTranscript, listTranscripts, loadKunye, likesProbe,
    startJob, jobStatus, jobControl,
    ytApi, makePlayer,
    srtFrom, vttFrom, download, copy, ytLink,
    store, toast, nav, videoBar, fillLangSelectors,
    STOPWORDS, tokenize, wordFreq, densityMap,
  };
})();
