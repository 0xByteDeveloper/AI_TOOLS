/* ============================================================
   GODMOD Stüdyo — v1.4.0
   Ana panelin "her şey" sekmesi: 10 lab deneyi tek sekmede.
   Oynatıcı + senkron transkript + sinema modu + altyazı bindirmesi
   + çift dil + AI dublaj (4 TTS motoru) + klip/kırpma + analiz
   + yorum zekası + Ctrl+K komut paleti.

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
  dub: { on: false, paused: false, played: new Set(), cache: new Map(), audio: null, fetching: new Set(), lastSpoken: -1 },
  cfg: gStore.get("cfg", {
    engine: "browser", dubLang: "tr", rate: 1, pitch: 1, dvol: 100, off: 0, autofit: true,
    browserVoice: "", edgeVoice: "", elevenKey: "", elevenVoice: "", hfToken: "", hfModel: "hexgrad/Kokoro-82M",
    ccOn: false, ccSize: 22, ccPos: "poslow", ccBg: 0.62, karaoke: true,
    quality: "auto", vol: 100,
  }),
};
function gSaveCfg() { gStore.set("cfg", G.cfg); }

/* ---------------------------------------------------------------- oynatıcı (YouTube iframe API) */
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
function gMakePlayer(videoId) {
  return new Promise(async (resolve, reject) => {
    let YT;
    try { YT = await gYtApi(); }
    catch (e) {
      $("#g-pwrap").classList.add("g-offline");
      toast("oynatıcı yüklenemedi — transkript/analiz/dublaj-metni yine çalışır", "err");
      reject(e); return;
    }
    let resolved = false;
    const give = (x) => { if (!resolved) { resolved = true; resolve(x); } };
    const p = new YT.Player("g-player", {
      videoId,
      playerVars: { playsinline: 1, rel: 0, modestbranding: 1, cc_load_policy: 0 },
      events: {
        onReady: (ev) => {
          G.ready = true;
          try { ev.target.setVolume(G.cfg.vol); } catch {}
          G.durMs = (ev.target.getDuration() || 0) * 1000;
          if (G.timer) clearInterval(G.timer);
          G.timer = setInterval(gTick, 200);
          gUpdPlayBtn();
          give(ev.target);
        },
        onStateChange: (ev) => {
          gUpdPlayBtn();
          // video durakladıysa dublajı da duraklat / devam
          if (G.dub.on) {
            if (ev.data === 2) gDubPause(true);
            else if (ev.data === 1 && G.dub.paused) gDubPause(false);
            else if (ev.data === 0) { gDubStop(); toast("video bitti — dublaj durdu"); }
          }
        },
        onError: () => toast("oynatıcı hatası: video gömülebilir olmayabilir", "err"),
      },
    });
    setTimeout(() => give(p), 2500);   /* onReady gecikirse de akışı kilitleme */
  });
}

/* ---------------------------------------------------------------- API: transkript / künye (panel çekirdeği) */
async function gLoadTranscript(video, opts) {
  opts = opts || {};
  const body = { video, format: "json", backend: opts.backend || "auto", timeout: opts.timeout || 30 };
  if (opts.lang) body.lang = opts.lang;
  if (opts.translate) body.translate = opts.translate;
  const r = await api("/api/video/transcript", body);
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
  const r = await api("/api/video/transcript", { video, list: true, timeout: 30 });
  if (!r.ok) throw new Error(r.error_message || r.error || "altyazı listesi alınamadı");
  return r.tracks || [];
}
async function gKunye(video) {
  const r = await api("/api/video/data", { video, thumb: false });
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
  gDubStop();
  G.curIdx = -1; G.matches = []; G.matchPos = -1;
  $("#g-trlist").innerHTML = `<div class="g-anwait"><span class="pulse"></span> transkript çekiliyor…</div>`;
  $("#g-trinfo").textContent = "transkript çekiliyor…";

  /* oynatıcı */
  let playerOk = true;
  if (!G.player) {
    try { G.player = await gMakePlayer(vid); } catch { playerOk = false; }
  } else {
    try { G.player.loadVideoById(vid); G.ready = false; G.durMs = 0; }
    catch { playerOk = false; }
  }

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

  if (playerOk) toast("GODMOD hazır ⚡ — sinema modu için 🎬, palet için Ctrl+K", "ok");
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
  } catch (e) {
    G.trEvents = []; G.trLang = "";
    toast("çeviri alınamadı: " + e.message, "err");
    $("#g-trinfo").textContent = G.events.length ? `✓ ${G.events.length} parça · ${G.origLang} · çeviri yok` : "transkript yok";
  }
}

function gFillLangs(video, langSel, trSel) {
  return gListTranscripts(video).then(tracks => {
    langSel.innerHTML = `<option value="">otomatik (ilk manuel parça)</option>` + tracks.map(t =>
      `<option value="${esc(t.lang)}">${esc(t.lang)} — ${esc(t.label || t.kind)}${t.kind === "asr" ? " (otomatik)" : ""}</option>`).join("");
    trSel.innerHTML = `<option value="">çevirme (tek dil)</option>` +
      ["tr", "en", "de", "es", "fr", "ar", "ru", "az"].map(l =>
        `<option value="${l}">${({ tr: "Türkçe", en: "İngilizce", de: "Almanca", es: "İspanyolca", fr: "Fransızca", ar: "Arapça", ru: "Rusça", az: "Azerbaycanca" })[l]}</option>`).join("");
  }).catch(() => {
    langSel.innerHTML = `<option value="">otomatik</option>`;
    trSel.innerHTML = `<option value="">çevirme</option>`;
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
  if (!G.ready || !G.player || !G.player.getCurrentTime) return 0;
  return G.player.getCurrentTime() * 1000;
}
function gTick() {
  if (!G.ready) return;
  const tMs = gCurMs();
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
    if (G.dub.on && !G.dub.paused && idx >= 0) gDubSpeak(idx);
  } else if (idx >= 0 && G.cfg.karaoke) gKaraokePaint(idx, tMs);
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
function gKaraokePaint(idx, tMs) {
  const box = $("#g-ccbox");
  const e = G.events[idx];
  if (!e || +box.dataset.i !== idx) return;
  const dur = Math.max(e.dur_ms || 0, 1200);
  const frac = Math.min(1, Math.max(0, (tMs - e.start_ms) / dur));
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
  if (!G.ready) { toast("oynatıcı henüz hazır değil", "err"); return; }
  try { G.player.getPlayerState() === 1 ? G.player.pauseVideo() : G.player.playVideo(); } catch {}
}
function gNudge(sec) { if (G.ready) { try { gSeek(Math.max(0, G.player.getCurrentTime() + sec)); } catch {} } }
function gSeek(sec) {
  if (G.player && G.player.seekTo) { try { G.player.seekTo(sec, true); } catch {} }
  if (G.dub.on) { G.dub.played.clear(); gDubCancelAudio(); }   // atlamada dublajı tazele
}
function gSetRate(r) {
  $("#g-rate").value = r;
  $("#g-rate-v").textContent = r + "×";
  if (G.ready && G.player.setPlaybackRate) { try { G.player.setPlaybackRate(+r); } catch {} }
}
function gUpdPlayBtn() {
  let playing = false;
  try { playing = G.ready && G.player.getPlayerState && G.player.getPlayerState() === 1; } catch {}
  $("#g-play").textContent = playing ? "⏸ Duraklat" : "▶ Oynat";
  $("#g-state").textContent = playing ? "oynuyor" : (G.ready ? "durakladı" : "hazır");
}
$("#g-play").onclick = gTogglePlay;
$("#g-b10").onclick = () => gNudge(-10);
$("#g-b5").onclick = () => gNudge(-5);
$("#g-f5").onclick = () => gNudge(5);
$("#g-f10").onclick = () => gNudge(10);
$("#g-rate").onchange = e => gSetRate(e.target.value);
$("#g-quality").onchange = e => {
  G.cfg.quality = e.target.value; gSaveCfg();
  const q = e.target.value;
  if (q !== "auto" && G.ready && G.player.setPlaybackQuality) {
    try {
      G.player.setPlaybackQuality(q);
      toast("kalite önerisi gönderildi: " + q.toUpperCase() +
        " — YouTube kabul ederse uygular (oynatıcı boyutuna göre değişebilir)");
    } catch {}
  }
};
$("#g-vol").oninput = e => {
  G.cfg.vol = +e.target.value; gSaveCfg();
  if (G.ready) { try { G.player.setVolume(G.cfg.vol); } catch {} }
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

/* ---------------------------------------------------------------- klavye (GODMOD sayfası aktifken) */
function gPageActive() { return $("#page-godmod").classList.contains("active") || G.cinema; }
document.addEventListener("keydown", (e) => {
  /* palet her sayfada değil — sadece GODMOD'da */
  if ((e.ctrlKey || e.metaKey) && (e.key === "k" || e.key === "K")) {
    if (gPageActive()) { e.preventDefault(); gPalOpen(); }
    return;
  }
  if (!gPageActive()) return;
  if (e.altKey && e.key >= "1" && e.key <= "5") {
    e.preventDefault();
    gShowTab(["tr", "dub", "clip", "an", "cm"][+e.key - 1]);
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
const G_ENGINE_NAMES = { browser: "Tarayıcı (klasik)", edge: "Edge Nöral", eleven: "ElevenLabs", hf: "HuggingFace" };
const G_ENGINE_NOTES = {
  browser: `🔊 <b>Tarayıcı sesleri (klasik)</b> — Google/Microsoft'ın tarayıcıya gömdüğü sesler.
    <b>Ücretsiz, sınırsız, anahtar yok.</b> Kalite işletim sistemine göre değişir;
    Windows/Edge'te adında <b>“Natural”</b> geçen sesler belirgin şekilde iyidir.
    <span class="ok">Sıfır kurulum, anında çalışır — basit seslendirme için ideal.</span>`,
  edge: `🧠 <b>Edge Nöral</b> — Microsoft'un Azure sinir sesleri, tarayıcıdan <b>DOĞRDAN WebSocket</b> ile:
    <b>ÜCRETSİZ, LİMİTSİZ, API anahtarı YOK</b> (Edge'in “Yüksek Sesle Oku” servisi).
    Türkçe <b>Ahmet/Emel</b>, 140+ ülke sesi — <span class="ok">ElevenLabs'a en yakın ücretsiz kalite.</span>
    Gecikme ~0,5–1 sn; ilk cümlede biraz bekleyebilir. Bağlantı kabul edilmezse tarayıcı motoruna döner.`,
  eleven: `💎 <b>ElevenLabs</b> — piyasanın en doğal TTS'i. Ücretsiz hesapta <b>ayda ~10 dakika</b> kredi.
    elevenlabs.io → profil → <b>API Keys</b> → anahtarı yukarıya yapıştır (ses alanına voice-id;
    boş bırakırsan Rachel kullanılır). Türkçe dahil 29 dil destekler.`,
  hf: `🤗 <b>HuggingFace Inference</b> — açık dünya modelleri: <b>Kokoro-82M</b> (TTS Arena birincisi),
    MeloTTS, XTTS-v2 (ses klonlama)… Ücretsiz hesap token'ı yeter (huggingface.co → Settings → Access Tokens).
    Model adını huggingface.co'dan kopyala; model TTS görevini desteklemeli. Kalite modele göre değişir.`,
};

/* ---- Edge Nöral: DRM anahtarı (Sec-MS-GEC) + WebSocket sentezi ---- */
const G_EDGE_TOKEN = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
async function gEdgeHash() {
  let ticks = (Date.now() / 1000 + 11644473600) * 1e7;   // 1601'den 100-ns tıkları
  ticks -= ticks % 3e9;                                    // 5 dakikaya yuvarla
  const str = G_EDGE_TOKEN + Math.floor(ticks).toString();
  const buf = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(str));
  return [...new Uint8Array(buf)].map(b => b.toString(16).padStart(2, "0")).join("").toUpperCase();
}
function gEdgeTts(text, voice) {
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
  } else if (eng === "edge") {
    const want = G.cfg.dubLang;
    const sorted = G_EDGE_VOICES.slice().sort((a, b) =>
      (b[0].startsWith(want) ? 1 : 0) - (a[0].startsWith(want) ? 1 : 0));
    sel.innerHTML = sorted.map(([id, label]) => `<option value="${esc(id)}">${esc(label)}</option>`).join("");
    if (G.cfg.edgeVoice && sorted.some(v => v[0] === G.cfg.edgeVoice)) sel.value = G.cfg.edgeVoice;
    else { const m = sorted.find(v => v[0].startsWith(want)); if (m) sel.value = m[0]; }
  } else {
    sel.innerHTML = `<option value="">— motor ayırıcı alanlarında belirtilir —</option>`;
  }
}
function gEngineApply(save) {
  const eng = $("#g-engine").value;
  G.cfg.engine = eng; gSaveCfg();
  $("#g-row-eleven").hidden = eng !== "eleven";
  $("#g-row-hf").hidden = eng !== "hf";
  $("#g-row-voice").hidden = eng === "eleven" || eng === "hf";
  $("#g-engine-note").innerHTML = G_ENGINE_NOTES[eng] || "";
  gFillVoices();
  gDubState("");
}
$("#g-engine").onchange = () => gEngineApply(true);
$("#g-voice").onchange = e => {
  if (G.cfg.engine === "browser") G.cfg.browserVoice = e.target.value;
  else if (G.cfg.engine === "edge") G.cfg.edgeVoice = e.target.value;
  gSaveCfg();
};
$("#g-voice-refresh").onclick = gFillVoices;
$("#g-dub-lang").onchange = e => { G.cfg.dubLang = e.target.value; gSaveCfg(); gFillVoices(); };
if (window.speechSynthesis) speechSynthesis.onvoiceschanged = gFillVoices;

/* ---- dublaj metni: çeviri (dubLang) yoksa orijinal ---- */
async function gDubPrepare() {
  const lang = G.cfg.dubLang;
  if (!G.events.length || lang === G.origLang) { G.dubEvents = null; return; }
  if (G.trLang === lang && G.trEvents.length) { G.dubEvents = null; return; }   // transkript çevirisi zaten yüklü
  try {
    const d = await gLoadTranscript(G.vid, { lang: $("#g-lang").value || undefined, translate: lang });
    if (d.events.length === G.events.length) G.dubEvents = d.events;
    else G.dubEvents = G.events.map(e => {
      let best = null, bd = 1e12;
      for (const t of d.events) { const dd = Math.abs(t.start_ms - e.start_ms); if (dd < bd) { bd = dd; best = t; } }
      return bd < 1600 ? best : null;
    });
    toast("dublaj metni " + lang.toUpperCase() + " çevirisiyle hazırlandı ✓", "ok");
  } catch (e) {
    toast("çeviri alınamadı — orijinal dilde seslendirilecek: " + e.message, "err");
    G.dubEvents = null;
  }
}
function gDubText(i) {
  const e = G.dubEvents && G.dubEvents[i];
  if (e && e.text) return e.text;
  return gCcText(i);            // transkript çevirisi ya da orijinal
}

/* ---- seslendirme: tarayıcı ---- */
function gPickBrowserVoice() {
  const voices = (window.speechSynthesis || {}).getVoices ? speechSynthesis.getVoices() : [];
  return voices.find(v => v.name === G.cfg.browserVoice) ||
    voices.find(v => v.lang.startsWith(G.cfg.dubLang)) || null;
}
function gSpeakBrowser(i) {
  const synth = window.speechSynthesis;
  if (!synth) { toast("bu tarayıcı konuşma sentezi desteklemiyor — Edge Nöral motorunu seç", "err"); gDubStop(); return; }
  const e = G.events[i];
  const text = gDubText(i);
  let rate = G.cfg.rate;
  if (G.cfg.autofit && e && e.dur_ms > 800) {
    const estSec = text.length / 14.5;
    rate = Math.min(1.8, Math.max(0.6, rate * (estSec / (e.dur_ms / 1000))));
  }
  const u = new SpeechSynthesisUtterance(text);
  const v = gPickBrowserVoice();
  if (v) { u.voice = v; u.lang = v.lang; }
  else u.lang = ({ tr: "tr-TR", en: "en-US", de: "de-DE", es: "es-ES", fr: "fr-FR", ar: "ar-SA", ru: "ru-RU", it: "it-IT", pt: "pt-BR", ja: "ja-JP" })[G.cfg.dubLang] || "tr-TR";
  u.rate = rate; u.pitch = G.cfg.pitch; u.volume = G.cfg.dvol / 100;
  G.dub.played.add(i);
  synth.cancel();
  synth.speak(u);
  gDubState("🔊 tarayıcı · konuşuyor");
}

/* ---- seslendirme: blob motorları (edge/eleven/hf) + önden getirme ---- */
function gDubEnsureAudio(i) {
  if (i < 0 || i >= G.events.length || G.dub.cache.has(i)) return;
  const text = gDubText(i);
  if (!text) return;
  const p = (async () => {
    if (G.cfg.engine === "edge") return gEdgeTts(text, G.cfg.edgeVoice || (G.cfg.dubLang === "tr" ? "tr-TR-AhmetNeural" : "en-US-GuyNeural"));
    if (G.cfg.engine === "eleven") return gElevenTts(text);
    return gHfTts(text);
  })();
  G.dub.cache.set(i, p);
  p.catch(() => { try { G.dub.cache.delete(i); } catch {} });
}
function gDubCancelAudio() {
  if (G.dub.audio) { try { G.dub.audio.pause(); } catch {} G.dub.audio = null; }
}
async function gDubSpeak(i) {
  if (!G.dub.on || G.dub.paused || i < 0 || !G.events[i]) return;
  if (G.cfg.engine === "browser") { if (!G.dub.played.has(i)) gSpeakBrowser(i); return; }
  if (G.dub.played.has(i)) return;
  G.dub.played.add(i);
  for (let j = i; j < Math.min(G.events.length, i + 4); j++) gDubEnsureAudio(j);   // önden getir: 4 cümle
  const key = i;
  try {
    const blob = await G.dub.cache.get(i);
    if (!G.dub.on || G.curIdx !== key) return;          // kullanıcı atladı / durdurdu
    gDubCancelAudio();
    const a = new Audio(URL.createObjectURL(blob));
    a.volume = G.cfg.dvol / 100;
    a.playbackRate = Math.min(2, Math.max(0.5, G.cfg.rate));
    G.dub.audio = a;
    a.onended = () => { if (G.dub.audio === a) G.dub.audio = null; };
    await a.play().catch(() => {});
    gDubState("🎧 " + G_ENGINE_NAMES[G.cfg.engine] + " · konuşuyor");
  } catch (e) {
    toast("dublaj sesi alınamadı: " + e.message, "err");
    gDubStop();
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
  if (!G.ready) { toast("oynatıcı hazır değil (internet?)", "err"); return; }
  gShowTab("dub");
  await gDubPrepare();
  G.dub.on = true; G.dub.paused = false; G.dub.played.clear();
  G.preDubVol = G.cfg.vol;
  try { G.player.setVolume(Math.min(G.cfg.vol, 15)); } catch {}    // orijinal sesi kıs (ducking)
  $("#g-dub-start").disabled = true;
  $("#g-dub-pause").disabled = false;
  $("#g-dub-stop").disabled = false;
  try { G.player.playVideo(); } catch {}
  gDubState("🎙️ " + G_ENGINE_NAMES[G.cfg.engine] + " · başlıyor…");
  if (G.curIdx >= 0) gDubSpeak(G.curIdx);
  toast("🎙️ dublaj: " + G_ENGINE_NAMES[G.cfg.engine] + " · " + G.cfg.dubLang.toUpperCase() +
    " — orijinal ses otomatik kısıldı (🔊 kaydırıcıyla ayarla)", "ok");
}
function gDubPause(pausing) {
  if (!G.dub.on) return;
  G.dub.paused = pausing;
  const synth = window.speechSynthesis;
  if (G.cfg.engine === "browser" && synth) { try { pausing ? synth.pause() : synth.resume(); } catch {} }
  else if (G.dub.audio) { try { pausing ? G.dub.audio.pause() : G.dub.audio.play().catch(() => {}); } catch {} }
  $("#g-dub-pause").textContent = pausing ? "▶ Devam" : "⏸ Duraklat";
  gDubState(pausing ? "duraklatıldı" : (G.dub.audio || G.cfg.engine === "browser" ? "🎙️ konuşuyor" : "hazır"));
}
function gDubStop() {
  G.dub.on = false; G.dub.paused = false;
  if (window.speechSynthesis) { try { speechSynthesis.cancel(); } catch {} }
  gDubCancelAudio();
  if (G.preDubVol != null && G.ready) { try { G.player.setVolume(G.preDubVol); } catch {} G.preDubVol = null; }
  $("#g-dub-start").disabled = false;
  $("#g-dub-pause").disabled = true;
  $("#g-dub-stop").disabled = true;
  $("#g-dub-pause").textContent = "⏸ Duraklat";
  gDubState("");
}
$("#g-dub-start").onclick = gDubStart;
$("#g-dub-pause").onclick = () => gDubPause(!G.dub.paused);
$("#g-dub-stop").onclick = gDubStop;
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
    const blob = G.cfg.engine === "edge"
      ? await gEdgeTts("Merhaba! Ben nöral dublaj sesin. Bu bir senkron testi.", G.cfg.edgeVoice || "tr-TR-AhmetNeural")
      : G.cfg.engine === "eleven" ? await gElevenTts("Merhaba! Ben nöral dublaj sesin. Bu bir senkron testi.")
      : await gHfTts("Merhaba! Ben nöral dublaj sesin. Bu bir senkron testi.");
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
  if (!G.ready) { toast("oynatıcı hazır değil", "err"); return; }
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
  if (G.loopOn && G.ready) { try { gSeek(G.A / 1000); G.player.playVideo(); } catch {} }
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
      try { G.player.playVideo(); } catch {}
    });
    body.querySelectorAll(".g-mrow").forEach(el => el.onclick = () => {
      gSeek(ev[+el.dataset.i].start_ms / 1000);
      try { G.player.playVideo(); } catch {}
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
G.cm = { job: null, since: 0, timer: null, comments: [] };
const G_POS = new Set(("harika muhteşem mükemmel süper güzel teşekkür sağol efsane komik ilginç faydalı eğlenceli sevimli iyi aşırı bayıldım müthiş kaliteli öneririm sevdim helalrespect saygı best favorite love great awesome amazing good cool nice funny helpful beautiful perfect thank thanks legend quality recommend incredible fire banger goat").split(" "));
const G_NEG = new Set(("kötü berbat rezalet sıkıcı saçma gereksiz felaket tiksindirici iğrenç utanç aptalca hataya hata yavaş uyuttu önermiyorum kopya çalmış intihal beğenmedim anlaşılmaz boşa rezil trash worst garbage boring stupid bad cringe horrible terrible waste clickbait scam dislike mid").split(" "));
const G_NEG_PHRASES = ["zaman kaybı", "beğenmedim", "izlemeyin", "kötü olmuş"];
$("#g-cm-start").onclick = async () => {
  if (!G.vid) { toast("önce video yükle", "err"); return; }
  gDubStop();
  const r = await api("/api/job/start", {
    type: "comments", videos: [G.vid],
    sort: $("#g-cm-sort").value,
    max: parseInt($("#g-cm-max").value) || 500, threads: 8,
  });
  if (!r.ok) { toast("yorum işi başlamadı: " + (r.error || "?"), "err"); return; }
  G.cm = { job: r.id, since: 0, timer: null, comments: [] };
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
function gCmRender() {
  const cs = G.cm.comments;
  if (!cs.length) { $("#g-cm-body").innerHTML = `<div class="g-anwait">yorumlar bekleniyor…</div>`; return; }
  let pos = 0, neg = 0, neu = 0, q = 0, emoji = 0;
  const authors = new Map();
  for (const c of cs) {
    const t = String(c.text || "").toLocaleLowerCase("tr-TR");
    let p = 0, n = 0;
    for (const w of G_POS) if (t.includes(w)) { p++; break; }
    for (const w of G_NEG) if (t.includes(w)) { n++; break; }
    if (!n) for (const ph of G_NEG_PHRASES) if (t.includes(ph)) { n++; break; }
    if (p > n) pos++; else if (n > p) neg++; else neu++;
    if (t.includes("?")) q++;
    if (/\p{Extended_Pictographic}/u.test(String(c.text || ""))) emoji++;
    const a = c.author || "?";
    authors.set(a, (authors.get(a) || 0) + 1);
  }
  const num = (v) => { const f = parseFloat(String(v).replace(/[^\d.]/g, "")); return isNaN(f) ? 0 : f; };
  const top3 = cs.slice().sort((a, b) => num(b.likes) - num(a.likes)).slice(0, 3);
  const topAuth = [...authors.entries()].sort((a, b) => b[1] - a[1]).slice(0, 5);
  const tot = cs.length;
  const pct = (x) => Math.round(x / tot * 100);

  let html = `<div class="g-statgrid">` +
    `<div class="g-stat"><b>${fmtN(tot)}</b><span>yorum</span></div>` +
    `<div class="g-stat"><b style="color:var(--ok)">%${pct(pos)}</b><span>olumlu</span></div>` +
    `<div class="g-stat"><b style="color:var(--err)">%${pct(neg)}</b><span>olumsuz</span></div>` +
    `<div class="g-stat"><b>%${pct(neu)}</b><span>nötr</span></div>` +
    `<div class="g-stat"><b>${fmtN(q)}</b><span>soru</span></div>` +
    `<div class="g-stat"><b>${fmtN(emoji)}</b><span>emoji'li</span></div></div>`;
  html += `<div class="g-senti" title="duygu dağılımı">
    <div class="pos" style="width:${pct(pos)}%">${pct(pos)}%</div>
    <div class="neu" style="width:${pct(neu)}%">${pct(neu)}%</div>
    <div class="neg" style="width:${pct(neg)}%">${pct(neg)}%</div></div>`;
  html += `<div class="panel" style="margin:12px 0 0"><div class="subtitle" style="margin-top:0">🏆 En beğenilen yorumlar</div>` +
    top3.map(c => `<div class="g-crow"><div class="ca"><b>${esc(c.author || "?")}</b><span>👍 ${esc(String(c.likes ?? "?"))}</span></div>
      <div class="ct">${esc(String(c.text || "").slice(0, 260))}</div></div>`).join("") + `</div>`;
  html += `<div class="panel" style="margin:12px 0 0"><div class="subtitle" style="margin-top:0">👤 En aktif yorumcular</div>` +
    topAuth.map(([a, n]) => `<div class="g-mrow" style="cursor:default"><span class="t">${n}×</span><span class="x">${esc(a)}</span></div>`).join("") + `</div>`;
  $("#g-cm-body").innerHTML = html;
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
  { s: "Motor: 🧠 Edge Nöral (ücretsiz Azure sesleri)", fn: () => { $("#g-engine").value = "edge"; gEngineApply(true); gShowTab("dub"); } },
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
$("#g-engine").value = G.cfg.engine;
gEngineApply(false);
gApplyCc();
gUpdAB();

/* GODMOD'dan başka sayfaya geçilirse sinema modundan çık */
window.addEventListener("hashchange", () => {
  if (location.hash !== "#godmod" && G.cinema) gCinema(false);
});
