/* ============================================================
   GODMOD Stüdyo — v1.6.0 (GODMOD ENGINE + MEGA SES SENKRON)
   Ana panelin "her şey" sekmesi: 10 lab deneyi tek sekmede.
   Oynatıcı + senkron transkript + sinema modu + altyazı bindirmesi
   + çift dil + AI dublaj (5 TTS motoru) + klip/kırpma + analiz
   + yorum zekası + Ctrl+K komut paleti.

   v1.5.1 DUBLAJ ÇEKİRDEĞİ YENİDEN YAZILDI:
   · Edge Nöral artık SUNUCU vekilinden (/api/tts) — tarayıcı
     WebSocket Origin engeli bitti (tarayıcı-WS yalnız yedek).
   · ☁ Google Klasik motoru eklendi — her makinede TR sesi.
   · Çeviri: /api/translate (gtx vekili) — ilk 10 cümle ÖNCEDEN,
     kalanı arka planda; 3 deneme + beklemeli yeniden dene;
     yedekler: MyMemory → YouTube timedtext → orijinal metin.
   · HIZ EŞLEME (kullanıcı mimarisi): her cümlenin konuşmacı süresi
     ölçülür (start/dur + sonraki cümle) → TTS sesinin doğal süresi
     ölçülür → playbackRate ile O CÜMLENİN süresine sığdırılır.
   · Dur/Duraklat senkronu: kuşak (gen) belirteci — durdurulunca
     bekleyen/promis'ten hiçbir ses sızamaz; sekme kapanınca
     dublaj tamamen durur.
   · 🐞 Debug Kayıtları: her olay kaydedilir — düğmeyle görüntüle,
     kopyala, .txt olarak KAYDET.

   app.js'den yeniden kullanılan global'ler: $, $$, esc, fmtN, fmtDur,
   toast, copyText, api, go.  (Yeniden tanımlanmazlar!)
   ============================================================ */
"use strict";

/* ---------------------------------------------------------------- kendi yardımcıları */
const gClock = (ms) => {
  ms = Math.max(0, Math.floor(Number(ms) || 0));
  const s = Math.floor(ms / 1000), h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = s % 60;
  const mm = String(m).padStart(2, "0"), xx = String(x).padStart(2, "0");
  return h ? `${h}:${mm}:${xx}` : `${mm}:${xx}`;
};
const gParseClock = (str) => {          // "1:02:03" | "02:03" | "83" → saniye
  const t = String(str || "").trim();
  if (!t) return NaN;
  const parts = t.split(":").map(p => p.trim());
  if (parts.some(p => p === "" || isNaN(Number(p)))) return NaN;
  const n = parts.map(Number);
  if (n.length === 3) return n[0] * 3600 + n[1] * 60 + n[2];
  if (n.length === 2) return n[0] * 60 + n[1];
  return n[0];
};
function gVideoId(s) {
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
const gDebounce = (fn, ms) => { let h; return (...a) => { clearTimeout(h); h = setTimeout(() => fn(...a), ms); }; };
const gYtLink = (vid, sec) => `https://www.youtube.com/watch?v=${vid}` + (sec > 0 ? `&t=${Math.floor(sec)}s` : "");
function gSrtFrom(events) {
  const ts = (ms) => {
    ms = Math.max(0, Math.floor(ms));
    const h = Math.floor(ms / 3600000), m = Math.floor((ms % 3600000) / 60000),
      s = Math.floor((ms % 60000) / 1000), ml = ms % 1000;
    return `${String(h).padStart(2, "0")}:${String(m).padStart(2, "0")}:${String(s).padStart(2, "0")},${String(ml).padStart(3, "0")}`;
  };
  return events.map((e, i) =>
    `${i + 1}\n${ts(e.start_ms)} --> ${ts(e.start_ms + (e.dur_ms || 2000))}\n${e.text}\n`).join("\n");
}
function gDownload(name, text, mime) {
  const blob = new Blob([text], { type: (mime || "text/plain") + ";charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = name;
  document.body.appendChild(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 4000);
}

/* ================================================================
   v1.5.1: 🐞 DEBUG KAYITLARI — GODMOD'daki her önemli olay kaydedilir.
   Düğme (g-status çubuğunda 🐞 Debug) → kayan pencere: kategori
   süzgeci + tümünü kopyala + .txt OLARAK KAYDET + temizle.
   Kategoriler: api | tts | xlat | dub | player | err | cfg
   ================================================================ */
const DBG = {
  entries: [], max: 5000, cat: "*",
  push(cat, msg, data) {
    try {
      const e = { d: new Date(), cat, msg,
        data: data === undefined ? "" : (typeof data === "string" ? data : JSON.stringify(data)) };
      this.entries.push(e);
      if (this.entries.length > this.max) this.entries.splice(0, this.entries.length - this.max);
      if (this._open) {
        if (!this._pending) {
          this._pending = true;
          requestAnimationFrame(() => { this._pending = false; DBG.render(); });
        }
      }
      if (this.mirror) console.log("[" + cat + "]", msg, e.data);
    } catch (err) { /* kayıt hatası kaydı bozmasın */ }
  },
  fmt(e) {
    const p2 = n => String(n).padStart(2, "0"), p3 = n => String(n).padStart(3, "0");
    return `${p2(e.d.getHours())}:${p2(e.d.getMinutes())}:${p2(e.d.getSeconds())}.${p3(e.d.getMilliseconds())} ` +
      `[${e.cat}] ${e.msg}` + (e.data ? "  |  " + e.data : "");
  },
  lines() {
    const cs = this.cat;
    return this.entries.filter(e => cs === "*" || e.cat === cs).map(e => this.fmt(e));
  },
  render() {
    const list = $("#g-dbg-list"), n = $("#g-dbg-n");
    if (!list) return;
    list.textContent = this.lines().join("\n") || "— henüz kayıt yok —";
    list.scrollTop = list.scrollHeight;
    if (n) n.textContent = String(this.entries.length);
  },
  header() {
    return [
      "GODMOD Debug Kayıtları — Video Merkezi v1.6.0",
      "Zaman: " + new Date().toString(),
      "URL: " + location.href,
      "Tarayıcı: " + navigator.userAgent,
      "Motor: " + G.cfg.engine + " · Dublaj dili: " + G.cfg.dubLang +
        " · ses: " + (G.cfg.edgeVoice || G.cfg.browserVoice || "-") +
        " · hız: " + G.cfg.rate + " · autofit: " + !!G.cfg.autofit,
      "Video: " + (G.vid || "-") + " · orijinal dil: " + (G.origLang || "?") +
        " · cümle: " + G.events.length,
      "=".repeat(72),
    ].join("\n");
  },
  save() {
    const d = new Date(), p = n => String(n).padStart(2, "0");
    /* KAYDET her zaman TAMAMINI yazar (süzgeç yalnız görünüme uygulanır) —
       kullanıcı isteği: "tümünü kaydedebileyim" */
    const all = this.entries.map(e => this.fmt(e)).join("\n");
    gDownload(`godmod_debug_${d.getFullYear()}${p(d.getMonth() + 1)}${p(d.getDate())}_${p(d.getHours())}${p(d.getMinutes())}${p(d.getSeconds())}.txt`,
      this.header() + (this.cat !== "*" ? `\n(süzgeç: ${this.cat} — dosyada TÜM ${this.entries.length} kayıt yazılı)\n` : "\n") + all + "\n");
    toast("debug kayıtları .txt olarak indirildi (" + this.entries.length + " kayıt)", "ok");
  },
};
function dlog(cat, msg, data) { DBG.push(cat, msg, data); }
window.addEventListener("error", e =>
  dlog("err", "JS hatası: " + e.message + "  @" + (e.filename || "?").split("/").pop() + ":" + e.lineno));
window.addEventListener("unhandledrejection", e =>
  dlog("err", "yakalanmamış Promise: " + (e.reason && (e.reason.message || e.reason) || "?")));

/* v1.5.1: GODMOD api() sarmalayıcı — her istek/yanıt kayda geçer */
async function gApi(path, body) {
  const t0 = performance.now();
  dlog("api", "→ " + path + (body ? "  " + JSON.stringify(body).slice(0, 180) : ""));
  let r;
  try { r = await api(path, body); }
  catch (e) { dlog("err", path + " AĞ HATASI: " + e.message); throw e; }
  const ms = Math.round(performance.now() - t0);
  dlog("api", "← " + path + "  " + (r && r.ok ? "ok" : "HATA: " + ((r && (r.error || r.error_message)) || "?").slice(0, 120)) + "  (" + ms + " ms)");
  return r;
}
const gStore = {
  get(k, d) { try { const v = localStorage.getItem("god." + k); return v == null ? d : JSON.parse(v); } catch { return d; } },
  set(k, v) { try { localStorage.setItem("god." + k, JSON.stringify(v)); } catch {} },
};

/* ---------------------------------------------------------------- metin madenciliği (lab 3 mirası) */
const G_STOP = new Set((
  "the a an and or but if of to in on at for with by from as is are was were be been being this that these those it its" +
  " i you he she we they me him her them my your his their our us who whom which what when where why how not no yes" +
  " do does did done have has had will would shall should can could may might must about into over under again then" +
  " there here all any both each few more most other some such only own same so than too very just also now" +
  " bir bu şu o da de ki mi mı mu mü ve ile için ama fakat ancak çünkü her hiç çok daha en gibi" +
  " ben sen biz siz onlar bana sana bize size ona onlara benim senin bizim sizin onun onların" +
  " var yok oldu olur olmak şey kadar sonra önce hem ya ne nasıl neden niçin işte" +
  " like yeah okay know going got get really right want thing things gonna kinda sort maybe" +
  " um uh hmm ah eh hey please thank thanks welcome hello hi"
).split(/\s+/).filter(Boolean));
function gTokenize(text) {
  return String(text || "")
    .toLocaleLowerCase("tr-TR")
    .replace(/[^\p{L}\p{N}\s'’-]/gu, " ")
    .split(/\s+/)
    .map(w => w.replace(/^['’-]+|['’-]+$/g, ""))
    .filter(w => w.length > 2);
}
function gWordFreq(tokens, minLen) {
  const f = new Map();
  for (const w of tokens) {
    if (w.length < (minLen || 3) || G_STOP.has(w)) continue;
    f.set(w, (f.get(w) || 0) + 1);
  }
  return f;
}
function gDensity(events, bucketMs) {
  bucketMs = bucketMs || 10000;
  const last = events.length ? events[events.length - 1].start_ms + (events[events.length - 1].dur_ms || 0) : 0;
  const n = Math.max(1, Math.ceil(last / bucketMs));
  const arr = new Array(n).fill(0);
  for (const e of events) arr[Math.min(n - 1, Math.floor(e.start_ms / bucketMs))]++;
  return arr;
}

/* ---------------------------------------------------------------- durum */
const G = {
  vid: "", events: [], trEvents: [], trLang: "", origLang: "",
  player: null, ready: false, timer: null, durMs: 0, curIdx: -1,
  kunye: null, chapters: [],
  A: null, B: null, loopOn: false, loops: 0,
  matches: [], matchPos: -1,
  dub: { on: false, paused: false, played: new Set(), cache: new Map(), audio: null, fetching: new Set(), lastSpoken: -1,
         gen: 0, lastIdx: -1, needTr: false, tr: null, trP: [], trDone: 0, trAbort: true, trSrc: "auto", via: "", trFailN: 0,
         /* v1.5.2 MEGA SES zamanlayıcı durumu */
         mega: { nextIdx: 0, speakingIdx: -1, speakEndWall: 0, speakStartWall: 0,
                 sRate: 1, sRateN: 0, lastRateAdj: 0, fit: { a: 0.075, b: 0.15, n: 0, s: [] },
                 dur: new Map(), spoken: 0, skipped: 0, cuts: 0, driftEma: 0, errN: 0,
                 timer: null, pendTo: null, statsAt: 0 } },
  cfg: gStore.get("cfg", {
    engine: "edge", dubLang: "tr", rate: 1, pitch: 1, dvol: 100, off: 0, autofit: true,
    browserVoice: "", edgeVoice: "", elevenKey: "", elevenVoice: "", hfToken: "", hfModel: "hexgrad/Kokoro-82M",
    ccOn: false, ccSize: 22, ccPos: "poslow", ccBg: 0.62, karaoke: true,
    quality: "auto", vol: 100,
  }),
};
function gSaveCfg() { gStore.set("cfg", G.cfg); }

/* ================================================================
   OYNATICI ÇEKİRDEĞİ (v1.5.0) — 4 MODLU soyutlama
   live : sunucudan canlı akış proxy'si   (<video> + gerekirse <audio>)
   prog : izledikçe indir (gcache önbelleği) — YouTube gibi
   full : tam indir → dosyadan oynat
   local: kullanıcı yerel dosyası (object URL)
   yt   : YouTube iframe (yedek — akış biçimleri hiç gelmezse otomatik)
   TÜM GODMOD özellikleri 4 modda da aynı soyutlamayla çalışır.
   ================================================================ */
const GP = {
  mode: gStore.get("mode", "live"),        // live | prog | full | local | yt
  v: null, a: null,                         // <video>, <audio> (çift akış)
  yt: null,                                 // iframe yedeği
  fmts: [], bestAudioSid: "",               // biçim listesi + en iyi ses
  sid: "",                                  // seçili biçim
  audioOn: false,                           // ayrı ses akışı aktif mi
  cacheJob: null, cacheTimer: null,
  turboTimer: null, turboRate: 0,
  syncTimer: null,
  localURL: "", localName: "",
  dlFile: null,                             // indirilenler seçimi {kind, sid|job, name}
  ready: false,
};

function gpV() { return GP.v; }
function gpA() { return GP.a; }

/* ---- yardımcılar: bekleme kutusu ---- */
function gpWait(on, txt) {
  const w = $("#g-waitbox"), t = $("#g-wait-txt");
  if (w) { w.hidden = !on; if (on && txt) t.textContent = txt; }
}

/* ---- modlar ---- */
function gpSetMode(m, opts) {
  opts = opts || {};
  if (["live", "prog", "full", "local", "yt"].indexOf(m) < 0) m = "live";
  dlog("player", "mod: " + (GP.mode || "-") + " → " + m);
  const keep = opts.keepTime !== false;
  const t = keep ? gpCurSec() : 0;
  GP.mode = m;
  gStore.set("mode", m);
  $$("#g-modes .g-mode").forEach(b => b.classList.toggle("on", b.dataset.m === m));
  $("#g-dlfile").disabled = (m === "local" || m === "yt");
  $("#g-quality").disabled = (m === "local" || m === "yt");
  if (G.vid) {
    if (m === "local") {
      gpOpenLocalPicker();
    } else {
      gpApplyMode({ time: t, autoplay: opts.autoplay !== false });
    }
  }
}
$$("#g-modes .g-mode").forEach(b => b.onclick = () => gpSetMode(b.dataset.m));

/* ---- biçim listesi + kalite seçici ---- */
async function gpLoadFormats() {
  const sel = $("#g-quality");
  sel.innerHTML = `<option value="">kalite: yüklenıyor…</option>`;
  try {
    const r = await gApi("/api/video/formats", { video: G.vid });
    if (!r.ok) {
      sel.innerHTML = `<option value="">kalite yok (${esc(String(r.error || "?").slice(0, 40))})</option>`;
      GP.fmts = [];
      return false;
    }
    GP.fmts = r.formats || [];
    GP.bestAudioSid = r.best_audio_sid || "";
    // sırala: sesli önce (yüksekten alçağa), sonra ayrı-ses video (yüksekten alçağa)
    const aud = GP.fmts.filter(f => f.has_audio && !f.audio_only)
      .sort((x, y) => (y.height || 0) - (x.height || 0));
    const vid = GP.fmts.filter(f => !f.has_audio && !f.audio_only)
      .sort((x, y) => (y.height || 0) - (x.height || 0));
    const audOnly = GP.fmts.filter(f => f.audio_only);
    const mb = (n) => n > 0 ? " · " + fmtBytes(n) : "";
    sel.innerHTML =
      (aud.length ? `<optgroup label="sesli (tek dosya)">` + aud.map(f =>
        `<option value="${esc(f.sid)}">${esc(f.label)}${mb(f.size)}</option>`).join("") + `</optgroup>` : "") +
      (vid.length ? `<optgroup label="yüksek kalite (ses ayrı akar)">` + vid.map(f =>
        `<option value="${esc(f.sid)}">${esc(f.label)} · ses ayrı${mb(f.size)}</option>`).join("") + `</optgroup>` : "") +
      (audOnly.length ? `<optgroup label="yalnız ses">` + audOnly.map(f =>
        `<option value="${esc(f.sid)}">${esc(f.label)} (ses)${mb(f.size)}</option>`).join("") + `</optgroup>` : "");
    // akıllı varsayılan: mevcut seçim listede mi? yoksa en iyi sesli, yoksa en iyi
    let def = GP.sid && GP.fmts.some(f => f.sid === GP.sid) ? GP.sid
      : (aud.length ? aud[0].sid : (vid.length ? vid[0].sid : (audOnly.length ? audOnly[0].sid : "")));
    if (def) sel.value = def;
    GP.sid = sel.value;
    return true;
  } catch (e) {
    sel.innerHTML = `<option value="">kalite: alınamadı</option>`;
    GP.fmts = [];
    return false;
  }
}
$("#g-quality").onchange = async () => {
  GP.sid = $("#g-quality").value;
  gStore.set("sid", GP.sid);
  if (!GP.sid) return;
  const t = gpCurSec();
  if (GP.mode === "live" || GP.mode === "prog" || GP.mode === "full")
    await gpApplyMode({ time: t, autoplay: true });
};

/* ---- mod uygula: kaynak kur + zamana dön ---- */
async function gpApplyMode(opts) {
  opts = opts || {};
  if (!G.vid) return;
  const t = Math.max(0, opts.time || 0);
  const wasPlaying = opts.autoplay !== false;
  gpStopCacheWatch();
  gpTurboStop();
  // mod: yt yedeği
  if (GP.mode === "yt") { gpUseYtFallback(); return; }
  // mod: local — dosya seçilmemişse seçiciyi aç
  if (GP.mode === "local" && !GP.localURL) { gpOpenLocalPicker(); return; }
  // indirilenler listesinden açık dosya
  if (GP.dlFile && GP.mode !== "local") {
    gpUseFileSource(GP.dlFile, t, wasPlaying);
    return;
  }
  const v = GP.v, a = GP.a;
  if (!GP.sid) { await gpLoadFormats(); }
  if (!GP.sid) { gpUseYtFallback(true); return; }   // biçim yok → iframe yedeği
  const f = GP.fmts.find(x => x.sid === GP.sid);
  if (!f) { gpUseYtFallback(true); return; }
  // ---- CANLI: doğrudan akış proxy'si ----
  if (GP.mode === "live") {
    gpWait(true, "canlı akış hazırlanıyor…");
    v.src = `/api/video/stream?vid=${G.vid}&sid=${encodeURIComponent(GP.sid)}`;
    v.load();
    if (!f.has_audio && !f.audio_only && GP.bestAudioSid && GP.bestAudioSid !== GP.sid) {
      a.src = `/api/video/stream?vid=${G.vid}&sid=${encodeURIComponent(GP.bestAudioSid)}`;
      a.load();
      GP.audioOn = true;
    } else { gpDetachAudio(); }
    gpOnReady(v, () => {
      gpWait(false);
      if (t > 0.3) v.currentTime = t;
      gpApplyVol();
      if (wasPlaying) gpPlay();
      toast(`🔴 canlı: ${f.label}${GP.audioOn ? " + ses" : ""} — kalite/volume/hız tam kontrollü`, "ok");
    });
    return;
  }
  // ---- PROG (izledikçe indir) / FULL (tam indir): önbellek işi + dosyadan oynat ----
  const full = GP.mode === "full";
  /* v1.5.2: TAM İNDİR artık BEKLETMEZ — dosya inerken izlenir (tamamlama
     arka planda sürer); kullanıcı: "tam indir uzun sürüyor" */
  gpWait(true, full ? "tam indirme başladı — yeterli veri gelince otomatik oynatılacak (indirme sürerken izle)…"
                    : "izledikçe indir modu başlıyor…");
  // eski önbellek işini durdur (aynı vid+sid için) + yeni iş başlat
  await gpStopCacheJob();
  const audioNeeded = !f.has_audio && !f.audio_only && GP.bestAudioSid && GP.bestAudioSid !== GP.sid;
  try {
    const r = await api("/api/job/start", {
      type: "download", video: G.vid, cache: true, sid: GP.sid,
    });
    if (!r.ok) {
      gpWait(false);
      toast("önbellek işi başlamadı: " + (r.error || "?"), "err");
      gpUseYtFallback(true);
      return;
    }
    GP.cacheJob = r.id;
    const srcPath = (sid) => `/api/video/file?vid=${G.vid}&sid=${encodeURIComponent(sid)}`;
    // ses: ayrı akış gerekiyorsa önce SES dosyası (küçük, hızlı biter)
    if (audioNeeded) {
      a.src = srcPath(GP.bestAudioSid);
      a.load();
      GP.audioOn = true;
    } else gpDetachAudio();
    v.src = srcPath(GP.sid);
    v.load();
    gpWatchCache({ full, time: t, autoplay: wasPlaying, label: f.label, audioNeeded });
  } catch (e) {
    gpWait(false);
    toast("indirme başlatılamadı: " + e.message, "err");
  }
}

function gpOnReady(v, fn) {
  const h = () => { cleanup(); fn(); };
  const e = () => { cleanup(); gpUseYtFallback(true); };
  const cleanup = () => {
    v.removeEventListener("loadedmetadata", h);
    v.removeEventListener("error", e);
    clearTimeout(to);
  };
  v.addEventListener("loadedmetadata", h, { once: true });
  v.addEventListener("error", e, { once: true });
  /* v1.5.2: 30 sn'de metadata gelmediyse küçük bildirimle sür — video
     oynayabilir, KARARTMA/BLUR yok (kullanıcı: "canlıda görüntü var ama
     blur + akış bekleniyor") */
  const to = setTimeout(() => { if (v.readyState >= 1) { cleanup(); fn(); } else gpWait(true, "akış bekleniyor… (sunucu biçimi hazırlıyor — video görünür)"); }, 30000);
}

/* önbellek işini izle: prog → dolan dosyayı oynat; full → bitince oynat */
function gpWatchCache(o) {
  const v = GP.v;
  let started = false;
  const tryStart = () => {
    if (started || !GP.cacheJob) return;
    started = true;
    gpWait(false);
    v.playbackRate = gClampRate();
    if (o.time > 0.3) { try { v.currentTime = o.time; } catch {} }
    gpApplyVol();
    if (o.autoplay) gpPlay();
    toast(`${o.full ? "💾" : "⏬"} ${o.label}: ${o.full ? "tam indirme arka planda sürüyor — şimdiden izleniyor" : "izledikçe indir — ileri geri serbest"}${o.audioNeeded ? " + ses" : ""}`, "ok");
  };
  const poll = async () => {
    if (!GP.cacheJob) { clearInterval(GP.cacheTimer); GP.cacheTimer = null; return; }
    let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(GP.cacheJob)}&since=0&limit=1`); } catch { return; }
    if (!s.ok) return;
    const m = s.meta || {};
    const doneB = m.bytes_done || 0, totB = m.bytes_total || 0;
    // önbellek çubuğu
    const line = $("#g-cacheline"), bar = $("#g-cachebar"), txt = $("#g-cachetxt");
    line.hidden = false;
    if (totB > 0) bar.firstElementChild.style.width = Math.min(100, doneB / totB * 100) + "%";
    txt.textContent = `${fmtBytes(doneB)} / ${totB ? fmtBytes(totB) : "?"} ${m.state === "running" ? "· iniyor" : "· " + ({ done: "bitti ✓", stopped: "durduruldu", error: "hata" }[m.state] || m.state)}`;
    if (m.state === "error") {
      clearInterval(GP.cacheTimer); GP.cacheTimer = null;
      gpWait(false); line.hidden = true;
      toast("indirme hatası: " + (m.error || "?"), "err");
      return;
    }
    if (m.state !== "running" && m.state !== "paused") {
      clearInterval(GP.cacheTimer); GP.cacheTimer = null; done = true;
      // job bitti: dosya adı değişmiş olabilir (split: .part → final) → src tazele
      const srcPath = (sid) => `/api/video/file?vid=${G.vid}&sid=${encodeURIComponent(sid)}`;
      if (v.src !== location.origin + srcPath(GP.sid) && v.src !== srcPath(GP.sid)) {
        const t = v.currentTime, wasP = !v.paused;
        v.src = srcPath(GP.sid); v.load();
        gpOnReady(v, () => { if (t > 0.3) v.currentTime = t; if (wasP) gpPlay(); });
      }
      if (!started) tryStart();
      gRefreshDlFiles();
      return;
    }
    // v1.5.2: prog VE full — ilk baytlar inince oynatmaya başla (full'da
    // indirme arka planda tamamlanır; kullanıcı beklemek yerine izler)
    if (!started && doneB > 262144) {
      if (v.readyState === 0) { /* metadata bekleniyor */ }
      tryStart();
    }
    if (o.full && !started && doneB >= totB && totB > 0) tryStart();
  };
  if (GP.cacheTimer) clearInterval(GP.cacheTimer);
  GP.cacheTimer = setInterval(poll, 1000);
  // prog VE full modda metadata'ı hemen dene (sunucu dosya dolana dek bekler)
  gpOnReady(v, () => { if (!started && (m0BytesOk())) tryStart(); });
  poll();
  function m0BytesOk() { return true; }
}

function gpStopCacheWatch() {
  if (GP.cacheTimer) { clearInterval(GP.cacheTimer); GP.cacheTimer = null; }
  $("#g-cacheline").hidden = true;
}
async function gpStopCacheJob() {
  if (GP.cacheJob) {
    try { await api("/api/job/control", { id: GP.cacheJob, action: "stop" }); } catch {}
    GP.cacheJob = null;
  }
}

/* ---- indirilenler listesi ---- */
async function gRefreshDlFiles(keepSel) {
  if (!G.vid) return;
  const sel = $("#g-dlfile");
  const cur = keepSel ? sel.value : "";
  try {
    const r = await api(`/api/video/files?vid=${encodeURIComponent(G.vid)}`);
    if (!r.ok || !r.files || !r.files.length) {
      sel.innerHTML = `<option value="">📁 indirilenler (yok)</option>`;
      GP.dlFile = null;
      return;
    }
    sel.innerHTML = `<option value="">📁 indirilenler (${r.files.length})</option>` +
      r.files.map(f => {
        const v = JSON.stringify(f);
        const lbl = `${f.label || f.name} · ${fmtBytes(f.size)}${f.running ? " · iniyor" : ""}`;
        return `<option value='${esc(v)}'>${esc(lbl)}</option>`;
      }).join("");
    if (cur) sel.value = cur;
  } catch { /* sessiz */ }
}
$("#g-dlfile").onchange = () => {
  const raw = $("#g-dlfile").value;
  if (!raw) { GP.dlFile = null; return; }
  try { GP.dlFile = JSON.parse(raw); } catch { GP.dlFile = null; return; }
  gpUseFileSource(GP.dlFile, 0, true);
};
function gpUseFileSource(f, t, autoplay) {
  const v = GP.v, a = GP.a;
  gpStopCacheWatch();
  gpTurboStop();
  gpWait(true, "dosya açılıyor…");
  const url = f.kind === "job"
    ? `/api/video/file?job=${encodeURIComponent(f.job)}`
    : `/api/video/file?vid=${G.vid}&sid=${encodeURIComponent(f.sid)}`;
  v.src = url;
  v.load();
  gpDetachAudio();
  // ses ayrıysa (gcache ses dosyası) — en iyi ses sid'iyle dene
  const hasAudioTrack = !(f.kind === "gcache" && GP.fmts.find(x => x.sid === f.sid && !x.has_audio && !x.audio_only));
  if (!hasAudioTrack && GP.bestAudioSid && GP.bestAudioSid !== f.sid) {
    a.src = `/api/video/file?vid=${G.vid}&sid=${encodeURIComponent(GP.bestAudioSid)}`;
    a.load();
    GP.audioOn = true;
  }
  gpOnReady(v, () => {
    gpWait(false);
    if (t > 0.3) v.currentTime = t;
    gpApplyVol();
    if (autoplay) gpPlay();
    toast(`📁 ${f.label || f.name} açıldı`, "ok");
  });
}

/* ---- yerel dosya ---- */
function gpOpenLocalPicker() {
  let inp = document.getElementById("g-localfile");
  if (!inp) {
    inp = document.createElement("input");
    inp.type = "file";
    inp.id = "g-localfile";
    inp.accept = "video/*,audio/*,.mp4,.webm,.mkv,.m4a,.mp3";
    inp.style.display = "none";
    document.body.appendChild(inp);
    inp.onchange = () => {
      const f = inp.files && inp.files[0];
      if (!f) return;
      if (GP.localURL) URL.revokeObjectURL(GP.localURL);
      GP.localURL = URL.createObjectURL(f);
      GP.localName = f.name;
      const v = GP.v, a = GP.a;
      gpStopCacheWatch();
      gpDetachAudio();
      v.src = GP.localURL;
      v.load();
      gpOnReady(v, () => {
        gpWait(false);
        G.durMs = (v.duration || 0) * 1000;
        gpApplyVol();
        gpPlay();
        toast(`📂 ${f.name} — tüm GODMOD özellikleri bu dosyada çalışır`, "ok");
      });
      // süre transkript yoksa da zaman çizgisi için gerekli
      v.addEventListener("durationchange", () => { G.durMs = (v.duration || 0) * 1000; }, { once: true });
    };
  }
  inp.click();
}

/* ---- iframe yedeği (biçimler hiç gelmediğinde) ---- */
function gpUseYtFallback(auto) {
  const v = GP.v, a = GP.a;
  v.removeAttribute("src"); v.load();
  gpDetachAudio();
  GP.mode = "yt";
  $$("#g-modes .g-mode").forEach(b => b.classList.toggle("on", b.dataset.m === "yt"));
  gpWait(true, "biçimler alınamadı — YouTube gömük oynatıcı kullanılıyor…");
  const boot = () => {
    gYtApi().then(YT => {
      $("#g-player").hidden = false;
      v.style.display = "none";
      if (GP.yt && GP.yt.loadVideoById) { try { GP.yt.loadVideoById(G.vid); } catch {} gpWait(false); return; }
      GP.yt = new YT.Player("g-player", {
        videoId: G.vid,
        playerVars: { playsinline: 1, rel: 0, modestbranding: 1, cc_load_policy: 0 },
        events: {
          onReady: (ev) => {
            gpWait(false);
            G.ready = true;
            try { ev.target.setVolume(G.cfg.vol); } catch {}
            G.durMs = (ev.target.getDuration() || 0) * 1000;
            if (G.timer) clearInterval(G.timer);
            G.timer = setInterval(gTick, 200);
            if (auto) ev.target.playVideo();
            toast("⚠ bu videonun biçimleri alınamadı — YouTube yedeği açık (kalite değiştirme yalnız 4 modda)", "err");
          },
          onStateChange: (ev) => {
            gUpdPlayBtn();
            if (G.dub.on) {
              if (ev.data === 2) gDubPause(true);
              else if (ev.data === 1 && G.dub.paused) gDubPause(false);
              else if (ev.data === 0) { gDubStop(); toast("video bitti — dublaj durdu"); }
            }
          },
          onError: () => toast("oynatıcı hatası: video gömülebilir olmayabilir", "err"),
        },
      });
    }).catch(() => {
      gpWait(false);
      toast("oynatıcı yüklenemedi — transkript/analiz/dublaj-metni yine çalışır", "err");
    });
  };
  boot();
}
let gYtLoading = null;
function gYtApi() {
  if (window.YT && window.YT.Player) return Promise.resolve(window.YT);
  if (gYtLoading) return gYtLoading;
  gYtLoading = new Promise((res, rej) => {
    window.onYouTubeIframeAPIReady = () => res(window.YT);
    const s = document.createElement("script");
    s.src = "https://www.youtube.com/iframe_api";
    s.onerror = () => rej(new Error("YouTube oynatıcı API yüklenemedi"));
    document.head.appendChild(s);
    setTimeout(() => { if (!(window.YT && window.YT.Player)) rej(new Error("YouTube oynatıcı API zaman aşımı")); }, 9000);
  });
  return gYtLoading;
}

/* ---- birleşik kontrol API'si (4 mod + yedek) ---- */
function gpIsYt() { return GP.mode === "yt" && GP.yt; }
function gpReady() {
  if (gpIsYt()) return !!G.ready;
  return !!(GP.v && (GP.v.currentSrc || GP.v.src));
}

function gpCurSec() {
  if (gpIsYt()) { try { return GP.yt.getCurrentTime() || 0; } catch { return 0; } }
  const v = GP.v;
  return v && v.currentTime ? v.currentTime : 0;
}
function gpDurationSec() {
  if (gpIsYt()) { try { return GP.yt.getDuration() || 0; } catch { return 0; } }
  const v = GP.v;
  return v && isFinite(v.duration) ? v.duration : 0;
}
function gpPlay() {
  if (gpIsYt()) { try { GP.yt.playVideo(); } catch {} return; }
  gpTurboCheck();
  GP.v.play().catch(() => {});
  if (GP.audioOn) { try { GP.a.currentTime = GP.v.currentTime; GP.a.play().catch(() => {}); } catch {} }
}
function gpPause() {
  if (gpIsYt()) { try { GP.yt.pauseVideo(); } catch {} return; }
  GP.v.pause();
  if (GP.audioOn) GP.a.pause();
}
function gpSeek(sec, keepPlaying) {
  sec = Math.max(0, sec);
  if (gpIsYt()) {
    try { GP.yt.seekTo(sec, true); } catch {}
    if (G.dub.on) { G.dub.gen++; gDubCancelAudio(); gMegaResetTo(sec * 1000); }
    return;
  }
  const v = GP.v;
  const wasPlaying = keepPlaying === undefined ? !v.paused : keepPlaying;
  try { v.currentTime = sec; } catch {}
  if (GP.audioOn) { try { GP.a.currentTime = sec; } catch {} }
  if (G.dub.on) { G.dub.gen++; gDubCancelAudio(); gMegaResetTo(sec * 1000); }
  if (wasPlaying && v.paused) gpPlay();
}
function gpIsPlaying() {
  if (gpIsYt()) { try { return GP.yt.getPlayerState() === 1; } catch { return false; } }
  return GP.v ? !GP.v.paused && !GP.v.ended : false;
}
function gpDetachAudio() {
  const a = GP.a;
  GP.audioOn = false;
  if (!a) return;
  try { a.pause(); a.removeAttribute("src"); a.load(); } catch {}
}
/* hız: ≤16 gerçek playbackRate; üstü TURBO (seek-ziplama) */
function gClampRate() {
  let r = parseFloat($("#g-rate").value) || 1;
  return Math.min(16, r);
}
function gpSetRate(r) {
  $("#g-rate").value = String(r);
  $("#g-rate-v").textContent = r + "×";
  const rr = parseFloat(r) || 1;
  if (gpIsYt()) { try { GP.yt.setPlaybackRate(Math.min(2, rr)); } catch {} return; }
  if (rr <= 16) {
    gpTurboStop();
    GP.v.playbackRate = rr;
    if (GP.audioOn) GP.a.playbackRate = rr;
    $("#g-state").textContent = "hız " + r + "×";
  } else {
    gpTurboStart(rr);
  }
}
function gpTurboStart(rate) {
  const v = GP.v;
  gpTurboStop();
  GP.turboRate = rate;
  v.muted = true;
  if (GP.audioOn) GP.a.muted = true;
  v.playbackRate = 8;   // alttan: kalanı seek zıplamayla
  const step = 0.2;
  GP.turboTimer = setInterval(() => {
    if (!gpIsPlaying()) return;
    const dt = (rate - 8) * step;
    try { v.currentTime = Math.min(v.duration || 1e9, v.currentTime + dt); } catch {}
  }, step * 1000);
  if (G.dub.on) { gDubStop(); toast("⚡ turbo hızda dublaj kapandı (anlamsız) — normal hıza dönünce yeniden başlat", "ok"); }
  $("#g-state").textContent = "⚡ turbo " + rate + "×";
  toast(`⚡ TURBO ${rate}× — ses kapalı, transkript + altyazı senkron akar`, "ok");
}
function gpTurboStop() {
  if (GP.turboTimer) { clearInterval(GP.turboTimer); GP.turboTimer = null; }
  if (GP.turboRate) {
    GP.turboRate = 0;
    if (GP.v) GP.v.muted = false;
    if (GP.a) GP.a.muted = false;
  }
}
function gpTurboCheck() {   // duraklatıp oynatınca turbo yeniden kur
  const r = parseFloat($("#g-rate").value) || 1;
  if (r > 16 && gpIsPlaying()) gpTurboStart(r);
}
function gpSetVol(pct) {
  const p = Math.max(0, Math.min(100, +pct || 0));
  if (gpIsYt()) { try { GP.yt.setVolume(p); } catch {} return; }
  if (GP.v) GP.v.volume = p / 100;
  if (GP.a) GP.a.volume = p / 100;
}
/* v1.5.2: dublaj açıksa orijinal ses kısıklığında uygula — mod değiştirince
   ses düzeyi dublaj durumuna göre doğru kalır (kullanıcı: "mod değiştirince
   ses gidiyor"). Dublaj kapalıyken normal ses. */
function gpApplyVol() {
  gpSetVol(G.dub.on && G.preDubVol != null ? Math.min(G.cfg.vol, 15) : G.cfg.vol);
}
/* çift akış senkron: her 400 ms drift düzelt (ayrı ses modu) */
GP.syncTimer = setInterval(() => {
  if (!GP.audioOn || !GP.v || !GP.a) return;
  const v = GP.v, a = GP.a;
  if (GP.turboRate) return;   // turbo: ses zaten kapalı
  if (v.paused) { if (!a.paused) a.pause(); return; }
  if (a.paused) { a.currentTime = v.currentTime; a.play().catch(() => {}); }
  const drift = a.currentTime - v.currentTime;
  if (Math.abs(drift) > 0.14) { try { a.currentTime = v.currentTime; } catch {} }
}, 400);
/* video duraklayınca dublajı da yönet (video elemanı sürümü) —
   v1.5.1 KÖK NEDEN DÜZELTMESİ (kullanıcı: "video durdurulsa bile dublaj
   konuşmaya devam ediyor"): eski kod bindEv'i yalnızca bir kez, GP.v daha
   NULL iken çağırıyordu → play/pause/ended dinleyicileri HİÇ bağlanmıyordu.
   Artık gLoad video elemanını bağlayana kadar her seferinde bağlanır
   (elemana __gBound damgası — çift bağlama olmaz). */
function gpBindPlayerEvents() {
  const v = GP.v, a = GP.a;
  if (!v || v.__gBound) return;
  v.__gBound = true;
  dlog("player", "oynatıcı olayları bağlandı (play/pause/ended/seeking)");
  v.addEventListener("play", () => { gUpdPlayBtn(); if (G.dub.on && G.dub.paused) gDubPause(false); dlog("player", "▶ oynat"); });
  v.addEventListener("pause", () => { gUpdPlayBtn(); if (G.dub.on && !G.dub.paused) gDubPause(true); dlog("player", "⏸ duraklat"); });
  v.addEventListener("ended", () => { if (G.dub.on) { gDubStop(); toast("video bitti — dublaj durdu"); } gUpdPlayBtn(); });
  /* v1.5.1: yerel video kumandasıyla atlama — konuşan dublajı da sıfırla */
  v.addEventListener("seeking", () => {
    if (G.dub.on) { G.dub.gen++; gDubCancelAudio(); gMegaResetTo(); }
  });
  v.addEventListener("loadedmetadata", () => {
    G.durMs = (v.duration || 0) * 1000;
    gRenderTlDots();
  });
  v.addEventListener("waiting", () => { if (GP.mode !== "yt") gpWait(true, "akış bekletiliyor… (önbellek doluyor)"); });
  v.addEventListener("playing", () => gpWait(false));
  /* v1.5.2: ayrı ses akışı hata verirse (önbellek henüz yok → 404 vb.)
     otomatik YENİDEN DENE — kullanıcı: "izledikçe indirde bazen ses
     gelmiyor / bozuk oluyor". Ses dosyası inene dek 2,5 sn'de bir dener. */
  a.__retryN = 0;
  a.addEventListener("canplay", () => { a.__retryN = 0; });
  a.addEventListener("error", () => {
    if (!GP.audioOn) return;
    if (++a.__retryN > 30) { dlog("player", "ses akışı yeniden deneme tavanı aşıldı — vazgeçildi"); return; }
    const src = a.src;
    dlog("player", "ayrı ses akışı hatası — 2,5 sn sonra yeniden denenecek (" + a.__retryN + "/30)");
    setTimeout(() => {
      if (GP.audioOn && a.src === src) {
        try { a.src = src; a.load(); } catch {}
      }
    }, 2500);
  });
  v.addEventListener("error", () => {
    // canlı akış 2 kez hata verirse yedeğe düş
    GP.__errN = (GP.__errN || 0) + 1;
    if (GP.mode === "live" && GP.__errN >= 2) { GP.__errN = 0; gpUseYtFallback(true); }
    else if (GP.mode !== "yt") toast("akış hatası — tekrar deneniyor (kaliteyi değiştirmeyi dene)", "err");
  });
  v.addEventListener("ratechange", () => { $("#g-rate-v").textContent = gClampRate() + "×"; });
}
gpBindPlayerEvents();

/* ---------------------------------------------------------------- API: transkript / künye (panel çekirdeği) */
async function gLoadTranscript(video, opts) {
  opts = opts || {};
  const body = { video, format: "json", backend: opts.backend || "auto", timeout: opts.timeout || 30 };
  if (opts.lang) body.lang = opts.lang;
  if (opts.translate) body.translate = opts.translate;
  const r = await gApi("/api/video/transcript", body);
  if (!r.ok) {
    const hint = r.error_hint ? " — Çözüm: " + r.error_hint : "";
    throw new Error(r.error_message || r.error || "transkript alınamadı" + hint);
  }
  let d = null;
  try { d = JSON.parse(r.content); }
  catch { throw new Error("transkript içeriği çözümlenemedi (backend değiştir)"); }
  return {
    events: (d.events || []).filter(e => e && e.text && e.text.trim()),
    lang: d.lang || (r.meta && r.meta.lang) || "?",
    translatedTo: d.translated_to || "",
    source: d.source || (r.meta && r.meta.source) || "?",
    title: d.title || "",
  };
}
async function gListTranscripts(video) {
  const r = await gApi("/api/video/transcript", { video, list: true, timeout: 30 });
  if (!r.ok) throw new Error(r.error_message || r.error || "altyazı listesi alınamadı");
  return r.tracks || [];
}
async function gKunye(video) {
  const r = await gApi("/api/video/data", { video, thumb: false });
  if (!r.ok) throw new Error(r.error || "künye alınamadı");
  return r.meta || {};
}

/* ---------------------------------------------------------------- yükleme akışı */
async function gLoad(raw) {
  const vid = gVideoId(raw);
  if (!vid) { toast("geçerli bir video ID'si çözümlenemedi", "err"); return; }
  G.vid = vid; gStore.set("vid", vid);
  $("#g-stage").hidden = false;
  $("#g-boot").hidden = true;
  $("#g-grid").classList.remove("engine-only");   // v1.6.1: video yüklenince motor-tek yerleşimden normal yerleşime dön
  gDubStop();
  gpStopCacheWatch();
  gpTurboStop();
  GP.dlFile = null; $("#g-dlfile").value = "";
  G.curIdx = -1; G.matches = []; G.matchPos = -1;
  G.durMs = 0; G.ready = false;
  $("#g-trlist").innerHTML = `<div class="g-anwait"><span class="pulse"></span> transkript çekiliyor…</div>`;
  $("#g-trinfo").textContent = "transkript çekiliyor…";

  /* oynatıcı: elemanları bağla + seçili modu kur */
  GP.v = $("#g-video"); GP.a = $("#g-audio");
  gpBindPlayerEvents();                      // v1.5.1: play/pause/ended dinleyicileri mutlaka bağlı
  if (!G.timer) G.timer = setInterval(gTick, 200);
  // kayıtlı kaliteyi geri yükle, biçim listesini çek, modu uygula
  // v1.5.1: biçim listesi 2 DENEME — innertube 429/boş yanıt geçicidir;
  // eski kod tek denemede YouTube yedeğine düşüyordu ("biçimler alınamadı")
  const savedSid = gStore.get("sid", "");
  if (savedSid) GP.sid = savedSid;
  let fmtsOk = await gpLoadFormats();
  if (!fmtsOk) {
    dlog("api", "biçimler 1. denemede alınamadı — 2,5 sn sonra yeniden deneniyor");
    await new Promise(z => setTimeout(z, 2500));
    fmtsOk = await gpLoadFormats();
    if (!fmtsOk) dlog("api", "biçimler 2. denemede de yok — YouTube yedeğine düşülüyor");
  }
  const savedMode = gStore.get("mode", "live");
  if (GP.mode === "yt" && fmtsOk) GP.mode = savedMode === "yt" ? "live" : savedMode;
  if (!fmtsOk && GP.mode !== "yt" && GP.mode !== "local") {
    // biçim yok — yedek iframe'e düş
    gpUseYtFallback(false);
  } else {
    await gpApplyMode({ time: 0, autoplay: true });
  }
  gRefreshDlFiles();

  /* dil seçicileri + transkript (orijinal) — önceki seçimler korunur */
  const langSel = $("#g-lang"), trSel = $("#g-translate");
  const keepLang = langSel.value, keepTr = trSel.value;
  try { await gFillLangs(vid, langSel, trSel); } catch {}
  if (keepLang && [...langSel.options].some(o => o.value === keepLang)) langSel.value = keepLang;
  if (keepTr && [...trSel.options].some(o => o.value === keepTr)) trSel.value = keepTr;
  try {
    const d = await gLoadTranscript(vid, { lang: langSel.value || undefined });
    G.events = d.events; G.origLang = d.lang;
    $("#g-trinfo").textContent = `✓ ${G.events.length} parça · ${d.lang} · kaynak: ${d.source}`;
    gRenderTranscript();
  } catch (e) {
    G.events = [];
    $("#g-trlist").innerHTML = `<div class="g-anwait" style="color:var(--err)">${esc(e.message)}</div>`;
    $("#g-trinfo").textContent = "transkript alınamadı";
    toast("transkript alınamadı", "err");
  }

  /* çeviri dilinde ikinci kopya (çift dil görünümü) */
  G.trEvents = []; G.trLang = "";
  if (trSel.value) await gLoadTranslation(trSel.value);

  /* künye arka planda (bölümler + analiz verisi) */
  gKunye(vid).then(m => {
    G.kunye = m;
    G.chapters = gParseChapters((m.description || m.desc || "") + " " + (m.title || ""));
    gRenderChapters();
  }).catch(() => { G.kunye = null; G.chapters = []; gRenderChapters(); });

  toast("GODMOD hazır ⚡ — mod: " + ({ live: "🔴 canlı", prog: "⏬ izledikçe indir", full: "💾 tam indir", local: "📂 yerel" }[GP.mode] || "YouTube yedeği"), "ok");
}

async function gLoadTranslation(lang) {
  if (!G.vid) return;
  $("#g-trinfo").textContent = `${lang} çevirisi çekiliyor…`;
  try {
    const d = await gLoadTranscript(G.vid, {
      lang: $("#g-lang").value || undefined, translate: lang,
    });
    /* aynı parçadan geldikleri için indeksle hizala; uzunluklar tutmazsa zamana yakınlıkla */
    if (d.events.length === G.events.length) G.trEvents = d.events;
    else {
      G.trEvents = G.events.map(e => {
        let best = null, bd = 1e12;
        for (const t of d.events) {
          const dd = Math.abs(t.start_ms - e.start_ms);
          if (dd < bd) { bd = dd; best = t; }
        }
        return bd < 1600 ? best : null;
      });
    }
    G.trLang = d.translatedTo || lang;
    $("#g-trinfo").textContent = `✓ çift dil: ${G.origLang} + ${G.trLang}`;
    gRenderTranscript();
    if (G.cfg.ccOn) gCcRender(G.curIdx, gCurMs(), true);
    gDubUpdNow();
  } catch (e) {
    /* v1.5.1: timedtext çevirisi (429 vb.) çöktüyse → gtx vekilinden
       cümle cümle çevir (dublaj çekirdeğindeki motor) */
    dlog("xlat", "transkript çevirisi timedtext'ten alınamadı (" + e.message + ") — gtx vekiline düşülüyor");
    try {
      const src = (G.origLang || "").slice(0, 2);
      const n = G.events.length;
      for (let i = 0; i < n; i += 3) {
        const idxs = [i, i + 1, i + 2].filter(x => x < n);
        const rs = await Promise.all(idxs.map(x => gTranslateOne(G.events[x].text, src, lang)));
        idxs.forEach((x, k) => { G.trEvents[x] = { start_ms: G.events[x].start_ms, dur_ms: G.events[x].dur_ms, text: rs[k].text }; });
      }
      G.trLang = lang;
      $("#g-trinfo").textContent = `✓ çift dil: ${G.origLang} + ${G.trLang} (gtx)`;
      gRenderTranscript();
      gDubUpdNow();
      toast("çeviri gtx vekilinden hazırlandı ✓", "ok");
      return;
    } catch (e2) {
      dlog("xlat", "gtx transkript çevirisi de başarısız: " + e2.message);
    }
    G.trEvents = []; G.trLang = "";
    toast("çeviri alınamadı: " + e.message, "err");
    $("#g-trinfo").textContent = G.events.length ? `✓ ${G.events.length} parça · ${G.origLang} · çeviri yok` : "transkript yok";
    gDubUpdNow();
  }
}

const G_TR_LANGS = ["tr", "en", "de", "es", "fr", "ar", "ru", "az"];
const G_TR_NAMES = { tr: "Türkçe", en: "İngilizce", de: "Almanca", es: "İspanyolca", fr: "Fransızca", ar: "Arapça", ru: "Rusça", az: "Azerbaycanca" };
function gFillLangs(video, langSel, trSel) {
  // v1.5.1: çeviri listesi HER KOŞULDA doludur — dil listesi alınamasa bile
  // (kullanıcı: "çevirme combobox'ı bomboş" kalmasın)
  const fillTr = () => { trSel.innerHTML = `<option value="">çevirme (tek dil)</option>` +
    G_TR_LANGS.map(l => `<option value="${l}">${G_TR_NAMES[l]}</option>`).join(""); };
  return gListTranscripts(video).then(tracks => {
    langSel.innerHTML = `<option value="">otomatik (ilk manuel parça)</option>` + tracks.map(t =>
      `<option value="${esc(t.lang)}">${esc(t.lang)} — ${esc(t.label || t.kind)}${t.kind === "asr" ? " (otomatik)" : ""}</option>`).join("");
    fillTr();
  }).catch(() => {
    langSel.innerHTML = `<option value="">otomatik</option>`;
    fillTr();
    dlog("api", "transkript dil listesi alınamadı — çeviri listesi yine dolduruldu");
  });
}

/* ---------------------------------------------------------------- transkript listesi */
function gDualText(i) {           // satır metni: [orijinal, çeviri]
  const e = G.events[i];
  if (!e) return ["", ""];
  const t = G.trEvents[i];
  return [e.text, t && G.trLang ? t.text : ""];
}
function gRenderTranscript() {
  const box = $("#g-trlist");
  if (!G.events.length) { box.innerHTML = `<div class="g-anwait">bu videoda transkript yok (ya da çekilemedi)</div>`; return; }
  box.innerHTML = G.events.map((e, i) => {
    const [orig, tr] = gDualText(i);
    return `<div class="g-line" data-i="${i}"><span class="t">${gClock(e.start_ms)}</span>` +
      `<span class="x">${esc(orig)}${tr ? `<span class="sub">${esc(tr)}</span>` : ""}</span></div>`;
  }).join("");
  box.querySelectorAll(".g-line").forEach(el => el.onclick = () => {
    const i = +el.dataset.i;
    gSeek(G.events[i].start_ms / 1000);
    gSetActive(i, true);
  });
  gUpdAB();
  if ($("#g-search").value.trim()) gSearch();
  gRenderTlDots();
}
function gSetActive(i, scroll) {
  if (i === G.curIdx && i >= 0) return;
  G.curIdx = i;
  const box = $("#g-trlist");
  box.querySelectorAll(".g-line.active").forEach(el => el.classList.remove("active"));
  if (i >= 0) {
    const el = box.querySelector(`.g-line[data-i="${i}"]`);
    if (el) { el.classList.add("active"); if (scroll) el.scrollIntoView({ block: "nearest", behavior: "smooth" }); }
  }
}
function gTotalMs() { return Math.max(G.durMs, G.events.length ? G.events[G.events.length - 1].start_ms + 4000 : 0); }

/* ---------------------------------------------------------------- zaman çizgisi + bölümler */
function gRenderTlDots() {
  const tl = $("#g-timeline");
  tl.querySelectorAll(".dot").forEach(d => d.remove());
  const total = gTotalMs();
  for (const e of G.events) {
    const d = document.createElement("div");
    d.className = "dot";
    d.style.left = (e.start_ms / total * 100) + "%";
    tl.appendChild(d);
  }
  gRenderChapters();
}
function gParseChapters(text) {
  const out = [];
  const re = /(?:^|\n)\s*\(?(\d{1,2}:\d{2}(?::\d{2})?)\)?\s*[-–—:.\)]*\s*(.{2,90})/g;
  let m;
  while ((m = re.exec(String(text || "")))) {
    const sec = gParseClock(m[1]);
    if (isNaN(sec)) continue;
    out.push({ t: sec * 1000, title: m[2].trim() });
  }
  return out.filter((c, i, a) => !i || c.t - a[i - 1].t > 25000);
}
function gRenderChapters() {
  const tl = $("#g-timeline"), strip = $("#g-chapters");
  tl.querySelectorAll(".chap").forEach(d => d.remove());
  strip.innerHTML = "";
  if (!G.chapters.length) return;
  const total = gTotalMs();
  for (const c of G.chapters) {
    const d = document.createElement("div");
    d.className = "chap";
    d.style.left = (c.t / total * 100) + "%";
    d.title = gClock(c.t) + " — " + c.title;
    tl.appendChild(d);
    const b = document.createElement("div");
    b.className = "g-chap";
    b.innerHTML = `<b>${gClock(c.t)}</b>${esc(c.title)}`;
    b.onclick = () => { gSeek(c.t / 1000); };
    strip.appendChild(b);
  }
}
$("#g-timeline").onclick = (ev) => {
  const r = ev.currentTarget.getBoundingClientRect();
  const frac = Math.min(1, Math.max(0, (ev.clientX - r.left) / r.width));
  gSeek(frac * gTotalMs() / 1000);
};

/* ---------------------------------------------------------------- ana sayaç */
function gCurMs() {
  return gpCurSec() * 1000;
}
/* v1.5.2: video zamanına göre cümle indeksi (MEGA imleci) */
function gIdxForTime(tMs) {
  let idx = 0;
  for (let i = 0; i < G.events.length; i++) {
    if (G.events[i].start_ms <= tMs) idx = i;
    else break;
  }
  return idx;
}
function gTick() {
  if (!G.ready && !GP.v && !gpIsYt()) return;
  const tMs = gCurMs();
  const dur = gpDurationSec() * 1000;
  if (dur > 0 && Math.abs(dur - G.durMs) > 500) { G.durMs = dur; gRenderTlDots(); }
  $("#g-time").textContent = gClock(tMs) + " / " + gClock(G.durMs || gTotalMs());
  if (G.durMs) $("#g-tl-fill").style.width = Math.min(100, tMs / G.durMs * 100) + "%";
  /* aktif cümle */
  let idx = -1;
  for (let i = 0; i < G.events.length; i++) {
    const end = G.events[i].start_ms + Math.max(G.events[i].dur_ms || 0, 1200);
    if (tMs >= G.events[i].start_ms - 150 && tMs <= end + 400) idx = i;
  }
  if (idx !== G.curIdx) {
    gSetActive(idx, true);
    gCcRender(idx, tMs, true);
  } else if (idx >= 0 && G.cfg.karaoke) gKaraokePaint(idx, tMs);
  /* v1.5.2 MEGA SES: dublaj KONUŞURKEN altyazı bindirmesi dublajcıyı
     izler (kulağının duyduğu gözünün okuduğu ile aynı olur) + karaoke
     gerçek ses ilerlemesine göre boyanır */
  if (G.dub.on && !G.dub.paused && G.dub.mega.speakingIdx >= 0) {
    const si = G.dub.mega.speakingIdx, se = G.events[si];
    if (se && G.cfg.ccOn) {
      if (+$("#g-ccbox").dataset.i !== si) gCcRender(si, tMs, true);
      const wd = Math.max(1, G.dub.mega.speakEndWall - G.dub.mega.speakStartWall);
      const frac = Math.min(1, Math.max(0, 1 - (G.dub.mega.speakEndWall - performance.now()) / wd));
      gKaraokePaint(si, tMs, frac);
    }
  }
  /* v1.5.2: MEGA SES zamanlayıcı kendi 100 ms döngüsünde çalışır
     (gDubStart başlatır) — burada eski cümle tetiği yok; ses asla
     ortadan kesilmez, hız asla cümle cümle değişmez */
  /* A-B döngüsü */
  if (G.loopOn && G.A != null && G.B != null && tMs >= G.B - 60) {
    G.loops++; gUpdAB();
    gSeek(G.A / 1000);
  }
  gUpdPlayBtn();
}

/* ---------------------------------------------------------------- altyazı bindirmesi (sinematik CC + karaoke) */
function gCcText(i) {
  const [, tr] = gDualText(i);
  return tr || (G.events[i] ? G.events[i].text : "");
}
function gCcRender(idx, tMs, fresh) {
  const box = $("#g-ccbox");
  if (!G.cfg.ccOn) { box.textContent = ""; return; }
  if (idx < 0 || !G.events[idx]) { box.textContent = ""; box.dataset.i = ""; return; }
  if (!fresh && +box.dataset.i === idx) { gKaraokePaint(idx, tMs); return; }
  box.dataset.i = idx;
  const txt = gCcText(idx);
  if (!txt) { box.textContent = ""; return; }
  if (G.cfg.karaoke) box.innerHTML = txt.split(/\s+/).map(w => `<span class="w">${esc(w)}</span>`).join(" ");
  else box.textContent = txt;
  gKaraokePaint(idx, tMs);
}
function gKaraokePaint(idx, tMs, fracOverride) {
  const box = $("#g-ccbox");
  const e = G.events[idx];
  if (!e || +box.dataset.i !== idx) return;
  const dur = Math.max(e.dur_ms || 0, 1200);
  const frac = fracOverride != null ? fracOverride : Math.min(1, Math.max(0, (tMs - e.start_ms) / dur));
  const spans = box.querySelectorAll(".w");
  const upto = Math.floor(frac * spans.length);
  spans.forEach((s, i) => s.classList.toggle("sung", i < upto));
}
function gApplyCc() {
  const cc = $("#g-cc"), box = $("#g-ccbox");
  cc.className = "g-cc " + G.cfg.ccPos;
  cc.hidden = !G.cfg.ccOn;
  box.style.fontSize = G.cfg.ccSize + "px";
  box.style.background = G.cfg.ccBg > 0 ? `rgba(8,8,8,${G.cfg.ccBg})` : "transparent";
  gSaveCfg();
}

/* ---------------------------------------------------------------- taşıma kontrolleri */
function gTogglePlay() {
  if (!gpIsYt() && !GP.v.src && !GP.localURL && !GP.v.currentSrc) { toast("oynatıcı henüz hazır değil (modu seç)", "err"); return; }
  if (gpIsPlaying()) gpPause(); else gpPlay();
}
function gNudge(sec) { gSeek(gpCurSec() + sec); }
function gSeek(sec) {
  gpSeek(sec);
}
function gSetRate(r) {
  gpSetRate(r);
}
function gUpdPlayBtn() {
  const playing = gpIsPlaying();
  $("#g-play").textContent = playing ? "⏸ Duraklat" : "▶ Oynat";
  $("#g-state").textContent = GP.turboRate ? ("⚡ turbo " + GP.turboRate + "×") : (playing ? "oynuyor" : (GP.v && GP.v.src || gpIsYt() ? "durakladı" : "hazır"));
}
$("#g-play").onclick = gTogglePlay;
$("#g-b10").onclick = () => gNudge(-10);
$("#g-b5").onclick = () => gNudge(-5);
$("#g-f5").onclick = () => gNudge(5);
$("#g-f10").onclick = () => gNudge(10);
$("#g-rate").onchange = e => gSetRate(e.target.value);
$("#g-vol").oninput = e => {
  G.cfg.vol = +e.target.value; gSaveCfg();
  gpSetVol(G.cfg.vol);
};
$("#g-full").onclick = () => {
  const w = $("#g-pwrap");
  if (document.fullscreenElement) document.exitFullscreen();
  else if (w.requestFullscreen) w.requestFullscreen();
};
$("#g-help").onclick = () => { $("#g-helpbox").hidden = !$("#g-helpbox").hidden; };
$("#g-copyline").onclick = () => {
  if (G.curIdx < 0 || !G.events[G.curIdx]) { toast("henüz bir cümle okunmuyor", "err"); return; }
  const e = G.events[G.curIdx];
  copyText(`"${gCcText(G.curIdx)}" — ${gYtLink(G.vid, e.start_ms / 1000)}`, "cümle + zaman linki");
};

/* ---------------------------------------------------------------- sinema modu */
function gCinema(on) {
  G.cinema = on;
  document.body.classList.toggle("god-cinema", on);
  if (on) {
    if (G.events.length && !G.cfg.ccOn) { G.cfg.ccOn = true; gApplyCc(); gCcRender(G.curIdx, gCurMs(), true); }
    toast("🎬 sinema modu — Esc çıkar, H arayüzü saklar, altyazı + transkript aktif", "ok");
  }
}
$("#g-cinema").onclick = () => gCinema(!G.cinema);
$("#g-cinema-exit").onclick = () => gCinema(false);
let gHideT = null;
function gHideUI() {
  if (!G.cinema) return;
  document.body.classList.add("g-hideui");
  clearTimeout(gHideT);
  gHideT = setTimeout(() => document.body.classList.remove("g-hideui"), 6000);
}

/* ---------------------------------------------------------------- yükleme girişi */
$("#g-load").onclick = () => gLoad($("#g-input").value);
$("#g-input").addEventListener("keydown", e => { if (e.key === "Enter") gLoad($("#g-input").value); });
const gSavedVid = gStore.get("vid", "");
if (gSavedVid) {
  $("#g-input").value = gSavedVid;
  gLoad(gSavedVid);
}

/* ---------------------------------------------------------------- transkript sekme kontrolleri */
$("#g-tr-reload").onclick = () => { if (G.vid) { G.dub.cache.clear(); gLoad(G.vid); } };
$("#g-lang").onchange = () => { if (G.vid) { G.dub.cache.clear(); gLoad(G.vid); } };
$("#g-translate").onchange = () => {
  const v = $("#g-translate").value;
  G.dub.cache.clear();
  if (v) gLoadTranslation(v);
  else { G.trEvents = []; G.trLang = ""; gRenderTranscript(); }
};
$("#g-srt").onclick = () => {
  if (!G.events.length) { toast("transkript yok", "err"); return; }
  gDownload(`${G.vid}_${G.origLang || "orijinal"}.srt`, gSrtFrom(G.events));
  if (G.trEvents.length) setTimeout(() =>
    gDownload(`${G.vid}_${G.trLang}.srt`, gSrtFrom(G.trEvents.filter(Boolean))), 350);
};

/* arama (lab 3 mirası) — orijinal + çeviri içinde arar, eşleşmeyi vurgular */
function gHi(text, q) {
  const escd = esc(text);
  if (!q) return escd;
  try {
    return escd.replace(new RegExp(q.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "gi"), m => `<mark>${m}</mark>`);
  } catch { return escd; }
}
function gSearch() {
  const q = $("#g-search").value.trim();
  G.matches = []; G.matchPos = -1;
  const ql = q ? q.toLocaleLowerCase("tr-TR") : "";
  $("#g-trlist").querySelectorAll(".g-line").forEach(el => {
    const i = +el.dataset.i;
    const e = G.events[i];
    if (!e) { el.style.display = ""; return; }
    const [orig, tr] = gDualText(i);
    const hit = q && (orig.toLocaleLowerCase("tr-TR").includes(ql) ||
      (tr && tr.toLocaleLowerCase("tr-TR").includes(ql)));
    el.style.display = (!q || hit) ? "" : "none";
    if (q && hit) G.matches.push(i);
    el.querySelector(".x").innerHTML =
      gHi(orig, q) + (tr ? `<span class="sub">${gHi(tr, q)}</span>` : "");
  });
  $("#g-matchn").textContent = String(G.matches.length);
  if (G.matches.length) gStepMatch(1);
}
function gStepMatch(dir) {
  if (!G.matches.length) return;
  G.matchPos = (G.matchPos + dir + G.matches.length) % G.matches.length;
  const i = G.matches[G.matchPos];
  const el = $(`#g-trlist .g-line[data-i="${i}"]`);
  if (el) {
    el.scrollIntoView({ block: "center", behavior: "smooth" });
    gSeek(G.events[i].start_ms / 1000);
    gSetActive(i, false);
  }
}
$("#g-search").addEventListener("input", gDebounce(gSearch, 160));
$("#g-search").addEventListener("keydown", e => {
  if (e.key === "Enter") { e.preventDefault(); gStepMatch(e.shiftKey ? -1 : 1); }
});
$("#g-prev").onclick = () => gStepMatch(-1);
$("#g-next").onclick = () => gStepMatch(1);

/* ---------------------------------------------------------------- dock sekmeleri */
$$("#g-dtabs .g-dtab").forEach(t => t.onclick = () => gShowTab(t.dataset.t));
function gShowTab(name) {
  $$("#g-dtabs .g-dtab").forEach(x => x.classList.toggle("on", x.dataset.t === name));
  $$("#page-godmod .g-dpanel").forEach(p => p.hidden = p.id !== "g-dp-" + name);
}

/* v1.6.1: 🎯 GODMOD ENGINE — video YÜKLEMEDEN açılır. Boot ekranındaki düğme,
   Alt+6 ya da komut paleti: sol oynatıcı sütunu gizlenir, dock tüm genişliğe
   yayılır (engine-only yerleşim), Motor sekmesi aktifleşir. Motor videodan
   bağımsızdır — kümeleri × zaman pencerelerini sunucudan tarar. */
function gmOpenEngine() {
  $("#g-boot").hidden = true;
  $("#g-stage").hidden = false;
  $("#g-grid").classList.add("engine-only");
  gShowTab("gm");
  gmRefreshFiles();
  /* motor daha önce hiç açılmadıysa durumu güncelle */
  if (!GM.job) $("#g-gm-state").textContent = "motor hazır — kümeleri yaz ve 📡 Tara'ya bas (video gerekmez)";
}
$("#g-engine-open").onclick = gmOpenEngine;

/* ---------------------------------------------------------------- klavye (GODMOD sayfası aktifken) */
function gPageActive() { return $("#page-godmod").classList.contains("active") || G.cinema; }
document.addEventListener("keydown", (e) => {
  /* palet her sayfada değil — sadece GODMOD'da */
  if ((e.ctrlKey || e.metaKey) && (e.key === "k" || e.key === "K")) {
    if (gPageActive()) { e.preventDefault(); gPalOpen(); }
    return;
  }
  if (!gPageActive()) return;
  if (e.altKey && e.key >= "1" && e.key <= "6") {
    e.preventDefault();
    const t = ["tr", "dub", "clip", "an", "cm", "gm"][+e.key - 1] || "gm";
    if (t === "gm" && $("#g-stage").hidden) gmOpenEngine();   // v1.6.1: video yokken Alt+6 motoru doğrudan açar
    else gShowTab(t);
    return;
  }
  if ($("#g-palwrap").classList.contains("open")) {
    if (e.key === "Escape") gPalClose();
    if (e.key === "ArrowDown") { e.preventDefault(); gPalSel = Math.min(gPalItems.length - 1, gPalSel + 1); gPalPaint(); }
    if (e.key === "ArrowUp") { e.preventDefault(); gPalSel = Math.max(0, gPalSel - 1); gPalPaint(); }
    if (e.key === "Enter") { e.preventDefault(); const it = gPalItems[gPalSel]; if (it) { gPalClose(); it.fn(); } }
    return;
  }
  const tag = (e.target.tagName || "").toLowerCase();
  if (tag === "input" || tag === "select" || tag === "textarea") return;
  switch (e.key) {
    case " ": case "k": case "K": e.preventDefault(); gTogglePlay(); break;
    case "j": case "J": gNudge(-10); break;
    case "l": case "L": gNudge(10); break;
    case "ArrowLeft": e.preventDefault(); gNudge(-5); break;
    case "ArrowRight": e.preventDefault(); gNudge(5); break;
    case "<": {
      const s = $("#g-rate"); const i = s.selectedIndex;
      if (i > 0) gSetRate(s.options[i - 1].value); break;
    }
    case ">": {
      const s = $("#g-rate"); const i = s.selectedIndex;
      if (i < s.options.length - 1) gSetRate(s.options[i + 1].value); break;
    }
    case "c": case "C": gCinema(!G.cinema); break;
    case "f": case "F": $("#g-full").click(); break;
    case "h": case "H": gHideUI(); break;
    case "t": case "T": { const d = $(".g-dock"); d.hidden = !d.hidden; break; }
    case "i": case "I": gSetAB("A"); break;
    case "o": case "O": gSetAB("B"); break;
    case "/": e.preventDefault(); gShowTab("tr"); $("#g-search").focus(); break;
    case "Escape": if (G.cinema) gCinema(false); break;
  }
});

/* ================================================================
   4 TTS MOTORU — tarayıcı (klasik) + Edge Nöral (ücretsiz Azure
   kalitesi) + ElevenLabs (kendi anahtarın) + HuggingFace (Kokoro vb.)
   ================================================================ */

/* Edge Nöral sesler (Microsoft Azure nöral seti — ücretsiz uç) */
const G_EDGE_VOICES = [
  ["tr-TR-AhmetNeural", "🇹🇷 Ahmet · Türkçe"], ["tr-TR-EmelNeural", "🇹🇷 Emel · Türkçe"],
  ["en-US-GuyNeural", "🇺🇸 Guy · İngilizce"], ["en-US-JennyNeural", "🇺🇸 Jenny · İngilizce"],
  ["en-US-AriaNeural", "🇺🇸 Aria · İngilizce"], ["en-GB-RyanNeural", "🇬🇧 Ryan · İngilizce"],
  ["en-GB-SoniaNeural", "🇬🇧 Sonia · İngilizce"],
  ["de-DE-KatjaNeural", "🇩🇪 Katja · Almanca"], ["de-DE-ConradNeural", "🇩🇪 Conrad · Almanca"],
  ["es-ES-ElviraNeural", "🇪🇸 Elvira · İspanyolca"], ["es-ES-AlvaroNeural", "🇪🇸 Álvaro · İspanyolca"],
  ["fr-FR-DeniseNeural", "🇫🇷 Denise · Fransızca"], ["fr-FR-HenriNeural", "🇫🇷 Henri · Fransızca"],
  ["ar-EG-SalmaNeural", "🇪🇬 Salma · Arapça"], ["ar-SA-ZariyahNeural", "🇸🇦 Zariyah · Arapça"],
  ["ru-RU-DmitryNeural", "🇷🇺 Dmitry · Rusça"], ["ru-RU-SvetlanaNeural", "🇷🇺 Svetlana · Rusça"],
  ["it-IT-ElsaNeural", "🇮🇹 Elsa · İtalyanca"], ["it-IT-DiegoNeural", "🇮🇹 Diego · İtalyanca"],
  ["pt-BR-FranciscaNeural", "🇧🇷 Francisca · Portekizce"], ["pt-BR-AntonioNeural", "🇧🇷 Antônio · Portekizce"],
  ["ja-JP-NanamiNeural", "🇯🇵 Nanami · Japonca"], ["ko-KR-SunHiNeural", "🇰🇷 Sun-Hi · Korece"],
  ["hi-IN-SwaraNeural", "🇮🇳 Swara · Hintçe"], ["zh-CN-XiaoxiaoNeural", "🇨🇳 Xiaoxiao · Çince"],
];
const G_ENGINE_NAMES = { browser: "Tarayıcı (klasik)", edge: "Edge Nöral", google: "Google Klasik", eleven: "ElevenLabs", hf: "HuggingFace" };
/* dil kodu → Edge nöral ses (varsayılan; kullanıcı listeden değiştirebilir) */
const G_LANG_EDGE = {
  tr: "tr-TR-AhmetNeural", en: "en-US-GuyNeural", de: "de-DE-ConradNeural", es: "es-ES-AlvaroNeural",
  fr: "fr-FR-HenriNeural", ar: "ar-SA-ZariyahNeural", ru: "ru-RU-DmitryNeural", it: "it-IT-DiegoNeural",
  pt: "pt-BR-AntonioNeural", ja: "ja-JP-NanamiNeural", ko: "ko-KR-SunHiNeural", hi: "hi-IN-SwaraNeural",
  zh: "zh-CN-XiaoxiaoNeural", az: "tr-TR-EmelNeural",
};
const G_LANG_NAMES = {
  tr: "Türkçe", en: "İngilizce", de: "Almanca", es: "İspanyolca", fr: "Fransızca", ar: "Arapça",
  ru: "Rusça", it: "İtalyanca", pt: "Portekizce", ja: "Japonca", ko: "Korece", hi: "Hintçe",
  zh: "Çince", az: "Azerbaycanca",
};
function gEdgeVoiceFor(lang) { return G_LANG_EDGE[lang] || (lang === "tr" ? "tr-TR-AhmetNeural" : "en-US-GuyNeural"); }
const G_ENGINE_NOTES = {
  browser: `🔊 <b>Tarayıcı sesleri (klasik)</b> — Google/Microsoft'ın tarayıcıya gömdüğü sesler.
    <b>Ücretsiz, sınırsız, anahtar yok.</b> Kalite işletim sistemine göre değişir;
    Windows/Edge'te adında <b>“Natural”</b> geçen sesler belirgin şekilde iyidir.
    <span class="ok">Sıfır kurulum, anında çalışır — basit seslendirme için ideal.</span>
    <b>Not:</b> sisteminizde seçtiğiniz dilin sesi yoksa (ör. Türkçe) Edge Nöral ya da
    Google Klasik motorunu seçin — ikisi de her makinede Türkçe konuşur.`,
  edge: `🧠 <b>Edge Nöral</b> — Microsoft Azure sinir sesleri, <b>artık SUNUCU vekiliyle</b> (v1.5.1):
    tarayıcı WebSocket'indeki <b>Origin engeli bitti</b> — kalite aynı, hata yok.
    <b>ÜCRETSİZ, LİMİTSİZ, API anahtarı YOK.</b>
    Türkçe <b>Ahmet/Emel</b>, 140+ ülke sesi — <span class="ok">ElevenLabs'a en yakın ücretsiz kalite.</span>
    Gecikme ~0,3–1 sn; ilk cümlede biraz bekleyebilir.`,
  google: `☁ <b>Google Klasik</b> — Google Çeviri'nin klasik ses motoru (translate.google.com),
    <b>sunucu vekiliyle</b>: her makinede <b>Türkçe dahil 40+ dil konuşur</b> —
    işletim sistemine ses paketi kurmak gerekmez. <b>Ücretsiz, anahtar yok.</b>
    <span class="ok">Edge Nöral'ın ulaşmadığı yerde güvenilir yedek.</span>`,
  eleven: `💎 <b>ElevenLabs</b> — piyasanın en doğal TTS'i. Ücretsiz hesapta <b>ayda ~10 dakika</b> kredi.
    elevenlabs.io → profil → <b>API Keys</b> → anahtarı yukarıya yapıştır (ses alanına voice-id;
    boş bırakırsan Rachel kullanılır). Türkçe dahil 29 dil destekler.`,
  hf: `🤗 <b>HuggingFace Inference</b> — açık dünya modelleri: <b>Kokoro-82M</b> (TTS Arena birincisi),
    MeloTTS, XTTS-v2 (ses klonlama)… Ücretsiz hesap token'ı yeter (huggingface.co → Settings → Access Tokens).
    Model adını huggingface.co'dan kopyala; model TTS görevini desteklemeli. Kalite modele göre değişir.`,
};

/* ---- v1.5.1: TTS ÇAĞRILARI — önce SUNUCU vekili (/api/tts), sonra yedekler ----
   Edge Nöral tarayıcıdan DOĞRUDAN çağrılamaz (WebSocket Origin engeli);
   panel sunucusu (aynı makinede) serbestçe bağlanır → ses base64 mp3
   olarak döner. Google Klasik (tw-ob) her makinede Türkçe konuşur. */
function gB64Blob(b64, type) {
  const bin = atob(b64);
  const u = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) u[i] = bin.charCodeAt(i);
  return new Blob([u], { type });
}
async function gServerTts(engine, text, extra) {
  const t0 = performance.now();
  const r = await gApi("/api/tts", Object.assign({ engine, text, timeout_ms: 15000 }, extra || {}));
  if (!r || !r.ok) throw new Error((r && (r.error || "sunucu TTS hatası")) || "sunucu TTS hatası");
  dlog("tts", `sunucu ${engine} ✓ ${r.bytes} bayt ${r.ms}ms (yol ${Math.round(performance.now() - t0)}ms)`,
    Object.assign({ ilk: text.slice(0, 48) }, extra || {}));
  return gB64Blob(r.audio, "audio/mpeg");
}
/* Edge Nöral: sunucu vekili → tarayıcı WS yedeği (tek başına açılan sayfalar için) */
async function gEdgeTts(text, voice) {
  try { return await gServerTts("edge", text, { voice }); }
  catch (e) {
    dlog("tts", "sunucu Edge başarısız — tarayıcı WS yedeği deneniyor: " + e.message);
    return gEdgeTtsDirect(text, voice);
  }
}
async function gGoogleTts(text, lang) { return gServerTts("google", text, { lang: lang || "tr" }); }

/* ---- Edge Nöral: DRM anahtarı (Sec-MS-GEC) + tarayıcı WS sentezi (YEDEK) ---- */
const G_EDGE_TOKEN = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
async function gEdgeHash() {
  let ticks = (Date.now() / 1000 + 11644473600) * 1e7;   // 1601'den 100-ns tıkları
  ticks -= ticks % 3e9;                                    // 5 dakikaya yuvarla
  const str = G_EDGE_TOKEN + Math.floor(ticks).toString();
  const buf = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(str));
  return [...new Uint8Array(buf)].map(b => b.toString(16).padStart(2, "0")).join("").toUpperCase();
}
function gEdgeTtsDirect(text, voice) {   // YEDEK: doğrudan tarayıcı WS (Origin engeline takılabilir)
  return new Promise(async (resolve, reject) => {
    let sec;
    try { sec = await gEdgeHash(); }
    catch { reject(new Error("crypto.subtle yok (https ya da localhost gerekir)")); return; }
    let ws;
    const url = `wss://speech.platform.bing.com/consumer/speech/synthesize/readaloud/edge/v1` +
      `?TrustedClientToken=${G_EDGE_TOKEN}&Sec-MS-GEC=${sec}&Sec-MS-GEC-Version=1-130.0.2849.68`;
    try { ws = new WebSocket(url); }
    catch (e) { reject(e); return; }
    ws.binaryType = "arraybuffer";
    const chunks = [];
    let done = false;
    const finish = (fn, v) => { if (done) return; done = true; clearTimeout(to); try { ws.close(); } catch {} fn(v); };
    const to = setTimeout(() => finish(reject, new Error("Edge zaman aşımı (servis/Origin engellemiş olabilir)")), 14000);
    ws.onopen = () => {
      ws.send(`X-Timestamp:${new Date().toISOString()}\r\nContent-Type:application/json; charset=utf-8\r\nPath:speech.config\r\n\r\n` +
        JSON.stringify({ context: { synthesis: { audio: { metadataoptions: { sentenceBoundaryEnabled: "false", wordBoundaryEnabled: "false" }, outputFormat: "audio-24khz-48kbitrate-mono-mp3" } } } }));
      const rid = [...crypto.getRandomValues(new Uint8Array(16))].map(b => b.toString(16).padStart(2, "0")).join("");
      ws.send(`X-RequestId:${rid}\r\nContent-Type:application/ssml+xml\r\nX-Timestamp:${new Date().toISOString()}Z\r\nPath:ssml\r\n\r\n` +
        `<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' xml:lang='${voice.split("-").slice(0, 2).join("-")}'><voice name='${voice}'>${esc(text)}</voice></speak>`);
    };
    ws.onmessage = (ev) => {
      if (typeof ev.data === "string") {
        if (ev.data.includes("Path:turn.end")) finish(resolve, new Blob(chunks, { type: "audio/mpeg" }));
        return;
      }
      const u = new Uint8Array(ev.data);
      if (u.length < 3) return;
      const hl = (u[0] << 8) | u[1];               // 2 bayt başlık uzunluğu (big-endian)
      if (u.length > hl + 2) chunks.push(u.slice(hl + 2));
    };
    ws.onerror = () => finish(reject, new Error("Edge servisine bağlanılamadı (bağlantı/Origin engeli)"));
    ws.onclose = () => {
      if (chunks.length) finish(resolve, new Blob(chunks, { type: "audio/mpeg" }));
      else finish(reject, new Error("Edge bağlantısı kapandı (ses üretilemedi)"));
    };
  });
}

/* ---- ElevenLabs REST ---- */
async function gElevenTts(text) {
  const key = (G.cfg.elevenKey || "").trim();
  if (!key) throw new Error("önce ElevenLabs API anahtarını gir (ücretsiz hesaptan)");
  const voice = (G.cfg.elevenVoice || "").trim() || "21m00Tcm4TlvDq8ikWAM";
  const r = await fetch(`https://api.elevenlabs.io/v1/text-to-speech/${encodeURIComponent(voice)}`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "xi-api-key": key, "Accept": "audio/mpeg" },
    body: JSON.stringify({ text, model_id: "eleven_multilingual_v2", voice_settings: { stability: 0.5, similarity_boost: 0.75 } }),
  });
  if (!r.ok) {
    let msg = "HTTP " + r.status;
    try { const j = await r.json(); msg = (j.detail && (j.detail.message || j.detail.status)) || msg; } catch {}
    throw new Error("ElevenLabs: " + msg + (r.status === 401 ? " (anahtar hatalı?)" : ""));
  }
  return await r.blob();
}

/* ---- HuggingFace Inference (önce yeni router, sonra klasik uç) ---- */
async function gHfTts(text) {
  const token = (G.cfg.hfToken || "").trim();
  const model = (G.cfg.hfModel || "").trim();
  if (!model) throw new Error("model adı gir (ör. hexgrad/Kokoro-82M)");
  const urls = [`https://router.huggingface.co/${model}`, `https://api-inference.huggingface.co/models/${model}`];
  let lastErr = "";
  for (const u of urls) {
    try {
      const r = await fetch(u, {
        method: "POST",
        headers: Object.assign({ "Content-Type": "application/json" }, token ? { Authorization: "Bearer " + token } : {}),
        body: JSON.stringify({ inputs: text }),
      });
      if (r.ok) {
        const ct = r.headers.get("content-type") || "";
        if (ct.includes("audio")) return await r.blob();
        const j = await r.json().catch(() => ({}));
        throw new Error(j.error || "model ses döndürmedi (TTS görevi olmayabilir)");
      }
      if (r.status === 404) { lastErr = "model bulunamadı: " + model; continue; }
      lastErr = "HTTP " + r.status + " (" + u.split("/")[2] + ")";
    } catch (e) { lastErr = e.message; }
  }
  throw new Error("HuggingFace: " + lastErr);
}

/* ---- motor seçimi / ses listesi ---- */
function gFillVoices() {
  const sel = $("#g-voice");
  const eng = G.cfg.engine;
  if (eng === "browser") {
    const synth = window.speechSynthesis;
    const voices = synth ? synth.getVoices() : [];
    if (!voices.length) { sel.innerHTML = `<option value="">ses bulunamadı — ↻ ile yenile</option>`; return; }
    const want = G.cfg.dubLang;
    const sorted = voices.slice().sort((a, b) => {
      const aw = a.lang.startsWith(want), bw = b.lang.startsWith(want);
      if (aw !== bw) return bw - aw;
      const an = /natural|online/i.test(a.name) ? 1 : 0, bn = /natural|online/i.test(b.name) ? 1 : 0;
      if (an !== bn) return bn - an;
      return a.name.localeCompare(b.name);
    });
    sel.innerHTML = sorted.map(v =>
      `<option value="${esc(v.name)}">${esc(v.name)} — ${esc(v.lang)}${v.localService ? "" : " ☁"}</option>`).join("");
    if (G.cfg.browserVoice && sorted.some(v => v.name === G.cfg.browserVoice)) sel.value = G.cfg.browserVoice;
    else { const m = sorted.find(v => v.lang.startsWith(want)); if (m) sel.value = m.name; }
    if (!sorted.some(v => v.lang.startsWith(want)))
      dlog("dub", `uyarı: tarayıcıda ${G_LANG_NAMES[want] || want} sesi yok (${voices.length} ses) — Edge Nöral veya Google Klasik seçilebilir`);
  } else if (eng === "edge") {
    const want = G.cfg.dubLang;
    const sorted = G_EDGE_VOICES.slice().sort((a, b) =>
      (b[0].startsWith(want) ? 1 : 0) - (a[0].startsWith(want) ? 1 : 0));
    sel.innerHTML = sorted.map(([id, label]) => `<option value="${esc(id)}">${esc(label)}</option>`).join("");
    if (G.cfg.edgeVoice && sorted.some(v => v[0] === G.cfg.edgeVoice)) sel.value = G.cfg.edgeVoice;
    else { const m = sorted.find(v => v[0].startsWith(want)); if (m) sel.value = m[0]; }
  } else if (eng === "google") {
    const want = G.cfg.dubLang;
    sel.innerHTML = `<option value="${esc(want)}">${esc(G_LANG_NAMES[want] || want)} — otomatik Google sesi</option>`;
  } else {
    sel.innerHTML = `<option value="">— motor ayırıcı alanlarında belirtilir —</option>`;
  }
  gDubUpdNow();
}
function gEngineApply(save) {
  const eng = $("#g-engine").value;
  if (G.cfg.engine !== eng) { G.dub.cache.clear(); dlog("cfg", "TTS motoru: " + G.cfg.engine + " → " + eng); }
  G.cfg.engine = eng; gSaveCfg();
  $("#g-row-eleven").hidden = eng !== "eleven";
  $("#g-row-hf").hidden = eng !== "hf";
  $("#g-engine-note").innerHTML = G_ENGINE_NOTES[eng] || "";
  gFillVoices();
  gDubState("");
}
$("#g-engine").onchange = () => gEngineApply(true);
$("#g-voice").onchange = e => {
  if (G.cfg.engine === "browser") G.cfg.browserVoice = e.target.value;
  else if (G.cfg.engine === "edge") { if (G.cfg.edgeVoice !== e.target.value) G.dub.cache.clear(); G.cfg.edgeVoice = e.target.value; }
  gSaveCfg();
  gDubUpdNow();
};
$("#g-voice-refresh").onclick = gFillVoices;
$("#g-dub-lang").onchange = e => {
  if (G.cfg.dubLang !== e.target.value) dlog("cfg", "dublaj dili: " + G.cfg.dubLang + " → " + e.target.value);
  G.cfg.dubLang = e.target.value; gSaveCfg(); gFillVoices();
  G.dub.trAbort = true; G.dub.tr = null; G.dub.trP = []; G.dub.cache.clear();
  if (G.dub.on) { gDubStop(); toast("dublaj dili değişti — yeniden başlat", "ok"); }
};
if (window.speechSynthesis) speechSynthesis.onvoiceschanged = gFillVoices;

/* v1.5.1: dublaj panelinde CANLI durum satırı — seçili dil/motor/ses/çeviri
   (kullanıcı: "dublaj dili Türkçe seçili ama görünmüyor") */
function gDubUpdNow() {
  const el = document.getElementById("g-dub-now");
  if (!el) return;
  const lang = G.cfg.dubLang;
  const eng = G_ENGINE_NAMES[G.cfg.engine] || G.cfg.engine;
  let voice = "—";
  if (G.cfg.engine === "edge") voice = G.cfg.edgeVoice || gEdgeVoiceFor(lang);
  else if (G.cfg.engine === "browser") voice = G.cfg.browserVoice || "otomatik";
  else if (G.cfg.engine === "google") voice = G_LANG_NAMES[lang] || lang;
  let tr = "gerekmiyor (aynı dil)";
  if (G.dub.needTr || (G.dub.tr && G.dub.tr.length))
    tr = G.dub.tr && G.dub.tr.length
      ? `${G.dub.trDone}/${G.dub.tr.length} cümle (${G.dub.via || "…"})`
      : (G.trLang === lang && G.trEvents.length ? `transkript çevirisi (${G.trLang})` : "hazırlanıyor…");
  el.innerHTML = `🎯 <b>${esc(G_LANG_NAMES[lang] || lang)}</b> · ${esc(eng)} · ses: <b>${esc(voice)}</b> · çeviri: ${esc(tr)}`;
}

/* ================================================================
   v1.5.2 DUBLAJ ÇEKİRDEĞİ — MEGA SES (kullanıcı mimarisi)
   1) Başlat anında İLK 10 CÜMLEYİ ÇEVİR **VE SENTEZLE** (süreler ölçülür)
   2) Kalan cümleler ARKA PLANDA çevrilir + önden sentezlenir (8 önde)
   3) HIZ SABİT (oturum hızı) — cümle cümle hızlanma/yavaşlama YOK;
      uzun cümleler ERKEN BAŞLATILIR (ax+b/medyan modeliyle hesap)
   4) Konuşan cümle ASLA ortalan kesilmez (yalnız video 2+ cümle
      ilerleyince yakalanır); yetişmeyen cümleler sessizce atlanır.
   Yedek zinciri: gtx → MyMemory (sunucu) → YouTube timedtext → orijinal.
   ================================================================ */
async function gTranslateOne(text, src, dst) {
  for (let i = 0; i < 3; i++) {
    try {
      const r = await gApi("/api/translate", { text, source: src || "auto", target: dst, timeout_ms: 12000 });
      if (r && r.ok && r.text) return { text: r.text, via: r.via || "?" };
      throw new Error((r && r.error) || "boş yanıt");
    } catch (e) {
      if (i === 2) throw e;
      const wait = 450 * (i + 1) + Math.floor(Math.random() * 250);
      dlog("xlat", `deneme ${i + 1}/3 başarısız (${e.message}) — ${wait} ms sonra yeniden`);
      await new Promise(z => setTimeout(z, wait));
    }
  }
}
/* tek cümlenin çeviri promise'u — önbellekli (arka plan + anlık aynı p'den) */
function gDubTrOne(i) {
  if (G.dub.trP[i]) return G.dub.trP[i];
  const src = G.events[i] && G.events[i].text;
  if (!src) return Promise.reject(new Error("cümle yok"));
  const p = gTranslateOne(src, G.dub.trSrc, G.cfg.dubLang)
    .then(r => { G.dub.tr[i] = r.text; G.dub.trDone++; gDubUpdNow(); return r.text; })
    .catch(e => { G.dub.trP[i] = null; throw e; });
  G.dub.trP[i] = p;
  return p;
}
/* arka plan: kalan cümleleri sırayla çevir (doğal hız sınırı) */
function gDubBgTranslate() {
  const gen = G.dub.gen;
  (async () => {
    for (let i = 0; i < G.events.length; i++) {
      if (G.dub.trAbort || G.dub.gen !== gen) break;
      if (G.dub.tr[i]) continue;
      try { await gDubTrOne(i); G.dub.trFailN = 0; }
      catch (e) {
        G.dub.trFailN = (G.dub.trFailN || 0) + 1;
        dlog("xlat", "arka plan cümle " + i + " başarısız: " + e.message);
        if (G.dub.trFailN >= 3) {
          toast("arka plan çevirisi durdu — çevrilenler konuşulacak", "err");
          break;
        }
        await new Promise(z => setTimeout(z, 900));
      }
    }
    gDubUpdNow();
    dlog("xlat", "arka plan çevirisi bitti: " + G.dub.trDone + "/" + G.events.length);
  })();
}
/* konuşmacı slotu: cümlenin kendi süresi + sonraki cümleye kadar boşluk
   (gMegaSlotMs aynı işi MEGA zamanlayıcı için yapar — bu kopya klip SRT'si
   ve eski çağrılar için durur) */
function gEventDurMs(i) {
  return gMegaSlotMs(i);
}
/* blob sesinin DOĞAL süresini ölç (metadata) */
function gBlobDur(blob) {
  return new Promise((res, rej) => {
    const u = URL.createObjectURL(blob);
    const a = new Audio();
    a.preload = "metadata";
    const to = setTimeout(() => { URL.revokeObjectURL(u); rej(new Error("meta süre aşımı")); }, 4000);
    a.onloadedmetadata = () => { clearTimeout(to); const d = a.duration; URL.revokeObjectURL(u); res(d); };
    a.onerror = () => { clearTimeout(to); URL.revokeObjectURL(u); rej(new Error("meta hatası")); };
    a.src = u;
  });
}
/* ---- çeviri hazırlığı: ilk 10 cümle ÖNCEDEN, kalanı arka planda ---- */
async function gDubPrepare() {
  const lang = G.cfg.dubLang;
  G.dub.trAbort = true;                    // önceki arka plan işini durdur
  G.dub.needTr = false;
  G.dub.tr = null; G.dub.trP = []; G.dub.trDone = 0; G.dub.trFailN = 0; G.dub.via = "";
  gDubUpdNow();
  if (!G.events.length) return;
  const orig = (G.origLang || "").slice(0, 2);
  if (!lang || lang === orig) {            // hedef = orijinal → çeviri gerekmez
    dlog("dub", "çeviri gerekmiyor: dublaj dili = orijinal (" + orig + ")");
    gDubUpdNow();
    return;
  }
  if (G.trLang === lang && G.trEvents.length) {   // transkript çevirisi zaten yüklü
    dlog("dub", "çeviri zaten yüklü (transkript: " + G.trLang + ") — orijinalden kullanılıyor");
    gDubUpdNow();
    return;
  }
  G.dub.needTr = true;
  G.dub.tr = new Array(G.events.length).fill(null);
  G.dub.trSrc = orig && orig !== "?" ? orig : "auto";
  gDubState("🌐 ilk cümleler çevriliyor…");
  const firstN = Math.min(10, G.events.length);
  try {
    for (let k = 0; k < firstN; k += 3)
      await Promise.all([...Array(Math.min(3, firstN - k)).keys()].map(x => gDubTrOne(k + x)));
    G.dub.via = "gtx";
    dlog("xlat", "ilk paket hazır: " + G.dub.trDone + "/" + firstN + " cümle (" + G.dub.trSrc + "→" + lang + ")");
    gDubUpdNow();
    gDubBgTranslate();                      // kalanlar arka planda
  } catch (e) {
    // gtx+MyMemory kümesi çöktü → YouTube timedtext çevirisi (eski yol)
    dlog("xlat", "gtx ilk paket başarısız (" + e.message + ") — YouTube timedtext deneniyor");
    try {
      const d = await gLoadTranscript(G.vid, { lang: $("#g-lang").value || undefined, translate: lang });
      G.dub.tr = G.events.map((e, i2) => {
        if (d.events.length === G.events.length) return d.events[i2] && d.events[i2].text;
        let best = null, bd = 1e12;
        for (const t of d.events) { const dd = Math.abs(t.start_ms - e.start_ms); if (dd < bd) { bd = dd; best = t; } }
        return bd < 1600 && best ? best.text : null;
      });
      G.dub.trDone = G.dub.tr.filter(Boolean).length;
      G.dub.via = "youtube";
      toast("çeviri YouTube altyazısından hazırlandı ✓", "ok");
    } catch (e2) {
      G.dub.needTr = false; G.dub.tr = null;
      toast("çeviri alınamadı (" + e.message + " / " + e2.message + ") — ORİJİNAL dilde seslendirilecek", "err");
      dlog("err", "çeviri tüm yollarla başarısız — orijinal konuşulacak");
    }
    gDubUpdNow();
  }
}
/* dublajda okunacak metin: önceden-çeviri → transkript çevirisi → orijinal */
function gDubText(i) {
  if (G.dub.needTr && G.dub.tr && G.dub.tr[i]) return G.dub.tr[i];
  if (!G.dub.needTr && G.trLang === G.cfg.dubLang && G.trEvents[i] && G.trEvents[i].text) return G.trEvents[i].text;
  const e = G.events[i];
  return e ? e.text : "";
}

/* ---- seslendirme: tarayıcı (MEGA: sabit hız — süre tahmini modele kalır) ---- */
function gPickBrowserVoice() {
  const voices = (window.speechSynthesis || {}).getVoices ? speechSynthesis.getVoices() : [];
  return voices.find(v => v.name === G.cfg.browserVoice) ||
    voices.find(v => v.lang.startsWith(G.cfg.dubLang)) || null;
}
function gSpeakBrowser(i, onend) {
  const synth = window.speechSynthesis;
  if (!synth) { toast("bu tarayıcı konuşma sentezi desteklemiyor — Edge Nöral ya da Google Klasik motorunu seç", "err"); gDubStop(); return; }
  const text = gDubText(i);
  const u = new SpeechSynthesisUtterance(text);
  const v = gPickBrowserVoice();
  if (v) { u.voice = v; u.lang = v.lang; }
  else u.lang = ({ tr: "tr-TR", en: "en-US", de: "de-DE", es: "es-ES", fr: "fr-FR", ar: "ar-SA", ru: "ru-RU", it: "it-IT", pt: "pt-BR", ja: "ja-JP" })[G.cfg.dubLang] || "tr-TR";
  u.rate = G.cfg.rate; u.pitch = G.cfg.pitch; u.volume = G.cfg.dvol / 100;
  if (onend) { u.onend = onend; u.onerror = onend; }
  G.dub.played.add(i);
  synth.cancel();
  synth.speak(u);
  dlog("dub", `MEGA 🎙 tarayıcı cümle ${i} · model ${(gMegaModelDur(text)).toFixed(1)} sn · "${text.slice(0, 48)}"`);
  gDubState("🔊 tarayıcı · Mega Ses · konuşuyor");
}

/* ---- seslendirme: blob motorları (edge/google/eleven/hf) + önden getirme ----
   ÖNBELLEK ANAHTARI metin+motor+ses'tir (indeks değil) — çeviri gelince
   bayat ses kullanılmaz. */
function gDubAudioKey(text) {
  return G.cfg.engine + "|" + (G.cfg.engine === "edge" ? (G.cfg.edgeVoice || gEdgeVoiceFor(G.cfg.dubLang)) : "") + "|" + text;
}
async function gDubEnsureAudio(i) {
  if (i < 0 || i >= G.events.length) return;
  if (G.dub.needTr && G.dub.tr && !G.dub.tr[i]) {
    try { await gDubTrOne(i); } catch (e) { dlog("xlat", "cümle " + i + " çevirisi yok: " + e.message); return; }
  }
  const text = gDubText(i);
  if (!text) return;
  const M = G.dub.mega;
  const ck = gDubAudioKey(text);
  if (G.dub.cache.has(ck)) {
    /* MEGA: önceden sentezlenmiş ses varsa süresi bu indeks için ölçülmemiş
       olabilir (anahtar metin temelli) → ölç, modele örnek ver */
    if (!M.dur.has(i)) {
      try {
        const b = await G.dub.cache.get(ck);
        const d = await gBlobDur(b);
        if (d > 0.2 && d < 180) { M.dur.set(i, d); gMegaAddSample(text.length, d); }
      } catch {}
    }
    return;
  }
  const eng = G.cfg.engine;
  const p = (async () => {
    const blob = eng === "edge" ? await gEdgeTts(text, G.cfg.edgeVoice || gEdgeVoiceFor(G.cfg.dubLang))
      : eng === "google" ? await gGoogleTts(text, G.cfg.dubLang)
      : eng === "eleven" ? await gElevenTts(text)
      : await gHfTts(text);
    /* MEGA: doğal süreyi ÖLÇ (metadata) → hem bu cümlenin planı hem
       ax+b modelinin kalibrasyonu için */
    try {
      const d = await gBlobDur(blob);
      if (d > 0.2 && d < 180) { M.dur.set(i, d); gMegaAddSample(text.length, d); }
    } catch {}
    return blob;
  })();
  G.dub.cache.set(ck, p);
  p.catch(() => { try { G.dub.cache.delete(ck); } catch {} });
}
function gDubCancelAudio() {
  if (G.dub.audio) {
    try { G.dub.audio.pause(); } catch {}
    try { if (G.dub.audio.src && G.dub.audio.src.startsWith("blob:")) URL.revokeObjectURL(G.dub.audio.src); } catch {}
    G.dub.audio = null;
  }
}
/* ================================================================
   v1.5.2 — MEGA SES ZAMANLAYICI (kullanıcı mimarisi, matematik özenli)
   • HIZ SABİT: playbackRate oturum boyunca değişmez (cümle cümü
     hızlanma/yavaşlama YOK). Konuşmacı sürekli daha hızlıysa başta
     BİR KEZ oturum hızı seçilir (kullanıcının hız ayarı korunur,
     yalnızca gerekiyorsa yukarı, en çok 1,35×) ve kullanıcıya duyurulur.
   • SÜRE MODELİ: doğal süre = a·karakter + b — Theil–Sen MEDYAN
     regresyonu ile kalibre edilir (her ölçülen cümle modeli besler);
     sentezlenen cümlelerde model yerine ÖLÇÜLMÜŞ gerçek süre kullanılır.
   • ERKEN BAŞLATMA: okuma süresi cümlenin slotundan uzunsa, önceki
     slotun boş kuyruğuna sızınır (en çok min(1,2 sn, %35 slot)) →
     cümle konuşmacıyla BİTİŞİR, bitmez üzerine binmez.
   • KESME YASAK: konuşan ses asla ortalan kesilmez; yalnız video
     2+ cümle ilerlemişse yakalanma kesmesi yapılır (bu da sayılır
     ve istatistiğe yazılır). Yetişemeyen cümleler sessizce atlanır.
   • Kendini düzelten duvar saati: her tikte video zamanından yeniden
     hesaplanır — seek, hız değişimi, duraklama otomatik telafi edilir.
   ================================================================ */
function gMegaSlotMs(i) {
  const e = G.events[i]; if (!e) return 2500;
  const nx = G.events[i + 1];
  if (!nx) return Math.min(15000, Math.max(e.dur_ms || 0, 2500));
  return Math.max(700, Math.min(nx.start_ms - e.start_ms, 15000));
}
/* Theil–Sen: medyan tabanlı sağlam ax+b uydurma (uç değerler sarsmaz) */
function gMegaAddSample(chars, durSec) {
  const F = G.dub.mega.fit;
  F.s.push({ x: chars, y: durSec });
  if (F.s.length > 24) F.s.shift();
  F.n = F.s.length;
  if (F.n < 4) return;
  const s = F.s, slopes = [];
  for (let i = 0; i < s.length; i++)
    for (let j = i + 1; j < s.length; j++)
      if (s[j].x !== s[i].x) slopes.push((s[j].y - s[i].y) / (s[j].x - s[i].x));
  if (!slopes.length) return;
  slopes.sort((p, q) => p - q);
  let a = slopes[Math.floor(slopes.length / 2)];
  if (!(a > 0.025 && a < 0.25)) return;   // makul karakter/sn aralığı dışı → örnek şüpheli
  const ints = s.map(o => o.y - a * o.x).sort((p, q) => p - q);
  const b = ints[Math.floor(ints.length / 2)];
  if (b >= -0.5 && b <= 3) { F.a = a; F.b = Math.max(0.05, b); }
}
function gMegaModelDur(text) {
  const F = G.dub.mega.fit;
  return Math.max(0.3, F.a * String(text || "").length + F.b);
}
/* oturum hızı: ölçülmüş EN SON ≤10 cümlede talep/gereken oranına göre
   (v1.5.2: son 10 — video ortasındaki HIZLI konuşma bölgeleri de yeniden
   kalibrasyon tetikler; ilk 10'a takılı kalmaz) */
function gMegaCalibrate() {
  const M = G.dub.mega;
  if (M.sRateN >= 2) return;
  /* zaman koruması yalnız İKİNCİ ve sonraki düzeltmeler için — ilk
     kalibrasyon (sRateN=0) asla engellenmez: aksi halde sayfa yeni
     açıldığında ilk uzun cümleler 1,00×'te konuşup dublajı geriletirdi */
  if (M.sRateN > 0 && performance.now() - M.lastRateAdj < 8000) return;
  const idxs = [];
  for (let i = 0; i < G.events.length; i++) if (M.dur.has(i)) idxs.push(i);
  const use = idxs.slice(-10);
  if (use.length < 6) return;
  let dsum = 0, ssum = 0;
  for (const i of use) { dsum += M.dur.get(i); ssum += gMegaSlotMs(i) / 1000; }
  if (ssum < 1) return;
  const demand = dsum / ssum;                    // 1.0 = tam eşit, >1 = dublaj yavaş
  dlog("dub", `MEGA hız gözlemi: talep ${demand.toFixed(2)} (ölçülen ${use.length} cümle, hız ${M.sRate.toFixed(2)}×)`);
  if (demand > Math.max(1.06, M.sRate * 1.06)) {
    const newRate = Math.min(1.35, Math.max(M.sRate, demand * 0.96));
    if (newRate > M.sRate + 0.02) {
      M.sRateN++; M.sRate = newRate; M.lastRateAdj = performance.now();
      toast(`⚡ Mega Ses: dublaj sesi ${newRate.toFixed(2).replace(".", ",")}× sabit hızla konuşacak (konuşmacı daha hızlı)`, "ok");
      dlog("dub", `MEGA hız kalibrasyonu: talep ${demand.toFixed(2)} → oturum hızı ${newRate.toFixed(2)}×`);
    }
  }
}
/* MEGA istatistik şeridi */
function gMegaStats() {
  const el = $("#g-mega-stats"), M = G.dub.mega;
  if (!el) return;
  if (!G.dub.on) { el.hidden = true; return; }
  el.hidden = false;
  const cps = M.fit.a > 0 ? (1 / M.fit.a) : 0;
  el.innerHTML = `⚡ Mega Ses · hız <b>${M.sRate.toFixed(2).replace(".", ",")}×</b> (sabit) · süre modeli <b>${cps ? cps.toFixed(1).replace(".", ",") : "?"} krk/sn</b>` +
    ` · ölçülen <b>${M.fit.n}</b> cümle · konuşulan <b>${M.spoken}</b> · atlanan <b>${M.skipped}</b> · kesilen <b>${M.cuts}</b>` +
    (M.driftEma > 250 ? ` · kayma <b>+${(M.driftEma / 1000).toFixed(1).replace(".", ",")} sn</b>` : "");
}
/* atlama/duraklatma sonrası imleci video zamanına taşı */
function gMegaResetTo(tMs) {
  const M = G.dub.mega;
  M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
  if (M.pendTo) { clearTimeout(M.pendTo); M.pendTo = null; }
  M.nextIdx = gIdxForTime(tMs != null ? tMs : gCurMs() - (G.cfg.off || 0) * 1000);
}
/* ---- 100 ms'lik zamanlayıcı döngüsü ---- */
function gMegaTick() {
  const M = G.dub.mega;
  if (!G.dub.on || G.dub.paused || !G.events.length) return;
  if (M.pendTo) return;                       // hassas başlatma kurulmuş — dokunma
  if (!gpIsPlaying()) return;                  // video oynamıyorsa konuşma
  const gen = G.dub.gen;
  const vRate = Math.min(4, Math.max(0.25, (GP.v && GP.v.playbackRate) || 1));
  const t = gCurMs() - (G.cfg.off || 0) * 1000;

  /* 1) KONUŞUYOR: asla kesme — yalnız umutsuz bayatlamada (video 3+
     cümle ilerledi) yakalanma kesmesi (kullanıcı istedi: ses asla yarım
     kalmasın — 2 cümle geride kalmak normal dublaj gerçeğidir) */
  if (M.speakingIdx >= 0) {
    const nxt3 = G.events[M.speakingIdx + 3];
    if (nxt3 && t > nxt3.start_ms + 400) {
      M.cuts++;
      dlog("dub", `MEGA ⚠ cümle ${M.speakingIdx} yarım bırakıldı — video 3+ cümle ilerledi (yakalanıyor)`);
      gDubCancelAudio();
      M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
    } else return;                             // normal: sesini bitirsin
  }

  /* 2) bayat bekleyen cümleleri sessizce atla (gerçek dublaj geleneği) */
  if (G.cfg.autofit) {
    while (M.nextIdx < G.events.length - 1) {
      const nx = G.events[M.nextIdx + 1];
      if (t > nx.start_ms + 900) { M.nextIdx++; M.skipped++; dlog("dub", `MEGA ↷ cümle ${M.nextIdx - 1} atlandı (video ileride)`); }
      else break;
    }
  }
  const i = M.nextIdx;
  if (i >= G.events.length) return;
  const e = G.events[i];
  if (!e) return;

  /* önden sentezle: [i, i+9) — sesler hazır olursa başlangıç anı ms hassas olur */
  for (let j = i; j < Math.min(G.events.length, i + 9); j++) gDubEnsureAudio(j);

  /* 3) ideal başlangıç anı: erken başlatma bütçesiyle
     (bütçe: 2 sn / slotun %45'i / taşma — hangisi küçükse; ses yine de
     önceki konuşma bitmeden başlamaz, bu yalnız PLANLANAN başlangıç) */
  const slot = gMegaSlotMs(i);
  const dWall = (M.dur.get(i) != null ? M.dur.get(i) : gMegaModelDur(gDubText(i))) * 1000 / M.sRate;
  let startV = e.start_ms;
  if (G.cfg.autofit) {
    const over = dWall - slot;
    if (over > 200) startV -= Math.min(2000, 0.45 * slot, over);
    if (startV < 0) startV = 0;
  }

  /* 4) video zamanı → duvar zamanı (her tikte yeniden: kendi kendini düzeltir) */
  const delayW = (startV - t) / vRate;
  if (delayW <= 45) { gMegaSpeak(i); return; }
  if (delayW < 330) {
    M.pendTo = setTimeout(() => {
      M.pendTo = null;
      if (G.dub.gen === gen && G.dub.on && !G.dub.paused && gpIsPlaying() && M.nextIdx === i && M.speakingIdx < 0)
        gMegaSpeak(i);
    }, Math.max(0, delayW - 40));
  }
  /* 330 ms+ → sonraki tik yeniden hesaplar */
  const now = performance.now();
  if (now - M.statsAt > 1500) { M.statsAt = now; gMegaStats(); }
}
/* ---- MEGA konuşma: cümleyi başlat (asla kesmeden, sabit hızla) ---- */
async function gMegaSpeak(i) {
  const M = G.dub.mega;
  if (!G.dub.on || G.dub.paused || i < 0 || !G.events[i]) return;
  const gen = G.dub.gen;
  M.nextIdx = Math.max(M.nextIdx, i + 1);
  G.dub.lastIdx = i; G.dub.lastSpoken = i; G.dub.played.add(i);
  const slot = gMegaSlotMs(i);
  const startV = G.events[i].start_ms;

  /* tarayıcı motoru: süre ölçülemez — model + onend kancası */
  if (G.cfg.engine === "browser") {
    const txt = gDubText(i);
    const est = gMegaModelDur(txt);
    M.speakingIdx = i;
    M.speakStartWall = performance.now();
    M.speakEndWall = M.speakStartWall + est * 1000;
    M.spoken++;
    gSpeakBrowser(i, () => { if (M.speakingIdx === i) { M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0; gMegaTick(); } });
    gMegaStats();
    return;
  }

  try {
    await gDubEnsureAudio(i);                        // çeviri (gerekirse) + ses önbelleği
    if (G.dub.gen !== gen || !G.dub.on || G.dub.paused) return;
    const text = gDubText(i);
    const blob = await G.dub.cache.get(gDubAudioKey(text));
    if (G.dub.gen !== gen || !G.dub.on || G.dub.paused) return;
    gDubCancelAudio();                               // (bu noktada konuşan ses yok — güvenlik)
    const a = new Audio(URL.createObjectURL(blob));
    a.volume = G.cfg.dvol / 100;
    a.playbackRate = M.sRate;                        // ← SABİT oturum hızı
    G.dub.audio = a;
    const dNat = M.dur.get(i) != null ? M.dur.get(i) : gMegaModelDur(text);
    const nowW = performance.now();
    M.speakingIdx = i;
    M.speakStartWall = nowW;
    M.speakEndWall = nowW + dNat * 1000 / M.sRate;
    M.spoken++;
    M.errN = 0;
    a.onended = () => {
      if (G.dub.audio === a) G.dub.audio = null;
      if (M.speakingIdx === i) {
        M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
        /* kayma istatistiği: sesin slot bitimine göre taşması */
        const endV = gCurMs() - (G.cfg.off || 0) * 1000;
        const overMs = endV - (startV + slot);
        if (overMs > 0) M.driftEma = M.driftEma * 0.75 + overMs * 0.25;
        gMegaCalibrate();                            // yeni ölçüler geldikçe hız gözden geçer
        gMegaTick();                                 // anında sıradaki plana geç
        gMegaStats();
      }
    };
    a.onerror = () => { if (M.speakingIdx === i) { M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0; } };
    dlog("dub", `MEGA 🎙 cümle ${i} · ${(dNat).toFixed(1).replace(".", ",")} sn / slot ${(slot / 1000).toFixed(1).replace(".", ",")} sn · ${M.sRate.toFixed(2)}× · "${text.slice(0, 42)}"`);
    await a.play().catch(() => {});
    gDubState(`🎧 ${G_ENGINE_NAMES[G.cfg.engine]} · Mega Ses · konuşuyor`);
    gMegaStats();
  } catch (err) {
    dlog("err", "TTS cümle " + i + ": " + err.message);
    M.errN = (M.errN || 0) + 1;
    M.speakingIdx = -1;
    if (M.errN >= 4) {          // üst üste 4 ses alınamadı → gerçek arıza, dur
      toast("dublaj sesi artık alınamıyor: " + err.message, "err");
      gDubStop();
    }
    /* tek cümle hatalıysa dublajı DURDURMA — sıradaki cümleyle sürer */
  }
}

/* ---- dublaj taşıma kontrolleri ---- */
function gDubState(t) {
  const el = $("#g-dub-state");
  if (!t) { el.hidden = true; return; }
  el.hidden = false;
  el.textContent = t;
}
async function gDubStart() {
  if (!G.events.length) { toast("önce transkript yükle", "err"); return; }
  if (!gpReady()) { toast("oynatıcı hazır değil (internet?)", "err"); return; }
  gShowTab("dub");
  const gen = ++G.dub.gen;                   // KUŞAK belirteci — eski bekleyenler ölür
  dlog("dub", "MEGA SES dublaj başlatılıyor: motor=" + G.cfg.engine + " dil=" + G.cfg.dubLang +
    " ses=" + (G.cfg.edgeVoice || G.cfg.browserVoice || "otomatik") +
    " (sabit hız + erken başlatma + ax+b/medyan süre modeli)");
  gDubState("hazırlanıyor…");
  await gDubPrepare();
  if (G.dub.gen !== gen) return;             // arada durduruldu
  /* MEGA durum sıfırla */
  const M = G.dub.mega;
  M.nextIdx = 0; M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
  M.sRate = Math.max(0.5, Math.min(1.8, G.cfg.rate || 1)); M.sRateN = 0;
  M.dur.clear(); M.fit = { a: 0.075, b: 0.15, n: 0, s: [] };
  M.spoken = 0; M.skipped = 0; M.cuts = 0; M.driftEma = 0; M.errN = 0;
  M.lastRateAdj = 0;          // ilk kalibrasyon hazırlık aşamasında da ateşlenebilsin
  if (M.pendTo) { clearTimeout(M.pendTo); M.pendTo = null; }
  /* ilk 10 cümleyi ÖNCEDEN sentezle (PARALEL) + sürelerini ölç → hız
     kalibrasyonu İLK KELİMEDEN ÖNCE yapılır (v1.5.2: önceki kod sentezin
     bitmesini beklemediği için hız 1,00× kalıyordu → ilk uzun cümle tüm
     dublajı geriletirdi) */
  if (G.cfg.engine !== "browser") {
    gDubState("🎧 ilk cümlelerin sesleri hazırlanıyor (ölçülüyor)…");
    const n0 = Math.min(10, G.events.length);
    await Promise.allSettled(Array.from({ length: n0 }, (_, k) =>
      gDubEnsureAudio(k).then(async () => {
        const txt = gDubText(k);
        if (txt) await G.dub.cache.get(gDubAudioKey(txt));
      })));
    if (G.dub.gen !== gen) return;
    dlog("dub", `MEGA hazırlık bitti: ${G.dub.mega.dur.size} cümle ölçüldü`);
    gMegaCalibrate();
  }
  G.dub.on = true; G.dub.paused = false; G.dub.trAbort = false;
  G.dub.played.clear(); G.dub.lastIdx = -1;
  /* video ortasından başladıysa imleci oraya koy */
  gMegaResetTo(gCurMs() - (G.cfg.off || 0) * 1000);
  G.preDubVol = G.cfg.vol;
  gpSetVol(Math.min(G.cfg.vol, 15));                                    // orijinal sesi kıs (ducking)
  $("#g-dub-start").disabled = true;
  $("#g-dub-pause").disabled = false;
  $("#g-dub-stop").disabled = false;
  /* MEGA zamanlayıcı döngüsü */
  if (M.timer) clearInterval(M.timer);
  M.timer = setInterval(gMegaTick, 100);
  gpPlay();
  gDubState("🎙️ " + G_ENGINE_NAMES[G.cfg.engine] + " · Mega Ses · başlıyor…");
  gDubUpdNow();
  gMegaTick();
  toast("🎙️ Mega Ses dublaj: hız sabit, uzun cümleler erken başlar, cümleler artık ortadan kesilmez", "ok");
}
function gDubPause(pausing) {
  if (!G.dub.on) return;
  G.dub.paused = pausing;
  G.dub.gen++;                              // bekleyen sentez/atlamalar anında ölsün
  const M = G.dub.mega;
  if (M.pendTo) { clearTimeout(M.pendTo); M.pendTo = null; }
  M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
  const synth = window.speechSynthesis;
  if (pausing) {
    /* DUR: konuşan sesi TAMAMEN kes (Chrome'un synth.pause()'ı hatalıdır:
       bekleyen cümleler dakikalar sonra yeniden konuşmaya başlardı) */
    if (synth) { try { synth.cancel(); } catch {} }
    gDubCancelAudio();
    dlog("dub", "dublaj duraklatıldı — konuşan ses kesildi");
  } else {
    /* DEVAM: imleci video zamanına taşı — içinde bulunulan cümle baştan söylenir */
    gMegaResetTo();
    dlog("dub", "dublaj devam ediyor — imleç cümle " + M.nextIdx);
  }
  $("#g-dub-pause").textContent = pausing ? "▶ Devam" : "⏸ Duraklat";
  gDubState(pausing ? "duraklatıldı" : "hazır — cümleyle devam edecek");
}
function gDubStop() {
  if (G.dub.on) dlog("dub", "dublaj durduruldu — Mega Ses: " + G.dub.mega.spoken + " cümle konuşuldu, " +
    G.dub.mega.skipped + " atlandı, " + G.dub.mega.cuts + " kesildi");
  G.dub.gen++;                              // bekleyen TTS/çeviri konuşmaları geçersiz
  G.dub.on = false; G.dub.paused = false;
  G.dub.trAbort = true;                     // arka plan çevirisi dursun
  const M = G.dub.mega;
  if (M.timer) { clearInterval(M.timer); M.timer = null; }
  if (M.pendTo) { clearTimeout(M.pendTo); M.pendTo = null; }
  M.speakingIdx = -1; M.speakEndWall = 0; M.speakStartWall = 0;
  if (window.speechSynthesis) { try { speechSynthesis.cancel(); } catch {} }
  gDubCancelAudio();
  if (G.preDubVol != null) { gpSetVol(G.preDubVol); G.cfg.vol = G.preDubVol; $("#g-vol").value = G.preDubVol; G.preDubVol = null; }
  $("#g-dub-start").disabled = false;
  $("#g-dub-pause").disabled = true;
  $("#g-dub-stop").disabled = true;
  $("#g-dub-pause").textContent = "⏸ Duraklat";
  gDubState("");
  gMegaStats();
  gDubUpdNow();
}
$("#g-dub-start").onclick = gDubStart;
$("#g-dub-pause").onclick = () => gDubPause(!G.dub.paused);
$("#g-dub-stop").onclick = gDubStop;
/* sekme KAPANINCA dublaj tamamen dursun — hayalet konuşma biter */
window.addEventListener("pagehide", () => {
  if (G.dub.on) { dlog("dub", "sayfa kapanıyor — dublaj durduruldu"); gDubStop(); }
  if (window.speechSynthesis) { try { speechSynthesis.cancel(); } catch {} }
});
$("#g-dub-test").onclick = async () => {
  if (G.cfg.engine === "browser") {
    const synth = window.speechSynthesis;
    if (!synth) { toast("bu tarayıcıda ses yok", "err"); return; }
    const u = new SpeechSynthesisUtterance("Merhaba! Ben dublaj sesin. Bu bir senkron testi.");
    const v = gPickBrowserVoice(); if (v) { u.voice = v; u.lang = v.lang; }
    u.rate = G.cfg.rate; u.pitch = G.cfg.pitch; u.volume = G.cfg.dvol / 100;
    synth.cancel(); synth.speak(u);
    return;
  }
  try {
    gDubState("🧪 test ediliyor…");
    const TEST = "Merhaba! Ben nöral dublaj sesin. Bu bir senkron testi.";
    const blob = G.cfg.engine === "edge"
      ? await gEdgeTts(TEST, G.cfg.edgeVoice || gEdgeVoiceFor(G.cfg.dubLang))
      : G.cfg.engine === "google" ? await gGoogleTts(TEST, G.cfg.dubLang || "tr")
      : G.cfg.engine === "eleven" ? await gElevenTts(TEST)
      : await gHfTts(TEST);
    const a = new Audio(URL.createObjectURL(blob));
    a.volume = G.cfg.dvol / 100;
    await a.play().catch(() => {});
    gDubState("✓ test tamam — motor çalışıyor");
    toast("motor testi başarılı ✓", "ok");
  } catch (e) {
    gDubState("✗ test başarısız");
    toast("test başarısız: " + e.message, "err");
  }
};

/* ================================================================
   KLİP / KIRPMA — A→B döngüsü, link, embed, alıntı, klip SRT,
   yt-dlp komutu, alıntı koleksiyonu, video indirme
   ================================================================ */
function gSetAB(which, tMs) {
  const t = tMs != null ? tMs : gCurMs();
  if (which === "A") { G.A = Math.max(0, t); if (G.B != null && G.B <= G.A) G.B = null; }
  else { G.B = t; if (G.A == null || G.A >= G.B) G.A = 0; }
  gUpdAB();
}
function gUpdAB() {
  $("#g-ab-a").textContent = G.A != null ? gClock(G.A) : "--:--";
  $("#g-ab-b").textContent = G.B != null ? gClock(G.B) : "--:--";
  const info = $("#g-ab-info");
  if (G.A != null && G.B != null) {
    info.hidden = false;
    info.textContent = `${G.loops} tur · ${((G.B - G.A) / 1000).toFixed(1).replace(".", ",")} sn`;
  } else info.hidden = true;
  $("#g-ab-loop").classList.toggle("on", G.loopOn);
  $("#g-ab-loop").textContent = G.loopOn ? "⏹ Döngüyü durdur" : "🔁 Döngü";
  const region = $("#g-ab-region");
  const total = gTotalMs();
  if (G.A != null && G.B != null && total) {
    region.hidden = false;
    region.style.left = (G.A / total * 100) + "%";
    region.style.width = Math.max(0.4, (G.B - G.A) / total * 100) + "%";
  } else region.hidden = true;
  /* transkript satırlarını işaretle */
  $("#g-trlist").querySelectorAll(".g-line").forEach(el => {
    const e = G.events[+el.dataset.i];
    if (!e) return;
    const inAB = G.A != null && (G.B == null ? e.start_ms >= G.A : (e.start_ms >= G.A - 1 && e.start_ms < G.B));
    el.classList.toggle("inAB", inAB);
    el.classList.toggle("markA", G.A != null && Math.abs(e.start_ms - G.A) < 1);
    el.classList.toggle("markB", G.B != null && Math.abs(e.start_ms + Math.max(e.dur_ms || 0, 0) - G.B) < 900);
  });
}
$$("#page-godmod [data-set]").forEach(b => b.onclick = () => {
  if (!gpReady()) { toast("oynatıcı hazır değil", "err"); return; }
  gSetAB(b.dataset.set);
});
$$("#page-godmod [data-set-in]").forEach(b => b.onclick = () => {
  const v = gParseClock($("#g-ab-in").value);
  if (isNaN(v)) { toast("mm:ss ya da saniye gir", "err"); return; }
  gSetAB(b.dataset.setIn, v * 1000);
  gSeek(v);
});
$("#g-ab-loop").onclick = () => {
  if (G.A == null || G.B == null) { toast("önce A ve B'yi ayarla (I / O kısayolları da olur)", "err"); return; }
  G.loopOn = !G.loopOn; G.loops = 0; gUpdAB();
  if (G.loopOn) { gSeek(G.A / 1000); gpPlay(); }
  toast(G.loopOn ? `döngü: ${gClock(G.A)} → ${gClock(G.B)}` : "döngü kapandı");
};
$("#g-ab-clear").onclick = () => { G.A = G.B = null; G.loops = 0; G.loopOn = false; gUpdAB(); };

function gClipEvents() {
  if (G.A == null) return [];
  const end = G.B != null ? G.B : (G.events.length ? G.events[G.events.length - 1].start_ms + 3000 : G.A + 3000);
  return G.events.filter(e => e.start_ms >= G.A - 1 && e.start_ms < end);
}
$("#g-sh-link").onclick = () => {
  if (G.A == null) { toast("A ayarlanmadı", "err"); return; }
  copyText(gYtLink(G.vid, G.A / 1000), "zaman linki");
};
$("#g-sh-embed").onclick = () => {
  if (G.A == null || G.B == null) { toast("A ve B gerekli", "err"); return; }
  copyText(`<iframe width="560" height="315" src="https://www.youtube.com/embed/${G.vid}?start=${Math.floor(G.A / 1000)}&end=${Math.floor(G.B / 1000)}" title="klip" frameborder="0" allow="accelerometer; autoplay; clipboard-write; encrypted-media; picture-in-picture" allowfullscreen></iframe>`, "embed kodu");
};
/* ---- v1.5.0: DOSYAYI KES (sunucuda ffmpeg) — indirilmiş/önbellek dosyada ---- */
let gFfmpegOK = null;
(async () => { try { const r = await api("/api/clip/probe", {}); gFfmpegOK = !!r.has_ffmpeg; } catch { gFfmpegOK = false; } })();
function gClipSource() {
  // öncelik: indirilenler seçimi > açık önbellek işi > bu videonun bitmiş indirmeleri
  if (GP.dlFile) {
    return GP.dlFile.kind === "job"
      ? { source: "job:" + GP.dlFile.job, name: GP.dlFile.name || "indirilen" }
      : { source: "gcache:" + G.vid + ":" + GP.dlFile.sid, name: GP.dlFile.name || "önbellek" };
  }
  return null;
}
$("#g-sh-cut").onclick = async () => {
  const state = $("#g-sh-state"), out = $("#g-sh-out");
  if (G.A == null || G.B == null) { toast("önce A ve B'yi ayarla (I / O)", "err"); return; }
  const src = gClipSource();
  if (!src) { toast("önce kaliteyle bir mod aç (İzledikçe/Tam indir) ya da İndirilenler'den dosya seç — canlı ve yerel modda 'Tarayıcıda kaydet' kullan", "err"); return; }
  if (gFfmpegOK === false) { toast("sunucuda ffmpeg yok — 'Tarayıcıda kaydet' düğmesini kullan", "err"); return; }
  state.hidden = false; state.textContent = "kesiliyor…";
  try {
    const r = await api("/api/clip/export", {
      source: src.source,
      a: Math.max(0, G.A / 1000), b: Math.max(0.2, G.B / 1000),
    });
    if (!r.ok) { state.hidden = true; toast("kesilemedi: " + (r.error || "?"), "err"); return; }
    state.hidden = true;
    out.innerHTML = `<div class="dlfile">✂ Klip hazır (<b>${fmtBytes(r.size)}</b>) —
      <a href="/api/clip/file?name=${encodeURIComponent(r.file)}" target="_blank">⬇ ${esc(r.file)} indir</a></div>`;
    toast("klip kesildi ✓ (" + fmtBytes(r.size) + ")", "ok");
  } catch (e) {
    state.hidden = true;
    toast("kesme hatası: " + e.message, "err");
  }
};
/* ---- v1.5.0: TARAYICIDA KAYDET (MediaRecorder, webm) — her modda çalışır ---- */
$("#g-sh-rec").onclick = async () => {
  const state = $("#g-sh-state"), out = $("#g-sh-out");
  if (G.A == null || G.B == null) { toast("önce A ve B'yi ayarla (I / O)", "err"); return; }
  if (gpIsYt()) { toast("YouTube yedeğiyle kayıt yapılamaz — 4 moddan birini kullan", "err"); return; }
  const v = GP.v;
  const dur = (G.B - G.A) / 1000;
  if (dur > 600) { toast("tarayıcı kaydı en çok 10 dk klibi destekler — Dosyayı kes'i kullan", "err"); return; }
  try {
    state.hidden = false; state.textContent = "kayıt sürüyor (gerçek zamanlı)…";
    gSeek(G.A / 1000);
    // canvas akışı
    const cv = document.createElement("canvas");
    cv.width = v.videoWidth || 640; cv.height = v.videoHeight || 360;
    const ctx = cv.getContext("2d");
    const paint = () => {
      if (!window.__gRecOn) return;
      try { ctx.drawImage(v, 0, 0, cv.width, cv.height); } catch {}
      requestAnimationFrame(paint);
    };
    const streams = [cv.captureStream(25)];
    try {
      const actx = new AudioContext();
      const srcN = actx.createMediaElementSource(GP.audioOn ? GP.a : v);
      const dest = actx.createMediaStreamDestination();
      srcN.connect(dest); srcN.connect(actx.destination);
      dest.stream.getAudioTracks().forEach(t => streams[0].addTrack(t));
    } catch { /* ses yakalanamazsa sessiz kayıt */ }
    const rec = new MediaRecorder(streams[0], { mimeType: "video/webm" });
    const chunks = [];
    rec.ondataavailable = ev => { if (ev.data.size) chunks.push(ev.data); };
    const done = () => new Promise(res => { rec.onstop = res; });
    window.__gRecOn = true;
    paint();
    rec.start(500);
    gpPlay();
    const t0 = performance.now();
    const stopAt = setInterval(() => {
      if (gpCurSec() >= G.B / 1000 || performance.now() - t0 > (dur + 15) * 1000) {
        clearInterval(stopAt);
        window.__gRecOn = false;
        rec.stop();
        gpPause();
      }
    }, 250);
    await done();
    state.hidden = true;
    const blob = new Blob(chunks, { type: "video/webm" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `${G.vid || "klip"}_${gClock(G.A).replace(/:/g, "-")}.webm`;
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 5000);
    out.innerHTML = `<div class="dlfile">🎥 Kayıt bitti — <b>${fmtBytes(blob.size)}</b> webm indirildi</div>`;
    toast("tarayıcı kaydı tamam ✓", "ok");
  } catch (e) {
    state.hidden = true;
    toast("kayıt hatası: " + e.message, "err");
  }
};
$("#g-sh-quote").onclick = () => {
  const md = gClipMarkdown();
  if (md) copyText(md, "alıntı");
};
function gClipMarkdown() {
  if (G.A == null) { toast("A ayarlanmadı", "err"); return null; }
  const seg = gClipEvents();
  const text = seg.map(e => {
    const i = G.events.indexOf(e);
    const tr = G.trEvents[i];
    return (tr && tr.text) || e.text;
  }).join(" ") || "—";
  return `> ${text}\n\n— [${gClock(G.A)}](${gYtLink(G.vid, G.A / 1000)})`;
}
$("#g-sh-srt").onclick = () => {
  if (G.A == null || G.B == null) { toast("A ve B gerekli", "err"); return; }
  const clip = gClipEvents();
  if (!clip.length) { toast("bu aralıkta cümle yok", "err"); return; }
  gDownload(`${G.vid}_klip_${gClock(G.A).replace(/:/g, "-")}.srt`, gSrtFrom(clip));
};
$("#g-sh-ytdlp").onclick = () => {
  if (G.A == null || G.B == null) { toast("A ve B gerekli", "err"); return; }
  const m = s => String(Math.floor(s / 60)).padStart(2, "0") + ":" + String(Math.floor(s % 60)).padStart(2, "0");
  copyText(`yt-dlp --download-sections "*${m(G.A / 1000)}-${m(G.B / 1000)}" --force-keyframes-at-cuts -f "bv*+ba/b" -o "klip_${G.vid}.%(ext)s" "${gYtLink(G.vid, 0)}"`, "yt-dlp kırpma komutu");
};

/* ---- alıntı koleksiyonu ---- */
let gQuotes = gStore.get("quotes", []);
function gRenderQuotes() {
  const box = $("#g-qlist");
  $("#g-q-count").textContent = String(gQuotes.length);
  if (!gQuotes.length) {
    box.innerHTML = `<div class="g-anwait">henüz alıntı yok — A→B ayarla ve "Alıntılara ekle"ye bas</div>`;
    return;
  }
  box.innerHTML = gQuotes.slice().reverse().map((q, idx) => {
    const i = gQuotes.length - 1 - idx;
    return `<div class="g-qrow"><span class="qt" data-open="${esc(q.vid)}">[${gClock(q.t)}]</span>
      <span class="qx">${esc(String(q.md).replace(/^> /, "").split("\n")[0].slice(0, 200))}</span>
      <span class="qa"><button class="btn small" data-cp="${i}">📋</button>
      <button class="btn small danger" data-del="${i}">✕</button></span></div>`;
  }).join("");
  box.querySelectorAll("[data-cp]").forEach(b => b.onclick = () => copyText(gQuotes[+b.dataset.cp].md, "alıntı"));
  box.querySelectorAll("[data-del]").forEach(b => b.onclick = () => {
    gQuotes.splice(+b.dataset.del, 1); gStore.set("quotes", gQuotes); gRenderQuotes();
  });
  box.querySelectorAll(".qt").forEach(b => b.onclick = () => {
    $("#g-input").value = b.dataset.open;
    gLoad(b.dataset.open);
    gShowTab("tr");
  });
}
$("#g-sh-addq").onclick = () => {
  const md = gClipMarkdown();
  if (!md) return;
  gQuotes.push({ vid: G.vid, md, t: G.A || 0 });
  gStore.set("quotes", gQuotes);
  gRenderQuotes();
  toast("alıntılara eklendi ⭐", "ok");
};
$("#g-q-md").onclick = () => {
  if (!gQuotes.length) { toast("alıntı yok", "err"); return; }
  gDownload("godmod_alintilar.md", "# Video alıntıları (GODMOD)\n\n" + gQuotes.map(q => q.md).join("\n\n") + "\n", "text/markdown");
};
$("#g-q-copy").onclick = () => {
  if (!gQuotes.length) { toast("alıntı yok", "err"); return; }
  copyText(gQuotes.map(q => q.md).join("\n\n"), "tüm alıntılar");
};
$("#g-q-clear").onclick = () => { gQuotes = []; gStore.set("quotes", []); gRenderQuotes(); };
gRenderQuotes();

/* ---- video indirme işi (kalite seçili gerçek dosya) ---- */
let gDlTimer = null;
$("#g-dl-go").onclick = async () => {
  if (!G.vid) { toast("önce video yükle", "err"); return; }
  const r = await api("/api/job/start", {
    type: "download", video: G.vid,
    quality: $("#g-dl-q").value, audio_only: $("#g-dl-a").checked,
  });
  if (!r.ok) { toast("indirme başlamadı: " + (r.error || "?"), "err"); return; }
  const st = $("#g-dl-state"), bar = $("#g-dl-bar");
  st.hidden = false; bar.hidden = false;
  if (gDlTimer) clearInterval(gDlTimer);
  const poll = async () => {
    let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(r.id)}&since=0&limit=800`); } catch { return; }
    if (!s.ok) return;
    const m = s.meta || {};
    st.textContent = m.state === "running"
      ? `${((m.bytes_done || 0) / 1048576).toFixed(1)} / ${((m.bytes_total || 0) / 1048576).toFixed(1)} MB`
      : ({ done: "bitti ✓", stopped: "durduruldu", error: "hata" }[m.state] || m.state);
    if (m.bytes_total) bar.firstElementChild.style.width = Math.min(100, m.bytes_done / m.bytes_total * 100) + "%";
    if (m.state === "done") {
      clearInterval(gDlTimer);
      $("#g-dl-out").innerHTML =
        `<div class="dlfile"><a href="/api/job/file?id=${encodeURIComponent(r.id)}&kind=out" target="_blank">🎬 Dosyayı oynat / indir</a>
         <a href="/api/job/file?id=${encodeURIComponent(r.id)}&kind=jsonl" target="_blank">🧾 iş dosyası</a></div>`;
      toast("indirme tamamlandı ✓", "ok");
    }
    if (m.state !== "running" && m.state !== "paused") clearInterval(gDlTimer);
  };
  poll(); gDlTimer = setInterval(poll, 1500);
};

/* ================================================================
   İLGİNÇ ANALİZ — sadece düğmeye basınca çalışır
   ================================================================ */
$("#g-an-run").onclick = () => gAnalyze();
function gAnalyze() {
  if (!G.events.length) { toast("önce transkript yükle", "err"); return; }
  const body = $("#g-an-body");
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> analiz ediliyor…</div>`;
  setTimeout(() => {
    const ev = G.events;
    const last = ev[ev.length - 1];
    const totalMs = Math.max(last.start_ms + (last.dur_ms || 0), 1000);
    const tokens = ev.flatMap(e => gTokenize(e.text));
    const uniq = new Set(tokens).size;
    const wpm = Math.round(tokens.length / (totalMs / 60000));
    const longest = ev.reduce((a, b) => (b.text.length > a.text.length ? b : a), ev[0]);
    const freq = gWordFreq(tokens, 3);
    const kws = [...freq.entries()].sort((a, b) => b[1] - a[1]).slice(0, 18);
    const dens = gDensity(ev, 10000);
    const dmax = Math.max(1, ...dens);

    /* ilginçlik puanı: cümlenin anahtar-kelime yoğunluğu (uzunluk cezasıyla) */
    const score = ev.map((e, i) => {
      const ws = gTokenize(e.text).filter(w => freq.has(w));
      const s = ws.reduce((a, w) => a + freq.get(w), 0);
      return { i, s: s / Math.sqrt(Math.max(4, e.text.length)) };
    });
    const moments = score.slice().sort((a, b) => b.s - a.s)
      .filter(x => ev[x.i].text.length > 25).slice(0, 3);
    const summary = score.slice().sort((a, b) => b.s - a.s)
      .filter(x => ev[x.i].text.length > 40).slice(0, 5)
      .sort((a, b) => ev[a.i].start_ms - ev[b.i].start_ms);

    const k = G.kunye || {};
    const likesPct = (k.views && k.likes) ? (k.likes / k.views * 100).toFixed(2).replace(".", ",") : null;

    const stat = (b, s) => `<div class="g-stat"><b>${b}</b><span>${s}</span></div>`;
    let html = `<div class="g-statgrid">` +
      stat(gClock(totalMs), "toplam süre") +
      stat(fmtN(ev.length), "cümle/parça") +
      stat(fmtN(tokens.length), "kelime") +
      stat(fmtN(uniq), "benzersiz kelime") +
      stat(fmtN(wpm), "kelime/dk (WPM)") +
      stat(fmtN(Math.round(tokens.length / ev.length)), "ort. kelime/cümle") +
      stat(G.origLang || "?", "transkript dili") +
      (k.views != null ? stat(fmtN(k.views), "izlenme") : "") +
      (k.likes != null ? stat(fmtN(k.likes), "beğeni") : "") +
      (likesPct ? stat("%" + likesPct, "beğeni oranı") : "") +
      (k.comment_count != null ? stat("~" + fmtN(k.comment_count), "yorum") : "") +
      `</div>`;

    html += `<div class="panel" style="margin:14px 0 0"><div class="subtitle" style="margin-top:0">Anahtar kelimeler <span style="text-transform:none; font-weight:400">(tıkla: transkriptte ara)</span></div>` +
      (kws.length ? kws.map(([w, c]) =>
        `<div class="g-kwbar" data-w="${esc(w)}"><span class="w">${esc(w)}</span>` +
        `<span class="bar"><div style="width:${(c / kws[0][1] * 100).toFixed(1)}%"></div></span><span class="c">${c}</span></div>`).join("")
        : `<div class="g-anwait">yeterli kelime yok</div>`) + `</div>`;

    html += `<div class="panel" style="margin:14px 0 0"><div class="subtitle" style="margin-top:0">Zaman yoğunluğu — 10 sn kovaları <span style="text-transform:none; font-weight:400">(tıkla: o ana atla)</span></div>
      <div class="g-dmap">` + dens.map((n, i) =>
        `<div class="b" data-t="${i * 10}" style="height:${Math.max(6, n / dmax * 100)}%" title="${gClock(i * 10000)} — ${n} cümle"></div>`).join("") + `</div>
      <div style="display:flex; justify-content:space-between; font-size:11px; color:var(--muted2); margin-top:6px">
        <span>00:00</span><span>${gClock(totalMs / 2)}</span><span>${gClock(totalMs)}</span></div></div>`;

    html += `<div class="panel" style="margin:14px 0 0"><div class="subtitle" style="margin-top:0">🎯 En ilginç anlar <span style="text-transform:none; font-weight:400">(anahtar-kelime yoğunluğuna göre — tıkla: o ana atla)</span></div>` +
      (moments.length ? moments.map(m =>
        `<div class="g-mrow" data-i="${m.i}"><span class="t">${gClock(ev[m.i].start_ms)}</span><span class="x">${esc(ev[m.i].text.slice(0, 220))}</span></div>`).join("")
        : `<div class="g-anwait">yeterli veri yok</div>`) + `</div>`;

    html += `<div class="panel" style="margin:14px 0 0"><div class="subtitle" style="margin-top:0">📝 Özet — en bilgi yoğun 5 cümle</div>` +
      (summary.length ? `<ol style="margin:0; padding-left:22px; font-size:13.8px; line-height:1.7">` +
        summary.map(m => `<li>${esc(ev[m.i].text.slice(0, 300))} <span class="g-mrow" data-i="${m.i}" style="display:inline; padding:0; color:var(--accent2); cursor:pointer">[${gClock(ev[m.i].start_ms)}]</span></li>`).join("") + `</ol>`
        : `<div class="g-anwait">yeterli veri yok</div>`) + `</div>`;

    const tags = kws.slice(0, 12).map(x => x[0]).concat((k.tags || []).slice(0, 6));
    html += `<div class="panel" style="margin:14px 0 0"><div class="subtitle" style="margin-top:0">🔍 SEO paketi</div>
      <div style="font-size:13.5px; line-height:1.8">
        <div><b>Başlık:</b> ${esc(k.title || (G.kunye ? "?" : "künye henüz gelmedi — yine de çalışır"))}</div>
        <div><b>Etiketler:</b> ${esc(tags.join(", "))}</div>
        <div><b>Hashtag:</b> ${esc(kws.slice(0, 8).map(x => "#" + x[0]).join(" "))}</div>
        <div><b>Açıklama önerisi:</b> ${esc(summary.map(m => ev[m.i].text.slice(0, 120)).join(" ").slice(0, 400))}</div>
      </div>
      <div class="btnrow" style="margin-top:10px"><button class="btn small" id="g-seo-copy">📋 SEO paketini kopyala</button></div></div>`;

    body.innerHTML = html;

    body.querySelectorAll(".g-kwbar").forEach(el => el.onclick = () => {
      gShowTab("tr");
      $("#g-search").value = el.dataset.w;
      gSearch();
    });
    body.querySelectorAll(".g-dmap .b").forEach(el => el.onclick = () => {
      gSeek(+el.dataset.t);
      gpPlay();
    });
    body.querySelectorAll(".g-mrow").forEach(el => el.onclick = () => {
      gSeek(ev[+el.dataset.i].start_ms / 1000);
      gpPlay();
      gSetActive(+el.dataset.i, true);
    });
    const seo = $("#g-seo-copy");
    if (seo) seo.onclick = () => copyText(
      `BAŞLIK: ${k.title || "?"}\n\nETİKETLER: ${tags.join(", ")}\n\nHASHTAG: ${kws.slice(0, 8).map(x => "#" + x[0]).join(" ")}\n\nAÇIKLAMA: ${summary.map(m => ev[m.i].text.slice(0, 120)).join(" ").slice(0, 400)}`, "SEO paketi");
    toast("analiz hazır ✓ — anahtar kelimelere ve anlara tıklayabilirsin", "ok");
  }, 40);
}

/* ================================================================
   YORUM ZEKASI — arkada çeker, akarken analiz eder
   ================================================================ */
G.cm = { job: null, since: 0, timer: null, comments: [], openAuthor: "" };

/* ---- çok dilli duygu sözlükleri (v1.5.0) ----
   Kullanıcı bulgusu: yalnız TR+EN sözlüklerle Portekizce yorumlar %3 olumlu
   görünüyordu. Artık PT/ES/FR/DE/IT/RU + emoji sinyalleri de sayılıyor. */
const G_POS = new Set((
  "harika muhteşem mükemmel süper güzel teşekkür sağol efsane komik ilginç faydalı eğlenceli sevimli iyi aşırı bayıldım müthiş kaliteli öneririm sevdim helalrespect saygı dostum" +
  " best favorite love loved great amazing awesome good cool nice funny helpful beautiful perfect thank thanks thanku thx legend quality recommend incredible fire banger goat epic nicee" +
  " ótimo otimo incrível incrivel perfeito obrigado obrigada maravilhoso demais adoro amei sensacional top fera mito show genial demais legal bacana brabo massa lindo linda sensacional" +
  " genial excelente gracias fantastico increíble increible maravilloso me encanta encanta encanta genial perfecto buenísimo buenisimo buenisimo" +
  " génial genial magnifique parfait super merci excellent adorable génial trop" +
  " wunderbar toll super danke schön schon großartig grossartig fantastisch geil perfekt hammer" +
  " fantastico perfetto grazie bellissimo meraviglioso stupendo top troppo bello" +
  " круто супер спасибо отлично класс огонь обожаю шикарно топ" +
  " obrigadão valeu showww demaiss ameii top dms melhor incrivrl"
).split(/\s+/).filter(Boolean));
const G_NEG = new Set((
  "kötü berbat rezalet sıkıcı saçma gereksiz felaket tiksindirici iğrenç utanç aptalca hataya hata yavaş uyuttu önermiyorum kopya çalmış intihal beğenmedim anlaşılmaz boşa rezil" +
  " trash worst garbage boring stupid bad cringe horrible terrible waste clickbait scam dislike mid awful sucks wack lame" +
  " péssimo pessimo horrível horrivel lixo ruim odeio odiei triste chato cansativo perda tempo não funciona nuncar funciona bugado erro falha" +
  " peor horrible basura malo mala aburrido aburrida inútil inutil pena pérdida no funciona" +
  " nul nulle mauvais déçu decu horrible ennuyeux inutile arnaque dommage casse" +
  " schlecht schlimm langweilig müll muder schlecht enttäusch endtaeusch doof kaputt" +
  " peggio brutto pessimo noioso inutile deluso schifo" +
  " плохо отстой мусор скучно фу плохо не работает отстойнейший"
).split(/\s+/).filter(Boolean));
const G_NEG_PHRASES = ["zaman kaybı", "beğenmedim", "izlemeyin", "kötü olmuş",
  "perda de tempo", "não funciona", "nao funciona", "no funciona", "ne fonctionne pas",
  "funktioniert nicht", "waste of time", "doesn't work", "dosent work", "dont work",
  "não presta", "nao presta", "perdi meu tempo", "perdí mi tiempo", "temps perdu"];
const G_POS_EMOJI = /([❤️😍🥰😘🔥💯👏🙌🎉🤩😊😇💖💘💝👍✨🫶😍🏆⚡])/u;
const G_NEG_EMOJI = /([👎💔😡🤮😤🙄😭😢😕😖😐😑🤬👎🏾])/u;

function gSentiment(c) {
  const t = String(c.text || "").toLocaleLowerCase("tr-TR");
  let p = 0, n = 0;
  for (const w of G_POS) if (t.includes(w)) { p++; break; }
  for (const w of G_NEG) if (t.includes(w)) { n++; break; }
  if (!n) for (const ph of G_NEG_PHRASES) if (t.includes(ph)) { n++; break; }
  if (G_POS_EMOJI.test(String(c.text || ""))) p += 0.5;
  if (G_NEG_EMOJI.test(String(c.text || ""))) n += 0.5;
  return p > n ? "pos" : (n > p ? "neg" : "neu");
}
function gCmBadges(c) {
  return c.parent ? `<span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(255,255,255,.07)">↩ yanıt</span>` :
    `<span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(80,180,120,.13); color:var(--ok)">video yorumu</span>`;
}
$("#g-cm-start").onclick = async () => {
  if (!G.vid) { toast("önce video yükle", "err"); return; }
  gDubStop();
  const r = await api("/api/job/start", {
    type: "comments", videos: [G.vid],
    sort: $("#g-cm-sort").value,
    max: parseInt($("#g-cm-max").value) || 500, threads: 8,
  });
  if (!r.ok) { toast("yorum işi başlamadı: " + (r.error || "?"), "err"); return; }
  G.cm = { job: r.id, since: 0, timer: null, comments: [], openAuthor: "" };
  $("#g-cm-stop").hidden = false;
  $("#g-cm-state").textContent = "yorumlar arkada çekiliyor… (bu sırada diğer her şeyi kullanabilirsin)";
  if (G.cm.timer) clearInterval(G.cm.timer);
  const poll = async () => {
    if (!G.cm.job) return;
    let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(G.cm.job)}&since=${G.cm.since}&limit=800`); } catch { return; }
    if (!s.ok) { clearInterval(G.cm.timer); return; }
    if (s.lines && s.lines.trim()) {
      for (const line of s.lines.split("\n")) {
        if (!line.trim()) continue;
        try { G.cm.comments.push(JSON.parse(line)); } catch {}
      }
      G.cm.since += (s.tail && s.tail.returned) || 0;
      gCmRender();
    }
    const m = s.meta || {}, c = m.counters || {};
    $("#g-cm-state").textContent =
      `${({ running: "çekiliyor", paused: "duraklatıldı", done: "bitti ✓", stopped: "durduruldu", error: "hata" })[m.state] || m.state} · ${fmtN(c.total || G.cm.comments.length)} yorum · ${c.per_sec || 0}/sn`;
    if (m.state !== "running" && m.state !== "paused") {
      clearInterval(G.cm.timer); G.cm.job = null;
      $("#g-cm-stop").hidden = true;
      if (G.cm.comments.length) toast(`yorum analizi hazır: ${G.cm.comments.length} yorum ✓`, "ok");
    }
  };
  poll(); G.cm.timer = setInterval(poll, 1300);
  toast("yorumlar arkada çekiliyor — dublaj/analiz/klip aynen çalışır", "ok");
};
$("#g-cm-stop").onclick = async () => {
  if (G.cm.job) { await api("/api/job/control", { id: G.cm.job, action: "stop" }); }
};
["g-cm-topn", "g-cm-authn"].forEach(id => {
  const el = document.getElementById(id);
  if (el) el.oninput = () => gCmRender();
});
function gCmRender() {
  const cs = G.cm.comments;
  if (!cs.length) { $("#g-cm-body").innerHTML = `<div class="g-anwait">yorumlar bekleniyor…</div>`; return; }
  let pos = 0, neg = 0, neu = 0, q = 0, emoji = 0;
  const authors = new Map();          // ad → {n, likes, comments[]}
  for (const c of cs) {
    const s2 = gSentiment(c);
    if (s2 === "pos") pos++; else if (s2 === "neg") neg++; else neu++;
    if (String(c.text || "").includes("?")) q++;
    if (/\p{Extended_Pictographic}/u.test(String(c.text || ""))) emoji++;
    const a = c.author || "?";
    if (!authors.has(a)) authors.set(a, { n: 0, likes: 0, top: 0, rep: 0, comments: [] });
    const A = authors.get(a);
    A.n++; A.likes += (parseInt(String(c.likes).replace(/[^\d]/g, "")) || 0);
    if (c.parent) A.rep++; else A.top++;
    A.comments.push(c);
  }
  const num = (v) => { const f = parseFloat(String(v).replace(/[^\d.]/g, "")); return isNaN(f) ? 0 : f; };
  const topN = Math.max(1, Math.min(50, parseInt($("#g-cm-topn").value) || 3));
  const authN = Math.max(1, Math.min(50, parseInt($("#g-cm-authn").value) || 5));
  const topC = cs.slice().sort((a, b) => num(b.likes) - num(a.likes)).slice(0, topN);
  const topAuth = [...authors.entries()].sort((a, b) => b[1].n - a[1].n).slice(0, authN);
  const tot = cs.length;
  const pct = (x) => Math.round(x / tot * 100);

  let html = `<div class="g-statgrid">` +
    `<div class="g-stat"><b>${fmtN(tot)}</b><span>yorum</span></div>` +
    `<div class="g-stat"><b style="color:var(--ok)">%${pct(pos)}</b><span>olumlu</span></div>` +
    `<div class="g-stat"><b style="color:var(--err)">%${pct(neg)}</b><span>olumsuz</span></div>` +
    `<div class="g-stat"><b>%${pct(neu)}</b><span>nötr</span></div>` +
    `<div class="g-stat"><b>${fmtN(q)}</b><span>soru</span></div>` +
    `<div class="g-stat"><b>${fmtN(emoji)}</b><span>emoji'li</span></div></div>`;
  html += `<div class="g-senti" title="duygu dağılımı (TR/EN/PT/ES/FR/DE/IT/RU sözlük + emoji)">
    <div class="pos" style="width:${pct(pos)}%">${pct(pos)}%</div>
    <div class="neu" style="width:${pct(neu)}%">${pct(neu)}%</div>
    <div class="neg" style="width:${pct(neg)}%">${pct(neg)}%</div></div>`;
  /* 🏆 en beğenilen N yorum (textbox ile sınırlı) */
  html += `<div class="panel" style="margin:12px 0 0"><div class="subtitle" style="margin-top:0">🏆 En beğenilen yorumlar <span class="chip" style="padding:2px 9px; margin-left:4px; font-size:11px">ilk ${topN}</span></div>` +
    topC.map(c => `<div class="g-crow"><div class="ca"><b>${esc(c.author || "?")}</b><span>👍 ${esc(String(c.likes ?? "?"))}</span></div>
      <div class="ct">${esc(String(c.text || "").slice(0, 260))}</div></div>`).join("") + `</div>`;
  /* 👤 en aktif N yorumcu — tıkla: yorumları açılır (video yorumu vs yanıt ayrımıyla) */
  html += `<div class="panel" style="margin:12px 0 0"><div class="subtitle" style="margin-top:0">👤 En aktif yorumcular <span class="chip" style="padding:2px 9px; margin-left:4px; font-size:11px">ilk ${authN} · tıkla: yorumları</span></div>` +
    topAuth.map(([a, A]) => {
      const open = G.cm.openAuthor === a;
      return `<div class="g-mrow" data-auth="${esc(a)}" style="cursor:pointer">
        <span class="t">${A.n}×</span><span class="x">${esc(a)}</span>
        <span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(80,180,120,.13); color:var(--ok)">${A.top} video</span>
        <span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(255,255,255,.07)">${A.rep} yanıt</span>
        <span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(255,255,255,.07)">👍 ${A.likes}</span>
        <span style="color:var(--muted)">${open ? "▾" : "▸"}</span></div>` +
        (open ? `<div class="g-authlist">` + A.comments.map(c =>
          `<div class="g-crow" style="padding:7px 10px; border-left:2px solid ${c.parent ? "var(--muted)" : "var(--ok)"}">
            <div class="ca"><b>${esc(c.author || "?")}</b>${gCmBadges(c)}<span>👍 ${esc(String(c.likes ?? "?"))}</span></div>
            <div class="ct">${esc(String(c.text || "").slice(0, 300))}</div></div>`).join("") + `</div>` : "");
    }).join("") + `</div>`;
  $("#g-cm-body").innerHTML = html;
  /* yorumcu satırlarına tıklama: o yazarın yorumlarını aç/kapat */
  $("#g-cm-body").querySelectorAll(".g-mrow[data-auth]").forEach(el => {
    el.onclick = () => {
      G.cm.openAuthor = G.cm.openAuthor === el.dataset.auth ? "" : el.dataset.auth;
      gCmRender();
    };
  });
}

/* ================================================================
   CTRL+K KOMUT PALETİ
   ================================================================ */
const G_LABS = [
  [1, "Senkron Oynatıcı"], [2, "Çift Dil"], [3, "Arama & Analiz"], [4, "Sinematik Mod"],
  [5, "Dublaj Lab"], [6, "AI Atölyesi"], [7, "Yorum Zekası"], [8, "Video Radar"],
  [9, "Klip Fabrikası"], [10, "Komuta Merkezi"],
];
const G_PAL = [
  { s: "Oynat / Duraklat", h: "boşluk", fn: gTogglePlay },
  { s: "10 sn geri / ileri", h: "J / L", fn: () => gNudge(10) },
  { s: "Hız: 0.5×", fn: () => gSetRate("0.5") },
  { s: "Hız: 1×", fn: () => gSetRate("1") },
  { s: "Hız: 1.5×", fn: () => gSetRate("1.5") },
  { s: "Hız: 2×", fn: () => gSetRate("2") },
  { s: "Sinema modu aç / kapat", h: "C", fn: () => gCinema(!G.cinema) },
  { s: "Tam ekran", h: "F", fn: () => $("#g-full").click() },
  { s: "Altyazı bindirmesini aç / kapat", fn: () => { G.cfg.ccOn = !G.cfg.ccOn; gApplyCc(); gCcRender(G.curIdx, gCurMs(), true); } },
  { s: "Transkripti yeniden yükle", fn: () => { if (G.vid) { G.dub.cache.clear(); gLoad(G.vid); } } },
  { s: "Türkçe'ye çevir (çift dil görünümü)", fn: () => { $("#g-translate").value = "tr"; $("#g-translate").onchange({ target: $("#g-translate") }); gShowTab("tr"); } },
  { s: "İngilizce'ye çevir", fn: () => { $("#g-translate").value = "en"; $("#g-translate").onchange({ target: $("#g-translate") }); gShowTab("tr"); } },
  { s: "Almanca'ya çevir", fn: () => { $("#g-translate").value = "de"; $("#g-translate").onchange({ target: $("#g-translate") }); gShowTab("tr"); } },
  { s: "Dublajı başlat", fn: () => { gShowTab("dub"); gDubStart(); } },
  { s: "Dublajı durdur", fn: () => gDubStop() },
  { s: "Motor: 🧠 Edge Nöral (ücretsiz Azure sesleri — sunucu vekili)", fn: () => { $("#g-engine").value = "edge"; gEngineApply(true); gShowTab("dub"); } },
  { s: "Motor: ☁ Google Klasik (her makinede Türkçe)", fn: () => { $("#g-engine").value = "google"; gEngineApply(true); gShowTab("dub"); } },
  { s: "Motor: 🔊 Tarayıcı (klasik, ücretsiz)", fn: () => { $("#g-engine").value = "browser"; gEngineApply(true); gShowTab("dub"); } },
  { s: "Motor: 💎 ElevenLabs (kendi anahtarın)", fn: () => { $("#g-engine").value = "eleven"; gEngineApply(true); gShowTab("dub"); } },
  { s: "Motor: 🤗 HuggingFace (Kokoro vb.)", fn: () => { $("#g-engine").value = "hf"; gEngineApply(true); gShowTab("dub"); } },
  { s: "Dublaj dilini Türkçe yap", fn: () => { $("#g-dub-lang").value = "tr"; $("#g-dub-lang").onchange({ target: $("#g-dub-lang") }); } },
  { s: "Dublaj dilini İngilizce yap", fn: () => { $("#g-dub-lang").value = "en"; $("#g-dub-lang").onchange({ target: $("#g-dub-lang") }); } },
  { s: "İlginç analiz et", fn: () => { gShowTab("an"); gAnalyze(); } },
  { s: "Yorumları çek + analiz et", fn: () => { gShowTab("cm"); $("#g-cm-start").click(); } },
  { s: "Şu anki zaman linkini kopyala", fn: () => copyText(gYtLink(G.vid, gCurMs() / 1000), "zaman linki") },
  { s: "Şu anki cümleyi kopyala", fn: () => $("#g-copyline").click() },
  { s: "SRT indir (çeviri varsa ikisi de)", fn: () => $("#g-srt").click() },
  { s: "A/B döngüsünü temizle", fn: () => { G.A = G.B = null; G.loopOn = false; gUpdAB(); } },
  { s: "Sekme: Transkript", h: "Alt+1", fn: () => gShowTab("tr") },
  { s: "Sekme: Dublaj", h: "Alt+2", fn: () => gShowTab("dub") },
  { s: "Sekme: Klip", h: "Alt+3", fn: () => gShowTab("clip") },
  { s: "Sekme: Analiz", h: "Alt+4", fn: () => gShowTab("an") },
  { s: "Sekme: Yorumlar", h: "Alt+5", fn: () => gShowTab("cm") },
  { s: "🎯 GODMOD ENGINE'i aç (trend/tahmin motoru — video gerekmez)", h: "Alt+6", fn: () => gmOpenEngine() },
  { s: "🐞 Debug kayıtlarını göster", h: "hata ayıklama", fn: () => gDbgToggle(true) },
  { s: "🐞 Debug kayıtlarını .txt indir", fn: () => DBG.save() },
];
[["arama", "Arama sayfası"], ["video", "Video Merkezi sayfası"], ["kanal", "Kanal sayfası"],
 ["indir", "İndir sayfası"], ["baglanti", "Bağlantı sayfası"], ["benchmark", "Benchmark sayfası"],
 ["isler", "İşler sayfası"]].forEach(([p, name]) => G_PAL.push({ s: "Panele git: " + name, fn: () => go(p) }));
G_LABS.forEach(([n, t]) => G_PAL.push({ s: `Lab ${n}: ${t}`, fn: () => { location.href = "/" + n + "/"; } }));

let gPalSel = 0, gPalItems = [];
function gPalOpen() { $("#g-palwrap").classList.add("open"); $("#g-pal-in").value = ""; gPalRender(""); $("#g-pal-in").focus(); }
function gPalClose() { $("#g-palwrap").classList.remove("open"); }
$("#g-pal-open").onclick = gPalOpen;
$("#g-pal-open2").onclick = gPalOpen;
$("#g-palwrap").addEventListener("click", e => { if (e.target === $("#g-palwrap")) gPalClose(); });
function gPalRender(query) {
  /* video: <ID> — ID küçük/büyük harfe duyarlı (lowercase'ten ÖNCE yakalanır) */
  const vm = String(query).match(/^video[:\s]*([A-Za-z0-9_-]{11})\s*$/);
  gPalItems = [];
  if (vm) gPalItems.push({
    s: `Videoyu aç: ${vm[1]}`, h: "değiştir",
    fn: () => { $("#g-input").value = vm[1]; gLoad(vm[1]); },
  });
  const q = String(query).toLocaleLowerCase("tr-TR");
  for (const c of G_PAL) {
    const hay = c.s.toLocaleLowerCase("tr-TR");
    if (!q || hay.includes(q)) gPalItems.push(c);
  }
  gPalItems = gPalItems.slice(0, 12);
  gPalSel = 0;
  gPalPaint();
}
function gPalPaint() {
  $("#g-pal-list").innerHTML = gPalItems.map((c, i) =>
    `<div class="g-pitem ${i === gPalSel ? "sel" : ""}" data-i="${i}">${esc(c.s)}<span class="ph">${esc(c.h || "")}</span></div>`).join("")
    || `<div class="g-anwait">komut yok</div>`;
  $("#g-pal-list").querySelectorAll(".g-pitem").forEach(el => el.onclick = () => {
    const it = gPalItems[+el.dataset.i];
    gPalClose();
    if (it) it.fn();
  });
}
$("#g-pal-in").addEventListener("input", () => gPalRender($("#g-pal-in").value));

/* ================================================================
   BAŞLANGIÇ AYARLARI
   ================================================================ */
function gBindCfg(id, key, fmt) {
  const el = document.getElementById(id);
  if (!el) return;
  el.value = G.cfg[key];
  const out = document.getElementById(id + "-v");
  const upd = () => {
    G.cfg[key] = +el.value;
    if (out) out.textContent = fmt(G.cfg[key]);
    gSaveCfg();
  };
  el.oninput = upd; upd();
}
gBindCfg("g-drate", "rate", v => v.toFixed(2) + "×");
gBindCfg("g-dpitch", "pitch", v => v.toFixed(2));
gBindCfg("g-dvol", "dvol", v => v + "%");
gBindCfg("g-doff", "off", v => (v >= 0 ? "+" : "") + v.toFixed(2).replace(".", ",") + " sn");
$("#g-autofit").checked = !!G.cfg.autofit;
$("#g-autofit").onchange = e => { G.cfg.autofit = e.target.checked; gSaveCfg(); };
$("#g-dub-lang").value = G.cfg.dubLang;
["g-eleven-key", "g-eleven-voice", "g-hf-token", "g-hf-model"].forEach(id => {
  const key = ({ "g-eleven-key": "elevenKey", "g-eleven-voice": "elevenVoice", "g-hf-token": "hfToken", "g-hf-model": "hfModel" })[id];
  const el = document.getElementById(id);
  el.value = G.cfg[key] || (id === "g-hf-model" ? "hexgrad/Kokoro-82M" : "");
  el.addEventListener("change", () => { G.cfg[key] = el.value.trim(); gSaveCfg(); });
});
if ([...$("#g-quality").options].some(o => o.value === G.cfg.quality)) $("#g-quality").value = G.cfg.quality;

/* altyazı bindirme ayarları — transkript sekmesinin altına yerleştir */
(function gCcSettingsInit() {
  const host = document.getElementById("g-dp-tr");
  if (!host) return;
  const row = document.createElement("div");
  row.className = "g-trhead";
  row.style.marginTop = "10px";
  row.innerHTML = `
    <span style="font-size:12.5px; color:var(--muted2)">Altyazı bindirmesi:</span>
    <input type="range" id="g-ccsize" min="14" max="44" style="width:90px; accent-color:var(--accent)" title="yazı boyutu">
    <b class="val" id="g-ccsize-v" style="font-size:12.5px"></b>
    <select class="big-select" id="g-ccpos" style="padding:6px 10px; font-size:12.5px">
      <option value="poslow">alt</option><option value="posmid">orta</option><option value="poshigh">üst</option>
    </select>
    <select class="big-select" id="g-ccbg" style="padding:6px 10px; font-size:12.5px">
      <option value="0.62">yumuşak zemin</option><option value="0.9">koyu zemin</option><option value="0">zemin yok</option>
    </select>
    <label class="chk" style="font-size:12.5px"><input type="checkbox" id="g-karaoke" checked> 🎤 karaoke</label>`;
  host.appendChild(row);
  const sizeEl = $("#g-ccsize"), posEl = $("#g-ccpos"), bgEl = $("#g-ccbg"), karEl = $("#g-karaoke");
  sizeEl.value = G.cfg.ccSize; posEl.value = G.cfg.ccPos; bgEl.value = String(G.cfg.ccBg); karEl.checked = !!G.cfg.karaoke;
  const apply = () => {
    G.cfg.ccSize = +sizeEl.value; G.cfg.ccPos = posEl.value;
    G.cfg.ccBg = +bgEl.value; G.cfg.karaoke = karEl.checked;
    $("#g-ccsize-v").textContent = G.cfg.ccSize + "px";
    gApplyCc();
    gCcRender(G.curIdx, gCurMs(), true);
  };
  sizeEl.oninput = apply; posEl.onchange = apply; bgEl.onchange = apply; karEl.onchange = apply;
  apply();
})();

$("#g-cc-toggle").onclick = () => {
  G.cfg.ccOn = !G.cfg.ccOn;
  gApplyCc();
  gCcRender(G.curIdx, gCurMs(), true);
  toast(G.cfg.ccOn ? "altyazı bindirmesi açık (çeviri yüklüyse çevirisi gösterilir)" : "altyazı bindirmesi kapalı");
};
/* v1.5.1: TEK SEFERLİK motor geçişi — eski varsayılan "Tarayıcı"da Türkçe ses
   bulunamıyordu ("ses listesinde Türkçe yok"); Edge Nöral artık sunucu vekiliyle
   her yerde çalıştığından varsayılan o olur (kullanıcı istediğinde geri alınır) */
if (G.cfg.engine === "browser" && gStore.get("engMig", 0) < 1) {
  G.cfg.engine = "edge"; gSaveCfg(); gStore.set("engMig", 1);
  dlog("cfg", "varsayılan motor: Tarayıcı → Edge Nöral (sunucu vekili; Türkçe ses her makinede)");
}
$("#g-engine").value = G.cfg.engine;
gEngineApply(false);
gApplyCc();
gUpdAB();

/* ================================================================
   v1.5.1: 🐞 DEBUG PANELİ — düğmeyle aç/kapa; kategori süzgeci;
   tümünü kopyala; .txt olarak kaydet; temizle; konsol aynası
   ================================================================ */
function gDbgToggle(on) {
  const box = $("#g-dbg");
  box.hidden = !on;
  DBG._open = on;
  if (on) {
    DBG.render();
    dlog("cfg", "debug paneli açıldı — " + DBG.entries.length + " kayıt");
  }
}
$("#g-dbg-btn").onclick = () => gDbgToggle($("#g-dbg").hidden);
$("#g-dbg-close").onclick = () => gDbgToggle(false);
$("#g-dbg-clear").onclick = () => { DBG.entries.length = 0; DBG.render(); dlog("cfg", "debug kayıtları temizlendi"); };
$("#g-dbg-copy").onclick = () => copyText(DBG.header() + "\n" + DBG.lines().join("\n"), "debug kayıtları (" + DBG.entries.length + ")");
$("#g-dbg-save").onclick = () => DBG.save();
$("#g-dbg-mirror").onchange = e => { DBG.mirror = e.target.checked; };
/* kategori süzgeci düğmeleri */
(function gDbgCatsInit() {
  const cats = [["*", "Tümü"], ["api", "API"], ["tts", "TTS"], ["xlat", "Çeviri"], ["dub", "Dublaj"], ["player", "Oynatıcı"], ["err", "Hatalar"]];
  $("#g-dbg-cats").innerHTML = cats.map(([c, n]) =>
    `<button class="btn small${c === "*" ? " accent" : " ghost"}" data-c="${c}">${n}</button>`).join("");
  $("#g-dbg-cats").querySelectorAll("button").forEach(b => b.onclick = () => {
    DBG.cat = b.dataset.c;
    $("#g-dbg-cats").querySelectorAll("button").forEach(x => {
      x.className = "btn small" + (x === b ? " accent" : " ghost");
    });
    DBG.render();
  });
})();
dlog("cfg", "GODMOD v1.5.2 yüklendi — dublaj çekirdeği: MEGA SES (sabit hız + erken başlatma + ax+b/medyan süre modeli)");

/* GODMOD'dan başka sayfaya geçilirse sinema modundan çık */
window.addEventListener("hashchange", () => {
  if (location.hash !== "#godmod" && G.cinema) gCinema(false);
});

/* ================================================================
   GODMOD ENGINE — v1.6.0 (🎯 Motor sekmesi)
   YouTube trend/tahmin motoru — sıfır AI/ML, şeffaf matematik.
   Sunucu uçları: /api/godmod/{analyze,velocity,list} + godmod_scan işi.
   ================================================================ */
const GM = { job: null, since: 0, timer: null, snapFiles: [], rows: {} };

function gmFmtN(n) {
  n = Number(n) || 0;
  if (n >= 1e9) return (n / 1e9).toFixed(1).replace(".", ",") + " Mr";
  if (n >= 1e6) return (n / 1e6).toFixed(1).replace(".", ",") + " Mn";
  if (n >= 1e3) return (n / 1e3).toFixed(1).replace(".", ",") + " B";
  return String(n);
}
function gmAge(h) {
  if (h == null) return "?";
  if (h < 1) return Math.round(h * 60) + " dk";
  if (h < 48) return (h < 10 ? h.toFixed(1) : Math.round(h)) + " sa";
  return (h / 24).toFixed(h < 240 ? 1 : 0) + " gün";
}
const GM_FLAGS = {
  "COK_ERKEN<2h": "çok erken (<2s)",
  "AZ_KANIT_<8_olgun": "az kanıt",
  "GURULTULU_KUME_sigma>1.2": "gürültülü küme",
  "UFUK_EKSTRAPOLASYONU": "ufuk küme menzili dışı",
  "DAGILIM_DISI_z>5": "dağılım dışı (z>5)",
  "COK_ALTINDA_PERFORMANS": "çok altında performans",
  "ETKILESIM_TUTARSIZ(bot_suphesi)": "etkileşim tutarsız (bot şüphesi)"
};
function gmFlagChip(f) {
  return `<span class="chip" style="padding:1px 8px; font-size:11px; background:rgba(255,150,60,.13); color:#ffb35c" title="${esc(f)}">${esc(GM_FLAGS[f] || f)}</span>`;
}

async function gmRefreshFiles() {
  try {
    const r = await api("/api/godmod/list", {});   // sunucu POST bekler
    if (!r.ok || !r.files) return;
    GM.snapFiles = r.files;
    const opts = ['<option value="">— snapshot yok —</option>']
      .concat(r.files.map(f => `<option value="${esc(f.file)}">${esc(f.file)}</option>`));
    for (const [sel, ph] of [[$("#g-gm-file"), null], [$("#g-gm-file2"), "— ikinci snapshot —"]]) {
      if (!sel) continue;
      const cur = sel.value;
      sel.innerHTML = ph
        ? opts.slice(0, 1).join("") + r.files.map(f => `<option value="${esc(f.file)}">${esc(f.file)}</option>`).join("")
        : opts.join("");
      if (cur) sel.value = cur;
    }
  } catch {}
}

async function gmScanStart() {
  const q = $("#g-gm-q").value.trim();
  if (!q) { toast("en az bir küme (sorgu) yaz", "err"); return; }
  const wins = [...$("#g-gm-win").selectedOptions].map(o => o.value);
  if (!wins.length) { toast("en az bir pencere seç", "err"); return; }
  const r = await api("/api/job/start", {
    type: "godmod_scan",
    queries: q.split(",").map(x => x.trim()).filter(Boolean),
    windows: wins,
    per_window: parseInt($("#g-gm-per").value) || 12,
    enrich: $("#g-gm-enrich").checked,
  });
  if (!r.ok) { toast("motor işi başlamadı: " + (r.error || "?"), "err"); return; }
  GM.job = r.id; GM.since = 0; GM.timer && clearInterval(GM.timer);
  $("#g-gm-stop").hidden = false;
  $("#g-gm-state").textContent = "taranıyor… (bu sırada diğer her şeyi kullanabilirsin)";
  GM.timer = setInterval(gmPoll, 1200);
  gmPoll();
}
async function gmPoll() {
  if (!GM.job) return;
  let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(GM.job)}&since=${GM.since}&limit=900`); } catch { return; }
  if (!s.ok) { clearInterval(GM.timer); GM.job = null; $("#g-gm-stop").hidden = true; return; }
  for (const line of (s.lines || "").split("\n")) {
    if (!line.trim()) continue;
    try {
      const row = JSON.parse(line);
      (GM.rows[row.cluster] = GM.rows[row.cluster] || []).push(row);
    } catch {}
  }
  GM.since += (s.tail && s.tail.returned) || 0;
  const m = s.meta || {}, c = m.counters || {};
  $("#g-gm-state").textContent = `${({running:"taranıyor",paused:"duraklatıldı",done:"bitti ✓",stopped:"durduruldu",error:"hata"})[m.state] || m.state} · ${fmtN(c.total || 0)} video · ${GM.rows ? Object.keys(GM.rows).length : 0} küme`;
  if (m.state !== "running" && m.state !== "paused") {
    clearInterval(GM.timer); GM.job = null; $("#g-gm-stop").hidden = true;
    if (Object.keys(GM.rows).length) {
      toast(`tarama bitti: ${Object.values(GM.rows).reduce((a, b) => a + b.length, 0)} video ✓`, "ok");
      gmRefreshFiles();
      /* tarama bitti → otomatik analiz (canlı satırlardan değil dosyadan — kalıcı) */
      const last = GM.snapFiles.length && GM.snapFiles[GM.snapFiles.length - 1];
      if (last) { $("#g-gm-file").value = last.file; gmAnalyze(); }
    }
  }
}
async function gmScanStop() {
  if (!GM.job) return;
  await api("/api/job/control", { id: GM.job, action: "stop" });
}

async function gmAnalyze() {
  const body = $("#g-gm-body");
  const f = $("#g-gm-file").value;
  if (!f) { toast("önce tara ya da snapshot seç", "err"); return; }
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> motor analizi…</div>`;
  const r = await api("/api/godmod/analyze", { file: f, limit: 8 });
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "analiz hatası")}</div>`; return; }
  GM_AI_CTX.motor = r;   // v1.8.0: 🤖 AI bağlamı (son motor analizi)
  let html = `<div class="g-statgrid">` +
    `<div class="g-stat"><b>${fmtN(r.rows)}</b><span>video</span></div>` +
    `<div class="g-stat"><b>${fmtN(r.clusters_n)}</b><span>küme</span></div></div>`;
  for (const cl of r.clusters || []) {
    const cu = cl.curve || {};
    html += `<div class="panel" style="margin:12px 0 0"><div class="subtitle" style="margin-top:0">🎯 ${esc(cl.cluster)} <span style="text-transform:none; font-weight:400">· n=${fmtN(cl.n)}</span></div>`;
    if (cu.beta != null) {
      html += `<div class="g-statgrid">` +
        `<div class="g-stat"><b>${cu.beta.toFixed(2)}</b><span>β (eğri)</span></div>` +
        `<div class="g-stat"><b>${Math.pow(10, cu.logC || 0) > 1e6 ? gmFmtN(Math.pow(10, cu.logC)) : Math.round(Math.pow(10, cu.logC || 0)).toLocaleString("tr-TR")}</b><span>C (t=1s)</span></div>` +
        `<div class="g-stat"><b>${(cu.sigma || 0).toFixed(2)}</b><span>σ (MAD)</span></div></div>`;
    } else {
      html += `<div class="g-anwait">eğri yok (küme çok küçük)</div>`;
    }
    if (cl.ptable) {
      const bs = cl.ptable.bins.filter(b => b.n >= 3);
      if (bs.length) {
        const maxP = Math.max(...bs.map(b => b.p), 0.01);
        html += `<div class="subtitle" style="font-size:11.5px">P(top %10) tablosu — olgun n=${fmtN(cl.ptable.mature_n)} <span style="text-transform:none; font-weight:400">(kalibre; garanti değil)</span></div>` +
          bs.map(b => `<div class="g-kwbar"><span class="w mono" style="width:110px; font-size:11px">z∈[${b.z_lo}, ${b.z_hi})</span>` +
            `<span class="bar"><div style="width:${(b.p / maxP * 100).toFixed(1)}%"></div></span>` +
            `<span class="c">%${Math.round(b.p * 100)} <span style="color:var(--muted2)">·n=${b.n}</span></span></div>`).join("");
      }
    }
    const recs = cl.recommend || [];
    if (recs.length) {
      html += `<div class="subtitle" style="font-size:11.5px">Öneriler — en yüksek skor</div>` + recs.map(r => {
        const p = r.p_top10 != null ? `%${Math.round(r.p_top10 * 100)}` : "—";
        return `<div class="g-mrow" data-u="${esc(r.url)}" style="cursor:pointer; flex-wrap:wrap; gap:4px">` +
          `<span class="t mono" title="skor">${(r.score || 0).toFixed(2)}</span>` +
          `<span class="x" style="flex:1; min-width:200px">${esc((r.title || "?").slice(0, 80))}</span>` +
          `<span class="mono" style="color:var(--muted); font-size:11.5px">${gmAge(r.age_h)} · ${gmFmtN(r.views)} izlenme · z=${r.z ?? "?"} · P=${p}</span>` +
          (r.flags || []).map(gmFlagChip).join("") + `</div>`;
      }).join("");
    }
    html += `</div>`;
  }
  body.innerHTML = html;
  body.querySelectorAll(".g-mrow[data-u]").forEach(el => el.onclick = () => {
    window.open(el.dataset.u, "_blank");
  });
  toast("motor analizi hazır ✓", "ok");
}

async function gmVelocity() {
  const body = $("#g-gm-body");
  const a = $("#g-gm-file").value, b = $("#g-gm-file2").value;
  if (!a || !b) { toast("iki snapshot seç (tara → bekle → tekrar tara)", "err"); return; }
  if (a === b) { toast("iki FARKLI an ölçümü gerekir (aynı dosya değil)", "err"); return; }
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> Δviews hesaplanıyor…</div>`;
  const r = await api("/api/godmod/velocity", { a, b });
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "hata")}</div>`; return; }
  const rows = r.rows || [];
  if (!rows.length) { body.innerHTML = `<div class="g-anwait">örtüşen video yok (iki tarama benzer kümelerle yapılmalı)</div>`; return; }
  let html = `<div class="panel"><div class="subtitle" style="margin-top:0">⚡ GERÇEK HIZ — Δviews (ölçüm, tahmin değil) · ${fmtN(r.pairs)} video</div>` +
    rows.slice(0, 40).map(x =>
      `<div class="g-mrow" data-u="${esc(x.url)}" style="cursor:pointer">` +
      `<span class="t mono">+${gmFmtN(x.delta)}</span>` +
      `<span class="x" style="flex:1">${esc((x.title || x.id).slice(0, 70))}</span>` +
      `<span class="mono" style="color:var(--muted); font-size:11.5px">${gmFmtN(x.vph)}/sa · ${x.hours.toFixed(1)} sa aralık · ${gmFmtN(x.views_0)}→${gmFmtN(x.views_1)}</span></div>`).join("") +
    `</div>`;
  body.innerHTML = html;
  body.querySelectorAll(".g-mrow[data-u]").forEach(el => el.onclick = () => window.open(el.dataset.u, "_blank"));
  toast(`Δviews hazır: ${r.pairs} video — ölçüm kesindir ✓`, "ok");
}

/* ---- v1.6.2: KEŞİF — konu YAZMADAN trend bulma ("şunu yap" eylem planı) ---- */
const GMD = { job: null, timer: null, since: 0, last: null };

async function gmDiscoverStart() {
  const r = await api("/api/job/start", {
    type: "godmod_discover",
    max_clusters: parseInt($("#g-gm-dk").value) || 6,
    lang: ($("#g-gm-dl") && $("#g-gm-dl").value) || "tr",   // v1.7.0: TR/EN bölge
  });
  if (!r.ok) { toast("keşif işi başlamadı: " + (r.error || "?"), "err"); return; }
  GMD.job = r.id; GMD.since = 0;
  $("#g-gm-disc-state").hidden = false;
  $("#g-gm-disc-stop").hidden = false;
  $("#g-gm-disc-state").textContent = "keşif sürüyor…";
  GMD.timer = setInterval(gmDiscoverPoll, 1500);
  gmDiscoverPoll();
}
async function gmDiscoverPoll() {
  if (!GMD.job) return;
  let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(GMD.job)}&since=${GMD.since}&limit=900`); } catch { return; }
  if (!s.ok) { clearInterval(GMD.timer); GMD.job = null; gmDiscEnd(); return; }
  GMD.since += (s.tail && s.tail.returned) || 0;
  const m = s.meta || {}, c = m.counters || {};
  $("#g-gm-disc-state").textContent = `${m.statusText || "keşif sürüyor…"} · ${fmtN(c.total || 0)} video`;
  if (m.state !== "running" && m.state !== "paused") {
    clearInterval(GMD.timer);
    const jid = GMD.job; GMD.job = null;
    gmDiscEnd();
    if (m.state === "done") gmDiscoverRender(jid);
    else toast("keşif durdu: " + m.state, "err");
  }
}
function gmDiscEnd() {
  $("#g-gm-disc-stop").hidden = true;
  $("#g-gm-disc-state").hidden = true;
}
async function gmDiscoverStop() {
  if (!GMD.job) return;
  await api("/api/job/control", { id: GMD.job, action: "stop" });
}
async function gmDiscoverRender(jobId) {
  const body = $("#g-gm-body");
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> keşif eylem planı hazırlanıyor…</div>`;
  const r = await api("/api/godmod/discover", { job: jobId });
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "hata")}</div>`; return; }
  await gmRefreshFiles();
  GMD.last = r;   // v1.6.3: deftere yazma için son keşif sonucu saklanır
  const cls = r.clusters || [];
  if (!cls.length) {
    body.innerHTML = `<div class="g-anwait">konu çıkarılamadı — bugünün yüklemelerinde ortak konu az (kanıt az → uydurma yok)</div>`;
    return;
  }
  const dl = new Date((r.deadline_epoch || (Date.now() / 1000 + 604800)) * 1000);
  const dlStr = dl.toLocaleDateString("tr-TR", { day: "numeric", month: "short" });
  let html = `<div class="g-statgrid">` +
    `<div class="g-stat"><b>${fmtN(r.rows)}</b><span>video</span></div>` +
    `<div class="g-stat"><b>${fmtN(r.clusters_n)}</b><span>KEŞFEDİLEN konu</span></div>` +
    `<div class="g-stat"><b>${dlStr}</b><span>öneri son tarihi (7 gün)</span></div></div>`;
  cls.forEach((cl, i) => {
    const cu = cl.curve || {};
    /* v1.6.3: dairesel yayın saati istatistiği — YEREL saat, 24h periyot.
       R = yoğunluk (1'e yakın = kanıt videolar aynı saatte çıkıyor) */
    const localHours = (cl.publish_epochs || []).map(e => new Date(e * 1000).getHours());
    let saatTxt = "kanıt yok";
    if (localHours.length >= 4) {
      let sx = 0, sy = 0;
      for (const h of localHours) { const th = h * Math.PI / 12; sx += Math.cos(th); sy += Math.sin(th); }
      const R = Math.hypot(sx, sy) / localHours.length;
      let m = Math.atan2(sy, sx) * 12 / Math.PI; if (m < 0) m += 24;
      if (R >= 0.25) {
        const spread = Math.sqrt(Math.max(0, -2 * Math.log(Math.max(R, 1e-9)))) * 12 / Math.PI;
        saatTxt = `<b class="mono">${String(Math.floor(m)).padStart(2, "0")}:00</b> ±${spread.toFixed(1)} saat ` +
          `(daire ort. · R=${R.toFixed(2)} · N=${localHours.length})`;
      } else {
        saatTxt = `dağınık (R=${R.toFixed(2)}) — sabit saat önerisi YOK`;
      }
    }
    /* katlanma süresi görselleştirme */
    let dblTxt = "";
    if (cl.doubling_hours != null && isFinite(cl.doubling_hours)) {
      const dh = cl.doubling_hours;
      dblTxt = dh >= 48 ? `${(dh / 24).toFixed(1)} gün` : `${dh.toFixed(0)} saat`;
    }
    /* v1.7.0: NEDEN BU KONU — keşif v2.0'ın 5-faktörlü şeffaf skoru.
       Skor kartı uydurma değil: her çarpan ölçümden türer ve burada açıkça
       yazılır (kanıt: df, momentum: medyan izlenme/sa, çeşitlilik: kanal sayısı) */
    const d = cl.disc || null;
    let nedenTxt = "";
    if (d) {
      const nf = (x, y = 2) => (x == null ? "?" : Number(x).toFixed(y));
      nedenTxt = `<div style="margin:7px 0 2px; padding:7px 10px; background:var(--surface2); border:1px solid var(--border2); border-radius:8px; font-size:12px; line-height:1.6">` +
        `<b style="color:var(--ok,#2ecc71)">NEDEN BU KONU?</b> keşif skoru <b class="mono">${nf(d.score)}</b> = ` +
        `kanıt <span class="mono">×${nf(d.f_evidence)}</span> <span style="color:var(--muted)">(df=${fmtN(d.df ?? 0)} belge, 8'de doyar)</span> · ` +
        `momentum <span class="mono">×${nf(d.f_momentum)}</span> <span style="color:var(--muted)">(medyan ${gmFmtN(d.med_vph ?? 0)} izlenme/sa — kimse izlemiyorsa ×1)</span> · ` +
        `özgüllük <span class="mono">×${nf(d.f_specificity)}</span> <span style="color:var(--muted)">(derlemin %${Math.round((1 - (d.f_specificity ?? 1)) * 100)}'ini kapsıyor)</span> · ` +
        `çeşitlilik <span class="mono">×${nf(d.f_diversity)}</span> <span style="color:var(--muted)">(${fmtN(d.channels ?? 0)} bağımsız kanal — 1 kanal spam zaten reddedilir)</span>` +
        (d.ngram ? ` · <b>özgün öbek</b> <span class="mono">×1.25</span> <span style="color:var(--muted)">(çok kelimeli = daha spesifik konu)</span>` : "") +
        `</div>`;
    }
    html += `<div class="panel" style="margin:12px 0 0; border-left:3px solid ${i === 0 ? "var(--err)" : "var(--border2)"}">` +
      `<div class="subtitle" style="margin-top:0">${i === 0 ? "🔥" : "🎯"} #${i + 1} ${esc(cl.term)} ` +
      `<span style="text-transform:none; font-weight:400">· n=${fmtN(cl.n)} (taze ${fmtN(cl.n_fresh)} + hafta ${fmtN(cl.n_week)} + ay ${fmtN(cl.n_month ?? 0)} + yıl ${fmtN(cl.n_year ?? 0)})` +
      (d ? ` · ${fmtN(d.channels ?? 0)} bağımsız kanal` : "") + `</span></div>` +
      (cl.category ? `<div class="g-info" style="margin:4px 0">⚠️ KATEGORİ kelimesi — bu bir KONU değil içerik TÜRÜ ("${esc(cl.term)} formatında video yap" diye oku, "${esc(cl.term)} hakkında" değil)</div>` : "") +
      `<div class="g-statgrid">` +
      `<div class="g-stat"><b>${(cl.heat ?? 0).toFixed(2)}</b><span>ISI skoru</span></div>` +
      `<div class="g-stat"><b>${cl.heat_mean_z ?? "?"}</b><span>ort. z (eğri üstü)</span></div>` +
      `<div class="g-stat"><b>${gmFmtN(cl.heat_vph)}</b><span>izlenme/sa (medyan)</span></div>` +
      (d ? `<div class="g-stat"><b>${Number(d.score ?? 0).toFixed(2)}</b><span>keşif skoru (5 faktör)</span></div>` : "") +
      (d ? `<div class="g-stat"><b>${fmtN(d.channels ?? 0)}</b><span>bağımsız kanal</span></div>` : "") +
      (cl.regime ? `<div class="g-stat"><b>${esc(cl.regime)}</b><span>rejim (β'dan)</span></div>` : "") +
      (cu.beta != null ? `<div class="g-stat"><b>${cu.beta.toFixed(2)}${cu.beta_se != null ? ` ±${(1.96 * cu.beta_se).toFixed(2)}` : ""}</b><span>β (Theil-Sen ±%95 CI)</span></div>` : "") +
      (dblTxt ? `<div class="g-stat"><b>${dblTxt}</b><span>×2 izlenme süresi (medyan yaş)</span></div>` : "") +
      `</div>` +
      nedenTxt +
      `<div style="margin:8px 0; font-size:13px; line-height:1.5"><b style="color:var(--err)">ŞUNU YAP:</b> <b>${esc(cl.term)}</b> ${cl.category ? "formatında" : "konusunda"} video yap — <b>${dlStr}</b>'e kadar (7 günlük momentum penceresi). ` +
      `Yayın saati önerisi (kanıt videoların yayın saatleri, dairesel ortalama): <b class="mono">${saatTxt}</b></div>` +
      (cl.flags || []).map(gmFlagChip).join("") +
      `<div style="margin:6px 0"><button class="btn small accent" data-save="${i}" style="padding:2px 10px; font-size:11px" title="Bu öneriyi TAHMİN DEFTERİ'ne yaz: kanıt videolar + eğri kaydedilir; her gün DOĞRULA ile TUTTU/TUTMADI ölçülür (1 hafta takip)">📕 Deftere Yaz — 1 hafta takip</button> ` +
      `<button class="btn small" data-ai="${i}" style="padding:2px 10px; font-size:11px" title="Bu konu kartındaki tüm ölçümleri (ISI, β, P, kanıt videolar, 5-faktörlü skor) 🤖 AI sekmesine bağlam olarak yükle ve AI'a yorumlat — algoritma ölçer, AI yorumlar">🤖 AI'a sor — yorumlat</button></div>` +
      `<div class="subtitle" style="font-size:11.5px">KANIT VİDEOLAR — "bunlar tutmuş → içeriğini çek, taklit et"</div>` +
      (cl.evidence || []).map(v => {
        const p = v.p_top10 != null ? `%${Math.round(v.p_top10 * 100)}` : "—";
        const saat = v.publish_epoch
          ? new Date(v.publish_epoch * 1000).toLocaleString("tr-TR", { day: "numeric", month: "short", hour: "2-digit", minute: "2-digit" })
          : "?";
        const wl = v.wilson_lb != null ? ` · ❤ Wilson %${(v.wilson_lb * 100).toFixed(2)}` : "";
        return `<div class="g-mrow" data-u="${esc(v.url)}" style="cursor:pointer; flex-wrap:wrap; gap:4px">` +
          `<span class="t mono" title="skor">${(v.score || 0).toFixed(2)}</span>` +
          `<span class="x" style="flex:1; min-width:200px">${esc((v.title || "?").slice(0, 80))}</span>` +
          `<span class="mono" style="color:var(--muted); font-size:11.5px">${gmFmtN(v.views)} izlenme · ${gmAge(v.age_h)} · z=${v.z ?? "?"} · P=${p} · ${saat}${wl}</span>` +
          (v.flags || []).map(gmFlagChip).join("") +
          `<button class="btn small accent" data-open="${esc(v.id)}" style="padding:2px 10px; font-size:11px">🎬 Stüdyoda aç</button>` +
          `</div>`;
      }).join("") +
      `</div>`;
  });
  html += `<div class="g-info" style="margin-top:10px">Dürüstlük: ISI sıralaması ölçüden türer (ort. z + log izlenme/sa); P(top %10) kalibre olasılıktır — garanti değil; AZ_KANIT kümesinde P yazılmaz. 📕 Deftere Yaz → 1 hafta boyunca her gün DOĞRULA ile TUTTU/TUTMADI ölçülür. Kanıt satırına tıkla → YouTube'da aç · 🎬 Stüdyoda aç → GODMOD stüdyoda transkript + künye + yorumlar otomatik çekilir (taklit malzemesi).</div>`;
  body.innerHTML = html;
  body.querySelectorAll(".g-mrow[data-u]").forEach(el => {
    el.onclick = (ev) => {
      const b = ev.target.closest("button[data-open]");
      if (b) {
        $("#g-input").value = b.dataset.open;
        gLoad(b.dataset.open);
        gShowTab("tr");
        toast("stüdyo yükleniyor — transkript + künye otomatik çekilir", "ok");
        return;
      }
      window.open(el.dataset.u, "_blank");
    };
  });
  body.querySelectorAll("button[data-save]").forEach(b => b.onclick = () => gmDefterSave(+b.dataset.save));
  body.querySelectorAll("button[data-ai]").forEach(b => b.onclick = () => gmAiFromKesif(+b.dataset.ai));
  toast(`keşif hazır: ${r.clusters_n} konu — eylem planı çizildi ✓`, "ok");
}

/* ---- v1.6.3: TAHMİN DEFTERİ — "1 hafta her gün doğrula" altyapısı ---- */
function gmVerdictChip(v) {
  const M = {
    TUTTU_UST: ["#2ecc71", "TUTTU ↑"], TUTTU: ["#2ecc71", "TUTTU"],
    COGUNLUK_TUTTU: ["#2ecc71", "ÇOĞUNLUK TUTTU"], KISMEN: ["#f1c40f", "KISMEN"],
    TUTMADI: ["#e74c3c", "TUTMADI"], ERKEN: ["#3498db", "ERKEN"],
    OLCUM_YOK: ["#888", "ÖLÇÜM YOK"], BEKLEME: ["#888", "BEKLEME"],
    SICAK: ["#e74c3c", "SICAK 🔥"], ILIK: ["#f39c12", "ILIK"],
    SOGUK: ["#3498db", "SOĞUK"], AZ_VERI: ["#888", "AZ VERİ"],
  };
  const c = M[v] || ["#888", v || "?"];
  return `<span class="g-verdict" style="background:${c[0]}1a; color:${c[0]}; border:1px solid ${c[0]}55">${c[1]}</span>`;
}
async function gmDefterSave(i) {
  if (!GMD.last || !GMD.last.clusters || !GMD.last.clusters[i]) { toast("önce KEŞİF çalıştır", "err"); return; }
  const cl = GMD.last.clusters[i];
  if (!cl.curve || cl.curve.beta == null) { toast("AZ_KANIT küme (β yok) — deftere yazılamaz, uydurma yok", "err"); return; }
  const r = await api("/api/godmod/ledger/save", {
    record: {
      term: cl.term, category: !!cl.category,
      heat: cl.heat, heat_mean_z: cl.heat_mean_z, heat_vph: cl.heat_vph,
      regime: cl.regime || "",
      curve: cl.curve, evidence: cl.evidence || [],
    },
    deadline_epoch: GMD.last.deadline_epoch,
  });
  if (!r.ok) { toast("deftere yazılamadı: " + (r.error || "?"), "err"); return; }
  toast(`deftere yazıldı ✓ (${r.id}) — 📕 TAHMİN DEFTERİ'nden her gün DOĞRULA`, "ok");
  gmDefterView();
}
async function gmDefterView() {
  const body = $("#g-gm-body");
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> defter okunuyor…</div>`;
  const r = await api("/api/godmod/ledger/list", {});
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "hata")}</div>`; return; }
  const recs = r.records || [];
  if (!recs.length) {
    body.innerHTML = `<div class="g-anwait">defter boş — 🔎 KEŞİF çalıştır → karttaki "📕 Deftere Yaz" ile tahmini kaydet; sonra her gün DOĞRULA (TUTTU/TUTMADI)</div>`;
    return;
  }
  let html = `<div class="panel"><div class="subtitle" style="margin-top:0">📕 TAHMİN DEFTERİ — ${recs.length} tahmin · her gün DOĞRULA → TUTTU/TUTMADI (şeffaf oran: beklenen=10^(logC+β·logt+zσ))</div></div>`;
  recs.slice().reverse().forEach(rec => {
    const created = rec.created ? new Date(rec.created * 1000).toLocaleDateString("tr-TR", { day: "numeric", month: "short" }) : "?";
    const dl = rec.deadline ? new Date(rec.deadline * 1000).toLocaleDateString("tr-TR", { day: "numeric", month: "short" }) : "?";
    const lastChk = rec.last_check ? new Date(rec.last_check * 1000).toLocaleString("tr-TR", { day: "numeric", month: "short", hour: "2-digit", minute: "2-digit" }) : "henüz doğrulanmadı";
    const lastTopic = (rec.topic_checks || [])[rec.topic_checks ? rec.topic_checks.length - 1 : 0];
    const cu = rec.curve || {};
    html += `<div class="panel" style="margin:12px 0 0; border-left:3px solid var(--border2)">` +
      `<div class="subtitle" style="margin-top:0">${esc(rec.term)} ${rec.category ? "<span style='text-transform:none;font-weight:400'>(kategori)</span>" : ""} · ${created} → <b>${dl}</b> · son denetim: ${lastChk}</div>` +
      `<div class="g-statgrid">` +
      (rec.status ? `<div class="g-stat">${gmVerdictChip(rec.status)}</div>` : gmVerdictChip("BEKLEME")) +
      (cu.beta != null ? `<div class="g-stat"><b>${cu.beta.toFixed(2)}${cu.beta_se != null ? ` ±${(1.96 * cu.beta_se).toFixed(2)}` : ""}</b><span>β ±%95 CI</span></div>` : "") +
      (rec.hit_n != null ? `<div class="g-stat"><b>${rec.hit_n}/${(rec.hit_n || 0) + (rec.partial_n || 0) + (rec.miss_n || 0)}</b><span>kanıt TUTTU${rec.early_n ? ` · ${rec.early_n} erken` : ""}</span></div>` : "") +
      (lastTopic ? `<div class="g-stat">${gmVerdictChip(lastTopic.verdict)}<span>konu (yeni videolar ort. z=${lastTopic.mean_z_new})</span></div>` : "") +
      `</div>` +
      ((rec.evidence || []).map(v => {
        const p = v.p_top10 != null ? `%${Math.round(v.p_top10 * 100)}` : "—";
        const l = v.last;
        const lastTxt = l
          ? `${gmFmtN(l.views)} izlenme · beklenen ${gmFmtN(l.expected)} · oran ${(l.ratio ?? "?")}× ${gmVerdictChip(l.verdict)}`
          : `kayıt: ${gmFmtN(v.views0)} izlenme · 7g beklenti ${gmFmtN(v.expected_7d)} [${gmFmtN(v.ci_lo)} – ${gmFmtN(v.ci_hi)}]`;
        return `<div class="g-mrow" style="flex-wrap:wrap; gap:4px">` +
          `<span class="x" style="flex:1; min-width:180px">${esc((v.title || v.id).slice(0, 64))}</span>` +
          `<span class="mono" style="color:var(--muted); font-size:11.5px">P=${p} · ${lastTxt}</span></div>`;
      }).join("")) +
      `<div style="margin:6px 0; display:flex; gap:8px">` +
      `<button class="btn small accent" data-verify="${esc(rec.id)}">🔍 DOĞRULA — bugünü ölç</button>` +
      `<button class="btn small danger" data-del="${esc(rec.id)}">🗑</button></div>` +
      `</div>`;
  });
  html += `<div class="g-info" style="margin-top:10px">Ölçüm kuralı (şeffaf): video kendi eğri tayfında kalıyor mu? oran ≥ 1.0 → TUTTU↑ · oran ≥ 10^(−σ) → TUTTU · oran ≥ 10^(−2σ) → KISMEN · altı → TUTMADI. Konu denetimi: aynı konu yeniden taranır, yeni videoların eski eğriye göre ort. z'si → SICAK/ILIK/SOĞUK.</div>`;
  body.innerHTML = html;
  body.querySelectorAll("button[data-verify]").forEach(b => b.onclick = () => gmDefterVerify(b.dataset.verify));
  body.querySelectorAll("button[data-del]").forEach(b => b.onclick = async () => {
    await api("/api/godmod/ledger/del", { id: b.dataset.del });
    gmDefterView();
  });
}
async function gmDefterVerify(id) {
  const body = $("#g-gm-body");
  const st = $("#g-gm-defter-state");
  st.hidden = false;
  st.textContent = "kanıt videolar yeniden ölçülüyor (ağ)…";
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> DOĞRULA: kanıt videoların bugünkü izlenmeleri yeniden ölçülüyor + konu yeniden taranıyor…</div>`;
  const r = await api("/api/godmod/ledger/verify", { id });
  st.hidden = true;
  if (!r.ok) { toast("doğrulama hatası: " + (r.error || "?"), "err"); gmDefterView(); return; }
  const rec = r.record || {};
  const hits = rec.hit_n || 0, judged = hits + (rec.partial_n || 0) + (rec.miss_n || 0);
  toast(`DOĞRULANDI: ${rec.status} — ${hits}/${judged} kanıt tuttu`, judged && hits * 2 >= judged ? "ok" : "err");
  gmDefterView();
}

/* ---- v1.6.3: MOTOR SAĞLAMASI — sentetik öz-test (deterministik) ---- */
async function gmSelftestView() {
  const body = $("#g-gm-body");
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> motor sağlaması çalışıyor (sentetik zemin: bilinen gerçek)…</div>`;
  const r = await api("/api/godmod/selftest", {});
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "hata")}</div>`; return; }
  let html = `<div class="panel"><div class="subtitle" style="margin-top:0">🔬 MOTOR SAĞLAMASI — ENGINE v${esc(r.engine_version || "?")} · <b style="color:${r.passed === r.total ? "#2ecc71" : "#e74c3c"}">${r.passed}/${r.total} GEÇTİ</b> · ağ yok, deterministik (her çalıştırmada aynı)</div></div>`;
  (r.checks || []).forEach(c => {
    html += `<div class="g-mrow" style="flex-wrap:wrap; gap:4px">` +
      `<span class="t mono" style="color:${c.ok ? "#2ecc71" : "#e74c3c"}; min-width:52px">${c.ok ? "✓ PASS" : "✗ FAIL"}</span>` +
      `<span class="x" style="flex:1; min-width:220px">${esc(c.name)}</span>` +
      (c.detail ? `<span class="mono" style="color:var(--muted); font-size:11.5px">${esc(c.detail)}</span>` : "") +
      `</div>`;
  });
  html += `<div class="g-info" style="margin-top:10px">Bu test BİLİNEN GERÇEĞİ olan sentetik veri üretir (β, C, σ, gizli kalite) ve motorun bunları geri kazanmasını denetler: eğri uydurma (Theil-Sen), olasılık kalibrasyonu (P(top%10)), jackknife güven aralığı, Wilson alt sınır, dairesel yayın saati, katlanma süresi, keşif kümeleme. Sıfır ağ — istediğin zaman tekrar çalıştır, aynı sonucu verir.</div>`;
  body.innerHTML = html;
  toast(`motor sağlaması: ${r.passed}/${r.total} geçti${r.passed === r.total ? " ✓" : " — HATA VAR"}`, r.passed === r.total ? "ok" : "err");
}

/* ---- düğmeler + klavye ---- */
if ($("#g-gm-scan")) {
  $("#g-gm-scan").onclick = gmScanStart;
  $("#g-gm-stop").onclick = gmScanStop;
  $("#g-gm-an").onclick = gmAnalyze;
  $("#g-gm-vel").onclick = gmVelocity;
  $("#g-gm-rl").onclick = async () => { await gmRefreshFiles(); toast("snapshot listesi tazelendi", "ok"); };
  gmRefreshFiles();
  dlog("cfg", "GODMOD ENGINE v1.6.0 motor sekmesi hazır");
}
if ($("#g-gm-disc")) {
  $("#g-gm-disc").onclick = gmDiscoverStart;
  $("#g-gm-disc-stop").onclick = gmDiscoverStop;
  dlog("cfg", "GODMOD ENGINE v1.6.2 KEŞİF hazır (konu yazmadan trend bulma)");
}
if ($("#g-gm-selftest")) {
  $("#g-gm-selftest").onclick = gmSelftestView;
  dlog("cfg", "GODMOD ENGINE v1.6.3 MOTOR SAĞLAMASI hazır (sentetik öz-test)");
}
if ($("#g-gm-defter")) {
  $("#g-gm-defter").onclick = gmDefterView;
  dlog("cfg", "GODMOD ENGINE v1.6.3 TAHMİN DEFTERİ hazır (1 hafta günlük doğrulama)");
}

/* ================================================================
   v1.8.0 🏷️ ETİKET MOTORU — kullanıcı isteği: "aramadaki en iyi
   videoların etiketlerine bak, değerli etiketleri bul, videoda kullan"
   + "youtubede anlık olarak hangi etiketler popüler"
   Kipler: KONU (arama → en iyi N video) | CANLI (trend listesi)
   DEĞER = kullanım% × log10(10+medyan hız) × çeşitlilik (şeffaf)
   ================================================================ */
const TAG = { job: null, timer: null, since: 0, last: null };
const GM_AI_CTX = { motor: null };   // 🤖 AI bağlamları (son ölçümler)

async function gmTagStart() {
  const mode = $("#g-tag-mode").value;
  const q = ($("#g-tag-q").value || "").trim();
  if (mode === "topic" && !q) { toast("konu yaz (ör. minecraft) ya da CANLI kip seç", "err"); return; }
  const r = await api("/api/job/start", {
    type: "tag_scan",
    mode,
    query: q,
    target: Math.max(10, Math.min(500, parseInt($("#g-tag-n").value) || 100)),
    sort: $("#g-tag-sort").value,
    window: $("#g-tag-win").value,
    lang: $("#g-tag-lang").value,
  });
  if (!r.ok) { toast("etiket işi başlamadı: " + (r.error || "?"), "err"); return; }
  TAG.job = r.id; TAG.since = 0; TAG.timer && clearInterval(TAG.timer);
  $("#g-tag-stop").hidden = false;
  $("#g-tag-state").hidden = false;
  $("#g-tag-state").textContent = "etiketler çekiliyor…";
  $("#g-tag-body").innerHTML = `<div class="g-anwait"><span class="pulse"></span> ${mode === "trending" ? "trend listesindeki" : "aramadaki"} videoların GERÇEK etiketleri (player) çekiliyor — arka planda, bu sırada diğer her şeyi kullanabilirsin…</div>`;
  TAG.timer = setInterval(gmTagPoll, 1500);
  gmTagPoll();
}
async function gmTagPoll() {
  if (!TAG.job) return;
  let s; try { s = await api(`/api/job/status?id=${encodeURIComponent(TAG.job)}&since=${TAG.since}&limit=900`); } catch { return; }
  if (!s.ok) { clearInterval(TAG.timer); TAG.job = null; gmTagEnd(); return; }
  TAG.since += (s.tail && s.tail.returned) || 0;
  const m = s.meta || {}, c = m.counters || {};
  $("#g-tag-state").textContent = `${m.statusText || "etiketler çekiliyor…"} · ${fmtN(c.total || 0)}/${fmtN(c.target || 0)}`;
  if (m.state !== "running" && m.state !== "paused") {
    clearInterval(TAG.timer);
    const jid = TAG.job; TAG.job = null;
    gmTagEnd();
    if (m.state === "done") gmTagRender(jid);
    else if (m.state === "error") {
      $("#g-tag-body").innerHTML = `<div class="g-anwait">${esc(m.error || "etiket taraması hata verdi")}</div>`;
      toast("etiket taraması hatası: " + (m.error || "?"), "err");
    } else toast("etiket taraması durdu: " + m.state, "err");
  }
}
function gmTagEnd() {
  $("#g-tag-stop").hidden = true;
  $("#g-tag-state").hidden = true;
}
async function gmTagStop() {
  if (!TAG.job) return;
  await api("/api/job/control", { id: TAG.job, action: "stop" });
}
function gmTagFlag(f) {
  if (f === 1) return `<span class="g-verdict" style="background:#3498db1a; color:#3498db; border:1px solid #3498db55">YAYGIN</span>`;
  if (f === 2) return `<span class="g-verdict" style="background:#2ecc711a; color:#2ecc71; border:1px solid #2ecc7155">NİŞ ↑</span>`;
  if (f === 3) return `<span class="g-verdict" style="background:#8881a; color:#888; border:1px solid #88888855">ZAYIF</span>`;
  return "";
}
async function gmTagRender(jobId) {
  const body = $("#g-tag-body");
  body.innerHTML = `<div class="g-anwait"><span class="pulse"></span> etiket DEĞER analizi…</div>`;
  const r = await api("/api/tags/analyze", { job: jobId });
  if (!r.ok) { body.innerHTML = `<div class="g-anwait">${esc(r.error || "hata")}</div>`; return; }
  TAG.last = r;   // 🤖 AI bağlamı (son etiket analizi)
  const tags = r.tags || [];
  if (!tags.length) { body.innerHTML = `<div class="g-anwait">etiket çıkarılamadı — videolarda etiket yok (özel/kapalı) ya da arama boş döndü</div>`; return; }
  let html = `<div class="g-statgrid">` +
    `<div class="g-stat"><b>${fmtN(r.n_videos)}</b><span>video tarandı</span></div>` +
    `<div class="g-stat"><b>${fmtN(r.n_tagged)}</b><span>etiketli video</span></div>` +
    `<div class="g-stat"><b>${fmtN(r.n_tags)}</b><span>tekil etiket</span></div>` +
    `<div class="g-stat"><b>${gmFmtN(r.gen_median_vpd)}</b><span>genel medyan izlenme/gün</span></div></div>`;
  if (r.n_tagged < 10) html += `<div class="g-info" style="margin:6px 0">⚠️ AZ KANIT: yalnız ${fmtN(r.n_tagged)} videoda etiket bulundu — sonuçlar kırılgan, daha çok video çek (video sayısını artır) ya da CANLI kipi dene.</div>`;
  if (r.n_no_tags > 0) html += `<div class="g-info" style="margin:6px 0">ℹ️ ${fmtN(r.n_no_tags)} videoda etiket okunamadı (özel yaş kısıtı / player engeli) — bunlar kullanım yüzdesine KATILMAZ (uydurma yok).</div>`;
  html += `<div style="margin:10px 0; display:flex; gap:8px; flex-wrap:wrap">` +
    `<button class="btn small accent" id="g-tag-copy" title="DEĞER sırasına göre ilk 20 etiketi virgüllü liste olarak kopyala — video yüklerken etiket kutusuna yapıştır">📋 Tavsiye listeyi kopyala (top 20)</button>` +
    `<button class="btn small" id="g-tag-ai" title="bu ölçümleri (kullanım%, medyan hız, çeşitlilik, DEĞER sıralaması) 🤖 AI sekmesine bağlam olarak yükle — algoritma ölçer, AI yorumlar">🤖 AI ile yorumla</button></div>`;
  html += `<div class="subtitle" style="font-size:11.5px">DEĞER sırası — kullanım% × log10(10+medyan hız) × çeşitlilik · YAYGIN ≥%60 kullanım · NİŞ %10-60 VE hız ≥ genel medyan · ZAYIF <%5</div>`;
  for (const t of tags) {
    const kanit = (t.kanit || []).slice(0, 2);
    html += `<div class="g-mrow" style="flex-wrap:wrap; gap:4px">` +
      `<span class="t mono" title="DEĞER skoru">${(t.deger_pct ?? 0)}</span>` +
      `<span class="x" style="min-width:150px"><b>${esc(t.tag)}</b></span>` +
      gmTagFlag(t.flag) +
      `<span class="mono" style="color:var(--muted); font-size:11.5px; flex:1; min-width:220px">%${t.kullan} (${fmtN(t.k)} video) · medyan ${gmFmtN(t.med_hiz)} izlenme/gün · ${fmtN(t.kanal)} kanal (çeşitlilik ${t.cesitlilik})</span>` +
      kanit.map(k => `<span class="g-mrow" data-u="https://www.youtube.com/watch?v=${esc(k.id)}" style="border:none; padding:0; cursor:pointer; max-width:260px; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; font-size:11px; color:var(--muted)" title="${esc(k.title)} — ${gmFmtN(k.views)} izlenme">🎬 ${esc((k.title || "?").slice(0, 34))}</span>`).join("") +
      `</div>`;
  }
  html += `<div class="g-info" style="margin-top:10px">Dürüst not: YouTube'da etiketler keşfetmede KÜÇÜK rol oynar (başlık/açıklama/kapak baskın) — bu motor 'bu konunun en iyi videoları HANGİ etiketleri taşıyor' sorusunu ölçer: YAYGIN = standart (koymamak eksi puan), NİŞ ↑ = az kullanılan ama hızlı (fırsat), ZAYIF = gürültü. En iyi 3-5 YAYGIN + 5-10 NİŞ karışımı mantıklı bir başlangıçtır.</div>`;
  body.innerHTML = html;
  const cp = () => {
    const list = (r.copy_list || []).join(", ");
    navigator.clipboard.writeText(list).then(
      () => toast(`kopyalandı ✓ (${(r.copy_list || []).length} etiket)`, "ok"),
      () => toast("pano izni yok — elle seç kopyala", "err"));
  };
  if ($("#g-tag-copy")) $("#g-tag-copy").onclick = cp;
  if ($("#g-tag-ai")) $("#g-tag-ai").onclick = () => gmAiRun("etiket", "Bu konudaki en iyi videoların etiket ölçümlerine bak: hangi etiketleri kullanmalıyım, hangileri gereksiz? YAYGIN/NİŞ/ZAYIF ayrımını yorumla ve videom için somut bir etiket listesi öner.");
  body.querySelectorAll("span[data-u]").forEach(el => el.onclick = () => window.open(el.dataset.u, "_blank"));
  toast(`etiket analizi hazır ✓ ${fmtN(r.n_tags)} tekil etiket`, "ok");
}

/* ================================================================
   v1.8.0 🤖 AI ANALİZ — kullanıcı isteği: "ai ile analiz eden skill
   yap — algoritma ölçer, ai yorumlar" (kripto bot mantığı)
   OpenAI-uyumlu uç: Z.ai GLM (varsayılan) / OpenAI / özel uç.
   (v1.8.1: Ollama seçeneği KALDIRILDI — kullanıcı isteği: 'onun PC'si
   yok, AI bulutta; SEN kodla, AI bağlanacak, takılacak işte'.)
   Anahtar YERELDE (server tarafında) kalır — tarayıcıya asla dönmez.
   ================================================================ */
const GM_AI_PRESETS = {
  zai:     { url: "https://api.z.ai/api/paas/v4/chat/completions", model: "glm-4.6", key: "" },
  openai:  { url: "https://api.openai.com/v1/chat/completions",    model: "gpt-4o-mini", key: "" },
  custom:  { url: "", model: "", key: "" },
};
const GM_AI_SYSTEM = "Sen bir YouTube strateji analistisin. Sana verilen veriler, sıfır-AI şeffaf matematik motorundan (Theil-Sen eğri, z-skor, Bayes kalibrasyonlu P(top %10), medyan hız, etiket DEĞER skoru) geliyor. KURALLAR: (1) YALNIZ verideki sayıları kullan; veride olmayan şeyi uydurma; eksikse 'veri yetersiz' de. (2) Sayıları aktarırken değiştirme; yorumunu ayrıca ekle. (3) Önerileri SOMUT ver: konu, video açısı, başlık önerisi, yayın saati, etiket listesi. (4) Belirsizlik varsa açıkça söyle, yanlış güven verme. (5) Kısa ve madde madde yaz; '-' işareti kullan; markdown başlığı/bold işareti kullanma; düz metin yaz. Türkçe cevap ver.";

function gmAiCtxKesif() {
  const r = GMD.last;
  if (!r || !r.clusters || !r.clusters.length) return null;
  return {
    kaynak: "GODMOD KEŞİF v2 (sıfır-AI trend keşfi)",
    olcum: { taze_video: r.rows, kesfedilen_konu: r.clusters_n, son_tarih_gun: 7 },
    konular: r.clusters.slice(0, 8).map((cl, i) => ({
      sira: i + 1, konu: cl.term, isi_skoru: cl.heat, video_sayisi: cl.n,
      bagimsiz_kanal: (cl.disc || {}).channels ?? null,
      egri_beta: (cl.curve || {}).beta ?? null, katlanma_saati: cl.doubling_hours ?? null,
      keşif_skoru: (cl.disc || {}).score ?? null,
      en_iyi_P_top10: (cl.recommend || []).filter(x => x.p_top10 != null).slice(0, 2).map(x => x.p_top10),
      kanit_videolar: (cl.evidence || []).slice(0, 3).map(v => ({ izlenme: v.views, yas_saat: v.age_h, z: v.z ?? null, baslik: (v.title || "").slice(0, 70) })),
    })),
  };
}
function gmAiCtxTags() {
  const r = TAG.last;
  if (!r || !r.tags || !r.tags.length) return null;
  return {
    kaynak: "ETİKET MOTORU (gerçek player keywords ölçümü)",
    olcum: { video: r.n_videos, etiketli_video: r.n_tagged, tekil_etiket: r.n_tags, genel_medyan_izlenme_gun: r.gen_median_vpd },
    degerli_etiketler: r.tags.slice(0, 20).map(t => ({
      etiket: t.tag, deger_skoru: t.deger, kullanım_yuzdesi: t.kullan,
      medyan_izlenme_gun: t.med_hiz, kanal_cesitliligi: t.cesitlilik,
      bayrak: t.flag === 1 ? "YAYGIN" : t.flag === 2 ? "NIS" : t.flag === 3 ? "ZAYIF" : "notr",
    })),
  };
}
function gmAiCtxMotor() {
  const r = GM_AI_CTX.motor;
  if (!r || !r.clusters) return null;
  return {
    kaynak: "GODMOD MOTOR ANALİZİ (küme eğrileri)",
    olcum: { video: r.rows, kume: r.clusters_n },
    kumeler: (r.clusters || []).slice(0, 8).map(cl => ({
      kume: cl.cluster, video: cl.n,
      egri: cl.curve ? { beta: cl.curve.beta, logC: cl.curve.logC, sigma: cl.curve.sigma } : null,
      en_iyi_oneriler: (cl.recommend || []).slice(0, 3).map(x => ({ skor: x.score, baslik: (x.title || "").slice(0, 70), izlenme: x.views, z: x.z ?? null, p_top10: x.p_top10 ?? null, bayraklar: x.flags || [] })),
    })),
  };
}
function gmAiContext(src) {
  if (src === "kesif") return { ad: "KEŞİF", ctx: gmAiCtxKesif() };
  if (src === "etiket") return { ad: "ETİKET", ctx: gmAiCtxTags() };
  if (src === "motor") return { ad: "MOTOR", ctx: gmAiCtxMotor() };
  return { ad: null, ctx: null };
}
async function gmAiRun(srcOverride, qOverride) {
  const src = srcOverride || $("#g-ai-src").value;
  const q = (qOverride != null ? qOverride : ($("#g-ai-q").value || "").trim());
  const st = $("#g-ai-state");
  const out = $("#g-ai-out");
  if (!q) { toast("soru yaz (ör: hangi konuda video çekmeliyim?)", "err"); return; }
  const { ad, ctx } = gmAiContext(src);
  let user = q;
  if (ctx) user += `\n\n--- ÖLÇÜM VERİSİ (${ad} — sıfır-AI motor çıktısı, JSON) ---\n` + JSON.stringify(ctx);
  st.hidden = false;
  st.textContent = "AI düşünüyor… (uzun sürebilir)";
  out.innerHTML = `<div class="g-anwait"><span class="pulse"></span> 🤖 AI düşünüyor… (model uzun düşünebilir — pencereyi kapatma, arka planda sürer)</div>`;
  const r = await api("/api/ai/analyze", { user, system: GM_AI_SYSTEM });
  st.hidden = true;
  if (!r.ok) {
    out.innerHTML = `<div class="g-anwait" style="color:var(--err)">❌ ${esc(r.error || "AI hatası")}</div>` +
      `<div class="g-info">Kontrol listesi: uç adresi doğru mu? model adı geçerli mi? anahtar kayıtlı mı? (Z.ai: https://api.z.ai/api/paas/v4/chat/completions · glm-4.6 · anahtar Z.ai/OpenAI'de zorunlu)</div>`;
    toast("AI hatası — ayrıntı AI sekmesinde", "err");
    return;
  }
  out.innerHTML = `<div class="g-ai-out">${esc(r.content || "")}</div>` +
    `<div class="g-info" style="margin-top:8px">model: <b>${esc(r.model || "?")}</b> · ${((r.ms || 0) / 1000).toFixed(1)} sn${ad ? ` · bağlam: ${ad} ölçümleri eklendi` : ""} · AI YORUMDUR — sayılar motordan, karar insandan</div>`;
  toast(`AI cevabı hazır ✓ (${((r.ms || 0) / 1000).toFixed(1)} sn)`, "ok");
}
async function gmAiFromKesif(i) {
  // keşif kartındaki "🤖 AI'a sor" → AI sekmesi + bağlam + otomatik soru
  gShowTab("ai");
  $("#g-ai-src").value = "kesif";
  const cl = GMD.last && GMD.last.clusters && GMD.last.clusters[i];
  $("#g-ai-q").value = `"${cl ? cl.term : "?"}" konusu için stratejik plan: bu konuda hangi açıyla video çekmeliyim, başlık nasıl olmalı, hangi saatte yayınlamalıyım? Ölçümlere (ISI, β eğrisi, P, kanıt videolar) dayan ve eksik veriyi belirt.`;
  toast("AI sekmesi hazır — 🤖 AI'a Sor düğmesine bas", "ok");
}
async function gmAiSave() {
  const body = { ai_url: $("#g-ai-url").value.trim(), ai_model: $("#g-ai-model").value.trim() };
  const k = $("#g-ai-key").value.trim();
  if (k) body.ai_key = k;          // boşsa kayıtlı anahtar DOKUNULMAZ
  const r = await api("/api/settings", body);
  if (!r.ok) { toast("ayar kaydedilemedi", "err"); return; }
  $("#g-ai-key").value = "";       // anahtar bir daha gösterilmez
  gmAiCfgInfo(r.settings || {});
  toast("AI ayarları kaydedildi ✓ (anahtar yerelde, panel_jobs/panel_settings.json)", "ok");
}
async function gmAiKeyClear() {
  const r = await api("/api/settings", { ai_key: "__clear__" });
  if (!r.ok) { toast("anahtar silinemedi", "err"); return; }
  gmAiCfgInfo(r.settings || {});
  toast("kaydedilmiş AI anahtarı silindi", "ok");
}
async function gmAiTest() {
  const st = $("#g-ai-state");
  // önce (yazılmışsa) kaydet — test kayıtlı ayarlarla yapılır
  if ($("#g-ai-url").value.trim() || $("#g-ai-model").value.trim() || $("#g-ai-key").value.trim()) await gmAiSave();
  st.hidden = false; st.textContent = "bağlantı test ediliyor…";
  const r = await api("/api/ai/analyze", { user: "Bağlantı testi. Yalnız şu kelimeyi yaz: TAMAM" });
  st.hidden = true;
  if (!r.ok) { toast("AI testi BAŞARISIZ: " + (r.error || "?").slice(0, 80), "err"); return; }
  toast(`AI bağlantısı TAMAM ✓ ${esc(r.model || "")} · ${((r.ms || 0) / 1000).toFixed(1)} sn`, "ok");
}
function gmAiCfgInfo(s) {
  const info = $("#g-ai-cfginfo");
  if (!info) return;
  const keyTxt = s.ai_key_set ? `anahtar kayıtlı (${s.ai_key_masked})` : "anahtar YOK";
  info.innerHTML = `— ALGORİTMA ölçer (sıfır AI motoru), AI yorumlar. Anahtar YERELDE kalır; AI kapalıysa panelin hiçbir ölçümü bozulmaz.<br>uç: <b class="mono">${esc(s.ai_url || "—")}</b> · model: <b class="mono">${esc(s.ai_model || "—")}</b> · ${esc(keyTxt)}`;
}
async function gmAiInit() {
  // hazır sağlayıcı seçimi → boşlukları doldur (elle değiştirilebilir)
  $("#g-ai-preset").onchange = () => {
    const p = GM_AI_PRESETS[$("#g-ai-preset").value];
    if (!p) return;
    $("#g-ai-url").value = p.url;
    $("#g-ai-model").value = p.model;
  };
  $("#g-ai-save").onclick = gmAiSave;
  $("#g-ai-test").onclick = gmAiTest;
  $("#g-ai-keyclear").onclick = gmAiKeyClear;
  $("#g-ai-run").onclick = () => gmAiRun();
  // kayıtlı ayarları yükle (anahtar maskeli gelir — tam metin ASLA)
  try {
    const h = await api("/api/hello");
    if (h.ok && h.settings) {
      if (h.settings.ai_url) $("#g-ai-url").value = h.settings.ai_url;
      if (h.settings.ai_model) $("#g-ai-model").value = h.settings.ai_model;
      gmAiCfgInfo(h.settings);
    }
  } catch {}
  dlog("cfg", "GODMOD v1.8.0 🤖 AI ANALİZ hazır (OpenAI-uyumlu uç — algoritma ölçer, AI yorumlar)");
}

/* ---- v1.8.0 düğme bağlantıları ---- */
if ($("#g-tag-start")) {
  $("#g-tag-start").onclick = gmTagStart;
  $("#g-tag-stop").onclick = gmTagStop;
  $("#g-tag-mode").onchange = () => {
    const trending = $("#g-tag-mode").value === "trending";
    $("#g-tag-q").disabled = trending;
    $("#g-tag-sort").disabled = trending;
    $("#g-tag-win").disabled = trending;
    $("#g-tag-q").style.opacity = trending ? 0.4 : 1;
    $("#g-tag-body").innerHTML = trending
      ? `<div class="g-anwait">🔥 CANLI kip: bölge ayarına göre ŞU AN trend listesindeki videoların etiketleri çekilir (arama/sıralama geçersiz) — 🏷️ Etiketleri Çek'e bas</div>`
      : `<div class="g-anwait">konu yaz ya da CANLI seç → 🏷️ Etiketleri Çek</div>`;
  };
  dlog("cfg", "GODMOD v1.8.0 🏷️ ETİKET MOTORU hazır (gerçek player keywords + DEĞER skoru)");
}
if ($("#g-ai-run")) gmAiInit();

