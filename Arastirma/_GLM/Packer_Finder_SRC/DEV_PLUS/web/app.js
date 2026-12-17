/* THANOS WebGUI — app.js */
"use strict";

const STONES = {
  T: { cls: "sc-power",    name: "T — Tespit İmzaları",   desc: "PEiD Master DB v3 (9.423 imza · 19 kaynak · yarım-bayt joker · kripto sabit katmanı)" },
  H: { cls: "sc-reality",  name: "H — Heuristik Yapı",    desc: "PyPackerDetect + pe-anomaly (5× formül) + packlab + Spinel + DosX + binscope + neoz VMP3" },
  A: { cls: "sc-space",    name: "A — Entropi Analizi",   desc: "Shannon + kayan pencere + chi² + carve (Spinel/entropy-map) + 7.8 şifre bandı" },
  N: { cls: "sc-time",     name: "N — Nitelik/Metadata",  desc: "Rich header + 3.849 comp.id + linker fallback + imphash + koruma bayrakları" },
  S: { cls: "sc-mind",     name: "S — Sorgu Kuralları",   desc: "ThanosRules (76 kural) — DIE desenleri + PackGenome + protector ASCII + .NET obfuscator" },
  "T+": { cls: "sc-power", name: "T+ — Import-Hash Kimliği", desc: "NFD/DosX: CRC32C-custom hash32/hash64/konum-hash · 540 kayıt (206 çift + 60 Armadillo + 274 konum)" },
  "H+": { cls: "sc-reality", name: "H+ — DosX Derin Sezgisel", desc: "DIE .sg motoru: 227 bölümlük sözlük + SFX + şifreli-PE kriptoanalizi + gömülü PE + DRM" },
  O: { cls: "sc-soul",     name: "O — Ortak Akıl",        desc: "Füzyon + binscope 0-100 risk modeli + IOC + anti-analizi (K-atc 461 işaret)" },
};

const $ = (id) => document.getElementById(id);

async function apiInfo() {
  try {
    const r = await fetch("/api/info");
    const j = await r.json();
    $("dbInfo").innerHTML =
      `<b>${j.signatures.toLocaleString("tr")}</b> imza · <b>${j.rules}</b> ThanosRule<br>` +
      `<b>9</b> motor + hasat katmanı (T T+ H H+ A N S Ω HRV) — v${j.version}`;
  } catch (e) { $("dbInfo").textContent = "API'ye ulaşılamadı"; }
}

function setBusy(busy) {
  $("pathBtn").disabled = busy;
  $("dropzone").style.opacity = busy ? .5 : 1;
}

/* ---------------- tarayıcı ---------------- */
async function scanBuffer(file) {
  setBusy(true);
  $("result").hidden = true;
  try {
    const buf = await file.arrayBuffer();
    const deep = $("deepChk").checked;
    const url = deep ? "/api/scan?deep=1" : "/api/scan";
    const r = await fetch(url, { method: "POST", body: buf, headers: { "X-Filename": file.name } });
    const j = await r.json();
    if (j.error) { alert("Hata: " + j.error); return; }
    render(j);
  } catch (e) { alert("Tarama hatası: " + e); }
  finally { setBusy(false); }
}

async function scanPath() {
  const p = $("pathInput").value.trim();
  if (!p) return;
  setBusy(true);
  $("result").hidden = true;
  try {
    const r = await fetch("/api/scan/path", { method: "POST", body: JSON.stringify({ path: p }) });
    const j = await r.json();
    if (j.error) { alert("Hata: " + j.error); return; }
    render(j);
  } catch (e) { alert("Tarama hatası: " + e); }
  finally { setBusy(false); }
}

/* ---------------- çizim ---------------- */
function render(j) {
  $("result").hidden = false;

  // karar bandı
  const vb = $("verdictBanner");
  vb.className = "verdict-banner " + j.verdict.toLowerCase();
  const VT = { PACKED: "PAKETLENMİŞ", SUSPICIOUS: "ŞÜPHELİ", CLEAN: "TEMİZ", UNKNOWN: "BİLİNMİYOR" };
  $("vbVerdict").textContent = VT[j.verdict] || j.verdict;
  $("vbFamily").textContent = j.family ? "→ " + j.family + (j.family_candidates ? "   (adaylar: " + j.family_candidates + ")" : "") : "";
  $("vbSummary").textContent = j.summary;
  const conf = Math.max(0, Math.min(99, j.confidence));
  $("gaugeFill").style.strokeDashoffset = 327 - 327 * (conf / 100);
  $("gaugeNum").textContent = conf;

  // eldiven taşları
  const litMap = { T: false, "T+": false, H: false, "H+": false, A: false, N: false, S: false, O: false };
  for (const [stone, verdict] of j.votes)
    if (verdict === "PACKED" || verdict === "SUSPICIOUS") litMap[stone] = true;
  if (j.verdict === "PACKED") litMap.O = true;
  for (const s of Object.keys(litMap))
    $("st-" + s).classList.toggle("lit", litMap[s]);

  // 6 taş kartı
  const grid = $("stonesGrid");
  grid.innerHTML = "";
  const engOrder = ["T", "T+", "H", "H+", "A", "N", "S"];
  for (const k of engOrder) {
    const e = j.engines[k];
    const s = STONES[k];
    const card = document.createElement("div");
    card.className = "stone-card " + s.cls + (litMap[k] ? " on" : "");
    card.innerHTML = `
      <div class="sc-head"><div class="sc-letter">${k}</div>
      <div><div class="sc-title">${e.name}</div></div></div>
      <div class="sc-verdict ${e.verdict}">${e.verdict} · skor ${e.score}</div>
      <div class="sc-stat">${e.matches.length} eşleşme · ${e.findings.length} bulgu · ${e.ms.toFixed(1)} ms</div>`;
    grid.appendChild(card);
  }
  // O kartı
  const oCard = document.createElement("div");
  oCard.className = "stone-card " + STONES.O.cls + (litMap.O ? " on" : "");
  oCard.innerHTML = `
    <div class="sc-head"><div class="sc-letter">O</div>
    <div><div class="sc-title">O — Ortak Akıl (Füzyon)</div></div></div>
    <div class="sc-verdict ${j.verdict}">${VT[j.verdict]} · skor ${j.score}</div>
    <div class="sc-stat">güven %${j.confidence} · ${j.time_ms.toFixed(1)} ms toplam</div>`;
  grid.appendChild(oCard);

  // matris
  const tb = $("matrixTable").querySelector("tbody");
  tb.innerHTML = "";
  for (const k of engOrder) {
    const e = j.engines[k];
    const tr = document.createElement("tr");
    tr.innerHTML = `<td>${k}</td><td>${STONES[k].name.split("—")[1].trim()}</td>
      <td><span class="vote-pill ${e.verdict}">${e.verdict}</span></td>
      <td>${e.score}</td><td>${e.matches.length}</td><td>${e.findings.length}</td><td>${e.ms.toFixed(1)} ms</td>`;
    tb.appendChild(tr);
  }
  const agree = j.votes.filter(v => v[1] === "PACKED").length;
  $("fusionNote").textContent =
    `Füzyon: ${agree}/7 motor "PACKED" dedi → anlaşma bonusu uygulandı. ` +
    `FFRI/PackerDetectorConsideration bulgusu: tek araçlar %80-95 TPR'de kalırken OR-ensemble %95.9 TPR verir.`;

  // entropi profili
  drawEntropy(j.entropy_detail);
  const ed = j.entropy_detail || {};
  $("entropyStats").innerHTML = [
    ["Dosya H", ed.file], ["Maks kod H", ed.max_code], ["Kod bölümü", ed.code_section || "-"],
    ["χ² ", ed.chi2], ["Yazdırılabilir", ed.printable != null ? (ed.printable * 100).toFixed(1) + "%" : "-"],
    ["Null oranı", ed.zero != null ? (ed.zero * 100).toFixed(1) + "%" : "-"],
  ].map(([l, v]) => `<div class="estat"><div class="ev">${v == null || v === "" ? "-" : (typeof v === "number" ? v.toFixed(3) : v)}</div><div class="el">${l}</div></div>`).join("");

  // bölümler
  const st = $("secTable");
  st.innerHTML = "<thead><tr><th>Bölüm</th><th>Entropi</th><th>Bayrak</th><th>VSize</th><th>RawSize</th></tr></thead><tbody>" +
    j.sections.map(s => {
      const e = s.entropy >= 0 ? s.entropy.toFixed(3) : "-";
      const w = s.entropy >= 0 ? Math.round(s.entropy / 8 * 90) : 0;
      return `<tr><td class="sec-name">${esc(s.name)}</td>
        <td>${e} <span class="ent-bar" style="width:${w}px"></span></td>
        <td>${s.flags || "-"}</td><td>${fmt(s.vsize)}</td><td>${fmt(s.rawsize)}${s.truncated ? " ⚠" : ""}</td></tr>`;
    }).join("") + "</tbody>";

  // kimlik
  const imp = j.imports || { dlls: 0, functions: 0 };
  $("idGrid").innerHTML = [
    ["Dosya", esc(j.file)], ["Biçim", `${esc(j.format)} (${esc(j.arch)})` + (j.dotnet ? " · .NET" : "")],
    ["Boyut", fmt(j.size)], ["SHA-256", j.sha256],
    ["Import", `${imp.dlls} DLL · ${imp.functions} fonksiyon`],
    ["Rich Header", j.rich.present ? `mevcut (${j.rich.entries} giriş)` : "yok"],
    ["Linker", esc(j.rich.linker || "-")], ["PDB", esc(j.pdb || "-")],
    ["Overlay", j.overlay.present ? `${fmt(j.overlay.size)} @ 0x${j.overlay.offset.toString(16)} (H=${j.overlay.entropy >= 0 ? j.overlay.entropy.toFixed(2) : "-"})` : "yok"],
    ["EP bölümü", j.entry_section >= 0 ? esc(j.sections[j.entry_section]?.name || String(j.entry_section)) : "orphan/yok"],
  ].map(([k, v]) => `<div class="row"><span class="k">${k}</span><span class="v">${v}</span></div>`).join("");

  // motor detayları
  const det = $("engineDetails");
  det.innerHTML = "";
  for (const k of engOrder) {
    const e = j.engines[k];
    if (!e.matches.length && !e.findings.length) continue;
    const blk = document.createElement("div");
    blk.className = "engine-block";
    blk.innerHTML = `<h3>${e.name} <span class="vote-pill ${e.verdict}">${e.verdict}</span></h3>` +
      e.matches.map(m => `<div class="match-item"><b>${esc(m.name)}</b> — ${esc(m.detail)} <span style="color:#7a6b9e">(güven %${Math.round(m.confidence)}, ${m.length} bayt @ 0x${m.offset.toString(16)})</span></div>`).join("") +
      e.findings.map(f => `<div class="finding-item sev-${f.sev}"><b>${esc(f.title)}</b> — ${esc(f.detail)}${f.family ? ` <span style="color:var(--gold)">[${esc(f.family)}]</span>` : ""}${f.source ? ` <span class="fi-src">← ${esc(f.source)}</span>` : ""}</div>`).join("");
    det.appendChild(blk);
  }

  // ham json
  $("rawJson").textContent = JSON.stringify(j, null, 1);
  $("result").scrollIntoView({ behavior: "smooth" });
}

function drawEntropy(ed) {
  const cv = $("entropyChart");
  const dpr = window.devicePixelRatio || 1;
  const W = cv.clientWidth || 800, H = 220;
  cv.width = W * dpr; cv.height = H * dpr;
  const ctx = cv.getContext("2d");
  ctx.scale(dpr, dpr);
  ctx.clearRect(0, 0, W, H);
  // ızgara
  ctx.strokeStyle = "#2c1e4a"; ctx.lineWidth = 1;
  for (let y = 0; y <= 8; y += 2) {
    const py = H - 20 - (y / 8) * (H - 34);
    ctx.beginPath(); ctx.moveTo(36, py); ctx.lineTo(W - 8, py); ctx.stroke();
    ctx.fillStyle = "#7a6b9e"; ctx.font = "10px sans-serif";
    ctx.fillText(y.toFixed(1), 8, py + 3);
  }
  // 7.2 eşiği
  const ty = H - 20 - (7.2 / 8) * (H - 34);
  ctx.strokeStyle = "#ff4d5e"; ctx.setLineDash([5, 4]);
  ctx.beginPath(); ctx.moveTo(36, ty); ctx.lineTo(W - 8, ty); ctx.stroke();
  ctx.setLineDash([]);
  ctx.fillStyle = "#ff4d5e"; ctx.fillText("7.2 packed eşiği", W - 108, ty - 4);
  if (!ed || !ed.profile || !ed.profile.length) return;
  // profil
  const n = ed.profile.length;
  const x0 = 36, x1 = W - 8;
  const px = (i) => x0 + (i / Math.max(1, n - 1)) * (x1 - x0);
  const py = (v) => H - 20 - (Math.max(0, Math.min(8, v)) / 8) * (H - 34);
  const grad = ctx.createLinearGradient(0, 0, 0, H);
  grad.addColorStop(0, "#f0c75eaa"); grad.addColorStop(1, "#f0c75e05");
  ctx.beginPath();
  ctx.moveTo(px(0), py(ed.profile[0]));
  for (let i = 1; i < n; ++i) ctx.lineTo(px(i), py(ed.profile[i]));
  ctx.strokeStyle = "#f0c75e"; ctx.lineWidth = 1.6; ctx.stroke();
  ctx.lineTo(px(n - 1), H - 20); ctx.lineTo(px(0), H - 20); ctx.closePath();
  ctx.fillStyle = grad; ctx.fill();
  // sıcak bölgeler
  ctx.fillStyle = "#ff4d5e1f";
  for (const r of ed.hot_regions || []) {
    const a = x0 + (r.start / Math.max(1, (n - 1) * ed.step)) * (x1 - x0);
    const b = x0 + (r.end / Math.max(1, (n - 1) * ed.step)) * (x1 - x0);
    ctx.fillRect(Math.min(a, b), 14, Math.abs(b - a), H - 34);
  }
}

/* ---------------- yardımcılar ---------------- */
const esc = (s) => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const fmt = (n) => { n = Number(n) || 0; return n >= 1048576 ? (n / 1048576).toFixed(1) + " MB" : n >= 1024 ? (n / 1024).toFixed(1) + " KB" : n + " B"; };

/* ---------------- olaylar ---------------- */
$("pickBtn").onclick = () => $("fileInput").click();
$("dropzone").onclick = (e) => { if (e.target.id !== "pickBtn") $("fileInput").click(); };
$("fileInput").onchange = (e) => { if (e.target.files[0]) scanBuffer(e.target.files[0]); };
$("pathBtn").onclick = scanPath;
$("pathInput").onkeydown = (e) => { if (e.key === "Enter") scanPath(); };
$("jsonToggle").onclick = () => { $("rawJson").hidden = !$("rawJson").hidden; };
const dz = $("dropzone");
["dragenter", "dragover"].forEach(ev => dz.addEventListener(ev, e => { e.preventDefault(); dz.classList.add("drag"); }));
["dragleave", "drop"].forEach(ev => dz.addEventListener(ev, e => { e.preventDefault(); dz.classList.remove("drag"); }));
dz.addEventListener("drop", e => { const f = e.dataTransfer.files[0]; if (f) scanBuffer(f); });
window.addEventListener("resize", () => { const r = $("result"); if (!r.hidden) drawEntropy(lastEd); });

let lastEd = null;
const _origRender = render;
render = function (j) { lastEd = j.entropy_detail; _origRender(j); };

apiInfo();
