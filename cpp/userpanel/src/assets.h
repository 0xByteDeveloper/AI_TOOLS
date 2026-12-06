/* assets.h — ÜRETİLMİŞ dosya (tools/embed_assets.py).
 * HTML kontrol paneli kaynakları EXE'ye gömülüdür.
 * Değiştirmek için html/ içinde düzenle ve bu scripti yeniden çalıştır.
 */
#ifndef YTPANEL_ASSETS_H
#define YTPANEL_ASSETS_H

/* index.html — 59929 bayt */
static const char *const ASSET_INDEX_HTML =
    R"asset_index_html(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>YouTube Panel — Yönetim Merkezi</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="style.css">
<link rel="stylesheet" href="godmod.css">
</head>
<body>

<header class="topbar">
  <div class="brand" id="brand-home">
    <div class="brand-logo">▶</div>
    <div>
      <div class="brand-title">YOUTUBE PANEL</div>
      <div class="brand-sub" id="brand-sub">C++ çekirdek · HTML kontrol menüsü</div>
    </div>
  </div>
  <div class="topbar-actions">
    <span class="chip" id="chip-proxy" title="Bağlantı: proxy">☁️ doğrudan</span>
    <span class="chip" id="chip-lang" title="Arama dili / ülke">🌐 tr / TR</span>
    <a class="btn ghost" href="/lab" title="10 deney sayfası: senkron oynatıcı, çift dil, dublaj, AI atölyesi, komuta merkezi…">🧪 Lab</a>
    <a class="btn ghost" href="#isler">İşler</a>
  </div>
</header>

<div class="layout">
<nav class="sidebar" id="nav">
  <a href="#arama" class="nav-item active" data-page="arama"><span class="ico">🔍</span> Arama</a>
  <a href="#godmod" class="nav-item" data-page="godmod" title="Her şey tek sekmede: oynatıcı + sinema modu + çift dil transkript + dublaj (TTS) + klip + analiz + yorumlar + Ctrl+K palet"><span class="ico">⚡</span> GODMOD</a>
  <a href="#video" class="nav-item" data-page="video"><span class="ico">🎬</span> Video</a>
  <a href="#kanal" class="nav-item" data-page="kanal"><span class="ico">📺</span> Kanal</a>
  <a href="#indir" class="nav-item" data-page="indir"><span class="ico">⬇️</span> İndir</a>
  <a href="#baglanti" class="nav-item" data-page="baglanti"><span class="ico">🛡️</span> Bağlantı</a>
  <a href="#benchmark" class="nav-item" data-page="benchmark"><span class="ico">⚡</span> Benchmark</a>
  <a href="#isler" class="nav-item" data-page="isler"><span class="ico">🗂️</span> İşler <span class="badge" id="jobs-badge" hidden>0</span></a>
  <div class="nav-note">
    <div class="nav-note-title">Kısayollar</div>
    <div>• Sonuç kartına tıkla → video paneli</div>
    <div>• <b>Duraklat / Devam</b> canlı çekimde her an</div>
    <div>• Durdurulan iş <b>kaldığı yerden devam</b> edebilir</div>
  </div>
</nav>

<main class="content">

<!-- ============================================================ ARAMA -->
<section id="page-arama" class="page active">
  <div class="hero">
    <h1>YouTube <span>Arama</span></h1>
    <p class="muted">Tüm YouTube filtreleri + kendi manuel filtrelerin + pencere genişletme ile derin arama.</p>
    <div class="searchbar">
      <input id="s-query" type="text" placeholder="sorgu(lar) — virgülle ayır: python dersleri, c++ tutorial" autocomplete="off">
      <button class="btn accent big" id="s-run">🔍 Ara</button>
    </div>
    <div class="hintbar"><span class="linklike" id="s-adv-toggle">⚙️ Gelişmiş: YouTube filtreleri · manuel filtre · hız ⌄</span></div>
  </div>

  <div class="panel adv" id="s-adv" hidden>
    <div class="grid3">
      <div class="fgroup"><label>Sıralama (1. combobox)</label>
        <select id="s-sort"><option value="">gelişişi (varsayılan)</option><option value="views">en çok izlenen</option><option value="date">en yeni</option><option value="rating">puan</option></select></div>
      <div class="fgroup"><label>Yükleme tarihi</label>
        <select id="s-date"><option value="">her zaman</option><option value="today">bugün</option><option value="week">bu hafta</option><option value="month">bu ay</option><option value="year">bu yıl</option><option value="hour">son saat</option><option value="manual">manuel (gün)…</option></select>
        <input id="s-date-days" type="number" min="1" placeholder="son kaç gün? örn. 3" hidden></div>
      <div class="fgroup"><label>Video süresi</label>
        <select id="s-duration"><option value="">her süre</option><option value="under3">3 dakikadan kısa</option><option value="m3to20">3-20 dakika</option><option value="over20">20 dakikadan fazla</option><option value="manual">manuel (dk)…</option></select>
        <div id="s-dur-man" hidden style="display:flex;gap:6px">
          <input id="s-dur-min" type="number" min="0" placeholder="min dk">
          <input id="s-dur-max" type="number" min="0" placeholder="max dk">
        </div></div>
      <div class="fgroup"><label>Tip</label>
        <select id="s-type"><option value="">hepsi</option><option value="video">videolar</option><option value="shorts">shorts</option><option value="channel">kanallar</option><option value="playlist">oynatma listeleri</option><option value="movie">filmler</option></select></div>
      <div class="fgroup"><label>Pencere genişletme</label>
        <select id="s-expand"><option value="auto" selected>otomatik — hedef dolana kadar</option><option value="none">kapalı (tek pencere)</option><option value="single">single (27 pencere)</option><option value="pairs">pairs (110 pencere)</option><option value="triples">triples (311 pencere)</option></select></div>
      <div class="fgroup"><label>Sonuç hedefi (max)</label>
        <input id="s-max" type="number" value="1000" min="1"></div>
    </div>
    <div class="fgroup">
      <label>Özellikler (YouTube'un izin verdikleri)</label>
      <div class="checks" id="s-features">
        <label class="chk"><input type="checkbox" value="hd"> HD</label>
        <label class="chk"><input type="checkbox" value="subtitles"> altyazı</label>
        <label class="chk"><input type="checkbox" value="cc"> CC</label>
        <label class="chk"><input type="checkbox" value="3d"> 3B</label>
        <label class="chk"><input type="checkbox" value="live"> canlı</label>
        <label class="chk"><input type="checkbox" value="purchased"> satın alınmış</label>
        <label class="chk"><input type="checkbox" value="4k"> 4K</label>
        <label class="chk"><input type="checkbox" value="360"> 360°</label>
        <label class="chk"><input type="checkbox" value="location"> konum</label>
        <label class="chk"><input type="checkbox" value="hdr"> HDR</label>
        <label class="chk"><input type="checkbox" value="vr180"> VR180</label>
      </div>
    </div>
    <div class="fgroup"><label>Özel pencereler (virgülle; ör. <code>type=video,date=year</code>)</label>
      <input id="s-windows" type="text" placeholder="type=video,date=week | duration=long,sort=date | ..."></div>

    <div class="subtitle">Manuel filtre (bizim post-filtre — çekildikten sonra uygulanır)</div>
    <div class="grid3">
      <div class="fgroup"><label>Min izlenme</label><input id="pf-min-views" type="number" placeholder="0"></div>
      <div class="fgroup"><label>Maks izlenme</label><input id="pf-max-views" type="number" placeholder="∞"></div>
      <div class="fgroup"><label>Başlıkta geçen</label><input id="pf-title" type="text" placeholder="ör. tutorial"></div>
      <div class="fgroup"><label>Yazarda geçen</label><input id="pf-author" type="text" placeholder="ör. Google"></div>
      <div class="fgroup"><label>Min süre (sn)</label><input id="pf-min-len" type="number" placeholder="0"></div>
      <div class="fgroup"><label>Maks süre (sn)</label><input id="pf-max-len" type="number" placeholder="∞"></div>
    </div>
    <div class="checks">
      <label class="chk"><input type="checkbox" id="pf-shorts-only"> sadece shorts (≤180sn)</label>
      <label class="chk"><input type="checkbox" id="pf-no-shorts"> shorts'ları ele</label>
      <label class="chk"><input type="checkbox" id="pf-kind-video" checked> video</label>
      <label class="chk"><input type="checkbox" id="pf-kind-channel"> kanal</label>
      <label class="chk"><input type="checkbox" id="pf-kind-playlist"> oynatma listesi</label>
    </div>

    <div class="subtitle">Hız ve paralellik</div>
    <div class="grid3">
      <div class="fgroup"><label>Zincir (thread)</label><input id="s-threads" type="number" value="8" min="1" max="64"></div>
      <div class="fgroup"><label>Pencere başına sonuç</label><input id="s-per-window" type="number" value="0" title="0 = pencere sonu"></div>
      <div class="fgroup"><label>İstek/sn tavanı (0=sınırsız)</label><input id="s-pace" type="number" value="0" step="0.5"></div>
      <div class="fgroup"><label>İstekler arası gecikme (sn)</label><input id="s-delay" type="number" value="0" step="0.1"></div>
      <div class="fgroup"><label>Yeniden deneme</label><input id="s-retries" type="number" value="3"></div>
      <div class="fgroup"><label>403 duvar uykusu (sn)</label><input id="s-wall" type="number" value="0"></div>
      <div class="fgroup"><label>Dil (hl)</label><input id="s-lang" type="text" value="tr"></div>
      <div class="fgroup"><label>Ülke (gl)</label><input id="s-gl" type="text" value="TR"></div>
      <div class="fgroup"><label>Duvar deneme sayısı</label><input id="s-wall-tries" type="number" value="3"></div>
    </div>
    <div class="subtitle">Bu iş için bağlantı (boş = genel ayar) — farklı işlerde farklı proxy/UA ile ÇOKLU DENEME</div>
    <div class="grid3">
      <div class="fgroup" style="grid-column: span 2"><label>Proxy (http:// | socks5://kullanıcı:şifre@sunucu:port)</label><input id="s-proxy" type="text" placeholder="boş = genel ayar (Bağlantı sekmesi)"></div>
      <div class="fgroup"><label>Parmak izi / UA</label><select id="s-ua"><option value="">genel ayar</option><option value="parity">Python-parite Chrome UA</option><option value="custom">genel özel UA metni</option><option value="identity">rastgele gerçekçi kimlik</option></select></div>
    </div>
  </div>

  <div id="s-jobmount"></div>
</section>

<!-- ============================================================ GODMOD -->
<section id="page-godmod" class="page">
  <div class="g-heroline">
    <h1>⚡ GODMOD <span>Stüdyo</span></h1>
    <p class="muted">10 lab deneyinin TÜMÜ tek sekmede: video + senkron transkript + <b>sinema modu</b> + çift dil +
      <b>AI dublaj</b> (ücretsiz nöral sesler) + klip/kırpma + ilginç analiz + yorum zekası — <b>Ctrl+K</b> komut paletiyle komuta edilir.</p>
    <div class="searchbar">
      <input id="g-input" type="text" placeholder="video linki veya ID — ör. https://youtu.be/jNQXAC9IVRw" autocomplete="off" spellcheck="false">
      <button class="btn accent big" id="g-load">⚡ Yükle</button>
      <button class="btn big" id="g-pal-open" title="Ctrl+K">⌘ Palet</button>
    </div>
  </div>

  <div id="g-boot" class="g-boot">👆 Bir video linki veya ID gir — oynatıcı, transkript, dublaj, klip ve analiz aynı anda hazırlanır.<br>Örnek: <b>jNQXAC9IVRw</b> (Me at the zoo)
    <div style="margin-top:20px">
      <button class="btn accent big" id="g-engine-open" title="YouTube trend/tahmin motoru — video GEREKMEZ: kümeler × zaman pencereleri tara, Theil-Sen eğri + z-skor + P(top %10) olasılık + GERÇEK Δviews hızı + bayraklı öneriler · Alt+6">🎯 GODMOD ENGINE'i Aç</button>
      <div style="margin-top:9px; font-size:12.5px">trend/tahmin motoru — <b>video yüklemeye gerek yok</b> · sıfır AI/ML, her formül tek satırda okunur · <b>Alt+6</b></div>
    </div>
  </div>

  <div id="g-stage" hidden>
    <div class="g-grid" id="g-grid">

      <!-- ============ SOL: OYNATICI ============ -->
      <div class="g-pcol">
        <!-- v1.5.0: 4 İZLEME MODU — canlı / izledikçe indir / tam indir / yerel dosya -->
        <div class="g-modes" id="g-modes">
          <button class="g-mode on" data-m="live" title="sunucudan anında akıt — diske hiçbir şey yazılmaz">🔴 Canlı</button>
          <button class="g-mode" data-m="prog" title="YouTube gibi: izlerken arkada dosyaya iner — izledikçe indirilir">⏬ İzledikçe indir</button>
          <button class="g-mode" data-m="full" title="önce tamamen iner, sonra oynatılır">💾 Tam indir</button>
          <button class="g-mode" data-m="local" title="bilgisayarındaki video/ses dosyasını seç ve tüm GODMOD özellikleriyle oynat">📂 Yerel dosya</button>
        </div>
        <div class="g-pwrap" id="g-pwrap">
          <video id="g-video" playsinline preload="metadata"></video>
          <audio id="g-audio" preload="metadata"></audio>
          <div id="g-player" hidden></div>
          <div class="g-cc poslow" id="g-cc" hidden><div class="g-ccbox" id="g-ccbox"></div></div>
          <div class="g-offline" id="g-waitbox" hidden><div><span class="pulse"></span> <span id="g-wait-txt">hazırlanıyor…</span></div></div>
        </div>
        <div class="g-cachelne" id="g-cacheline" hidden>
          <div class="g-cbar" id="g-cachebar"><div></div></div>
          <span class="mono" id="g-cachetxt">—</span>
        </div>
        <div class="g-timeline" id="g-timeline" title="cümle noktaları + bölümler — tıkla: atla">
          <div class="abregion" id="g-ab-region" hidden></div>
          <div class="fill" id="g-tl-fill"></div>
        </div>
        <div class="g-chapters" id="g-chapters"></div>

        <div class="g-ctl">
          <button class="btn small" id="g-b10" title="J · 10 sn geri">⏪ 10</button>
          <button class="btn small" id="g-b5" title="← · 5 sn geri">◀ 5</button>
          <button class="btn accent" id="g-play" title="Boşluk / K">▶ Oynat</button>
          <button class="btn small" id="g-f5" title="→ · 5 sn ileri">5 ▶</button>
          <button class="btn small" id="g-f10" title="L · 10 sn ileri">10 ⏩</button>
          <select class="big-select" id="g-rate" style="padding:9px 10px; font-size:13px" title="oynatma hızı — 16× üstü TURBO: seek-ziplama ile (video kare kare akar)">
            <option value="0.25">0.25×</option><option value="0.5">0.5×</option><option value="0.75">0.75×</option>
            <option value="1" selected>1×</option><option value="1.25">1.25×</option><option value="1.5">1.5×</option>
            <option value="1.75">1.75×</option><option value="2">2×</option><option value="3">3×</option>
            <option value="4">4×</option><option value="8">8×</option><option value="16">16×</option>
            <option value="24">24× ⚡</option><option value="32">32× ⚡</option><option value="50">50× ⚡⚡</option>
          </select>
          <select class="big-select" id="g-quality" style="padding:9px 10px; font-size:13px; max-width:190px" title="GERÇEK kalite — sunucudaki biçim listesinden; değiştirince oynatıcı kaldığı yerden yeni kaliteyle sürer">
            <option value="">kalite: yükleniyor…</option>
          </select>
          <select class="big-select" id="g-dlfile" style="padding:9px 10px; font-size:13px; max-width:210px" title="bu videonun indirilmiş/önbellek dosyaları — seçince o dosyadan oynatılır">
            <option value="">📁 indirilenler…</option>
          </select>
          <span class="g-vol" title="video sesi">🔊<input type="range" id="g-vol" min="0" max="100" value="100"></span>
          <button class="btn small" id="g-cc-toggle" title="panel transkriptinden altyazı bindirmesi (karaoke dahil)">💬 Altyazı</button>
          <button class="btn small" id="g-cinema" title="C · sinema modu: siyah perde + büyük oynatıcı + altyazı">🎬 Sinema</button>
          <button class="btn small" id="g-full" title="F · tam ekran">⛶ Tam ekran</button>
          <button class="btn small" id="g-pal-open2" title="Ctrl+K">⌘</button>
        </div>
        <div class="g-status">
          <span class="mono" id="g-time">00:00 / --:--</span>
          <span>hız: <b class="rate-chip" id="g-rate-v">1×</b></span>
          <span id="g-state" class="chip" style="padding:2px 10px">hazır</span>
          <span id="g-dub-state" class="chip" style="padding:2px 10px" hidden></span>
          <div style="flex:1"></div>
          <button class="btn small" id="g-copyline" title="şu an okunan cümleyi + zaman linkini kopyala">📋 Bu cümleyi kopyala</button>
          <button class="btn small ghost" id="g-dbg-btn" title="🐞 debug kayıtları — tüm olaylar (api/tts/çeviri/dublaj/hatalar) + .txt olarak kaydet">🐞 Debug</button>
          <button class="btn small ghost" id="g-help">⌨ Kısayollar</button>
        </div>
        <div class="panel" id="g-helpbox" hidden style="margin-top:12px">
          <div class="g-kbd-tbl">
            <kbd>Boşluk / K</kbd><span>oynat / duraklat</span>
            <kbd>J / L</kbd><span>10 sn geri / ileri</span>
            <kbd>← / →</kbd><span>5 sn geri / ileri</span>
            <kbd>&lt; / &gt;</kbd><span>hızı azalt / artır</span>
            <kbd>C</kbd><span>sinema modu (siyah perde)</span>
            <kbd>F</kbd><span>tam ekran</span>
            <kbd>H</kbd><span>sinema modunda arayüzü sakla</span>
            <kbd>T</kbd><span>transkript panelini kapat / aç</span>
            <kbd>I / O</kbd><span>klip başlangıcı A / bitişi B (şu andan)</span>
            <kbd>/</kbd><span>transkript aramasına odaklan</span>
            <kbd>Ctrl+K</kbd><span>komut paleti</span>
            <kbd>Alt+1…6</kbd><span>dock sekmeleri (6 = 🎯 Motor)</span>
          </div>
        </div>
      </div>

      <!-- ============ SAĞ: DOCK ============ -->
      <div class="g-dock">
        <div class="g-dtabs" id="g-dtabs">
          <div class="g-dtab on" data-t="tr">📝 Transkript</div>
          <div class="g-dtab" data-t="dub">🎙️ Dublaj</div>
          <div class="g-dtab" data-t="clip">✂️ Klip</div>
          <div class="g-dtab" data-t="an">🧠 Analiz</div>
          <div class="g-dtab" data-t="cm">💬 Yorumlar</div>
          <div class="g-dtab" data-t="gm">🎯 Motor</div>
          <div class="g-dtab" data-t="tag">🏷️ Etiket</div>
          <div class="g-dtab" data-t="ai">🤖 AI</div>
        </div>

        <!-- ---- TRANSKRİPT ---- -->
        <div class="g-dpanel" id="g-dp-tr">
          <div class="g-trhead">
            <select class="big-select" id="g-lang" style="padding:9px 12px; font-size:13px" title="altyazı parçası"></select>
            <select class="big-select" id="g-translate" style="padding:9px 12px; font-size:13px" title="YouTube otomatik çevirisi — ikinci dil satır altında görünür"></select>
            <button class="btn small accent" id="g-tr-reload">↻ Yükle</button>
            <a class="btn small" id="g-srt" title="orijinal dilde SRT indir">⬇ SRT</a>
          </div>
          <div class="g-trhead">
            <input id="g-search" type="text" class="quickfilter" placeholder="🔍 transkriptte ara — Enter: sıradaki eşleşme">
            <button class="btn small" id="g-prev">↑</button>
            <button class="btn small" id="g-next">↓</button>
            <span class="chip" id="g-matchn" style="padding:4px 11px">0</span>
          </div>
          <div class="g-trlist" id="g-trlist"><div class="g-anwait">transkript bekleniyor…</div></div>
          <div class="g-info" id="g-trinfo">—</div>
        </div>

        <!-- ---- DUBLAJ ---- -->
        <div class="g-dpanel" id="g-dp-dub" hidden>
          <div class="g-vrow"><span style="min-width:118px">Ses motoru</span>
            <select class="big-select" id="g-engine" style="flex:1; padding:9px 12px; font-size:13px">
              <option value="edge">🧠 Edge Nöral — Azure kalitesi (ÜCRETSİZ, limitsiz; sunucu vekili)</option>
              <option value="google">☁ Google Klasik — her makinede Türkçe (ücretsiz)</option>
              <option value="browser">🔊 Tarayıcı — klasik (Google/Microsoft, ücretsiz)</option>
              <option value="eleven">💎 ElevenLabs — en üst kalite (kendi anahtarın, 10dk/ay ücretsiz)</option>
              <option value="hf">🤗 HuggingFace — Kokoro vb. (ücretsiz token)</option>
            </select></div>
          <div class="g-vrow" id="g-dub-langrow"><span style="min-width:118px">Dublaj dili</span>
            <select class="big-select" id="g-dub-lang" style="flex:1; padding:9px 12px; font-size:13px">
              <option value="tr" selected>Türkçe (video + çeviri + seslendirme)</option>
              <option value="en">İngilizce</option><option value="de">Almanca</option>
              <option value="es">İspanyolca</option><option value="fr">Fransızca</option>
              <option value="ar">Arapça</option><option value="ru">Rusça</option><option value="it">İtalyanca</option>
              <option value="pt">Portekizce</option><option value="ja">Japonca</option>
            </select></div>
          <div class="g-vrow" id="g-row-voice"><span style="min-width:118px">Ses</span>
            <select class="big-select" id="g-voice" style="flex:1; padding:9px 12px; font-size:13px"></select>
            <button class="btn small" id="g-voice-refresh" title="ses listesini yenile">↻</button></div>
          <div class="g-vrow" id="g-row-eleven" hidden><span style="min-width:118px">ElevenLabs</span>
            <input id="g-eleven-key" type="password" placeholder="xi-api-key (ücretsiz hesaptan)" style="flex:1; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none">
            <input id="g-eleven-voice" type="text" placeholder="voice-id / boş = Rachel" style="width:170px; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none"></div>
          <div class="g-vrow" id="g-row-hf" hidden><span style="min-width:118px">HuggingFace</span>
            <input id="g-hf-token" type="password" placeholder="hf_… token (ücretsiz hesap)" style="flex:1; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none">
            <input id="g-hf-model" type="text" value="hexgrad/Kokoro-82M" style="width:190px; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none"></div>
          <div class="g-vrow"><span style="min-width:118px">Konuşma hızı</span>
            <input type="range" id="g-drate" min="0.5" max="1.8" step="0.05" value="1" style="flex:1">
            <b class="val" id="g-drate-v">1.00×</b></div>
          <div class="g-vrow"><span style="min-width:118px">Ses perdesi</span>
            <input type="range" id="g-dpitch" min="0.5" max="1.8" step="0.05" value="1" style="flex:1">
            <b class="val" id="g-dpitch-v">1.00</b></div>
          <div class="g-vrow"><span style="min-width:118px">Dublaj sesi</span>
            <input type="range" id="g-dvol" min="0" max="100" value="100" style="flex:1">
            <b class="val" id="g-dvol-v">100%</b></div>
          <div class="g-vrow"><span style="min-width:118px">Senkron ofset</span>
            <input type="range" id="g-doff" min="-5" max="5" step="0.25" value="0" style="flex:1">
            <b class="val" id="g-doff-v">0,00 sn</b></div>
          <label class="g-vrow" style="cursor:pointer" title="Hız sabit kalır; uzun cümleler erken başlatılır, konuşan cümle asla ortadan kesilmez, süreler ölçülüp ax+b/medyan modeliyle planlanır"><input type="checkbox" id="g-autofit" checked style="accent-color:var(--accent)">
            ⚡ <b>Mega Ses</b> senkron — sabit hız + akıllı erken başlatma</label>
          <div class="g-mega-stats" id="g-mega-stats" hidden></div>
          <div class="btnrow">
            <button class="btn accent" id="g-dub-start">🎙️ Dublajı başlat</button>
            <button class="btn" id="g-dub-pause" disabled>⏸ Duraklat</button>
            <button class="btn danger" id="g-dub-stop" disabled>⏹ Durdur</button>
            <button class="btn small" id="g-dub-test">🔊 Ses testi</button>
          </div>
          <div class="g-dub-now" id="g-dub-now">🎯 seçili dil · motor · ses · çeviri durumu burada görünür</div>
          <div class="g-engine-note" id="g-engine-note"></div>
        </div>

        <!-- ---- KLİP ---- -->
        <div class="g-dpanel" id="g-dp-clip" hidden>
          <div class="g-abrow">
            <span class="g-abbox">A <b id="g-ab-a" style="color:var(--blue)">--:--</b>
              <button class="btn small" data-set="A">⏱ şu an</button></span>
            <span class="g-abbox">B <b id="g-ab-b" style="color:var(--ok)">--:--</b>
              <button class="btn small" data-set="B">⏱ şu an</button></span>
            <button class="btn accent small" id="g-ab-loop">🔁 Döngü</button>
            <button class="btn small danger" id="g-ab-clear">temizle</button>
            <span class="chip" id="g-ab-info" hidden style="padding:4px 11px">0 tur · 0 sn</span>
          </div>
          <div class="g-abrow">
            <input id="g-ab-in" type="text" placeholder="mm:ss ya da sn" style="width:150px; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none">
            <button class="btn small" data-set-in="A">→ A</button>
            <button class="btn small" data-set-in="B">→ B</button>
            <span class="chip" style="padding:4px 11px">kısayol: I / O</span>
          </div>
          <div class="panel">
            <div class="subtitle" style="margin-top:0">Klibi çıkar (A→B)</div>
            <div class="btnrow" style="margin-top:4px">
              <button class="btn accent small" id="g-sh-cut" title="indirilmiş/önbellek dosyayı ffmpeg ile kes (saniyeler sürer, mp4) — canlı/yerel modda tarayıcı kaydına düşer">✂ Dosyayı kes</button>
              <button class="btn small" id="g-sh-rec" title="tarayıcıda A→B arasını GERÇEK ZAMANLI kaydeder (webm) — her modda çalışır">🎥 Tarayıcıda kaydet</button>
              <span class="chip" id="g-sh-state" hidden style="padding:4px 11px">…</span>
            </div>
            <div id="g-sh-out" style="margin-top:8px"></div>
          </div>
          <div class="panel">
            <div class="subtitle" style="margin-top:0">Klibi paylaş</div>
            <div class="btnrow" style="margin-top:4px">
              <button class="btn small" id="g-sh-link">🔗 Zaman linki</button>
              <button class="btn small" id="g-sh-embed">📦 Embed kodu</button>
              <button class="btn small" id="g-sh-quote">💬 Alıntı (Markdown)</button>
              <button class="btn small" id="g-sh-srt">⬇ Klip SRT</button>
              <button class="btn small" id="g-sh-addq">⭐ Alıntılara ekle</button>
              <button class="btn small" id="g-sh-ytdlp" title="gerçek dosya kırpma komutu (yt-dlp)">🛠 yt-dlp komutu</button>
            </div>
          </div>
          <div class="panel">
            <div class="subtitle" style="margin-top:0">Videoyu indir (kalite seç → gerçek dosya)</div>
            <div class="btnrow" style="margin-top:4px">
              <select class="big-select" id="g-dl-q" style="padding:9px 12px; font-size:13px">
                <option value="best">en iyi</option><option value="1080">1080p</option>
                <option value="720">720p</option><option value="360">360p</option><option value="240">240p</option>
              </select>
              <label class="chk"><input type="checkbox" id="g-dl-a"> yalnız ses</label>
              <button class="btn accent small" id="g-dl-go">⬇ İndir</button>
              <span class="chip" id="g-dl-state" hidden style="padding:4px 11px">sürüyor…</span>
            </div>
            <div class="g-dlbar" id="g-dl-bar" hidden><div style="width:0%"></div></div>
            <div id="g-dl-out" style="margin-top:8px"></div>
          </div>
          <div class="panel">
            <div class="subtitle" style="margin-top:0">⭐ Alıntı koleksiyonu <span class="chip" id="g-q-count" style="padding:2px 10px; margin-left:6px">0</span></div>
            <div id="g-qlist"><div class="g-anwait">henüz alıntı yok — A→B ayarla ve "Alıntılara ekle"ye bas</div></div>
            <div class="btnrow" style="margin-top:10px">
              <button class="btn small" id="g-q-md">⬇ Tümü Markdown</button>
              <button class="btn small" id="g-q-copy">📋 Kopyala</button>
              <button class="btn small danger" id="g-q-clear">🗑 Temizle</button>
            </div>
          </div>
        </div>

        <!-- ---- ANALİZ ---- -->
        <div class="g-dpanel" id="g-dp-an" hidden>
          <div class="btnrow" style="margin-top:0">
            <button class="btn accent big" id="g-an-run">🧠 İlginç Analiz Et</button>
            <span class="chip" style="padding:8px 14px">tıklayınca çalışır</span>
          </div>
          <div id="g-an-body"><div class="g-anwait">video yüklenince "Analiz Et"e bas — istatistikler, anahtar kelimeler,
            zaman yoğunluğu, en ilginç anlar, özet cümleleri ve SEO paketi hazırlanır.</div></div>
        </div>

        <!-- ---- YORUMLAR ---- -->
        <div class="g-dpanel" id="g-dp-cm" hidden>
          <div class="g-trhead">
            <select class="big-select" id="g-cm-sort" style="padding:9px 12px; font-size:13px">
              <option value="top">en popüler</option><option value="newest">en yeni</option>
            </select>
            <input id="g-cm-max" type="number" value="500" min="10" style="width:96px; padding:9px 12px; border-radius:9px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none" title="hedef yorum sayısı">
            <button class="btn accent small" id="g-cm-start">💬 Çek + Analiz Et</button>
            <button class="btn small danger" id="g-cm-stop" hidden>⏹ Durdur</button>
          </div>
          <div class="g-info" id="g-cm-state" style="margin:0 0 8px">— yorumlar ARKADA çekilir, sen bu sırada diğer her şeyi kullanmaya devam edebilirsin</div>
          <div class="g-trhead" style="border:none; padding-top:0">
            <label class="mono" style="font-size:12px; color:var(--muted)">🏆 en beğenilen: <input id="g-cm-topn" type="number" value="3" min="1" max="50" style="width:64px; padding:6px 9px; border-radius:8px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none"> yorum</label>
            <label class="mono" style="font-size:12px; color:var(--muted)">👤 en aktif: <input id="g-cm-authn" type="number" value="5" min="1" max="50" style="width:64px; padding:6px 9px; border-radius:8px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none"> kişi</label>
          </div>
          <div id="g-cm-body"><div class="g-anwait">analiz bekleniyor…</div></div>
        </div>
        <!-- ---- GODMOD ENGINE (v1.6.0) ---- -->
        <div class="g-dpanel" id="g-dp-gm" hidden>
          <div class="g-trhead">
            <input id="g-gm-q" type="text" class="quickfilter" style="flex:1" placeholder="🎯 kümeler (sorgular) — virgülle: music video, gaming highlights, kids cartoon" value="music video,gaming highlights,football highlights,python tutorial">
            <button class="btn small accent" id="g-gm-scan">📡 Tara</button>
            <button class="btn small danger" id="g-gm-stop" hidden>⏹ Durdur</button>
          </div>
          <div class="g-trhead" style="border:none; padding-top:0">
            <label class="mono" style="font-size:12px; color:var(--muted)">pencereler:</label>
            <select class="big-select" id="g-gm-win" multiple size="1" style="padding:6px 10px; font-size:12px" title="Ctrl ile çoklu seçim">
              <option value="hour" selected>son 1 saat</option>
              <option value="today" selected>bugün</option>
              <option value="week" selected>bu hafta</option>
              <option value="month" selected>bu ay</option>
            </select>
            <label class="mono" style="font-size:12px; color:var(--muted)">pencere başı:</label>
            <input id="g-gm-per" type="number" value="12" min="3" max="40" style="width:64px; padding:6px 9px; border-radius:8px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none" title="her pencereden en fazla kaç video">
            <label class="mono" style="font-size:12px; color:var(--muted)"><input type="checkbox" id="g-gm-enrich" checked> zenginleştir (kesin izlenme+tarih)</label>
          </div>
          <div class="g-info" id="g-gm-state" style="margin:0 0 8px">— küme × pencere tara → eğri (Theil-Sen) + z-skor + P(top %10) + Δviews (ölçüm) + öneriler (bayraklı). Sıfır AI/ML — her formül görülebilir.</div>
          <div class="g-trhead" style="border:none; padding-top:0">
            <select class="big-select" id="g-gm-file" style="padding:6px 10px; font-size:12px; max-width:240px" title="snapshot seç (analyze için)"><option value="">— snapshot yok —</option></select>
            <button class="btn small" id="g-gm-an">🧠 Analiz Et</button>
            <select class="big-select" id="g-gm-file2" style="padding:6px 10px; font-size:12px; max-width:240px" title="ikinci snapshot (Δviews için)"><option value="">— ikinci snapshot —</option></select>
            <button class="btn small" id="g-gm-vel">⚡ GERÇEK Hız (Δviews)</button>
            <button class="btn small ghost" id="g-gm-rl">↻</button>
          </div>
          <!-- v1.7.0: KEŞİF v2.0 — 5-faktörlü şeffaf skor (kanıt × momentum × özgüllük × çeşitlilik × özgünlük), saf rakam/yıl asla konu değil, tek kanal spam reddi, Türkçe tokenizer, TR/EN bölge -->
          <div class="g-trhead" style="border:none; padding:10px; background:rgba(255,60,90,.07); border-radius:10px">
            <button class="btn small accent" id="g-gm-disc" title="SIFIR girdi: tarafsız tohum aramalarıyla bugünün yüklemeleri taranır, konular başlıklardan OTOMATİK çıkarılır (5-faktörlü şeffaf skor: kanıt × momentum × özgüllük × çeşitlilik × özgünlük), her konu hafta/ay/yıl penceresinde derinleştirilir → ISI sıralı EYLEM planı: 'şu konuda 1 hafta içinde video yap' + kanıt videolar + yayın saatleri + P(top %10). v2.0: '2026' gibi saf rakam konu olamaz, tek kanal spam reddedilir, kartta NEDEN BU KONU kırılımı gösterilir">🔎 KEŞİF v2 — konu yazmadan trend bul</button>
            <label class="mono" style="font-size:12px; color:var(--muted)">konu sayısı:</label>
            <input id="g-gm-dk" type="number" value="6" min="3" max="10" style="width:54px; padding:6px 9px; border-radius:8px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none" title="en fazla kaç konu çıkarılsın">
            <label class="mono" style="font-size:12px; color:var(--muted)">bölge:</label>
            <select id="g-gm-dl" class="big-select" style="padding:6px 10px; font-size:12px" title="keşif hangi YouTube bölgesinde/dilinde tarama yapsın? TR = Türkiye trendleri (başlıklar Türkçe gelir), EN = küresel/İngilizce">
              <option value="tr" selected>🇹🇷 Türkiye</option>
              <option value="en">🌍 Global (EN)</option>
            </select>
            <span class="chip" id="g-gm-disc-state" hidden style="padding:4px 11px">…</span>
            <button class="btn small danger" id="g-gm-disc-stop" hidden>⏹</button>
          </div>
          <!-- v1.6.3: MOTOR SAĞLAMASI (sentetik öz-test) + TAHMİN DEFTERİ (1 hafta günlük doğrulama) -->
          <div class="g-trhead" style="border:none; padding:10px; background:rgba(80,180,255,.06); border-radius:10px">
            <button class="btn small" id="g-gm-selftest" title="Motor matematiği BİLİNEN GERÇEK (sentetik) veriyle denetlenir: β/C geri kazanımı, P(top%10) kalibrasyonu, jackknife β güven aralığı, Wilson alt sınır, dairesel yayın saati, katlanma süresi, keşif kümeleme. Ağ YOK — deterministik, her çalıştırmada aynı sonuç">🔬 MOTOR SAĞLAMASI (öz-test)</button>
            <button class="btn small" id="g-gm-defter" title="Deftere yazılan 'ŞUNU YAP' önerileri: her gün DOĞRULA → kanıt videoların bugünkü izlenmeleri yeniden ölçülür, beklenen eğriyle karşılaştırılır → TUTTU / TUTMADI. Konu SICAK/ILIK/SOĞUK">📕 TAHMİN DEFTERİ</button>
            <span class="chip" id="g-gm-defter-state" hidden style="padding:4px 11px">…</span>
          </div>
          <div id="g-gm-body"><div class="g-anwait">motor bekleniyor — tara ya da analiz et</div></div>
        </div>

        <!-- ---- 🏷️ ETİKET MOTORU (v1.8.0 — kullanıcı isteği) ---- -->
        <div class="g-dpanel" id="g-dp-tag" hidden>
          <div class="g-trhead">
            <select class="big-select" id="g-tag-mode" style="padding:6px 10px; font-size:12px" title="KONU: aradığın konu/oyun adındaki en iyi videoların etiketleri · CANLI: şu an trenddeki videoların etiketleri (bölge ayarına göre TR/Global)">
              <option value="topic" selected>🔎 KONU — arama sonucu etiketleri</option>
              <option value="trending">🔥 CANLI — trenddeki videoların etiketleri</option>
            </select>
            <input id="g-tag-q" type="text" class="quickfilter" style="flex:1" placeholder="🏷️ konu / oyun adı — ör. minecraft, gta 6, turkish rap" value="minecraft">
          </div>
          <div class="g-trhead" style="border:none; padding-top:0">
            <label class="mono" style="font-size:12px; color:var(--muted)">video sayısı:</label>
            <input id="g-tag-n" type="number" value="100" min="10" max="500" step="10" style="width:70px; padding:6px 9px; border-radius:8px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none" title="en iyi kaç videonun etiketi incelensin? (10-500; her video için ~0.3 sn + ağ süresi)">
            <label class="mono" style="font-size:12px; color:var(--muted)">sıralama:</label>
            <select class="big-select" id="g-tag-sort" style="padding:6px 10px; font-size:12px">
              <option value="relevance" selected>alaka</option>
              <option value="views">izlenme</option>
              <option value="date">tarih</option>
            </select>
            <label class="mono" style="font-size:12px; color:var(--muted)">pencere:</label>
            <select class="big-select" id="g-tag-win" style="padding:6px 10px; font-size:12px">
              <option value="" selected>tümü</option>
              <option value="today">bugün</option>
              <option value="week">bu hafta</option>
              <option value="month">bu ay</option>
            </select>
            <label class="mono" style="font-size:12px; color:var(--muted)">bölge:</label>
            <select class="big-select" id="g-tag-lang" style="padding:6px 10px; font-size:12px">
              <option value="tr" selected>🇹🇷 TR</option>
              <option value="en">🌍 EN</option>
            </select>
            <button class="btn small accent" id="g-tag-start">🏷️ Etiketleri Çek</button>
            <button class="btn small danger" id="g-tag-stop" hidden>⏹ Durdur</button>
            <span class="chip" id="g-tag-state" hidden style="padding:4px 11px">…</span>
          </div>
          <div class="g-info" id="g-tag-info" style="margin:0 0 8px">— etiketler videonun GERÇEK keywords listesinden okunur (player). DEĞER = kullanım% × log10(10+medyan hız) × çeşitlilik. Dürüst not: etiketler keşfetmede küçük rol oynar (başlık/açıklama baskın) — bu motor 'bu konuda kim ne kullanıyor' sorusuna ÖLÇÜLMÜŞ cevap verir.</div>
          <div id="g-tag-body"><div class="g-anwait">konu yaz ya da CANLI seç → 🏷️ Etiketleri Çek</div></div>
        </div>

        <!-- ---- 🤖 AI ANALİZ (v1.8.0 — kullanıcı isteği: 'algoritma ölçer, AI yorumlar') ---- -->
        <div class="g-dpanel" id="g-dp-ai" hidden>
          <div class="g-trhead" style="padding:10px; background:rgba(155,120,255,.07); border-radius:10px">
            <select class="big-select" id="g-ai-preset" style="padding:6px 10px; font-size:12px" title="hazır sağlayıcı — seçince uç/model boşlukları dolar">
              <option value="zai" selected>Z.ai GLM</option>
              <option value="openai">OpenAI</option>
              <option value="ollama">Ollama (yerel — anahtar gerekmez)</option>
              <option value="custom">Özel uç</option>
            </select>
            <input id="g-ai-url" type="text" class="quickfilter" style="flex:1; min-width:180px" placeholder="uç adresi — https://api.z.ai/api/paas/v4/chat/completions" title="OpenAI-uyumlu chat/completions adresi">
            <input id="g-ai-model" type="text" class="quickfilter" style="width:150px" placeholder="model — glm-4.6" title="model adı">
            <input id="g-ai-key" type="password" class="quickfilter" style="width:170px" placeholder="API anahtarı (yerelde kalır)" title="anahtar PANELE kaydedilir, tarayıcıya asla gönderilmez — yalnız sunucudan uca gider">
            <button class="btn small" id="g-ai-save" title="ayarları sunucuya kaydet (panel_jobs/panel_settings.json)">💾 Kaydet</button>
            <button class="btn small" id="g-ai-test" title="uçla mini bir mesaj dene — bağlantı/anahtar/model doğrulanır">🔌 Test</button>
            <button class="btn small ghost" id="g-ai-keyclear" title="kaydedilmiş anahtarı sil">🗑 Anahtar</button>
          </div>
          <div class="g-info" id="g-ai-cfginfo" style="margin:6px 0 8px">— ALGORİTMA ölçer (sıfır AI motoru), AI yorumlar. Anahtar YERELDE kalır; AI kapalıysa panelin hiçbir ölçümü bozulmaz.</div>
          <div class="g-trhead" style="border:none; padding-top:0">
            <select class="big-select" id="g-ai-src" style="padding:6px 10px; font-size:12px" title="neyi analiz etsin? seçim sonucu otomatik bağlam olarak soruya eklenir">
              <option value="free" selected>💬 Serbest soru</option>
              <option value="kesif">🔎 Son KEŞİF sonucu</option>
              <option value="etiket">🏷️ Son ETİKET sonucu</option>
              <option value="motor">🧠 Son MOTOR analizi</option>
            </select>
            <button class="btn small accent" id="g-ai-run">🤖 AI'a Sor</button>
            <span class="chip" id="g-ai-state" hidden style="padding:4px 11px">…</span>
          </div>
          <textarea id="g-ai-q" rows="3" placeholder="soru — ör: hangi konuda video çekmeliyim, başlık nasıl olmalı? (bağlam seçilirse motor ölçümleri otomatik eklenir)" style="width:100%; resize:vertical; padding:9px 12px; border-radius:10px; background:var(--surface2); color:var(--text); border:1px solid var(--border2); outline:none; font-size:13px"></textarea>
          <div id="g-ai-out" style="margin-top:10px"><div class="g-anwait">AI kapalı ya da ayarlanmamış olabilir — önce uç/model/anahtar gir, 🔌 Test ile doğrula</div></div>
        </div>

      </div>
    </div>
  </div>

  <button class="btn danger g-cinema-exit" id="g-cinema-exit">✕ Sinemayı kapat (Esc)</button>

  <div class="g-palwrap" id="g-palwrap">
    <div class="g-pal">
      <input id="g-pal-in" placeholder="komut yaz… (ör: hız 1.5, çevir tr, dublaj başlat, sinema, video: jNQXAC9IVRw, lab 5)" autocomplete="off">
      <div class="plist" id="g-pal-list"></div>
    </div>
  </div>

  <!-- v1.5.1: 🐞 DEBUG KAYITLARI — kayan pencere (g-dbg-btn ile açılır) -->
  <div class="g-dbg" id="g-dbg" hidden>
    <div class="g-dbg-head">
      <b>🐞 Debug Kayıtları</b>
      <span class="chip" id="g-dbg-n" style="padding:2px 10px">0</span>
      <span style="color:var(--muted2); font-size:12px">api · tts · çeviri · dublaj · oynatıcı · hatalar</span>
      <div style="flex:1"></div>
      <button class="btn small" id="g-dbg-copy">📋 Kopyala</button>
      <button class="btn small accent" id="g-dbg-save">⬇ .txt Kaydet</button>
      <button class="btn small danger" id="g-dbg-clear">🗑 Temizle</button>
      <button class="btn small ghost" id="g-dbg-close">✕ Kapat</button>
    </div>
    <div class="g-dbg-cats" id="g-dbg-cats"></div>
    <div class="g-dbg-list" id="g-dbg-list">— henüz kayıt yok —</div>
    <div class="g-dbg-foot">
      <label class="chk" style="font-size:12px"><input type="checkbox" id="g-dbg-mirror"> konsola da yaz</label>
      <span style="color:var(--muted2); font-size:12px">son 5000 kayıt tutulur — .txt olarak tamamı indirilir</span>
    </div>
  </div>
</section>

<!-- ============================================================ VIDEO -->
<section id="page-video" class="page">
  <h1>Video <span>Merkezi</span></h1>
  <p class="muted">Link veya ID gir; künyesini çıkar, transkriptini al, yorumlarını çek, beğenenleri sondajla.</p>
  <div class="searchbar">
    <input id="v-input" type="text" placeholder="https://youtu.be/jNQXAC9IVRw ya da video ID">
    <button class="btn accent big" id="v-data">📋 Künye</button>
    <button class="btn big" id="v-tr">📝 Transkript</button>
    <button class="btn big" id="v-cm">💬 Yorumlar</button>
    <button class="btn big" id="v-lk">👍 Beğenenler</button>
  </div>

  <!-- künye -->
  <div id="v-data-mount"></div>

  <!-- transkript -->
  <div class="panel" id="v-tr-panel" hidden>
    <div class="subtitle">Transkript ayarları</div>
    <div class="grid3">
      <div class="fgroup"><label>Dil</label><input id="tr-lang" type="text" placeholder="ör. tr, en-US (boş = ilk manuel)"></div>
      <div class="fgroup"><label>Çeviri (translate)</label><input id="tr-translate" type="text" placeholder="ör. en, tr (boş = çevirme)"></div>
      <div class="fgroup"><label>Biçim</label><select id="tr-format"><option>text</option><option>srt</option><option>vtt</option><option>json</option></select></div>
      <div class="fgroup"><label>Backend</label><select id="tr-backend"><option>auto</option><option>web</option><option>innertube</option><option>invidious</option><option>piped</option></select></div>
      <div class="fgroup"><label>Zaman damgaları</label><select id="tr-ts"><option value="0">kapalı</option><option value="1">[SS:DD.SSS] ekle</option></select></div>
      <div class="fgroup"><label>Zaman aşımı (sn)</label><input id="tr-timeout" type="number" value="25"></div>
    </div>
    <div class="btnrow">
      <button class="btn" id="tr-list">🌐 Dilleri listele</button>
      <button class="btn accent" id="tr-run">📝 Transkripti çek</button>
    </div>
    <div id="tr-out" class="out"></div>
  </div>

  <!-- yorumlar -->
  <div class="panel" id="v-cm-panel" hidden>
    <div class="subtitle">Yorum çekme ayarları</div>
    <div class="grid3">
      <div class="fgroup"><label>Sıralama</label><select id="cm-sort"><option value="newest">en yeni</option><option value="top">en popüler</option><option value="both">ikisi</option></select></div>
      <div class="fgroup"><label>Hedef yorum sayısı</label><input id="cm-max" type="number" value="10000"></div>
      <div class="fgroup"><label>Zincir (thread)</label><input id="cm-threads" type="number" value="8" min="1" max="64"></div>
      <div class="fgroup"><label>Her üst yorumun yanıtları (0 = otomatik çekme yok)</label><input id="cm-replies" type="number" value="0" title="0 = yanıtlar otomatik çekilmez; sonuç listesinde 💬'e tıklayınca tek tek çekilir"></div>
      <div class="fgroup"><label>Yazar filtresi (UC-id veya isim)</label><input id="cm-author" type="text" placeholder="ör. UCxxxx… ya da Ahmet"></div>
      <div class="fgroup"><label>İstek/sn tavanı</label><input id="cm-pace" type="number" value="0" step="0.5"></div>
      <div class="fgroup"><label>Gecikme (sn)</label><input id="cm-delay" type="number" value="0" step="0.1"></div>
      <div class="fgroup"><label>403 duvar uykusu (sn)</label><input id="cm-wall" type="number" value="0"></div>
      <div class="fgroup"><label>Dil (hl)</label><input id="cm-lang" type="text" placeholder="tr"></div>
      <div class="fgroup" style="grid-column: span 2"><label>Bu iş için proxy (boş = genel ayar)</label><input id="cm-proxy" type="text" placeholder="http:// | socks5://sunucu:port"></div>
    </div>
    <p class="muted" style="margin:8px 0 0">İpucu: <b>💬 N</b>'ye tıklayınca o yorumun yanıtları <b>tek tıkla çekilip kartın altında açılır</b> (yanıtları hiç çekmeden biten işlerde bile) — 19 üst + 8 yanıt = 27 gibi toplamlar böyle kapanır.</p>
    <button class="btn accent big" id="cm-run">💬 Yorumları çekmeyi başlat</button>
  </div>
  <div id="cm-jobmount"></div>

  <!-- beğenenler -->
  <div id="v-lk-mount"></div>
</section>

<!-- ============================================================ KANAL -->
<section id="page-kanal" class="page">
  <h1>Kanal <span>Videoları</span></h1>
  <p class="muted">Bir kanalın TÜM videolarını çek: pencere katmanı (~20.000'e kadar hızlı) + sekmeler (sonsuz yürüyüş). @handle, URL, UC-id ya da düz ad.</p>
  <div class="searchbar">
    <input id="ch-input" type="text" placeholder="@kanaladi ya da https://youtube.com/@kanal ya da UC…">
    <button class="btn accent big" id="ch-run">📺 Çekmeye başla</button>
  </div>
  <div class="panel adv" id="ch-adv" hidden>
    <div class="hintbar"><span class="linklike" id="ch-adv-toggle">⚙️ Hız ve sekmeler ⌄</span></div>
    <div class="grid3" id="ch-adv-body" hidden>
      <div class="fgroup"><label>Zincir sayısı</label><input id="ch-threads" type="number" value="16" min="1" max="64"></div>
      <div class="fgroup"><label>Hedef video (0=sınırsız)</label><input id="ch-max" type="number" value="0"></div>
      <div class="fgroup"><label>İstek/sn tavanı</label><input id="ch-pace" type="number" value="0" step="0.5"></div>
      <div class="fgroup"><label>403 duvar uykusu (sn)</label><input id="ch-wall" type="number" value="60"></div>
      <div class="fgroup" style="grid-column: span 2"><label>Sekmeler</label>
        <div class="checks">
          <label class="chk"><input type="checkbox" id="ch-tab-videos" checked> videolar</label>
          <label class="chk"><input type="checkbox" id="ch-tab-shorts" checked> shorts</label>
          <label class="chk"><input type="checkbox" id="ch-tab-live" checked> canlı</label>
          <label class="chk"><input type="checkbox" id="ch-tab-force"> zorla (pencere yeterli olsa da)</label>
        </div>
      </div>
      <div class="fgroup"><label>Yalnız pencere sondajı</label>
        <div class="checks"><label class="chk"><input type="checkbox" id="ch-probe"> sayma, çekme (sadece ölç)</label></div>
      </div>
      <div class="fgroup" style="grid-column: span 2"><label>Bu iş için proxy (boş = genel ayar)</label><input id="ch-proxy" type="text" placeholder="http:// | socks5://sunucu:port"></div>
    </div>
  </div>
  <div id="ch-jobmount"></div>
</section>

<!-- ============================================================ İNDİR -->
<section id="page-indir" class="page">
  <h1>Video <span>İndir</span></h1>
  <p class="muted">innertube (6 istemci) → piped kaynak zinciri ile indir. Kaliteyi seç, canlı ilerlemeyi izle.</p>
  <div class="searchbar">
    <input id="dl-input" type="text" placeholder="video URL veya ID">
    <select id="dl-quality" class="big-select">
      <option value="best">en iyi</option>
      <option value="1080">1080p</option>
      <option value="720">720p</option>
      <option value="360">360p</option>
      <option value="240">240p</option>
    </select>
    <label class="chk"><input type="checkbox" id="dl-audio"> yalnız ses</label>
    <button class="btn accent big" id="dl-run">⬇️ İndir</button>
  </div>
  <div id="dl-jobmount"></div>
</section>

<!-- ============================================================ BAĞLANTI -->
<section id="page-baglanti" class="page">
  <h1>Bağlantı <span>&amp; Kimlik</span></h1>
  <p class="muted">VPN/proxy + tarayıcı parmak izi kombinasyonları. Her iş kendi proxy'sini kullanabilir ya da genel ayarı kullanır.</p>

  <div class="panel">
    <div class="subtitle">Genel bağlantı ayarı (varsayılan proxy)</div>
    <div class="grid3">
      <div class="fgroup" style="grid-column: span 2"><label>Proxy (http:// | https:// | socks5://kullanıcı:şifre@sunucu:port)</label>
        <input id="net-proxy" type="text" placeholder="boş = doğrudan bağlantı"></div>
      <div class="fgroup"><label>&nbsp;</label><button class="btn accent" id="net-save">💾 Kaydet</button></div>
    </div>
    <div class="btnrow">
      <button class="btn" id="net-ip">🌐 IP kontrolü (bu bağlantıyla çıkış)</button>
    </div>
    <div id="net-ip-out" class="out"></div>
  </div>

  <div class="panel">
    <div class="subtitle">Tarayıcı kimliği üreteci (fingerprint)</div>
    <div class="grid3">
      <div class="fgroup"><label>Tarayıcı</label><select id="id-browser"><option value="auto">rastgele</option><option>chrome</option><option>edge</option><option>safari</option><option>firefox</option></select></div>
      <div class="fgroup"><label>İşletim sistemi</label><select id="id-os"><option value="auto">rastgele</option><option>windows</option><option>macos</option><option>linux</option><option>android</option><option>ios</option></select></div>
      <div class="fgroup"><label>Yerel ayar</label><input id="id-locale" type="text" placeholder="rastgele (ör. tr-TR)"></div>
      <div class="fgroup"><label>Adet</label><input id="id-count" type="number" value="3" min="1" max="20"></div>
    </div>
    <div class="btnrow">
      <button class="btn accent" id="id-gen">🎲 Kimlik üret</button>
      <button class="btn" id="id-use-ua" title="Üretilen ilk kimliğin User-Agent'ını arama işlerinde kullan">Bu UA'yı kullan</button>
    </div>
    <div id="id-out" class="out"></div>
  </div>

  <div class="panel">
    <div class="subtitle">Stealth GET (kimlik + proxy ile herhangi bir URL)</div>
    <div class="grid3">
      <div class="fgroup" style="grid-column: span 2"><label>URL</label><input id="st-url" type="text" placeholder="https://www.youtube.com/"></div>
      <div class="fgroup"><label>&nbsp;</label><button class="btn" id="st-run">🛡️ Gönder</button></div>
    </div>
    <div id="st-out" class="out"></div>
  </div>
</section>

<!-- ============================================================ BENCHMARK -->
<section id="page-benchmark" class="page">
  <h1>⚡ Hız <span>Benchmark</span></h1>
  <p class="muted">Aynı iş yükünü TÜM hız modlarında koş, kendi makinende hangi modun kaç sonuç/sn verdiğini gör. mod_6 <b>AI_TOOLS VPN'lerini otomatik bağlar</b> (önce zaten açık olan opera/warp/hola proxy'si, yoksa Python ile opera→warp başlatır, sonra kapatır) — sonuç her koşuda panel_jobs/benchmarks/ altına kaydedilir.</p>

  <div class="panel">
    <div class="subtitle">İş yükü</div>
    <div class="grid3">
      <div class="fgroup"><label>Ölçülecek işlem</label>
        <select id="bm-workload"><option value="search">arama</option><option value="comments">yorumlar</option><option value="channel">kanal videoları</option></select></div>
      <div class="fgroup" style="grid-column: span 2"><label id="bm-target-label">Sorgu</label>
        <input id="bm-target-input" type="text" value="youtube" placeholder="aranacak sorgu"></div>
      <div class="fgroup"><label id="bm-target-num-label">Hedef sonuç (arama)</label>
        <input id="bm-target" type="number" value="120" min="10"></div>
      <div class="fgroup"><label>Dil (hl)</label><input id="bm-lang" type="text" value="tr"></div>
      <div class="fgroup"><label>Bu iş için proxy (boş = genel ayar)</label>
        <input id="bm-proxy" type="text" placeholder="mod_6 VPN yoksa bu proxy'yi dener"></div>
      <div class="fgroup"><label>VPN kaynağı (mod_6)</label>
        <select id="bm-vpn">
          <option value="auto">auto — önerilen (yerel → opera → warp → warp-cli)</option>
          <option value="opera">opera VPN (Python · Windows'ta da çalışır)</option>
          <option value="warp">warp / wireproxy (Python · SOCKS5)</option>
          <option value="warp-cli">warp-cli (kurulu resmî istemci)</option>
          <option value="off">kapalı (mod_6 VPN'siz ölçer)</option>
        </select></div>
      <div class="fgroup" style="grid-column: span 2"><label>AI_TOOLS klasörü (mod_6 VPN — boş = otomatik bulunur)</label>
        <input id="bm-aitools" type="text" placeholder="ör. C:\Users\adın\Downloads\AI_TOOLS — Net_VPN/opera_vpn.py burada aranır; bir kez girilince hatırlanır"></div>
    </div>

    <div class="subtitle">Modlar (hepsi işaretli = tüm modlarda benchmark)</div>
    <div class="modgrid" id="bm-modes">
      <div class="modcard on" data-mode="mod_1"><div class="mico">🐢</div><div><div class="mname">mod_1 · temel</div><div class="mdesc">tek zincir · gecikmesiz · parite UA</div></div></div>
      <div class="modcard on" data-mode="mod_2"><div class="mico">⏱️</div><div><div class="mname">mod_2 · gecikmeli</div><div class="mdesc">0,05 sn aralık (yumuşatma optimumu)</div></div></div>
      <div class="modcard on" data-mode="mod_3"><div class="mico">🧵</div><div><div class="mname">mod_3 · çoklu</div><div class="mdesc">8 paralel zincir</div></div></div>
      <div class="modcard on" data-mode="mod_4"><div class="mico">🎭</div><div><div class="mname">mod_4 · parmak izli</div><div class="mdesc">her istekte farklı tarayıcı kimliği</div></div></div>
      <div class="modcard on" data-mode="mod_5"><div class="mico">🚦</div><div><div class="mname">mod_5 · pace'li</div><div class="mdesc">10 istek/sn tavan + 403 uykusu</div></div></div>
      <div class="modcard on" data-mode="mod_6"><div class="mico">🛰️</div><div><div class="mname">mod_6 · VPN'li</div><div class="mdesc">AI_TOOLS VPN otomatik (opera/warp/warp-cli) → ölç → kapat</div></div></div>
      <div class="modcard on" data-mode="mod_7"><div class="mico">🚀</div><div><div class="mname">mod_7 · kombin</div><div class="mdesc">parmak izi + 8 zincir + 15/sn pace</div></div></div>
    </div>

    <div class="btnrow" style="margin-top:14px">
      <button class="btn accent big" id="bm-run">▶ Tüm modları koş</button>
      <button class="btn big" id="bm-vpn-test">🛰️ VPN bağlantı testi</button>
      <span class="muted" style="font-size:12.5px">Her mod ayrı koşulur, saniye/sonuç/hız canlı tabloda akar; bitince panel_jobs/benchmarks/ altına kaydedilir. VPN testi: seçili kaynağı dene → IP önce/sonra → kapat (Python AI_TOOLS klasörü otomatik aranır: diskler, Masaüstü, İndirilenler, Belgeler).</span>
    </div>
    <div id="bm-vpn-test-out" hidden style="margin-top:10px"></div>
  </div>

  <div id="bm-jobmount"></div>

  <div class="panel">
    <div class="subtitle">Benchmark geçmişi (kayıtlı sonuçlar)</div>
    <div class="btnrow"><button class="btn" id="bm-hist-btn">🔄 Geçmişi yenile</button></div>
    <div id="bm-hist"><div class="empty">henüz kayıtlı benchmark yok</div></div>
  </div>
</section>

<!-- ============================================================ İŞLER -->
<section id="page-isler" class="page">
  <h1>İş <span>Yönetimi</span></h1>
  <p class="muted">Tüm çekim işleri: duraklat, durdur, kaldığı yerden devam et, dosyaları indir.</p>
  <div id="jobs-table"></div>
  <div id="jobs-viewer-mount"></div>
</section>

</main>
</div>

<div id="toast-box"></div>
<script src="app.js"></script>
<script src="godmod.js"></script>
</body>
</html>
)asset_index_html";

/* app.js — 68799 bayt */
static const char *const ASSET_APP_JS =
    R"asset_app_js(/* YouTube Panel — uygulama katmanı (vanilla JS, bağımlılık yok) */
"use strict";

/* ---------------------------------------------------------------- yardımcılar */
const $ = (s, r) => (r || document).querySelector(s);
const $$ = (s, r) => Array.from((r || document).querySelectorAll(s));
const esc = (s) => String(s == null ? "" : s).replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
const fmtN = (n) => { n = Number(n) || 0; return n.toLocaleString("tr-TR"); };
const fmtK = (n) => {
  n = Number(n) || 0;
  if (n >= 1e9) return (n / 1e9).toFixed(1).replace(".", ",") + " Mr";
  if (n >= 1e6) return (n / 1e6).toFixed(1).replace(".", ",") + " Mn";
  if (n >= 1e3) return (n / 1e3).toFixed(1).replace(".", ",") + " B";
  return String(n);
};
const fmtDur = (s) => {
  s = Number(s); if (!(s >= 0)) return "";
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = Math.floor(s % 60);
  return h ? `${h}:${String(m).padStart(2,"0")}:${String(x).padStart(2,"0")}` : `${m}:${String(x).padStart(2,"0")}`;
};
const fmtBytes = (b) => { b = Number(b)||0; if (b >= 1e9) return (b/1e9).toFixed(2)+" GB"; if (b >= 1e6) return (b/1e6).toFixed(1)+" MB"; if (b >= 1e3) return (b/1e3).toFixed(1)+" KB"; return b+" B"; };
const fmtElapsed = (s) => { s = Math.floor(Number(s)||0); if (s < 60) return s+" sn"; if (s < 3600) return Math.floor(s/60)+" dk "+(s%60)+" sn"; return Math.floor(s/3600)+" sa "+Math.floor((s%3600)/60)+" dk"; };

function toast(msg, cls) {
  const box = $("#toast-box");
  const t = document.createElement("div");
  t.className = "toast " + (cls || "");
  t.innerHTML = msg;
  box.appendChild(t);
  setTimeout(() => { t.style.opacity = "0"; t.style.transition = "opacity .4s"; setTimeout(() => t.remove(), 400); }, 4200);
}

/* --------------------------------------------------- yükleme yaşı (saat) */
// "3 gün önce" / "2 hafta önce yayınlandı" / "streamed 5 years ago" → saat
function ageHours(p) {
  if (!p) return null;
  const s = String(p).toLowerCase();
  const m = s.match(/(\d+)\s*(saniye|second|dakika|minute|dk|saat|hour|gün|gun|day|hafta|week|ay|month|yıl|yil|year)/);
  if (!m) return null;
  const n = parseInt(m[1]) || 0;
  const u = m[2];
  if (u === "hafta" || u === "week") return n * 168;
  if (u === "yıl" || u === "yil" || u === "year") return n * 8760;
  if (u === "ay" || u === "month") return n * 730;
  if (u === "gün" || u === "gun" || u === "day") return n * 24;
  if (u === "saat" || u === "hour") return n;
  if (u === "dakika" || u === "minute" || u === "dk") return n ? 1 : 0;
  return 0;
}

/* ------------------------------------------------------- panoya kopyalama */
function fallbackCopy(s, what) {
  const ta = document.createElement("textarea");
  ta.value = s;
  ta.style.cssText = "position:fixed;opacity:0;left:-999px";
  document.body.appendChild(ta);
  ta.select();
  try { document.execCommand("copy"); toast((what || "metin") + " kopyalandı ✓", "ok"); }
  catch { toast("kopyalanamadı — tarayıcı izni gerekli", "err"); }
  ta.remove();
}
function copyText(s, what) {
  s = String(s == null ? "" : s);
  if (!s) { toast("kopyalanacak metin yok", "err"); return; }
  if (navigator.clipboard && navigator.clipboard.writeText)
    navigator.clipboard.writeText(s).then(() => toast((what || "metin") + " kopyalandı ✓", "ok")).catch(() => fallbackCopy(s, what));
  else fallbackCopy(s, what);
}

/* --------------------------------------------------------- sağ tık menüsü */
const CTX = { el: null };
function ensureCtx() {
  if (CTX.el) return CTX.el;
  const el = document.createElement("div");
  el.id = "ctxmenu";
  el.hidden = true;
  document.body.appendChild(el);
  CTX.el = el;
  return el;
}
function openCtx(x, y, items) {
  const el = ensureCtx();
  el.innerHTML = items.map((it, i) => it === "-"
    ? `<div class="ctxsep"></div>`
    : `<div class="ctxitem" data-i="${i}">${it.icon || "•"} ${esc(it.label)}</div>`).join("");
  el.hidden = false;
  const r = el.getBoundingClientRect();
  el.style.left = Math.max(6, Math.min(x, innerWidth - r.width - 8)) + "px";
  el.style.top = Math.max(6, Math.min(y, innerHeight - r.height - 8)) + "px";
  $$(".ctxitem", el).forEach(d => d.onclick = () => { closeCtx(); items[+d.dataset.i].fn(); });
}
function closeCtx() { if (CTX.el) CTX.el.hidden = true; }
document.addEventListener("click", e => { if (CTX.el && !CTX.el.hidden && !e.target.closest("#ctxmenu")) closeCtx(); });
document.addEventListener("keydown", e => { if (e.key === "Escape") closeCtx(); });
window.addEventListener("resize", closeCtx);
window.addEventListener("scroll", closeCtx, true);

// sonuç kartı için menü: bağlantı kopyala, YouTube'da aç, künye, yorumlar,
// transkript, indir, kanal videoları
function cardMenu(ev, x) {
  ev.preventDefault(); ev.stopPropagation();
  const vid = x.id || x.video_id || "";
  const isShort = x.kind === "short";
  const vUrl = vid
    ? (isShort ? `https://www.youtube.com/shorts/${vid}` : `https://www.youtube.com/watch?v=${vid}`)
    : (x.url || "");
  const chUrl = x.channel_id ? `https://www.youtube.com/channel/${x.channel_id}` : "";
  const items = [];
  if (vUrl) {
    items.push({ icon: "🔗", label: "Bağlantıyı kopyala", fn: () => copyText(vUrl, "Bağlantı") });
    items.push({ icon: "🌐", label: "YouTube'da aç", fn: () => window.open(vUrl, "_blank", "noreferrer") });
  } else if (chUrl) {
    items.push({ icon: "🔗", label: "Kanal bağlantısını kopyala", fn: () => copyText(chUrl, "Kanal bağlantısı") });
    items.push({ icon: "🌐", label: "YouTube'da aç", fn: () => window.open(chUrl, "_blank", "noreferrer") });
  }
  if (x.title) items.push({ icon: "📋", label: "Başlığı kopyala", fn: () => copyText(x.title, "Başlık") });
  const isVideo = vid && x.kind !== "playlist" && x.kind !== "mix" && x.kind !== "channel" && x.kind !== "course";
  if (isVideo) {
    items.push("-");
    items.push({ icon: "📊", label: "Künye", fn: () => { go("video"); $("#v-input").value = vid; fetchKunye(vid); } });
    items.push({ icon: "💬", label: "Yorumları çek", fn: () => { go("video"); $("#v-input").value = vid; fetchKunye(vid); $("#v-cm-panel").hidden = false; $("#v-cm-panel").scrollIntoView({ behavior: "smooth" }); } });
    items.push({ icon: "📝", label: "Transkript", fn: () => { go("video"); $("#v-input").value = vid; $("#v-tr-panel").hidden = false; fetchKunye(vid); runTranscript(false); } });
    items.push({ icon: "⬇️", label: "İndir", fn: () => { go("indir"); $("#dl-input").value = vid; } });
  }
  if (x.channel_id || x.author) {
    if (items.length && items[items.length - 1] !== "-") items.push("-");
    items.push({ icon: "📺", label: "Kanal videoları", fn: () => { go("kanal"); $("#ch-input").value = x.channel_id || x.author || ""; toast("kanal dolduruldu — çekmeye başla'ya bas", "ok"); } });
  }
  if (!items.length) return;
  openCtx(ev.clientX, ev.clientY, items);
}

async function api(path, body) {
  const opt = body != null
    ? { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) }
    : undefined;
  const r = await fetch(path, opt);
  const txt = await r.text();
  try { return JSON.parse(txt); }
  catch { return { ok: false, error: "yanıt çözümlenemedi: " + txt.slice(0, 200) }; }
}

/* ---------------------------------------------------------------- durum */
const APP = {
  settings: { proxy: "", ua_mode: "parity", ua_text: "", lang: "tr", gl: "TR" },
  views: new Map(),        // jobId -> JobView
  identityCache: null,
};

/* ---------------------------------------------------------------- JobView */
class JobView {
  constructor(id, mount, opts) {
    this.id = id;
    this.mount = mount;
    this.type = (opts && opts.type) || "";
    this.lines = [];          // çözümlenmiş sonuç nesneleri
    this.since = 0;
    this.meta = null;
    this.lastCount = 0;
    this.viewMode = (opts && opts.view) || "card";
    this.filterText = "";
    this.sortMode = "default";
    this.showMax = 500;        // görünen sonuç penceresi (+500 / tümünü ile büyür)
    this._renderedOnce = false;
    // akıllı filtreler (sonuç çubuğundaki comboboxlar)
    this.vfDate = ""; this.vfDateDays = "";
    this.vfDur = ""; this.vfDurMin = ""; this.vfDurMax = "";
    this.vfTip = ""; this.vfCount = "";
    this.timer = null;
    this.dead = false;
    this.build();
    this.poll();
  }

  build() {
    const t = this;
    const viewSel = this.type === "comments" || this.type === "download" || this.type === "benchmark" ? "" : `
      <div class="viewtoggle">
        <button data-v="card" class="${t.viewMode==="card"?"on":""}">▤ Kart</button>
        <button data-v="list" class="${t.viewMode==="list"?"on":""}">☰ Liste</button>
        <button data-v="raw" class="${t.viewMode==="raw"?"on":""}">{ } Ham</button>
      </div>`;
    this.mount.innerHTML = `
      <div class="jobhead">
        <div>
          <div class="title" id="jh-title-${t.id}">iş yükleniyor…</div>
          <div class="sub" id="jh-sub-${t.id}"></div>
        </div>
        <span class="state-chip running" id="jh-state-${t.id}">başlatılıyor</span>
        <div class="jobstats" id="jh-stats-${t.id}"></div>
        <div class="spacer" style="flex:1"></div>
        <div class="btnrow" style="margin:0">
          <button class="btn small" id="jc-pause-${t.id}">⏸ Duraklat</button>
          <button class="btn small danger" id="jc-stop-${t.id}">⏹ Durdur</button>
          <button class="btn small" id="jc-resume-${t.id}" hidden>▶ Kaldığı yerden devam</button>
        </div>
      </div>
      <div class="progress" id="jp-${t.id}" style="display:none"><div></div></div>
      <div class="resultbar" id="jrb-${t.id}">
        <input class="quickfilter" id="jf-${t.id}" placeholder="🔍 hızlı filtre (başlık / yazar / metin)">
        <select class="quickfilter" id="js-${t.id}" style="min-width:150px">
          <option value="default">sıralama: geldiği gibi</option>
          <option value="views_desc">izlenme ↓</option>
          <option value="views_asc">izlenme ↑</option>
          <option value="len_desc">süre ↓</option>
          <option value="len_asc">süre ↑</option>
          <option value="age_asc">tarih ↓ (en yeni)</option>
          <option value="likes_desc">beğeni ↓ (yorum)</option>
        </select>
        ${t.type === "search" ? `
        <select class="quickfilter" id="vf-date-${t.id}" title="yükleme tarihine göre filtrele">
          <option value="">📅 yükleme: hepsi</option>
          <option value="1">bugün</option>
          <option value="7">bu hafta</option>
          <option value="30">bu ay</option>
          <option value="365">bu yıl</option>
          <option value="m">manuel (gün)…</option>
        </select>
        <input class="quickfilter vfnum" id="vf-dd-${t.id}" type="number" placeholder="gün" hidden>
        <select class="quickfilter" id="vf-dur-${t.id}" title="video süresine göre filtrele">
          <option value="">⏱ süre: hepsi</option>
          <option value="u3">3 dk altı</option>
          <option value="m320">3-20 dk</option>
          <option value="o20">20 dk üstü</option>
          <option value="m">manuel…</option>
        </select>
        <input class="quickfilter vfnum" id="vf-dmn-${t.id}" type="number" placeholder="min dk" hidden>
        <input class="quickfilter vfnum" id="vf-dmx-${t.id}" type="number" placeholder="max dk" hidden>
        <select class="quickfilter" id="vf-tip-${t.id}" title="sonuç tipine göre filtrele">
          <option value="">tür: hepsi</option>
          <option value="video">videolar</option>
          <option value="short">shorts</option>
          <option value="channel">kanallar</option>
          <option value="playlist">oynatma listeleri</option>
          <option value="movie">filmler</option>
        </select>
        <select class="quickfilter" id="vf-count-${t.id}" title="izlenme sıralaması">
          <option value="">izlenme: sıralama kapalı</option>
          <option value="views_desc">en çok izlenen</option>
        </select>` : ""}
        ${viewSel}
        <div class="spacer"></div>
        <a class="btn small" href="/api/job/file?id=${t.id}&kind=jsonl">⬇ JSONL</a>
        <a class="btn small" href="/api/job/file?id=${t.id}&kind=csv">⬇ CSV</a>
        <a class="btn small" href="/api/job/file?id=${t.id}&kind=json">⬇ JSON</a>
      </div>
      <div id="jr-${t.id}"><div class="empty">sonuç bekleniyor…</div></div>
      <div class="out mono" id="jlog-${t.id}" style="max-height:160px;margin-top:12px" hidden></div>
    `;
    $(`#jc-pause-${t.id}`).onclick = () => api("/api/job/control", { id: t.id, action: "pause" }).then(r => { if (!r.ok) toast("duraklatılamadı: " + r.error, "err"); t.pollSoon(); });
    $(`#jc-stop-${t.id}`).onclick = () => api("/api/job/control", { id: t.id, action: "stop" }).then(() => t.pollSoon());
    $(`#jc-resume-${t.id}`).onclick = () => t.resumeFromHere();
    $(`#jf-${t.id}`).oninput = (e) => { t.filterText = e.target.value.toLowerCase(); t.render(); };
    $(`#js-${t.id}`).onchange = (e) => { t.sortMode = e.target.value; t.render(); };
    const logT = $(`#jlog-${t.id}`);
    const head = this.mount.querySelector(".jobhead");
    if (head) {
      const lb = document.createElement("div");
      lb.className = "btn small";
      lb.textContent = "🧾 olay günlüğü";
      lb.style.cursor = "pointer";
      lb.onclick = () => { logT.hidden = !logT.hidden; };
      head.appendChild(lb);
    }
    $$(`.viewtoggle button`, this.mount).forEach(b => b.onclick = () => {
      t.viewMode = b.dataset.v;
      $$(`.viewtoggle button`, t.mount).forEach(x => x.classList.toggle("on", x === b));
      t.render();
    });
    // akıllı filtre comboboxları (arama görünümleri)
    if (this.type === "search") {
      const sel = (id, fn) => { const el = $(`#${id}-${t.id}`); if (el) el.onchange = e => { fn(e.target.value); t.render(); }; };
      const inp = (id, fn) => { const el = $(`#${id}-${t.id}`); if (el) el.oninput = e => { fn(e.target.value); t.render(); }; };
      sel("vf-date", v => { t.vfDate = v; $(`#vf-dd-${t.id}`).hidden = v !== "m"; });
      inp("vf-dd", v => t.vfDateDays = v);
      sel("vf-dur", v => { t.vfDur = v; $(`#vf-dmn-${t.id}`).hidden = v !== "m"; $(`#vf-dmx-${t.id}`).hidden = v !== "m"; });
      inp("vf-dmn", v => t.vfDurMin = v);
      inp("vf-dmx", v => t.vfDurMax = v);
      sel("vf-tip", v => t.vfTip = v);
      sel("vf-count", v => t.vfCount = v);
    }
  }

  pollSoon() { this.poll(); }

  async poll() {
    if (this.dead || this._pollInFlight) return;   // üst üste binen poll'lar aynı
    this._pollInFlight = true;                     // satırları iki kez yükler — engelle
    try {
    let r;
    try { r = await api(`/api/job/status?id=${this.id}&since=${this.since}&limit=800`); }
    catch { this.schedule(2500); return; }
    if (!r.ok) {
      this.mount.innerHTML = `<div class="empty">iş bulunamadı (silinmiş olabilir)</div>`;
      return;
    }
    this.meta = r.meta;
    const hadBefore = this.lines.length;
    if (r.lines && r.lines.trim()) {
      for (const line of r.lines.split("\n")) {
        if (!line.trim()) continue;
        try { this.lines.push(JSON.parse(line)); } catch {}
      }
      this.since += r.tail.returned;
    }
    const st = r.meta.state;
    this.updateHead();
    // yalnızca YENİ sonuç geldiğinde yeniden çiz: canlı akış sırasında
    // binlerce kartın boşuna yeniden kurulmasını (görüntü kayması) engeller
    if (this.lines.length !== hadBefore || !this._renderedOnce) {
      this._renderedOnce = true;
      this.render();
    }
    this.updateLog(r.log || []);
    if (st === "running" || st === "paused") this.schedule(1200);
    else this.schedule(5000);
    } finally {
      this._pollInFlight = false;
    }
  }

  schedule(ms) {
    if (this.dead) return;
    clearTimeout(this.timer);
    this.timer = setTimeout(() => this.poll(), ms);
  }

  updateHead() {
    const m = this.meta;
    const t = this;
    $(`#jh-title-${t.id}`).textContent = m.title || t.id;
    $(`#jh-sub-${t.id}`).textContent = (m.status_text || "") + (m.error ? " — " + m.error : "") +
      (m.resume_from ? " · ⛓ birleşik zincir: önceki işin sonuçları bu listede" : "");
    const chip = $(`#jh-state-${t.id}`);
    chip.className = "state-chip " + m.state;
    chip.textContent = { running: "çalışıyor", paused: "duraklatıldı", done: "tamamlandı", stopped: "durduruldu", error: "hata" }[m.state] || m.state;
    if (m.state === "running") chip.insertAdjacentHTML("afterbegin", '<span class="pulse"></span>');
    const c = m.counters || {};
    const net = m.net || {};
    let stats = [
      ["sonuç", fmtN(c.total)],
      ["hız", (c.per_sec || 0) + "/sn"],
      ["süre", fmtElapsed(m.elapsed)],
    ];
    if (t.type === "comments") stats.push(["üst / yanıt", fmtN(c.toplevel) + " / " + fmtN(c.replies)]);
    if (m.youtube_estimate) stats.push(["YT tahmini", fmtK(m.youtube_estimate)]);
    if (m.type === "download") {
      // v1.5.0: GERÇEK inen kalite etiketi + itag — "240p istedim, 360p indi"
      // belirsizliği bitti; önbellek işi (izledikçe indir) de işaretlenir
      const q = m.quality_label ? m.quality_label : "";
      const cache = m.cache ? " · önbellek (izledikçe indir)" : "";
      stats = [
        ["kalite", q ? q + (m.itag ? " (itag " + m.itag + ")" : "") : "?"],
        ["indirilen", fmtBytes(m.bytes_done)],
        ["toplam", m.bytes_total ? fmtBytes(m.bytes_total) : "?"],
        ["süre", fmtElapsed(m.elapsed) + cache],
      ];
    }
    $(`#jh-stats-${t.id}`).innerHTML =
      stats.map(s => `<div class="stat"><b>${esc(s[1])}</b><span>${esc(s[0])}</span></div>`).join("") +
      `<div class="stat" title="istek / hata / 429"><b>${fmtN(net.requests)}</b><span>istek</span></div>`;
    // duraklat / devam düğmeleri
    const pauseB = $(`#jc-pause-${t.id}`), stopB = $(`#jc-stop-${t.id}`), resB = $(`#jc-resume-${t.id}`);
    pauseB.hidden = !(m.state === "running" || m.state === "paused");
    pauseB.textContent = m.state === "paused" ? "▶ Sürdür" : "⏸ Duraklat";
    pauseB.onclick = () => api("/api/job/control", { id: t.id, action: m.state === "paused" ? "resume" : "pause" }).then(() => t.pollSoon());
    stopB.hidden = !(m.state === "running" || m.state === "paused");
    resB.hidden = !(m.state === "stopped" || m.state === "done");
    // indirme ilerlemesi
    const prog = $(`#jp-${t.id}`);
    if (m.type === "download") {
      prog.style.display = "";
      const pct = m.bytes_total > 0 ? Math.min(100, m.bytes_done / m.bytes_total * 100) : 0;
      prog.classList.toggle("donep", m.state === "done");
      prog.firstElementChild.style.width = pct + "%";
      if (m.state === "done" && m.out_file && !this.dlShown) {
        this.dlShown = true;
        const qTxt = m.quality_label ? " [" + m.quality_label + "]" : "";
        $(`#jr-${t.id}`).insertAdjacentHTML("beforeend",
          `<div class="dlfile">📦 <a href="/api/job/file?id=${t.id}&kind=out" download>⬇ ${esc(m.out_file || "dosya")}${qTxt} indir (${fmtBytes(m.bytes_done)})</a></div>`);
      }
    } else prog.style.display = "none";
  }

  updateLog(log) {
    const el = $(`#jlog-${this.id}`);
    if (!el || !log.length) return;
    el.textContent = log.join("\n");
  }

  /* -------- sonuç listesi (hızlı filtre + akıllı filtre + sıralama) -------- */
  filtered() {
    let arr = this.lines;
    if (this.filterText) arr = arr.filter(x => JSON.stringify(x).toLowerCase().includes(this.filterText));
    // ---- akıllı filtreler (sonuç çubuğu comboboxları; yalnız arama) ----
    if (this.type === "search") {
      // yükleme tarihi: preset + manuel gün
      if (this.vfDate) {
        const days = this.vfDate === "m" ? (parseFloat(this.vfDateDays) || 0) : parseFloat(this.vfDate);
        if (days > 0) arr = arr.filter(x => {
          const h = ageHours(x.published);
          return h != null && h <= days * 24 + 6;   // yaklaşık sınır toleransı
        });
      }
      // video süresi: preset + manuel min/max dk
      if (this.vfDur) {
        let mn = 0, mx = 0;
        if (this.vfDur === "u3") mx = 180;
        else if (this.vfDur === "m320") { mn = 180; mx = 1200; }
        else if (this.vfDur === "o20") mn = 1200;
        else { mn = (parseFloat(this.vfDurMin) || 0) * 60; mx = (parseFloat(this.vfDurMax) || 0) * 60; }
        arr = arr.filter(x => {
          const s = x.length_s;
          if (s == null) {
            // shorts'lar süre verisi taşımaz ama hep ≤3 dk'dır
            if (x.kind === "short") return (!mn || mn <= 180) && (!mx || mx >= 60);
            return false;
          }
          if (mn && s < mn) return false;
          if (mx && s > mx) return false;
          return true;
        });
      }
      // tip: videolar / shorts / kanallar / oynatma listeleri / filmler
      if (this.vfTip) arr = arr.filter(x => {
        if (this.vfTip === "movie") {
          const b = ((x.badges || []).join(" ") + " " + (x.title || "") + " " + (x.snippet || "")).toLowerCase();
          return x.kind === "video" && (b.includes("film") || b.includes("movie"));
        }
        if (this.vfTip === "playlist") return x.kind === "playlist" || x.kind === "mix" || x.kind === "course";
        return x.kind === this.vfTip;
      });
    }
    // ---- sıralama (1. combobox + Count combobox) ----
    let s = this.sortMode;
    if (this.vfCount === "views_desc") s = "views_desc";   // Count: en çok izlenen
    if (s !== "default") {
      const num = s.startsWith("views") ? (x => x.views_n || 0) :
                  s.startsWith("len") ? (x => x.length_s || 0) :
                  s.startsWith("age") ? (x => ageHours(x.published) == null ? 1e12 : ageHours(x.published)) :
                  (x => parseInt(String(x.likes || "0").replace(/\D/g, "")) || 0);
      arr = [...arr].sort((a, b) => s.endsWith("_desc") ? num(b) - num(a) : num(a) - num(b));
    }
    return arr;
  }

  render() {
    const el = $(`#jr-${this.id}`);
    if (!el) return;
    if (this.meta && this.meta.type === "download") {
      if (!this.dlShown && !el.dataset.dlmsg) {
        el.dataset.dlmsg = "1";
        el.innerHTML = `<div class="empty">⬇️ indiriliyor — ilerleme üstteki çubukta${this.meta.state === "error" ? "" : ""}</div>`;
      }
      if (this.meta.state === "error" && this.meta.error && !this.dlErrShown) {
        this.dlErrShown = true;
        el.innerHTML = `<div class="out err">${esc(this.meta.error)}</div>`;
      }
      return;
    }
    const arr = this.filtered();
    // bildirimler innerHTML'e gömülür (v1.1.0'da insert edildikten hemen
    // sonra innerHTML değiştiği için kullanıcı hiç göremiyordu)
    const notes = [];
    if (this.type === "search" && arr.length < this.lines.length)
      notes.push(`<div class="empty" style="padding:10px">🔎 akıllı filtre: ${fmtN(arr.length)} / ${fmtN(this.lines.length)} sonuç görünüyor — filtreleri temizlemek için çubuktaki seçimleri “hepsi” yap</div>`);
    // ---- görüntüleme penceresi (v1.1.1 düzeltmesi) ----
    // v1.1.0 hatası: her modda slice(-MAX) alınıyordu → sonuç 500'ü geçince
    // sıralamanın EN İYİLERİ (en çok izlenen / en uzun) kesiliyor, ekrana
    // yalnızca en küçükler kalıyordu; arama sürerken listeye "sadece yeni
    // gelen küçük sonuçlar" doluyormuş gibi görünüyordu.
    // Doğrusu: sıralı görünümde pencere TEPE'den (slice(0,MAX)), sıralama
    // yoksa canlı kuyruk (en yeni sonuçlar en altta).
    const sMode = (this.type === "search" && this.vfCount === "views_desc") ? "views_desc" : this.sortMode;
    const sorted = sMode !== "default";
    const MAX = this.showMax;
    let show = arr;
    // yorumlarda dış pencere KESİLMEZ: ağaç bozulur (yanıt ebeveynsiz kalır);
    // renderComments kendi penceresini ÜST YORUMLAR üzerinden yönetir
    if (arr.length > MAX && this.type !== "comments") {
      show = sorted ? arr.slice(0, MAX) : arr.slice(-MAX);
      notes.push(`<div class="empty" style="padding:10px">` +
        (sorted
          ? `⬆️ sıralı görünüm: sıralamanın tepesindeki <b>${fmtN(show.length)}</b> / ${fmtN(arr.length)} sonuç gösteriliyor`
          : `canlı akış: en son gelen <b>${fmtN(show.length)}</b> / ${fmtN(arr.length)} sonuç gösteriliyor (yeniler en altta)`) +
        ` &nbsp;<button class="btn small" id="jmore-${this.id}">+500 göster</button>` +
        ` <button class="btn small" id="jall-${this.id}">tümünü göster (${fmtN(arr.length)})</button></div>`);
    }
    const top = notes.join("");
    if (!show.length) {
      el.innerHTML = top + `<div class="empty">henüz sonuç yok…</div>`;
      this.bindMore();
      return;
    }
    if (this.viewMode === "raw") {
      el.innerHTML = top + `<div class="out mono" style="max-height:640px">` +
        show.map(x => esc(JSON.stringify(x))).join("\n") + `</div>`;
      this.bindMore();
      return;
    }
    if (this.type === "comments") {
      el.innerHTML = top + this.renderComments(show);
      this.bindCommentCards();
      this.bindMore();
      return;
    }
    if (this.type === "benchmark") {
      el.innerHTML = top + this.renderBench(show);
      this.bindMore();
      return;
    }
    if (this.type === "channel") {
      el.innerHTML = top + this.renderChannel(show);
      this.bindChannelCards(show);
      this.bindMore();
      return;
    }
    el.innerHTML = top + this.renderSearch(show, this.viewMode);
    this.bindSearchCards(show);   // işleyiciler CANLI elemanlara bağlanır (innerHTML'e değil)
    this.bindMore();
  }

  // “+500 göster / tümünü göster” düğmeleri (500+ sonuçta pencereyi açar)
  bindMore() {
    const t = this;
    const m = $(`#jmore-${t.id}`);
    if (m) m.onclick = () => { t.showMax += 500; t.render(); };
    const a = $(`#jall-${t.id}`);
    if (a) a.onclick = () => { t.showMax = Math.max(t.showMax, t.filtered().length); t.render(); };
  }

  /* -------- arama sonuçları -------- */
  renderSearch(items, mode) {
    const card = (x) => {
      const vid = x.id || "";
      const isVid = x.kind === "video" || x.kind === "short";
      const dur = x.length || (x.length_s != null ? fmtDur(x.length_s) : "");
      const vUrl = x.url || (vid ? `https://youtu.be/${vid}` : "#");
      return `
      <div class="vcard" data-vid="${esc(vid)}" data-ch="${esc(x.channel_id || "")}" data-kind="${esc(x.kind || "")}">
        <div class="vthumb">
          ${isVid && vid ? `<img loading="lazy" src="https://i.ytimg.com/vi/${esc(vid)}/mqdefault.jpg" onerror="this.outerHTML='<div class=&quot;vplaceholder&quot;>▶</div>'">` : `<div class="vplaceholder">${x.kind === "channel" ? "👤" : x.kind === "playlist" || x.kind === "mix" ? "☰" : "▶"}</div>`}
          ${dur ? `<span class="vdur">${esc(dur)}</span>` : ""}
          ${x.live ? `<span class="vlive">CANLI</span>` : ""}
        </div>
        <div class="vmeta">
          <div class="vavatar">${x.kind === "channel" ? "👤" : esc((x.author || "?").slice(0, 1).toUpperCase())}</div>
          <div class="vinfo">
            <div class="vtitle"><a href="${esc(vUrl)}" target="_blank" rel="noreferrer" title="sağ tık: bağlantıyı kopyala · ctrl+tık: YouTube'da aç">${esc(x.title || "?")}</a></div>
            <div class="vby"><span class="vbylink" title="kanalın videolarını gör">${esc(x.author || "bilinmiyor")}</span>${x.verified ? " ✓" : ""}</div>
            <div class="vstats">${esc(x.views || (x.views_n ? fmtK(x.views_n) + " izlenme" : ""))}${x.published ? " · " + esc(x.published) : ""}${x.subscribers ? " · " + esc(x.subscribers) + " abone" : ""}${x.video_count ? " · " + x.video_count + " video" : ""}</div>
            ${x.snippet ? `<div class="vsnip">${esc(x.snippet)}</div>` : ""}
            ${(x.badges || []).length ? `<div style="margin-top:5px">${x.badges.map(b => `<span class="vbadge">${esc(b)}</span>`).join("")}</div>` : ""}
            ${x.window && x.window !== "temel" ? `<span class="vbadge" style="margin-top:5px">🪟 ${esc(x.window)}</span>` : ""}
          </div>
        </div>
      </div>`;
    };
    const row = (x) => `
      <div class="vrow" data-vid="${esc(x.id || "")}" data-ch="${esc(x.channel_id || "")}" data-kind="${esc(x.kind || "")}">
        <div class="vthumb">
          ${x.id ? `<img loading="lazy" src="https://i.ytimg.com/vi/${esc(x.id)}/mqdefault.jpg" onerror="this.outerHTML='<div class=&quot;vplaceholder&quot;>▶</div>'">` : `<div class="vplaceholder">▶</div>`}
          ${x.length ? `<span class="vdur">${esc(x.length)}</span>` : ""}
        </div>
        <div class="vinfo" style="flex:1">
          <div class="vtitle"><a href="${esc(x.url || "#")}" target="_blank" rel="noreferrer" title="sağ tık: bağlantıyı kopyala">${esc(x.title || "?")}</a></div>
          <div class="vstats"><span class="vbylink" title="kanalın videolarını gör">${esc(x.author || "")}</span> · ${esc(x.views || (x.views_n ? fmtK(x.views_n) + " izlenme" : ""))}${x.published ? " · " + esc(x.published) : ""} · [${esc(x.kind || "?")}]</div>
          ${x.snippet ? `<div class="vsnip">${esc(x.snippet)}</div>` : ""}
          <a class="vrowlink" href="${esc(x.url || "#")}" target="_blank" onclick="event.stopPropagation()">${esc(x.url || "")}</a>
        </div>
      </div>`;
    const html = mode === "list" ? `<div class="vlist">${items.map(row).join("")}</div>` : `<div class="vgrid">${items.map(card).join("")}</div>`;
    return html;
  }

  /* arama kartlarına işleyiciler (render'dan sonra, CANLI elemanlara) */
  bindSearchCards(items) {
    const el = $(`#jr-${this.id}`);
    if (!el) return;
    $$(".vcard, .vrow", el).forEach((c, i) => {
      const x = items[i] || {};
      c.onclick = () => {
        const vid = x.id || "", ch = x.channel_id || "", kind = x.kind || "";
        if (kind === "channel" && ch) { go("kanal"); $("#ch-input").value = ch; toast("kanal sekmesi dolduruldu — çekmeye başla'ya bas", "ok"); return; }
        if (kind === "playlist" || kind === "mix") { toast("Oynatma listesi — video eylemi yok"); return; }
        if (vid) { go("video"); $("#v-input").value = vid; fetchKunye(vid); }
      };
      // sağ tık: bağlantı kopyala / YouTube'da aç / künye / yorumlar / transkript / indir / kanal
      c.oncontextmenu = (ev) => cardMenu(ev, x);
      // başlık: sol tık künye (kart işleyicisi), orta/ctrl tık YouTube (gerçek bağlantı),
      // sağ tık tarayıcı menüsü: “Bağlantı adresini kopyala”
      const ta = c.querySelector(".vtitle a");
      if (ta) ta.onclick = (ev) => { if (!ev.ctrlKey && !ev.metaKey && !ev.shiftKey) ev.preventDefault(); };
      // kanal ismine tıkla → kanal videoları sekmesi
      const chl = c.querySelector(".vbylink");
      if (chl) chl.onclick = (ev) => {
        ev.stopPropagation();
        const ch = x.channel_id || x.author || "";
        if (ch) { go("kanal"); $("#ch-input").value = ch; toast("kanal sekmesi dolduruldu: " + (x.author || ch), "ok"); }
      };
    });
  }

  /* -------- kanal sonuçları -------- */
  renderChannel(items) {
    const card = (x) => `
      <div class="vcard" data-vid="${esc(x.video_id)}">
        <div class="vthumb">
          <img loading="lazy" src="https://i.ytimg.com/vi/${esc(x.video_id)}/mqdefault.jpg" onerror="this.outerHTML='<div class=&quot;vplaceholder&quot;>▶</div>'">
          ${x.length ? `<span class="vdur">${esc(x.length)}</span>` : ""}
        </div>
        <div class="vmeta">
          <div class="vavatar">▶</div>
          <div class="vinfo">
            <div class="vtitle">${esc(x.title || x.video_id)}</div>
            <div class="vstats">${esc(x.video_id)} · ${esc(x.length || "?")}</div>
            <span class="vbadge">${esc(x.source || "")}</span>
          </div>
        </div>
      </div>`;
    const html = `<div class="vgrid">${items.map(card).join("")}</div>`;
    return html;
  }

  /* kanal kartlarına işleyiciler (render'dan sonra, CANLI elemanlara) */
  bindChannelCards(items) {
    const el = $(`#jr-${this.id}`);
    if (!el) return;
    $$(".vcard", el).forEach((c, i) => {
      const x = items[i] || {};
      c.onclick = () => { go("video"); $("#v-input").value = c.dataset.vid; fetchKunye(c.dataset.vid); };
      c.oncontextmenu = (ev) => cardMenu(ev, x);
    });
  }

  /* -------- yorumlar (ağaç: yanıtlar üst yorumun altında gruplanır) -------- */
  renderComments(items) {
    const t = this;
    t.replyCache = t.replyCache || {};    // üst yorum ID → {open, busy, empty}
    t._cmap = t._cmap || {};              // üst yorum ID → yorum nesnesi (💬 çekimi için)
    const byParent = new Map();           // üst yorum ID → [yanıtlar]
    const tops = [];
    for (const x of items) {
      if (x.parent) {
        if (!byParent.has(x.parent)) byParent.set(x.parent, []);
        byParent.get(x.parent).push(x);
      } else {
        tops.push(x);
        t._cmap[x.id] = x;
      }
    }
    // görüntüleme penceresi
    let shown = tops, note = "";
    if (tops.length > this.showMax) {
      shown = tops.slice(0, this.showMax);
      note = `<div class="empty" style="padding:10px">ilk <b>${fmtN(shown.length)}</b> / ${fmtN(tops.length)} üst yorum gösteriliyor` +
        ` &nbsp;<button class="btn small" id="jmore-${t.id}">+500 göster</button>` +
        ` <button class="btn small" id="jall-${t.id}">tümünü göster (${fmtN(tops.length)})</button></div>`;
    }
    const replyCount = (x) => {
      const listed = (byParent.get(x.id) || []).length;
      const claimed = parseInt(String(x.replies == null || x.replies === "null" ? "0" : x.replies).replace(/\D/g, "")) || 0;
      return Math.max(listed, claimed);
    };
    const card = (x) => {
      const n = replyCount(x);
      const st = t.replyCache[x.id] || {};
      const canToggle = n > 0 || x._reply_token;
      const open = !!(st && st.open);
      const repList = byParent.get(x.id) || [];
      const repCard = (y) => `
        <div class="ccard reply" data-cid="${esc(y.id)}">
          ${y.author_avatar ? `<img class="cavatar" loading="lazy" src="${esc(y.author_avatar)}" onerror="this.outerHTML=''">` : `<div class="cavatar" style="width:40px;height:40px;border-radius:50%;background:#2b2b2b;flex-shrink:0"></div>`}
          <div style="flex:1;min-width:0">
            <div class="chead">
              <span class="cauthor">${esc(y.author || "?")}</span>
              ${y.verified ? '<span class="vchip verified">✓ doğrulanmış</span>' : ""}
              ${y.is_creator ? '<span class="vchip">yaratıcı</span>' : ""}
              <span class="vchip replychip">yanıt</span>
              <span class="cdate">${esc(y.published || "")}</span>
            </div>
            <div class="ctext">${esc(y.text || "")}</div>
            <div class="clikes">👍 ${esc(y.likes || "0")}</div>
          </div>
        </div>`;
      return `
      <div class="ccard" data-cid="${esc(x.id)}">
        ${x.author_avatar ? `<img class="cavatar" loading="lazy" src="${esc(x.author_avatar)}" onerror="this.outerHTML=''">` : `<div class="cavatar" style="width:40px;height:40px;border-radius:50%;background:#2b2b2b;flex-shrink:0"></div>`}
        <div style="flex:1;min-width:0">
          <div class="chead">
            <span class="cauthor">${esc(x.author || "?")}</span>
            ${x.verified ? '<span class="vchip verified">✓ doğrulanmış</span>' : ""}
            ${x.is_creator ? '<span class="vchip">yaratıcı</span>' : ""}
            <span class="cdate">${esc(x.published || "")}${x.video ? " · video " + esc(x.video) : ""}</span>
          </div>
          <div class="ctext">${esc(x.text || "")}</div>
          <div class="clikes">
            👍 ${esc(x.likes || "0")}
            ${canToggle ? `<span class="ctoggle ${open ? "open" : ""} ${st.busy ? "busy" : ""}" data-cid="${esc(x.id)}" title="yanıtları çek / aç-kapa">💬 ${fmtN(n)} ${st.busy ? "⏳" : open ? "▲ kapat" : "▼ aç"}</span>` : (n ? ` · 💬 ${fmtN(n)}` : "")}
          </div>
          ${(open && (repList.length || st.empty)) ? `<div class="creplies">${repList.map(repCard).join("")}${st.empty ? `<div class="empty" style="padding:6px 10px">yanıt bulunamadı</div>` : ""}</div>` : ""}
        </div>
      </div>`;
    };
    return note + `<div class="cmlist">${shown.map(card).join("")}</div>`;
  }

  // 💬 tıklanınca: yanıtları çek (yoksa) → aç/kapa
  bindCommentCards() {
    const t = this;
    const el = $(`#jr-${t.id}`);
    if (!el) return;
    $$(".ctoggle", el).forEach(b => {
      b.onclick = (ev) => { ev.stopPropagation(); t.toggleReplies(b.dataset.cid, b); };
    });
  }

  async toggleReplies(cid, btn) {
    const t = this;
    if (!cid) return;
    t.replyCache = t.replyCache || {};
    const c = (t._cmap || {})[cid];
    const st = t.replyCache[cid] || (t.replyCache[cid] = {});
    const inJob = t.lines.filter(x => x.parent === cid);
    // 1) açıksa kapat
    if (st.open) { st.open = false; t.render(); return; }
    // 2) zaten işin içinde çekilmiş yanıtlar → sadece aç
    if (inJob.length) { st.open = true; t.render(); return; }
    if (!c) { toast("yorum bulunamadı", "err"); return; }
    if (!c._reply_token) {
      toast("bu yorumun yanıtı yok ya da yanıt token'ı yok (iş eski sürümde çekilmiş)", "err");
      return;
    }
    // 3) isteğe bağlı çek → aç
    st.busy = true; t.render();
    const lang = (t.meta && t.meta.params && t.meta.params.lang) || "tr";
    const r = await api("/api/comment/replies", { video: c.video, token: c._reply_token, parent: cid, max: 500, lang });
    st.busy = false;
    if (r.ok) {
      const got = r.comments || [];
      if (got.length) {
        const seen = new Set(t.lines.map(x => x.id));
        let added = 0;
        for (const g of got) if (!seen.has(g.id)) { seen.add(g.id); t.lines.push(g); added++; }
        st.open = true;
        toast(`${added} yanıt çekildi ve açıldı ✓`, "ok");
      } else {
        st.empty = true;
        toast("bu yorumda yanıt yok", "err");
      }
    } else {
      toast("yanıtlar çekilemedi: " + (r.error || "?"), "err");
    }
    t.render();
  }

  /* -------- benchmark: mod sonuç tablosu -------- */
  renderBench(items) {
    const rows = items.filter(x => x.kind === "bench_mode");
    if (!rows.length) return `<div class="empty">mod koşusu bekleniyor… (her mod sırayla ölçülür)</div>`;
    // en hızlı modu bul (vurgula)
    let fastest = null;
    for (const r of rows) if (r.ok && r.per_sec > 0 && (!fastest || r.per_sec > fastest.per_sec)) fastest = r;
    const row = (x) => `
      <tr>
        <td><span class="bmode">${esc(x.mode)} · ${esc(x.name)}</span><div style="color:var(--muted2);font-size:11.5px">${esc(x.desc || "")}</div></td>
        <td><b>${fmtN(x.results)}</b></td>
        <td><b class="${fastest && x.mode === fastest.mode ? "bfast" : ""}">${x.per_sec || 0}/sn${fastest && x.mode === fastest.mode ? " 🏆" : ""}</b></td>
        <td>${x.seconds || 0} sn</td>
        <td>${fmtN(x.requests)}</td>
        <td>${x.avg_latency ? x.avg_latency + " sn" : "—"}</td>
        <td>${fmtN(x.errors)}${x.http403 ? " / 403:" + fmtN(x.http403) : ""}</td>
        <td class="bnote">${esc(x.note || (x.ok ? "" : "başarısız"))}</td>
      </tr>`;
    return `
      <div class="bench-intro">İş yükü tamamlanana kadar her mod ayrı koşulur — tablo canlı dolar. En hızlı mod 🏆 ile işaretlenir.</div>
      <table class="benchtable">
        <tr><th>mod</th><th>sonuç</th><th>hız</th><th>süre</th><th>istek</th><th>ort. gecikme</th><th>hata</th><th>not</th></tr>
        ${rows.map(row).join("")}
      </table>`;
  }

  /* -------- kaldığı yerden devam -------- */
  resumeFromHere() {
    const m = this.meta;
    if (!m) return;
    const p = JSON.parse(JSON.stringify(m.params || {}));
    p.type = m.type;
    p.resume_from = this.id;
    api("/api/job/start", p).then(r => {
      if (!r.ok) { toast("devam başlatılamadı: " + r.error, "err"); return; }
      toast("kaldığı yerden devam ediliyor → " + r.id, "ok");
      const mount = this.mount;
      const type = m.type;
      this.dead = true;
      const v = new JobView(r.id, mount, { type, view: this.viewMode });
      APP.views.set(r.id, v);
    });
  }
}

/* ---------------------------------------------------------------- sayfa yönlendirme */
const PAGES = ["arama", "godmod", "video", "kanal", "indir", "baglanti", "benchmark", "isler"];
function go(page) {
  location.hash = page;
}
function route() {
  let h = (location.hash || "#arama").slice(1);
  if (!PAGES.includes(h)) h = "arama";
  $$(".page").forEach(p => p.classList.toggle("active", p.id === "page-" + h));
  $$(".nav-item").forEach(a => a.classList.toggle("active", a.dataset.page === h));
  if (h === "isler") renderJobsTable();
  if (h === "benchmark") renderBenchHistory();
}
window.addEventListener("hashchange", route);
$("#brand-home").onclick = () => go("arama");
$$(".nav-item").forEach(a => a.onclick = (e) => { e.preventDefault(); go(a.dataset.page); });

/* ---------------------------------------------------------------- ayarlar */
async function loadSettings() {
  const r = await api("/api/hello");
  if (r.ok) {
    APP.settings = r.settings || APP.settings;
    $("#brand-sub").textContent = `v${r.version} · panel_jobs hazır`;
    $("#net-proxy").value = APP.settings.proxy || "";
    $("#s-lang").value = APP.settings.lang || "tr";
    $("#s-gl").value = APP.settings.gl || "TR";
    // v1.2.2: sunucu ayarlarından AI_TOOLS yolu — başka tarayıcıda bile gelir
    const at = APP.settings.ai_tools;
    if (at && !$("#bm-aitools").value.trim()) $("#bm-aitools").value = at;
    if (APP.settings.vpn_provider) $("#bm-vpn").value = APP.settings.vpn_provider;
    updateChips();
  }
}
function updateChips() {
  const p = APP.settings.proxy || "";
  $("#chip-proxy").textContent = p ? ("☁️ " + p.replace(/^https?:\/\//, "").split("@").pop().slice(0, 26)) : "☁️ doğrudan";
  $("#chip-proxy").classList.toggle("on", false);
  $("#chip-lang").textContent = `🌐 ${APP.settings.lang || "tr"} / ${APP.settings.gl || "TR"}`;
}
$("#net-save").onclick = async () => {
  APP.settings.proxy = $("#net-proxy").value.trim();
  const r = await api("/api/settings", { proxy: APP.settings.proxy });
  if (r.ok) { toast("genel proxy kaydedildi", "ok"); updateChips(); }
  else toast("kaydedilemedi", "err");
};

/* ---------------------------------------------------------------- ARAMA sayfası */
$("#s-adv-toggle").onclick = () => { const a = $("#s-adv"); a.hidden = !a.hidden; };
$("#s-date").onchange = (e) => { $("#s-date-days").hidden = e.target.value !== "manual"; };
$("#s-duration").onchange = (e) => { $("#s-dur-man").hidden = e.target.value !== "manual"; };
$("#s-run").onclick = async () => {
  const queries = $("#s-query").value.split(",").map(s => s.trim()).filter(Boolean);
  if (!queries.length) { toast("sorgu gir", "err"); return; }
  const feats = $$("#s-features input:checked").map(i => i.value);
  const pf = {};
  const mv = parseInt($("#pf-min-views").value) || 0; if (mv > 0) pf.min_views = mv;
  const xv = parseInt($("#pf-max-views").value) || 0; if (xv > 0) pf.max_views = xv;
  const ml = parseInt($("#pf-min-len").value) || 0; if (ml > 0) pf.min_len = ml;
  const xl = parseInt($("#pf-max-len").value) || 0; if (xl > 0) pf.max_len = xl;
  if ($("#pf-title").value.trim()) pf.title_has = $("#pf-title").value.trim();
  if ($("#pf-author").value.trim()) pf.author_has = $("#pf-author").value.trim();
  if ($("#pf-shorts-only").checked) pf.shorts_only = true;
  if ($("#pf-no-shorts").checked) pf.no_shorts = true;
  // video süresi: manuel dk → birebir post-filtre (saniye)
  if ($("#s-duration").value === "manual") {
    const dmn = Math.round((parseFloat($("#s-dur-min").value) || 0) * 60);
    const dmx = Math.round((parseFloat($("#s-dur-max").value) || 0) * 60);
    if (dmn > 0) pf.min_len = dmn;
    if (dmx > 0) pf.max_len = dmx;
  }
  const kinds = [];
  if ($("#pf-kind-video").checked) kinds.push("video");
  if ($("#pf-kind-channel").checked) kinds.push("channel");
  if ($("#pf-kind-playlist").checked) kinds.push("playlist");
  const p = {
    type: "search",
    queries,
    sort: $("#s-sort").value,
    date: $("#s-date").value,
    video_type: $("#s-type").value,
    duration: $("#s-duration").value,
    features: feats,
    expand: $("#s-expand").value,
    windows: $("#s-windows").value.split("|").map(s => s.trim()).filter(Boolean),
    max: parseInt($("#s-max").value) || 1000,
    per_window: parseInt($("#s-per-window").value) || 0,
    threads: parseInt($("#s-threads").value) || 8,
    pace: parseFloat($("#s-pace").value) || 0,
    delay: parseFloat($("#s-delay").value) || 0,
    retries: parseInt($("#s-retries").value) || 3,
    wall_sleep: parseFloat($("#s-wall").value) || 0,
    wall_tries: parseInt($("#s-wall-tries").value) || 3,
    lang: $("#s-lang").value || "tr",
    gl: $("#s-gl").value || "TR",
    proxy: $("#s-proxy").value.trim(),
    ua_mode: $("#s-ua").value || undefined,
  };
  // yükleme tarihi: manuel gün sayısı
  if ($("#s-date").value === "manual") {
    const dd = parseInt($("#s-date-days").value) || 0;
    if (dd > 0) p.date_days = dd;
  }
  if (kinds.length && kinds.length < 3) pf.kind = kinds[0];
  if (Object.keys(pf).length) p.post_filter = pf;
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("başlatılamadı: " + (r.error || "?"), "err"); return; }
  toast("arama işi başladı — sonuçlar canlı akıyor", "ok");
  const v = new JobView(r.id, $("#s-jobmount"), { type: "search" });
  APP.views.set(r.id, v);
};

/* ---------------------------------------------------------------- VIDEO sayfası */
async function fetchKunye(vid) {
  $("#v-data-mount").innerHTML = `<div class="empty">künye çekiliyor…</div>`;
  const r = await api("/api/video/data", { video: vid, thumb: true });
  const mnt = $("#v-data-mount");
  if (!r.ok) { mnt.innerHTML = `<div class="out err">${esc(r.error || "alınamadı")}</div>`; return; }
  const m = r.meta || {};
  const ch = m.channel || {};
  mnt.innerHTML = `
  <div class="kunye">
    <div>
      <img class="kthumb" src="https://i.ytimg.com/vi/${esc(r.video_id)}/maxresdefault.jpg"
           onerror="this.src='https://i.ytimg.com/vi/${esc(r.video_id)}/hqdefault.jpg'">
    </div>
    <div>
      <h2>${esc(m.title || "?")}</h2>
      <div class="ktable">
        <span class="k">Kanal</span><span class="v">${esc(ch.name || "?")} ${ch.subscribers_text ? "· " + esc(ch.subscribers_text) : ""}</span>
        <span class="k">Kanal ID</span><span class="v">${esc(ch.id || "?")}</span>
        <span class="k">Tarih</span><span class="v">${esc(m.date || m.upload_date || "?")}${m.relative_date ? " (" + esc(m.relative_date) + ")" : ""}</span>
        <span class="k">Görüntülenme</span><span class="v">${m.views != null ? fmtN(m.views) : esc(m.views_text || "?")}</span>
        <span class="k">Beğeni</span><span class="v">${m.likes != null ? fmtN(m.likes) + " (yaklaşık)" : esc(m.likes_text || "?")}</span>
        <span class="k">TOPLAM YORUM</span><span class="v">${m.comment_count != null ? "~" + fmtN(m.comment_count) : esc(m.comment_count_text || "?")}</span>
        ${m.duration_seconds ? `<span class="k">Süre</span><span class="v">${fmtDur(m.duration_seconds)}</span>` : ""}
        <span class="k">Kaynaklar</span><span class="v">${esc((m.sources || []).join(", "))}</span>
      </div>
      <div class="btnrow">
        <button class="btn accent" id="kunye-yorum">💬 Yorumları çek</button>
        <button class="btn" id="kunye-tr">📝 Transkript</button>
        <button class="btn" id="kunye-kanal">📺 Kanal videoları</button>
        <button class="btn" id="kunye-indir">⬇️ İndir</button>
        <a class="btn ghost" target="_blank" href="https://www.youtube.com/watch?v=${esc(r.video_id)}">↗ YouTube'da aç</a>
      </div>
      ${m.description ? `<div class="subtitle">Açıklama</div><div class="kdesc">${esc(m.description)}</div>` : ""}
    </div>
  </div>`;
  $("#kunye-yorum").onclick = () => { $("#v-cm-panel").hidden = false; $("#v-cm-panel").scrollIntoView({ behavior: "smooth" }); };
  $("#kunye-tr").onclick = () => { $("#v-tr-panel").hidden = false; $("#v-tr-panel").scrollIntoView({ behavior: "smooth" }); };
  $("#kunye-kanal").onclick = () => { go("kanal"); $("#ch-input").value = ch.id || ch.name || ""; };
  $("#kunye-indir").onclick = () => { go("indir"); $("#dl-input").value = r.video_id; };
}

$("#v-data").onclick = () => {
  const v = $("#v-input").value.trim();
  if (!v) { toast("video linki veya ID gir", "err"); return; }
  fetchKunye(v);
};
$("#v-tr").onclick = () => { $("#v-tr-panel").hidden = false; runTranscript(); };
$("#v-cm").onclick = () => { $("#v-cm-panel").hidden = false; $("#v-cm-panel").scrollIntoView({ behavior: "smooth" }); };
$("#v-lk").onclick = async () => {
  const v = $("#v-input").value.trim();
  if (!v) { toast("video linki veya ID gir", "err"); return; }
  const mnt = $("#v-lk-mount");
  mnt.innerHTML = `<div class="empty">beğenenler erişilebilirliği sondajlanıyor…</div>`;
  const r = await api("/api/video/likes", { videos: [v] });
  if (!r.ok) { mnt.innerHTML = `<div class="out err">${esc(r.error)}</div>`; return; }
  mnt.innerHTML = `<div class="panel"><div class="subtitle">Beğenenler listesi erişim sondajı</div>
    <div class="out mono">${esc(r.report || "")}</div>
    ${r.proof_file ? `<div class="dlfile">🧾 <a href="javascript:downloadProof()">kanıt JSON'u indir</a></div>` : ""}
  </div>`;
  window.downloadProof = () => {
    fetch("/api/hello").then(() => {
      const a = document.createElement("a");
      a.href = "/api/job/file?id=" + encodeURIComponent(r.proof_file) + "&kind=proof";
      a.download = "begenenler_kanit.json";
      a.click();
    });
  };
};

async function runTranscript(listMode) {
  const v = $("#v-input").value.trim();
  if (!v) { toast("video linki veya ID gir", "err"); return; }
  const out = $("#tr-out");
  out.innerHTML = "çalışıyor…";
  const body = {
    video: v,
    lang: $("#tr-lang").value.trim(),
    translate: $("#tr-translate").value.trim(),
    format: $("#tr-format").value,
    backend: $("#tr-backend").value,
    timestamps: $("#tr-ts").value === "1",
    timeout: parseInt($("#tr-timeout").value) || 25,
  };
  const r = listMode ? await api("/api/video/transcript", { ...body, list: true })
                     : await api("/api/video/transcript", body);
  if (listMode) {
    out.innerHTML = r.ok
      ? `<div class="okline">video: ${esc(r.video_id || "")} — parçalar:</div>` + esc(r.tracks || "").split(",").map(s => "• " + s).join("\n")
      : `<span class="err">${esc(r.error_message || "liste alınamadı")}</span>`;
    return;
  }
  if (!r.ok) {
    out.innerHTML = `<span class="err">${esc(r.error_message || "transkript alınamadı")}</span>` +
      (r.error_hint ? `\n\nÇözüm: ${esc(r.error_hint)}` : "");
    return;
  }
  const meta = r.meta || {};
  out.innerHTML = `<div class="okline">✓ ${esc(meta.source || "")} · dil: ${esc(meta.lang || "?")} · ${esc(meta.event_count || "?")} parça</div>
    <div style="margin:8px 0"><button class="btn small" id="tr-dl">⬇ ${esc(body.format)} olarak indir</button></div>`;
  const content = r.content || "";
  $("#tr-dl").onclick = () => {
    const blob = new Blob([content], { type: "text/plain;charset=utf-8" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `${r.video_id}_transkript.${body.format}`;
    a.click();
    URL.revokeObjectURL(a.href);
  };
  const pre = document.createElement("pre");
  pre.className = "mono";
  pre.style.cssText = "margin:0;white-space:pre-wrap;word-break:break-word";
  pre.textContent = content;
  out.appendChild(pre);
}
$("#tr-run").onclick = () => runTranscript(false);
$("#tr-list").onclick = () => runTranscript(true);

$("#cm-run").onclick = async () => {
  const v = $("#v-input").value.trim();
  if (!v) { toast("video linki veya ID gir", "err"); return; }
  const p = {
    type: "comments",
    videos: [v],
    sort: $("#cm-sort").value,
    max: parseInt($("#cm-max").value) || 10000,
    threads: parseInt($("#cm-threads").value) || 8,
    replies: parseInt($("#cm-replies").value) || 0,
    author: $("#cm-author").value.trim(),
    pace: parseFloat($("#cm-pace").value) || 0,
    delay: parseFloat($("#cm-delay").value) || 0,
    wall_sleep: parseFloat($("#cm-wall").value) || 0,
    lang: $("#cm-lang").value.trim(),
    proxy: $("#cm-proxy").value.trim(),
  };
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("başlatılamadı: " + r.error, "err"); return; }
  toast("yorum çekme başladı — durdur/duraklat her an mümkün", "ok");
  const mount = document.createElement("div");
  $("#cm-jobmount").innerHTML = "";
  $("#cm-jobmount").appendChild(mount);
  const view = new JobView(r.id, mount, { type: "comments" });
  APP.views.set(r.id, view);
};

/* ---------------------------------------------------------------- KANAL sayfası */
$("#ch-adv-toggle").onclick = () => { $("#ch-adv").hidden = !$("#ch-adv").hidden; if (!$("#ch-adv").hidden) $("#ch-adv-body").hidden = false; };
$("#ch-run").onclick = async () => {
  const c = $("#ch-input").value.trim();
  if (!c) { toast("kanal gir", "err"); return; }
  const tabs = [];
  if ($("#ch-tab-videos").checked) tabs.push("videos");
  if ($("#ch-tab-shorts").checked) tabs.push("shorts");
  if ($("#ch-tab-live").checked) tabs.push("live");
  if ($("#ch-tab-force").checked) tabs.push("force");
  const p = {
    type: "channel",
    channel: c,
    threads: parseInt($("#ch-threads").value) || 16,
    max: parseInt($("#ch-max").value) || 0,
    pace: parseFloat($("#ch-pace").value) || 0,
    wall_sleep: parseInt($("#ch-wall").value) || 60,
    tabs: tabs.join(","),
    window_probe: $("#ch-probe").checked,
    proxy: $("#ch-proxy").value.trim(),
  };
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("başlatılamadı: " + r.error, "err"); return; }
  toast("kanal çekme başladı — pencere katmanı + sekmeler", "ok");
  const view = new JobView(r.id, $("#ch-jobmount"), { type: "channel" });
  APP.views.set(r.id, view);
};

/* ---------------------------------------------------------------- İNDİR sayfası */
$("#dl-run").onclick = async () => {
  const v = $("#dl-input").value.trim();
  if (!v) { toast("video linki veya ID gir", "err"); return; }
  const p = {
    type: "download",
    video: v,
    quality: $("#dl-quality").value,
    audio_only: $("#dl-audio").checked,
  };
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("başlatılamadı: " + r.error, "err"); return; }
  toast("indirme başladı", "ok");
  const view = new JobView(r.id, $("#dl-jobmount"), { type: "download" });
  APP.views.set(r.id, view);
};

/* ---------------------------------------------------------------- BAĞLANTI sayfası */
$("#net-ip").onclick = async () => {
  const out = $("#net-ip-out");
  out.innerHTML = "sorgulanıyor…";
  const r = await api("/api/net/ipcheck", {});
  if (!r.ok) { out.innerHTML = `<span class="err">${esc(r.error)}</span>`; return; }
  const i = r.info || {};
  const flag = i.flag === "riskli" ? "⚠️ RİSKLİ (datacenter/proxy olarak işaretli)" : "✅ temiz";
  out.innerHTML = `<div class="ktable">
    <span class="k">IP</span><span class="v">${esc(i.ip || "?")}</span>
    <span class="k">Ülke</span><span class="v">${esc(i.country || "?")} (${esc(i.country_code || "")}) · ${esc(i.city || "")}</span>
    <span class="k">ISP</span><span class="v">${esc(i.isp || "?")}</span>
    <span class="k">AS</span><span class="v">${esc(i.as || "?")}</span>
    <span class="k">Durum</span><span class="v">${flag}${i.hosting ? " · hosting" : ""}${i.proxy ? " · proxy" : ""}${i.mobile ? " · mobil" : ""}</span>
    <span class="k">Kaynak</span><span class="v">${esc(i.source || "")}</span>
  </div>`;
};

$("#id-gen").onclick = async () => {
  const out = $("#id-out");
  out.innerHTML = "üretiliyor…";
  const r = await api("/api/net/identity", {
    browser: $("#id-browser").value,
    os: $("#id-os").value,
    locale: $("#id-locale").value.trim(),
    count: parseInt($("#id-count").value) || 3,
  });
  if (!r.ok) { out.innerHTML = `<span class="err">${esc(r.error || "?")}</span>`; return; }
  APP.identityCache = (r.identities || [])[0] || null;
  out.innerHTML = (r.identities || []).map((id, n) => `
    <div style="margin-bottom:12px">
      <div class="okline">#${n + 1} — ${esc(id.browser || "?")} / ${esc(id.os || "?")} / ${esc(id.locale || "?")}</div>
      <div class="mono" style="font-size:12px;color:#bbb">${Object.entries(id.nav_headers || {}).map(([k, v]) => `${esc(k)}: ${esc(v)}`).join("<br>")}</div>
    </div>`).join("");
};

$("#id-use-ua").onclick = async () => {
  const id = APP.identityCache;
  if (!id || !id.nav_headers || !id.nav_headers["User-Agent"]) { toast("önce kimlik üret", "err"); return; }
  const ua = id.nav_headers["User-Agent"];
  const r = await api("/api/settings", { ua_mode: "custom", ua_text: ua });
  if (r.ok) {
    APP.settings = r.settings;
    toast("arama işleri artık bu UA ile çalışacak:\n" + ua, "ok");
  }
};

$("#st-run").onclick = async () => {
  const out = $("#st-out");
  out.innerHTML = "gönderiliyor…";
  const r = await api("/api/net/fetch", {
    url: $("#st-url").value.trim(),
    browser: $("#id-browser").value,
    os: $("#id-os").value,
    locale: $("#id-locale").value.trim(),
    timeout: 25,
  });
  if (!r.ok) { out.innerHTML = `<span class="err">${esc(r.error)}</span>`; return; }
  out.innerHTML = `<div class="okline">HTTP ${r.http} · ${fmtBytes(r.bytes)} bayt</div>
    <div class="mono" style="font-size:12px;color:#bbb;margin-top:8px">${esc(r.body_preview || "")}</div>`;
};

/* ---------------------------------------------------------------- İŞLER sayfası */
let jobsTimer = null;
async function renderJobsTable() {
  const box = $("#jobs-table");
  const r = await api("/api/job/list");
  if (!r.ok) { box.innerHTML = `<div class="empty">${esc(r.error)}</div>`; return; }
  const jobs = r.jobs || [];
  const running = jobs.filter(j => j.state === "running" || j.state === "paused").length;
  const badge = $("#jobs-badge");
  badge.hidden = !running;
  badge.textContent = running;
  if (!jobs.length) { box.innerHTML = `<div class="empty">henüz iş yok — arama sekmesinden başlat</div>`; jobsTimer = setTimeout(renderJobsTable, 3000); return; }
  box.innerHTML = `
  <table class="jobtable">
    <tr><th>iş</th><th>tür</th><th>durum</th><th>sonuç</th><th>hız</th><th>süre</th><th style="width:280px">eylemler</th></tr>
    ${jobs.map(j => `
      <tr>
        <td><div class="jtitle">${esc(j.title || j.id)}</div><div class="jsub">${esc(j.id)}${j.resume_from ? " · " + esc(j.resume_from) + " devamı" : ""}${j.restored ? " · 💾 geri yüklenen" : ""}</div></td>
        <td>${esc(j.type)}</td>
        <td><span class="state-chip ${j.state}">${{running:"çalışıyor",paused:"duraklatıldı",done:"tamamlandı",stopped:"durduruldu",error:"hata"}[j.state] || j.state}</span></td>
        <td><b>${j.type === "download" ? fmtBytes(j.bytes_done || 0) : fmtN((j.counters || {}).total || 0)}</b>${j.youtube_estimate ? ' <span class="vbadge">YT ~' + fmtK(j.youtube_estimate) + "</span>" : ""}</td>
        <td>${(j.counters || {}).per_sec || 0}/sn</td>
        <td>${fmtElapsed(j.elapsed)}</td>
        <td>
          <button class="btn small" data-act="pause" data-id="${j.id}">${j.state === "paused" ? "▶ sürdür" : "⏸ duraklat"}</button>
          <button class="btn small danger" data-act="stop" data-id="${j.id}">⏹ durdur</button>
          <button class="btn small" data-act="view" data-id="${j.id}" data-type="${j.type}">👁 görüntüle</button>
          <button class="btn small danger" data-act="delete" data-id="${j.id}" title="iş + disk dosyalarını sil">🗑</button>
        </td>
      </tr>`).join("")}
  </table>`;
  $$("#jobs-table button").forEach(b => b.onclick = async () => {
    const id = b.dataset.id, act = b.dataset.act;
    if (act === "view") {
      const type = b.dataset.type;
      const page = { search: "arama", comments: "video", channel: "kanal", download: "indir", benchmark: "benchmark" }[type] || "isler";
      const mountSel = { search: "#s-jobmount", comments: "#cm-jobmount", channel: "#ch-jobmount", download: "#dl-jobmount", benchmark: "#bm-jobmount" }[type];
      go(page);
      if (mountSel) {
        const existing = APP.views.get(id);
        if (!existing || existing.dead) {
          const mount = document.createElement("div");
          $(mountSel).innerHTML = "";
          $(mountSel).appendChild(mount);
          const v = new JobView(id, mount, { type });
          APP.views.set(id, v);
        }
      }
      return;
    }
    if (act === "delete" && !confirm("İş ve disk dosyaları (sonuçlar dahil) silinsin mi?")) return;
    const r2 = await api("/api/job/control", { id, action: act === "pause" ? "pause" : act });
    if (!r2.ok) toast("başarısız: " + r2.error, "err");
    renderJobsTable();
  });
  jobsTimer = setTimeout(renderJobsTable, 2500);
}

/* ---------------------------------------------------------------- BENCHMARK sayfası */
// iş yükü seçimi: arama ↔ yorumlar ↔ kanal (etiket/placeholder/hedef değişir)
$("#bm-workload").onchange = (e) => {
  const wl = e.target.value;
  $("#bm-target-label").textContent =
    wl === "comments" ? "Video (link ya da ID)" :
    wl === "channel" ? "Kanal (URL / @kullanıcı / ID)" : "Sorgu";
  $("#bm-target-input").placeholder =
    wl === "comments" ? "https://youtu.be/… ya da video ID" :
    wl === "channel" ? "ör. TED ya da youtube.com/@TED" : "aranacak sorgu";
  $("#bm-target-num-label").textContent =
    wl === "comments" ? "Hedef yorum" :
    wl === "channel" ? "Hedef video" : "Hedef sonuç (arama)";
  if (!$("#bm-target").dataset.touched) $("#bm-target").value =
    wl === "comments" ? 300 : wl === "channel" ? 600 : 120;
};
$("#bm-target").oninput = (e) => { e.target.dataset.touched = "1"; };
// mod kartları: tıkla → seç/kaldır (hepsi seçili = tüm modlarda koş)
$$("#bm-modes .modcard").forEach(c => c.onclick = () => c.classList.toggle("on"));

$("#bm-run").onclick = async () => {
  const wl = $("#bm-workload").value;
  const targetVal = $("#bm-target-input").value.trim();
  if (!targetVal) { toast(wl === "comments" ? "video gir" : wl === "channel" ? "kanal gir" : "sorgu gir", "err"); return; }
  const modes = $$("#bm-modes .modcard.on").map(c => c.dataset.mode).filter(Boolean);
  if (!modes.length) { toast("en az bir mod seç", "err"); return; }
  const p = {
    type: "benchmark",
    workload: wl,
    query: wl === "search" ? targetVal : "",
    video: wl === "comments" ? targetVal : "",
    channel: wl === "channel" ? targetVal : "",
    target: parseInt($("#bm-target").value) || (wl === "comments" ? 300 : 120),
    lang: $("#bm-lang").value.trim() || "tr",
    proxy: $("#bm-proxy").value.trim(),
    vpn_provider: $("#bm-vpn").value || "auto",
    ai_tools: $("#bm-aitools").value.trim(),
    modes: modes.join(","),
  };
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("benchmark başlatılamadı: " + (r.error || "?"), "err"); return; }
  toast(`benchmark başladı — ${modes.length} mod sırayla koşuluyor`, "ok");
  const view = new JobView(r.id, $("#bm-jobmount"), { type: "benchmark" });
  APP.views.set(r.id, view);
};

// v1.2.2: VPN bağlantı testi — benchmark koşmadan zinciri doğrula:
// seçili kaynağı dene → IP önce/sonra → bizim başlattıysam kapat
$("#bm-vpn-test").onclick = async () => {
  const out = $("#bm-vpn-test-out");
  const btn = $("#bm-vpn-test");
  btn.disabled = true;
  out.hidden = false;
  out.innerHTML = `<div class="empty">VPN zinciri deneniyor (opera → warp → warp-cli; ilk kezse wireproxy indirilebilir, birkaç dakika sürebilir)…</div>`;
  const r = await api("/api/vpn/test", {
    provider: $("#bm-vpn").value || "auto",
    ai_tools: $("#bm-aitools").value.trim(),
  });
  btn.disabled = false;
  if (!r.ok) { out.innerHTML = `<div class="out err">${esc(r.error || "?")}</div>`; return; }
  const lines = (r.log || []).map(l => `<div class="muted" style="font-size:12px">${esc(l)}</div>`).join("");
  out.innerHTML = r.up
    ? `<div class="out okline">✅ <b>${esc(r.provider)}</b> bağlandı — çıkış IP: ${esc(r.ip_before)} → <b>${esc(r.ip_after)}</b>. ${esc(r.note || "")}</div>${lines ? `<div style="margin-top:6px">${lines}</div>` : ""}`
    : `<div class="out err">❌ VPN sağlanamadı. ${esc(r.note || "")}</div>${lines ? `<div style="margin-top:6px">${lines}</div>` : ""}`;
};

// benchmark geçmişi: kayıtlı koşular + indirme bağlantıları
async function renderBenchHistory() {
  const box = $("#bm-hist");
  if (!box) return;
  const r = await api("/api/bench/list");
  if (!r.ok) { box.innerHTML = `<div class="empty">${esc(r.error || "?")}</div>`; return; }
  const list = r.benchmarks || [];
  if (!list.length) { box.innerHTML = `<div class="empty">henüz kayıtlı benchmark yok — yukarıdan koş</div>`; return; }
  const MODE_NAMES = { mod_1: "temel", mod_2: "gecikmeli", mod_3: "çoklu", mod_4: "parmak izli", mod_5: "pace'li", mod_6: "VPN'li", mod_7: "kombin" };
  box.innerHTML = `
  <table class="benchtable">
    <tr><th>tarih</th><th>iş yükü</th><th>hedef</th><th>mod sonuçları (sonuç/sn)</th><th></th></tr>
    ${list.map(b => `
      <tr>
        <td>${esc(b.date || b.file)}</td>
        <td>${b.workload === "comments" ? "yorumlar" + (b.video ? " · " + esc(b.video) : "") : "arama · " + esc(b.query || "?")}</td>
        <td>${fmtN(b.target)}</td>
        <td>${(b.modes || []).map(m => `<span class="vbadge" style="margin:1px 3px 1px 0">${esc(m.mode)} ${esc(MODE_NAMES[m.mode] || m.name || "")}: <b>${m.per_sec || 0}/sn</b></span>`).join("")}</td>
        <td><a class="btn small" href="/api/bench/file?name=${encodeURIComponent(b.file)}">⬇ özet</a></td>
      </tr>`).join("")}
  </table>`;
}
$("#bm-hist-btn").onclick = renderBenchHistory;

/* ---------------------------------------------------------------- form kalıcılığı (otomatik kaydet/yükle)
   Kullanıcının girdiği HER ŞEY (sorgular, ayarlar, sayfa konumu) tarayıcıda
   otomatik kaydedilir; panel yeniden açıldığında otomatik geri yüklenir.
   Sunucu tarafındaki işler/sonuçlar da yeniden başlatmada geri gelir (C++). */
const FORM_STORE = "ytpanel_form_v1";
let formSaveTimer = null;
function collectFormState() {
  const st = { __page: (location.hash || "#arama").slice(1), __panels: {} };
  // gizli/görünür panel durumları (yorum/transkript ayar panelleri)
  ["v-cm-panel", "v-tr-panel", "s-adv"].forEach(id => {
    const el = document.getElementById(id);
    if (el) st.__panels[id] = !el.hidden;
  });
  $$("input[id], select[id], textarea[id]").forEach(el => {
    if (!el.id || el.id.startsWith("jh-") || el.id.startsWith("jc-") || el.id.startsWith("jp-") ||
        el.id.startsWith("jf-") || el.id.startsWith("js-") || el.id.startsWith("vf-")) return;
    if (el.type === "checkbox") st[el.id] = el.checked;
    else st[el.id] = el.value;
  });
  return st;
}
function saveFormState() {
  try { localStorage.setItem(FORM_STORE, JSON.stringify(collectFormState())); } catch {}
}
function scheduleFormSave() {
  clearTimeout(formSaveTimer);
  formSaveTimer = setTimeout(saveFormState, 400);
}
document.addEventListener("input", scheduleFormSave);
document.addEventListener("change", scheduleFormSave);
function restoreFormState() {
  let st;
  try { st = JSON.parse(localStorage.getItem(FORM_STORE) || "null"); } catch {}
  if (!st) return;
  for (const [id, panels] of Object.entries(st.__panels || {})) {
    const el = document.getElementById(id);
    if (el) el.hidden = !panels;
  }
  for (const [id, v] of Object.entries(st)) {
    if (id.startsWith("__")) continue;
    const el = document.getElementById(id);
    if (!el) continue;
    try {
      if (el.type === "checkbox") el.checked = !!v;
      else if (el.value !== undefined) el.value = v == null ? "" : String(v);
    } catch {}
  }
  if (st.__page && PAGES.includes(st.__page)) location.hash = st.__page;
}
window.addEventListener("hashchange", scheduleFormSave);

/* ---------------------------------------------------------------- başlangıç */
restoreFormState();
route();
loadSettings();
saveFormState();
)asset_app_js";

/* style.css — 19533 bayt */
static const char *const ASSET_STYLE_CSS =
    R"asset_style_css(/* YouTube Panel — koyu tema, kırmızı vurgu */
:root {
  --bg: #0f0f0f;
  --surface: #181818;
  --surface2: #212121;
  --surface3: #2b2b2b;
  --border: #303030;
  --border2: #3f3f3f;
  --text: #f1f1f1;
  --muted: #9a9a9a;
  --muted2: #717171;
  --accent: #ff0033;
  --accent2: #ff4d6a;
  --ok: #2ba640;
  --warn: #f5a623;
  --err: #ff5252;
  --blue: #3ea6ff;
  --radius: 12px;
  --shadow: 0 4px 24px rgba(0,0,0,.45);
}
* { box-sizing: border-box; }
html, body { margin: 0; padding: 0; }
body {
  background: var(--bg);
  color: var(--text);
  font-family: "Segoe UI", system-ui, -apple-system, Roboto, Arial, sans-serif;
  font-size: 15px;
  min-height: 100vh;
}
::-webkit-scrollbar { width: 10px; height: 10px; }
::-webkit-scrollbar-thumb { background: #3d3d3d; border-radius: 6px; }
::-webkit-scrollbar-track { background: transparent; }

/* ---------- üst çubuk ---------- */
.topbar {
  position: sticky; top: 0; z-index: 50;
  display: flex; align-items: center; justify-content: space-between;
  height: 60px; padding: 0 22px;
  background: rgba(15,15,15,.92); backdrop-filter: blur(10px);
  border-bottom: 1px solid var(--border);
}
.brand { display: flex; align-items: center; gap: 12px; cursor: pointer; }
.brand-logo {
  width: 36px; height: 36px; border-radius: 10px;
  background: linear-gradient(135deg, var(--accent), #c4001d);
  display: flex; align-items: center; justify-content: center;
  color: #fff; font-size: 15px; box-shadow: 0 2px 12px rgba(255,0,51,.35);
}
.brand-title { font-weight: 800; letter-spacing: 1.5px; font-size: 15px; }
.brand-sub { color: var(--muted2); font-size: 11.5px; letter-spacing: .4px; }
.topbar-actions { display: flex; gap: 10px; align-items: center; }
.chip {
  background: var(--surface2); border: 1px solid var(--border);
  padding: 5px 12px; border-radius: 999px; font-size: 12.5px; color: var(--muted);
}
.chip.on { color: var(--ok); border-color: rgba(43,166,64,.4); }

/* ---------- düzen ---------- */
.layout { display: flex; min-height: calc(100vh - 60px); }
.sidebar {
  width: 230px; flex-shrink: 0; padding: 18px 12px;
  border-right: 1px solid var(--border);
  position: sticky; top: 60px; height: calc(100vh - 60px);
  display: flex; flex-direction: column; gap: 4px;
}
.nav-item {
  display: flex; align-items: center; gap: 12px;
  padding: 10px 14px; border-radius: 10px;
  color: var(--text); text-decoration: none; font-size: 14.5px;
  transition: background .15s;
}
.nav-item:hover { background: var(--surface2); }
.nav-item.active { background: var(--surface3); font-weight: 600; }
.nav-item .ico { width: 20px; text-align: center; }
.badge {
  margin-left: auto; background: var(--accent); color: #fff;
  font-size: 11px; border-radius: 999px; padding: 1px 8px; font-weight: 700;
}
.nav-note {
  margin-top: auto; padding: 12px; border-radius: 10px;
  background: var(--surface); border: 1px solid var(--border);
  color: var(--muted2); font-size: 12px; line-height: 1.75;
}
.nav-note-title { color: var(--muted); font-weight: 700; margin-bottom: 4px; }
.content { flex: 1; padding: 30px 38px 80px; max-width: 1500px; }

/* ---------- sayfa ---------- */
.page { display: none; animation: fadein .18s ease; }
.page.active { display: block; }
@keyframes fadein { from { opacity: 0; transform: translateY(6px); } to { opacity: 1; transform: none; } }
h1 { font-size: 30px; font-weight: 800; margin: 4px 0 6px; }
h1 span { color: var(--accent); }
.muted { color: var(--muted); margin: 0 0 18px; font-size: 14px; }

/* ---------- arama başlığı ---------- */
.hero { margin-bottom: 20px; }
.searchbar { display: flex; gap: 10px; margin: 14px 0 8px; }
.searchbar input[type=text], .searchbar input:not([type]) {
  flex: 1; padding: 13px 18px; font-size: 15.5px;
  background: var(--surface2); color: var(--text);
  border: 1px solid var(--border2); border-radius: 999px; outline: none;
  transition: border .15s, box-shadow .15s;
}
.searchbar input:focus {
  border-color: var(--accent); box-shadow: 0 0 0 3px rgba(255,0,51,.12);
}
.big-select { padding: 12px 14px; border-radius: 999px; background: var(--surface2); color: var(--text); border: 1px solid var(--border2); font-size: 14px; }
.hintbar { font-size: 13px; color: var(--muted2); }
.linklike { color: var(--blue); cursor: pointer; user-select: none; }
.linklike:hover { text-decoration: underline; }

/* ---------- butonlar ---------- */
.btn {
  padding: 10px 20px; border-radius: 999px; border: 1px solid var(--border2);
  background: var(--surface3); color: var(--text);
  font-size: 14px; font-weight: 600; cursor: pointer;
  transition: transform .12s, background .15s, box-shadow .15s;
  text-decoration: none; display: inline-flex; align-items: center; gap: 7px;
  white-space: nowrap;
}
.btn:hover { background: #3a3a3a; }
.btn:active { transform: scale(.97); }
.btn.accent {
  background: linear-gradient(135deg, var(--accent), #d1002b);
  border-color: transparent; color: #fff;
  box-shadow: 0 3px 14px rgba(255,0,51,.3);
}
.btn.accent:hover { background: linear-gradient(135deg, #ff1a49, #e60033); }
.btn.big { padding: 13px 26px; font-size: 15px; }
.btn.ghost { background: transparent; }
.btn.small { padding: 6px 13px; font-size: 12.5px; }
.btn.danger { background: #3a1116; border-color: #6b2530; color: #ff8f9d; }
.btn.danger:hover { background: #4d151d; }
.btn:disabled { opacity: .45; cursor: not-allowed; }
.btnrow { display: flex; gap: 10px; margin-top: 12px; flex-wrap: wrap; }

/* ---------- formlar ---------- */
.panel {
  background: var(--surface); border: 1px solid var(--border);
  border-radius: var(--radius); padding: 20px; margin: 14px 0;
}
.panel.adv { background: linear-gradient(180deg, #191919, #141414); }
.subtitle {
  font-size: 13px; font-weight: 700; color: var(--muted);
  letter-spacing: .6px; text-transform: uppercase;
  margin: 18px 0 10px; padding-bottom: 6px; border-bottom: 1px solid var(--border);
}
.subtitle:first-child { margin-top: 0; }
.grid3 { display: grid; grid-template-columns: repeat(auto-fill, minmax(210px, 1fr)); gap: 12px; }
.fgroup { display: flex; flex-direction: column; gap: 5px; margin-bottom: 4px; }
.fgroup label { font-size: 12.5px; color: var(--muted); }
.fgroup input, .fgroup select {
  padding: 9px 12px; border-radius: 9px;
  background: var(--surface2); color: var(--text);
  border: 1px solid var(--border2); outline: none; font-size: 14px;
}
.fgroup input:focus, .fgroup select:focus { border-color: var(--accent); }
.checks { display: flex; flex-wrap: wrap; gap: 8px 18px; padding: 4px 0; }
.chk { display: inline-flex; align-items: center; gap: 7px; font-size: 13.5px; color: var(--text); cursor: pointer; }
.chk input { accent-color: var(--accent); width: 16px; height: 16px; cursor: pointer; }
code { background: var(--surface3); padding: 1px 6px; border-radius: 5px; font-size: 12.5px; }

/* ---------- iş başlığı / durum ---------- */
.jobhead {
  display: flex; align-items: center; gap: 14px; flex-wrap: wrap;
  background: var(--surface); border: 1px solid var(--border);
  border-radius: var(--radius); padding: 14px 18px; margin: 16px 0 10px;
}
.jobhead .title { font-weight: 700; font-size: 15px; }
.jobhead .sub { color: var(--muted2); font-size: 12px; margin-top: 2px; }
.jobstats { display: flex; gap: 8px; flex-wrap: wrap; }
.stat {
  background: var(--surface2); border: 1px solid var(--border);
  border-radius: 9px; padding: 6px 12px; text-align: center; min-width: 74px;
}
.stat b { display: block; font-size: 16.5px; }
.stat span { font-size: 10.5px; color: var(--muted2); text-transform: uppercase; letter-spacing: .5px; }
.state-chip { padding: 5px 13px; border-radius: 999px; font-size: 12px; font-weight: 700; }
.state-chip.running { background: rgba(62,166,255,.12); color: var(--blue); border: 1px solid rgba(62,166,255,.35); }
.state-chip.paused { background: rgba(245,166,35,.12); color: var(--warn); border: 1px solid rgba(245,166,35,.35); }
.state-chip.done { background: rgba(43,166,64,.12); color: var(--ok); border: 1px solid rgba(43,166,64,.35); }
.state-chip.stopped { background: rgba(255,82,82,.1); color: var(--err); border: 1px solid rgba(255,82,82,.3); }
.state-chip.error { background: rgba(255,82,82,.15); color: var(--err); border: 1px solid var(--err); }

/* ---------- sonuç araç çubuğu ---------- */
.resultbar {
  display: flex; align-items: center; gap: 10px; flex-wrap: wrap;
  margin: 14px 0 12px;
}
.resultbar .spacer { flex: 1; }
.viewtoggle { display: flex; background: var(--surface2); border: 1px solid var(--border2); border-radius: 999px; padding: 3px; }
.viewtoggle button {
  border: none; background: transparent; color: var(--muted);
  padding: 7px 16px; border-radius: 999px; cursor: pointer; font-size: 13px; font-weight: 600;
}
.viewtoggle button.on { background: var(--accent); color: #fff; }
.quickfilter {
  padding: 8px 14px; border-radius: 999px; min-width: 220px;
  background: var(--surface2); border: 1px solid var(--border2); color: var(--text); outline: none;
}
.quickfilter:focus { border-color: var(--accent); }

/* ---------- video kartları (YouTube benzeri) ---------- */
.vgrid {
  display: grid; gap: 20px 16px;
  grid-template-columns: repeat(auto-fill, minmax(290px, 1fr));
}
.vcard { cursor: pointer; border-radius: 12px; transition: background .15s; padding: 8px; }
.vcard:hover { background: var(--surface); }
.vthumb {
  position: relative; border-radius: 12px; overflow: hidden;
  aspect-ratio: 16/9; background: linear-gradient(135deg, #222, #191919);
}
.vthumb img { width: 100%; height: 100%; object-fit: cover; display: block; }
.vdur {
  position: absolute; right: 6px; bottom: 6px;
  background: rgba(0,0,0,.85); color: #fff; font-size: 12px; font-weight: 700;
  border-radius: 5px; padding: 2px 6px; letter-spacing: .3px;
}
.vlive {
  position: absolute; left: 6px; top: 6px;
  background: var(--accent); color: #fff; font-size: 10.5px; font-weight: 800;
  border-radius: 5px; padding: 2px 7px; letter-spacing: .5px;
}
.vthumb .vplaceholder {
  width: 100%; height: 100%; display: flex; align-items: center; justify-content: center;
  font-size: 42px; color: var(--surface3); font-weight: 900;
}
.vmeta { display: flex; gap: 10px; margin-top: 10px; }
.vavatar {
  width: 36px; height: 36px; border-radius: 50%; flex-shrink: 0;
  background: var(--surface3); display: flex; align-items: center; justify-content: center;
  color: var(--muted); font-weight: 800; font-size: 15px; overflow: hidden;
}
.vavatar img { width: 100%; height: 100%; object-fit: cover; }
.vinfo { min-width: 0; }
.vtitle {
  font-size: 14.5px; font-weight: 600; line-height: 1.35; margin: 0 0 4px;
  display: -webkit-box; -webkit-line-clamp: 2; -webkit-box-orient: vertical; overflow: hidden;
}
.vby { color: var(--muted); font-size: 13px; }
.vby:hover { color: var(--text); }
.vstats { color: var(--muted2); font-size: 12.5px; margin-top: 2px; }
.vsnip { color: var(--muted2); font-size: 12px; margin-top: 4px; display: -webkit-box; -webkit-line-clamp: 2; -webkit-box-orient: vertical; overflow: hidden; }
.vbadge {
  display: inline-block; background: var(--surface3); color: var(--muted);
  font-size: 10.5px; padding: 1px 7px; border-radius: 4px; margin-right: 4px;
}

/* ---------- liste görünümü ---------- */
.vlist { display: flex; flex-direction: column; }
.vrow {
  display: flex; gap: 14px; padding: 10px; border-radius: 12px; cursor: pointer;
  align-items: flex-start;
}
.vrow:hover { background: var(--surface); }
.vrow .vthumb { width: 190px; flex-shrink: 0; }
.vrow .vtitle { font-size: 15px; -webkit-line-clamp: 2; }
.vrowlink { color: var(--blue); font-size: 12.5px; text-decoration: none; }
.vrowlink:hover { text-decoration: underline; }

/* ---------- yorum kartları ---------- */
.cmlist { display: flex; flex-direction: column; gap: 6px; }
.ccard {
  display: flex; gap: 14px; padding: 12px 14px; border-radius: 12px;
  background: var(--surface); border: 1px solid var(--border);
}
.ccard.reply { background: #161d16; border-color: #233323; margin-left: 48px; }
.ccard .cavatar { width: 40px; height: 40px; border-radius: 50%; background: var(--surface3); object-fit: cover; flex-shrink: 0; }
.ccard .chead { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; }
.ccard .cauthor { font-weight: 700; font-size: 13.5px; }
.ccard .cdate { color: var(--muted2); font-size: 12px; }
.ccard .ctext { margin: 5px 0 6px; font-size: 14px; line-height: 1.5; white-space: pre-wrap; word-break: break-word; }
.ccard .clikes { color: var(--muted); font-size: 12.5px; display: flex; gap: 14px; align-items: center; }
.vchip { font-size: 10.5px; padding: 1px 8px; border-radius: 999px; background: var(--surface3); color: var(--muted); }
.vchip.verified { color: var(--blue); }
.vchip.replychip { color: var(--ok); }

/* ---------- künye kartı ---------- */
.kunye {
  display: grid; grid-template-columns: 400px 1fr; gap: 22px;
  background: var(--surface); border: 1px solid var(--border);
  border-radius: var(--radius); padding: 22px;
}
.kunye img.kthumb { width: 100%; border-radius: 12px; aspect-ratio: 16/9; object-fit: cover; background: #111; }
.kunye h2 { margin: 0 0 8px; font-size: 21px; line-height: 1.3; }
.ktable { display: grid; grid-template-columns: auto 1fr; gap: 7px 16px; font-size: 14px; margin: 12px 0; }
.ktable .k { color: var(--muted); font-weight: 600; }
.ktable .v { word-break: break-word; }
.kdesc {
  color: var(--muted); font-size: 13.5px; line-height: 1.6;
  max-height: 150px; overflow: auto; white-space: pre-wrap;
  background: var(--surface2); padding: 12px 14px; border-radius: 10px;
}
@media (max-width: 900px) { .kunye { grid-template-columns: 1fr; } }

/* ---------- çıktı alanları ---------- */
.out {
  margin-top: 14px; background: var(--surface2); border: 1px solid var(--border);
  border-radius: 10px; padding: 14px 16px; font-size: 13.5px;
  max-height: 420px; overflow: auto; white-space: pre-wrap; word-break: break-word;
  line-height: 1.55; color: #d6d6d6;
}
.out .k { color: var(--blue); }
.out .err { color: var(--err); }
.out .okline { color: var(--ok); }
.mono { font-family: "Cascadia Code", Consolas, monospace; }

/* ---------- ilerleme çubuğu ---------- */
.progress { height: 8px; background: var(--surface3); border-radius: 999px; overflow: hidden; margin: 10px 0 4px; }
.progress > div {
  height: 100%; border-radius: 999px;
  background: linear-gradient(90deg, var(--accent), #ff5e3a);
  transition: width .3s ease; min-width: 0;
}
.progress.donep > div { background: linear-gradient(90deg, var(--ok), #59d874); }

/* ---------- iş tablosu ---------- */
.jobtable { width: 100%; border-collapse: collapse; font-size: 13.5px; }
.jobtable th {
  text-align: left; color: var(--muted2); font-size: 11.5px; text-transform: uppercase;
  letter-spacing: .6px; padding: 10px 12px; border-bottom: 1px solid var(--border);
}
.jobtable td { padding: 11px 12px; border-bottom: 1px solid #232323; vertical-align: middle; }
.jobtable tr:hover td { background: var(--surface); }
.jobtable .jtitle { font-weight: 700; }
.jobtable .jsub { color: var(--muted2); font-size: 11.5px; }

/* ---------- toast ---------- */
#toast-box { position: fixed; right: 22px; bottom: 22px; z-index: 100; display: flex; flex-direction: column; gap: 8px; }
.toast {
  background: var(--surface3); border: 1px solid var(--border2);
  border-left: 4px solid var(--accent);
  padding: 12px 18px; border-radius: 10px; font-size: 13.5px; max-width: 380px;
  box-shadow: var(--shadow); animation: fadein .2s ease;
}
.toast.ok { border-left-color: var(--ok); }
.toast.err { border-left-color: var(--err); }

/* ---------- durum noktası ---------- */
.pulse { width: 9px; height: 9px; border-radius: 50%; background: var(--ok); display: inline-block; margin-right: 6px; animation: pulse 1.2s infinite; }
@keyframes pulse { 0% { box-shadow: 0 0 0 0 rgba(43,166,64,.5);} 70% { box-shadow: 0 0 0 7px rgba(43,166,64,0);} 100% { box-shadow: 0 0 0 0 rgba(43,166,64,0);} }

.empty { color: var(--muted2); text-align: center; padding: 50px 0; font-size: 14px; }
.dlfile { display: flex; align-items: center; gap: 12px; background: var(--surface2); border: 1px solid var(--border); border-radius: 10px; padding: 14px 16px; margin-top: 12px; }
.dlfile a { color: var(--blue); font-weight: 700; text-decoration: none; }
.dlfile a:hover { text-decoration: underline; }

@media (max-width: 780px) {
  .sidebar { display: none; }
  .content { padding: 20px; }
  .kunye { grid-template-columns: 1fr; }
  .vrow .vthumb { width: 130px; }
}

/* ---------- v1.1.0: sağ tık menüsü + akıllı filtre ---------- */
#ctxmenu {
  position: fixed; z-index: 9999; min-width: 230px; max-width: 320px;
  background: #1c1c1f; border: 1px solid var(--border2); border-radius: 12px;
  padding: 6px; box-shadow: 0 14px 42px rgba(0,0,0,.6);
}
#ctxmenu .ctxitem {
  padding: 8px 12px; border-radius: 8px; cursor: pointer;
  color: var(--text); font-size: 13.5px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
#ctxmenu .ctxitem:hover { background: var(--surface3); }
#ctxmenu .ctxsep { height: 1px; background: var(--border2); margin: 5px 8px; }
.vtitle a { color: inherit; text-decoration: none; }
.vtitle a:hover { text-decoration: underline; text-decoration-color: var(--accent); text-underline-offset: 3px; }
.vbylink { cursor: pointer; border-bottom: 1px dotted transparent; }
.vbylink:hover { color: #fff; border-bottom-color: var(--accent); }
.vfnum { min-width: 0 !important; width: 82px; }
.resultbar .vfnum { min-width: 0; width: 82px; }
@media (max-width: 1100px) {
  .resultbar { flex-wrap: wrap; }
}

/* ---------------- v1.2.0: yorum yanıtları (💬 tıkla-çek / aç-kapa) ---------------- */
.ctoggle {
  cursor: pointer; user-select: none;
  color: var(--ok, #6ab04c); font-size: 12.5px; font-weight: 600;
  padding: 2px 8px; border-radius: 12px; border: 1px solid #2b3a2b; background: #152015;
  transition: background .15s;
}
.ctoggle:hover { background: #1d2d1d; }
.ctoggle.open { background: #24391f; }
.ctoggle.busy { opacity: .55; cursor: wait; }
.creplies { margin: 6px 0 2px 22px; display: flex; flex-direction: column; gap: 6px; }
.creplies .ccard.reply { margin-left: 26px; }

/* ---------------- v1.2.0: benchmark ---------------- */
.benchtable { width: 100%; border-collapse: collapse; font-size: 13.5px; }
.benchtable th {
  text-align: left; padding: 9px 10px; font-size: 11.5px; text-transform: uppercase;
  letter-spacing: .4px; color: var(--muted2); border-bottom: 2px solid #262626;
}
.benchtable td { padding: 10px 10px; border-bottom: 1px solid #232323; vertical-align: middle; }
.benchtable tr:hover td { background: var(--surface); }
.benchtable .bmode { font-weight: 700; white-space: nowrap; }
.benchtable .bfast { color: var(--ok, #6ab04c); font-weight: 800; }
.benchtable .bnote { color: var(--muted2); font-size: 12px; max-width: 300px; }
.bench-intro { color: var(--muted); font-size: 12.5px; margin: 4px 0 10px; }
.modgrid { display: grid; grid-template-columns: repeat(auto-fill, minmax(240px, 1fr)); gap: 8px; }
.modcard {
  display: flex; gap: 9px; align-items: flex-start; padding: 10px 11px;
  background: var(--surface, #141414); border: 1px solid #262626; border-radius: 10px;
  cursor: pointer; user-select: none;
}
.modcard:hover { border-color: #3a3a3a; }
.modcard.on { border-color: var(--ok, #568c37); background: #16200f; }
.modcard .mico { font-size: 15px; margin-top: 1px; }
.modcard .mname { font-weight: 700; font-size: 13px; }
.modcard .mdesc { color: var(--muted2); font-size: 11.5px; line-height: 1.35; margin-top: 2px; }
)asset_style_css";

/* godmod.js — 192922 bayt */
static const char *const ASSET_GODMOD_JS =
    R"asset_godmod_js(/* ============================================================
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
   OpenAI-uyumlu uç: Z.ai GLM / OpenAI / Ollama (yerel) / özel.
   Anahtar YERELDE (server tarafında) kalır — tarayıcıya asla dönmez.
   ================================================================ */
const GM_AI_PRESETS = {
  zai:     { url: "https://api.z.ai/api/paas/v4/chat/completions", model: "glm-4.6", key: "" },
  openai:  { url: "https://api.openai.com/v1/chat/completions",    model: "gpt-4o-mini", key: "" },
  ollama:  { url: "http://localhost:11434/v1/chat/completions",    model: "llama3.1", key: "" },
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
      `<div class="g-info">Kontrol listesi: uç adresi doğru mu? model adı geçerli mi? anahtar kayıtlı mı? (Z.ai: https://api.z.ai/api/paas/v4/chat/completions · Ollama yerelde anahtar gerekmez)</div>`;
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

)asset_godmod_js";

/* godmod.css — 19230 bayt */
static const char *const ASSET_GODMOD_CSS =
    R"asset_godmod_css(/* ============================================================
   GODMOD Stüdyo — v1.4.0 (ana panelin içindeki "her şey" sekmesi)
   Oynatıcı + sinema modu + çift dil transkript + dublaj (TTS motorları)
   + klip/kırpma + analiz + yorumlar + Ctrl+K komut paleti
   ============================================================ */

/* ---------- genel yerleşim ---------- */
.g-grid {
  display: grid; grid-template-columns: minmax(400px, 1.4fr) minmax(370px, 1fr);
  gap: 18px; align-items: start; margin-top: 16px;
}
@media (max-width: 1080px) { .g-grid { grid-template-columns: 1fr; } }
/* v1.6.1: ENGINE-ONLY yerleşim — 🎯 Motor video YÜKLENMEDEN açıldığında sol
   oynatıcı sütunu gizlenir, dock tüm genişliğe yayılır (boot ekranındaki
   "🎯 GODMOD ENGINE'i Aç" düğmesi / Alt+6 / komut paleti). Video yüklenince
   gLoad() sınıfı geri kaldırır → normal iki sütunlu yerleşim. */
.g-grid.engine-only { grid-template-columns: 1fr; }
.g-grid.engine-only .g-pcol { display: none; }
.g-boot .btn.big { font-size: 14px; }

.g-boot {
  margin-top: 16px; background: var(--surface); border: 1px dashed var(--border2);
  border-radius: 14px; padding: 40px 20px; text-align: center; color: var(--muted2); font-size: 14px;
}
.g-boot b { color: var(--text); }

/* ---------- oynatıcı ---------- */
.g-pwrap {
  position: relative; width: 100%; aspect-ratio: 16/9; background: #000;
  border-radius: 14px; overflow: hidden; border: 1px solid var(--border);
}
.g-pwrap iframe, .g-pwrap #g-player { position: absolute; inset: 0; width: 100%; height: 100%; border: 0; }
.g-pwrap.g-offline::after {
  content: "oynatıcı çevrimdışı — transkript ve analiz yine çalışır"; position: absolute; inset: 0;
  display: flex; align-items: center; justify-content: center; color: var(--muted2);
  background: var(--surface); font-size: 14px; padding: 20px; text-align: center;
}
.g-cinema-exit {
  position: fixed; top: 14px; right: 16px; z-index: 1600; display: none;
}
body.god-cinema .g-cinema-exit { display: inline-flex; }

/* altyazı bindirmesi (sinematik CC) */
.g-cc { position: absolute; left: 50%; transform: translateX(-50%); width: 90%; text-align: center; pointer-events: none; z-index: 6; }
.g-cc.poslow { bottom: 34px; } .g-cc.posmid { bottom: 46%; } .g-cc.poshigh { top: 34px; }
.g-ccbox {
  display: inline-block; max-width: 100%; padding: 6px 16px; border-radius: 10px;
  background: rgba(8,8,8,.62); color: #fff; font-weight: 600; line-height: 1.45;
  text-shadow: 0 1px 3px rgba(0,0,0,.9); letter-spacing: .1px;
}
.g-ccbox .w { color: rgba(255,255,255,.5); transition: color .1s; }
.g-ccbox .w.sung { color: var(--accent2); }

/* ---------- zaman çizgisi ---------- */
.g-timeline {
  position: relative; height: 16px; margin-top: 12px; cursor: pointer;
  background: var(--surface2); border: 1px solid var(--border); border-radius: 999px; overflow: hidden;
}
.g-timeline .fill {
  position: absolute; left: 0; top: 0; bottom: 0; width: 0%;
  background: linear-gradient(90deg, var(--accent), #ff5e3a); opacity: .85;
}
.g-timeline .dot { position: absolute; top: 5px; width: 3px; height: 6px; border-radius: 2px; background: rgba(255,255,255,.28); }
.g-timeline .chap { position: absolute; top: 0; bottom: 0; width: 2px; background: rgba(62,166,255,.55); z-index: 2; }
.g-timeline .abregion {
  position: absolute; top: 0; bottom: 0; background: rgba(255,0,51,.16);
  border-left: 2px solid var(--accent); border-right: 2px solid var(--accent); z-index: 1;
}
.g-chapters { display: flex; gap: 8px; overflow-x: auto; padding: 8px 2px 2px; }
.g-chap {
  flex-shrink: 0; font-size: 12px; color: var(--muted); background: var(--surface2);
  border: 1px solid var(--border); border-radius: 999px; padding: 4px 12px; cursor: pointer;
}
.g-chap:hover, .g-chap.on { color: #fff; border-color: var(--accent); }
.g-chap b { color: var(--blue); font-family: "Cascadia Code", Consolas, monospace; font-weight: 600; margin-right: 6px; }

/* ---------- kontrol çubuğu ---------- */
.g-ctl { display: flex; gap: 8px; flex-wrap: wrap; align-items: center; margin-top: 12px; }
.g-ctl .gap { flex: 1; }
.g-status { display: flex; gap: 14px; flex-wrap: wrap; align-items: center; margin-top: 10px; font-size: 13px; color: var(--muted); }
.g-status b { color: var(--text); }
.g-status .rate-chip { font-weight: 800; color: var(--accent2); }
.g-dot-live { width: 9px; height: 9px; border-radius: 50%; background: var(--ok); display: inline-block; animation: gpulse 1s infinite; }
@keyframes gpulse { 50% { opacity: .35; } }
.g-vol { display: flex; align-items: center; gap: 6px; font-size: 12.5px; color: var(--muted); }
.g-vol input { width: 90px; accent-color: var(--accent); }

/* ---------- dock (sağ panel sekmeleri) ---------- */
.g-dtabs { display: flex; gap: 6px; flex-wrap: wrap; margin-bottom: 10px; }
.g-dtab {
  padding: 8px 15px; border-radius: 999px; background: var(--surface2); border: 1px solid var(--border);
  cursor: pointer; font-size: 13px; font-weight: 600; color: var(--muted); user-select: none;
}
.g-dtab:hover { color: var(--text); }
.g-dtab.on { background: linear-gradient(135deg, var(--accent), #d1002b); border-color: transparent; color: #fff; box-shadow: 0 2px 12px rgba(255,0,51,.3); }
.g-trhead { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; margin-bottom: 10px; }
.g-trhead .mini { flex: 1; min-width: 130px; padding: 8px 14px; }

/* ---------- transkript listesi ---------- */
.g-trlist {
  height: 520px; overflow: auto; background: var(--surface); border: 1px solid var(--border);
  border-radius: 12px; padding: 6px;
}
.g-line { display: flex; gap: 10px; padding: 6px 10px; border-radius: 8px; cursor: pointer; }
.g-line:hover { background: var(--surface2); }
.g-line.active { background: rgba(255,0,51,.13); box-shadow: inset 3px 0 0 var(--accent); }
.g-line.active .t { color: var(--accent2); }
.g-line .t { font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; color: var(--muted2); flex-shrink: 0; padding-top: 2px; min-width: 46px; }
.g-line .x { flex: 1; font-size: 13.8px; line-height: 1.5; }
.g-line .x .sub { display: block; color: var(--muted); font-size: 12.5px; margin-top: 2px; }
.g-line mark { background: rgba(255,0,51,.28); color: #fff; border-radius: 3px; padding: 0 2px; }
.g-line mark.cur { background: var(--accent); }
.g-line.markA { box-shadow: inset 3px 0 0 var(--blue); background: rgba(62,166,255,.08); }
.g-line.markB { box-shadow: inset 3px 0 0 var(--ok); background: rgba(43,166,64,.08); }
.g-line.inAB { background: rgba(255,0,51,.07); }
.g-line.g-match { outline: 1px dashed rgba(255,0,51,.5); }
.g-info { margin-top: 8px; font-size: 12px; color: var(--muted2); }

/* ---------- dublaj paneli ---------- */
.g-vrow { display: flex; gap: 10px; align-items: center; margin: 9px 0; font-size: 13px; color: var(--muted); flex-wrap: wrap; }
.g-vrow b.val { color: var(--text); font-family: "Cascadia Code", Consolas, monospace; font-size: 12.5px; min-width: 48px; }
.g-engine-note { font-size: 12.5px; color: var(--muted2); line-height: 1.55; background: var(--surface2); border: 1px solid var(--border); border-radius: 10px; padding: 10px 12px; margin-top: 10px; }
.g-engine-note b { color: var(--text); }
.g-engine-note .ok { color: var(--ok); }

/* ---------- klip paneli ---------- */
.g-abrow { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; margin-top: 12px; }
.g-abbox { display: inline-flex; align-items: center; gap: 8px; border: 1px solid var(--border2); border-radius: 10px; padding: 7px 12px; background: var(--surface2); font-size: 13px; }
.g-dlbar { height: 7px; background: var(--surface3); border-radius: 999px; overflow: hidden; margin-top: 8px; }
.g-dlbar > div { height: 100%; background: linear-gradient(90deg, var(--accent), #ff5e3a); transition: width .4s; }
.g-qrow { display: flex; gap: 10px; padding: 8px 12px; border: 1px solid var(--border); border-radius: 10px; background: var(--surface); margin-bottom: 8px; align-items: flex-start; }
.g-qrow .qt { color: var(--accent2); font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; cursor: pointer; flex-shrink: 0; }
.g-qrow .qx { font-size: 13px; flex: 1; line-height: 1.5; }
.g-qrow .qa { display: flex; gap: 5px; }

/* ---------- analiz paneli ---------- */
.g-statgrid { display: grid; grid-template-columns: repeat(auto-fill, minmax(140px, 1fr)); gap: 10px; }
.g-stat { background: var(--surface); border: 1px solid var(--border); border-radius: 12px; padding: 12px 14px; }
.g-stat b { display: block; font-size: 17px; }
.g-stat span { font-size: 10.5px; color: var(--muted2); text-transform: uppercase; letter-spacing: .5px; }
.g-kwbar { display: flex; align-items: center; gap: 10px; margin: 4px 0; cursor: pointer; padding: 3px 6px; border-radius: 8px; }
.g-kwbar:hover { background: var(--surface2); }
.g-kwbar .w { width: 120px; font-size: 13px; font-weight: 600; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.g-kwbar .bar { flex: 1; height: 8px; background: var(--surface3); border-radius: 6px; overflow: hidden; }
.g-kwbar .bar > div { height: 100%; background: linear-gradient(90deg, var(--accent), #ff7a4d); border-radius: 6px; }
.g-kwbar .c { width: 36px; text-align: right; color: var(--muted); font-size: 12px; }
.g-dmap { display: flex; align-items: flex-end; gap: 2px; height: 84px; margin-top: 10px; }
.g-dmap .b { flex: 1; min-width: 3px; background: var(--surface3); border-radius: 2px 2px 0 0; cursor: pointer; transition: background .15s; }
.g-dmap .b:hover { background: var(--accent2); }
.g-mrow { display: flex; gap: 10px; padding: 7px 12px; border-radius: 9px; cursor: pointer; transition: background .12s; }
.g-mrow:hover { background: var(--surface2); }
.g-mrow .t { font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; color: var(--accent2); flex-shrink: 0; padding-top: 2px; }
.g-mrow .x { font-size: 13.5px; line-height: 1.5; }
.g-anwait { color: var(--muted2); text-align: center; padding: 36px 0; font-size: 14px; }

/* ---------- yorum paneli ---------- */
.g-senti { display: flex; height: 22px; border-radius: 999px; overflow: hidden; border: 1px solid var(--border); margin: 8px 0; }
.g-senti > div { display: flex; align-items: center; justify-content: center; font-size: 10.5px; font-weight: 800; color: rgba(255,255,255,.9); min-width: 0; overflow: hidden; white-space: nowrap; }
.g-senti .pos { background: var(--ok); } .g-senti .neg { background: var(--err); } .g-senti .neu { background: var(--surface3); }
.g-crow { padding: 8px 12px; border-radius: 10px; background: var(--surface); border: 1px solid var(--border); margin-bottom: 8px; }
.g-crow .ca { font-size: 12px; color: var(--muted2); display: flex; gap: 10px; flex-wrap: wrap; }
.g-crow .ca b { color: var(--text); font-size: 13px; }
.g-crow .ct { font-size: 13.5px; line-height: 1.5; margin-top: 4px; word-break: break-word; }

/* ---------- komut paleti ---------- */
.g-palwrap {
  position: fixed; inset: 0; z-index: 2000; background: rgba(0,0,0,.55); backdrop-filter: blur(4px);
  display: none; align-items: flex-start; justify-content: center; padding-top: 11vh;
}
.g-palwrap.open { display: flex; }
.g-pal { width: min(660px, 92vw); background: var(--surface); border: 1px solid var(--border2); border-radius: 16px; box-shadow: var(--shadow); overflow: hidden; }
.g-pal input { width: 100%; padding: 17px 20px; font-size: 16px; background: transparent; border: none; outline: none; color: var(--text); border-bottom: 1px solid var(--border); }
.g-pal .plist { max-height: 380px; overflow: auto; padding: 6px; }
.g-pitem { display: flex; justify-content: space-between; align-items: center; gap: 12px; padding: 10px 14px; cursor: pointer; font-size: 14px; border-radius: 8px; }
.g-pitem:hover, .g-pitem.sel { background: var(--surface3); }
.g-pitem .ph { color: var(--muted2); font-size: 11.5px; flex-shrink: 0; }

/* ---------- klavye kısayolları kartı ---------- */
.g-kbd-tbl { display: grid; grid-template-columns: auto 1fr; gap: 8px 16px; font-size: 13.5px; align-items: center; }
.g-kbd-tbl kbd {
  background: var(--surface3); border: 1px solid var(--border2); border-radius: 6px;
  padding: 2px 9px; font-size: 12px; font-family: "Cascadia Code", Consolas, monospace;
}

/* ============================================================
   SİNEMA MODU — tüm panel siyahlaşır, oynatıcı büyür,
   transkript alt şeride iner, altyazı bindirmesi devreye girer
   ============================================================ */
body.god-cinema { overflow: hidden; }
body.god-cinema .topbar, body.god-cinema .sidebar { display: none !important; }
body.god-cinema .layout { display: block; min-height: 0; }
body.god-cinema .content { padding: 0; max-width: none; }
body.god-cinema .page { display: none !important; }
body.god-cinema #page-godmod {
  display: block !important; position: fixed; inset: 0; z-index: 900;
  overflow: auto; background: #000; padding: 0 14px 12px;
}
body.god-cinema .g-heroline, body.god-cinema .g-boot { display: none !important; }
body.god-cinema .g-grid { display: flex; flex-direction: column; gap: 10px; height: 100%; margin-top: 8px; }
body.god-cinema .g-pcol { width: 100%; flex: 0 1 auto; }
body.god-cinema .g-pwrap {
  width: min(100%, calc((100vh - 300px) * 16 / 9)); margin: 0 auto;
  border-radius: 12px; border-color: #1c1c1c;
}
body.god-cinema .g-dock { flex: 1; min-height: 0; display: flex; flex-direction: column; max-width: 1100px; margin: 0 auto; width: 100%; }
body.god-cinema .g-trlist { flex: 1; height: auto; min-height: 90px; max-height: 34vh; }
body.god-cinema .g-ctl, body.god-cinema .g-status, body.god-cinema .g-timeline, body.god-cinema .g-chapters { max-width: min(100%, calc((100vh - 300px) * 16 / 9)); margin-left: auto; margin-right: auto; }
body.god-cinema .g-ctl { margin-top: 10px; }
/* arayüz gizleme (H) */
body.god-cinema.g-hideui .g-ctl, body.god-cinema.g-hideui .g-status,
body.god-cinema.g-hideui .g-timeline, body.god-cinema.g-hideui .g-chapters,
body.god-cinema.g-hideui .g-cinema-exit { opacity: 0; transition: opacity .4s; }
body.god-cinema .g-ctl, body.god-cinema .g-status, body.god-cinema .g-timeline,
body.god-cinema .g-chapters, body.god-cinema .g-cinema-exit { transition: opacity .4s; }

/* ---------- dar ekran ---------- */
@media (max-width: 780px) {
  .g-grid { grid-template-columns: 1fr; }
  .g-trlist { height: 400px; }
  body.god-cinema .g-pwrap { width: 100%; }
}

/* ================================================================
   v1.5.0 — 4 MODLU OYNATICI: mod çubuğu, <video>, önbellek çubuğu
   ================================================================ */
.g-modes {
  display: flex; gap: 6px; flex-wrap: wrap; margin-bottom: 8px;
}
.g-mode {
  flex: 1; min-width: 118px; padding: 8px 10px; border-radius: 10px;
  border: 1px solid var(--border2); background: var(--surface2);
  color: var(--text); font-size: 12.5px; font-weight: 600; cursor: pointer;
  transition: all .15s; text-align: center; white-space: nowrap;
}
.g-mode:hover { border-color: var(--blue); }
.g-mode.on {
  background: linear-gradient(135deg, rgba(66,133,244,.22), rgba(66,133,244,.08));
  border-color: var(--blue); box-shadow: 0 0 0 1px rgba(66,133,244,.25) inset;
}
.g-pwrap video#g-video {
  position: absolute; inset: 0; width: 100%; height: 100%;
  background: #000; object-fit: contain; border-radius: inherit;
}
.g-pwrap video#g-video::-webkit-media-controls { display: none !important; }
/* v1.5.2 — KARARTMA/BLUR BİTTİ: bekleme kutusu artık videonun üstünü
   örtmeyen küçük bir hap (kullanıcı: "arkaplana blur atmasa videoyu
   izleyebilsek aynı youtubedeki gibi") — video her koşulda görünür */
.g-offline {
  position: absolute; top: 12px; left: 50%; transform: translateX(-50%);
  display: flex; align-items: center; justify-content: center;
  background: rgba(10, 10, 14, .86); z-index: 6; color: var(--text);
  font-size: 12.5px; border-radius: 999px; padding: 7px 16px;
  max-width: calc(100% - 24px); box-shadow: 0 3px 16px rgba(0,0,0,.45);
  border: 1px solid rgba(255,255,255,.08); white-space: nowrap; overflow: hidden;
}
.g-offline .pulse { margin-right: 8px; flex-shrink: 0; }
/* önbellek/indirme çubuğu (izledikçe indir) */
.g-cachelne {
  display: flex; align-items: center; gap: 10px; margin: 6px 0 2px;
  font-size: 11.5px; color: var(--muted);
}
.g-cbar {
  flex: 1; height: 4px; border-radius: 3px; background: var(--surface2);
  overflow: hidden;
}
.g-cbar > div {
  height: 100%; width: 0%;
  background: linear-gradient(90deg, #34a853, #4285f4); transition: width .4s;
}
/* aktif yorumcu listesi (tıklayınca açılan yorumlar) */
.g-authlist {
  margin: 2px 0 8px 34px; border-left: 2px solid var(--border2);
  border-radius: 6px; overflow: hidden;
}
.g-authlist .g-crow { border-radius: 0; border-bottom: 1px solid rgba(255, 255, 255, .04); }

/* ================================================================
   v1.5.2 — 🐞 DEBUG PANELİ + MEGA SES istatistik şeridi
   ================================================================ */
.g-dub-now {
  margin-top: 10px; font-size: 12.5px; line-height: 1.5;
  color: var(--text); background: var(--surface2);
  border: 1px solid var(--border); border-radius: 10px; padding: 8px 12px;
}
.g-dub-now b { color: var(--ok); }
.g-dbg {
  position: fixed; inset: 24px; z-index: 1200;
  display: flex; flex-direction: column; gap: 8px;
  background: rgba(10, 10, 14, .97); backdrop-filter: blur(6px);
  border: 1px solid var(--border2); border-radius: 14px; padding: 14px 16px;
  box-shadow: 0 18px 60px rgba(0, 0, 0, .6);
}
.g-dbg[hidden] { display: none; }
.g-dbg-head { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; }
.g-dbg-head b { font-size: 14.5px; }
.g-dbg-cats { display: flex; gap: 6px; flex-wrap: wrap; }
.g-dbg-list {
  flex: 1; overflow: auto; margin: 0; padding: 10px 12px;
  font: 11.5px/1.65 "JetBrains Mono", "Cascadia Mono", Consolas, monospace;
  color: #b8e2c8; background: rgba(0, 0, 0, .55);
  border: 1px solid var(--border); border-radius: 10px;
  white-space: pre-wrap; word-break: break-all; tab-size: 2;
}
.g-dbg-foot { display: flex; align-items: center; gap: 14px; }

/* ---------- v1.5.2 MEGA SES istatistik şeridi ---------- */
.g-mega-stats {
  font-size: 11.5px; color: var(--muted2); background: var(--surface2);
  border: 1px solid var(--border); border-radius: 9px; padding: 7px 11px;
  line-height: 1.65; word-break: break-word;
}
.g-mega-stats b { color: var(--text); font-weight: 700; }

/* ---------- v1.6.3 TAHMİN DEFTERİ + SAĞLAMA ---------- */
.g-verdict {
  display: inline-block; padding: 2px 10px; border-radius: 999px;
  font: 700 11px/1.6 "JetBrains Mono", Consolas, monospace;
  letter-spacing: .4px; white-space: nowrap; vertical-align: middle;
}
.g-stat .g-verdict { margin-top: 3px; }

/* ---------- v1.8.0 🏷️ ETİKET MOTORU + 🤖 AI ANALİZ ---------- */
.g-ai-out {
  padding: 14px 16px; background: var(--surface2);
  border: 1px solid var(--border); border-radius: 10px;
  font-size: 13px; line-height: 1.7; color: var(--text);
  white-space: pre-wrap; word-break: break-word; max-height: 46vh; overflow: auto;
}
.g-ai-out:empty { display: none; }
)asset_godmod_css";

/* lab/lab.css — 17969 bayt */
static const char *const ASSET_LAB_CSS =
    R"asset_lab_css(/* Panel Lab — ortak tasarım sistemi (userpanel ana tema ile aynı DNA)
 * Kullanım: her lab sayfası <link rel="stylesheet" href="/lab.css"> ile bağlar.
 * Sunucu bu dosyayı ASSET_LAB_CSS olarak EXE'nin içine gömer. */

:root {
  --bg: #0f0f0f;
  --surface: #181818;
  --surface2: #212121;
  --surface3: #2b2b2b;
  --border: #303030;
  --border2: #3f3f3f;
  --text: #f1f1f1;
  --muted: #9a9a9a;
  --muted2: #717171;
  --accent: #ff0033;
  --accent2: #ff4d6a;
  --ok: #2ba640;
  --warn: #f5a623;
  --err: #ff5252;
  --blue: #3ea6ff;
  --violet: #b388ff;
  --radius: 12px;
  --shadow: 0 4px 24px rgba(0,0,0,.45);
}
* { box-sizing: border-box; }
html, body { margin: 0; padding: 0; }
body {
  background:
    radial-gradient(1200px 500px at 80% -200px, rgba(255,0,51,.07), transparent 60%),
    var(--bg);
  color: var(--text);
  font-family: "Segoe UI", system-ui, -apple-system, Roboto, Arial, sans-serif;
  font-size: 15px;
  min-height: 100vh;
}
::-webkit-scrollbar { width: 10px; height: 10px; }
::-webkit-scrollbar-thumb { background: #3d3d3d; border-radius: 6px; }
::-webkit-scrollbar-track { background: transparent; }
::selection { background: rgba(255,0,51,.35); }
a { color: var(--blue); }

/* ---------------- lab üst şeridi (10 sayfa arası gezinme) ---------------- */
.labnav {
  position: sticky; top: 0; z-index: 60;
  display: flex; align-items: center; gap: 8px; flex-wrap: wrap;
  padding: 10px 20px;
  background: rgba(15,15,15,.94); backdrop-filter: blur(10px);
  border-bottom: 1px solid var(--border);
}
.labnav .labbrand {
  display: flex; align-items: center; gap: 10px; cursor: pointer;
  margin-right: 8px; text-decoration: none; color: var(--text);
}
.labnav .labbrand .lg {
  width: 30px; height: 30px; border-radius: 9px;
  background: linear-gradient(135deg, var(--accent), #c4001d);
  display: flex; align-items: center; justify-content: center;
  color: #fff; font-size: 13px; font-weight: 900;
  box-shadow: 0 2px 10px rgba(255,0,51,.35);
}
.labnav .labbrand .lt { font-weight: 800; letter-spacing: 1.2px; font-size: 13px; }
.labnav .labbrand .ls { color: var(--muted2); font-size: 10.5px; letter-spacing: .3px; }
.labnav .navlinks { display: flex; gap: 4px; flex-wrap: wrap; align-items: center; }
.labnav .nl {
  display: inline-flex; align-items: center; gap: 6px;
  padding: 6px 11px; border-radius: 999px; text-decoration: none;
  color: var(--muted); font-size: 12.5px; font-weight: 600;
  border: 1px solid transparent; transition: all .15s; white-space: nowrap;
}
.labnav .nl:hover { background: var(--surface2); color: var(--text); }
.labnav .nl.active {
  background: rgba(255,0,51,.12); color: #ff8fa3;
  border-color: rgba(255,0,51,.4);
}
.labnav .nl .n { font-size: 11px; font-weight: 800; color: var(--muted2); }
.labnav .nl.active .n { color: var(--accent2); }
.labnav .spacer { flex: 1; }
.labnav .home {
  font-size: 12.5px; color: var(--muted); text-decoration: none;
  padding: 6px 12px; border-radius: 999px; border: 1px solid var(--border);
}
.labnav .home:hover { color: var(--text); background: var(--surface2); }

/* ---------------- sayfa başlığı + video çubuğu ---------------- */
.lhero { padding: 26px 28px 4px; max-width: 1480px; margin: 0 auto; }
.lhero h1 { font-size: 27px; font-weight: 800; margin: 0 0 6px; }
.lhero h1 span { color: var(--accent); }
.lhero .lsub { color: var(--muted); margin: 0 0 16px; font-size: 13.5px; line-height: 1.5; }
.lsearch { display: flex; gap: 10px; flex-wrap: wrap; }
.lsearch input[type=text], .lsearch input:not([type]) {
  flex: 1; min-width: 260px; padding: 12px 18px; font-size: 15px;
  background: var(--surface2); color: var(--text);
  border: 1px solid var(--border2); border-radius: 999px; outline: none;
  transition: border .15s, box-shadow .15s;
}
.lsearch input:focus { border-color: var(--accent); box-shadow: 0 0 0 3px rgba(255,0,51,.12); }
.lmain { padding: 10px 28px 90px; max-width: 1480px; margin: 0 auto; }

/* ---------------- genel bileşenler ---------------- */
.lbtn {
  padding: 10px 18px; border-radius: 999px; border: 1px solid var(--border2);
  background: var(--surface3); color: var(--text);
  font-size: 13.5px; font-weight: 600; cursor: pointer; user-select: none;
  transition: transform .12s, background .15s, box-shadow .15s;
  display: inline-flex; align-items: center; gap: 7px; white-space: nowrap;
  text-decoration: none;
}
.lbtn:hover { background: #3a3a3a; }
.lbtn:active { transform: scale(.97); }
.lbtn.accent {
  background: linear-gradient(135deg, var(--accent), #d1002b);
  border-color: transparent; color: #fff;
  box-shadow: 0 3px 14px rgba(255,0,51,.3);
}
.lbtn.accent:hover { background: linear-gradient(135deg, #ff1a49, #e60033); }
.lbtn.big { padding: 12px 24px; font-size: 14.5px; }
.lbtn.small { padding: 6px 13px; font-size: 12px; }
.lbtn.ghost { background: transparent; }
.lbtn.on { background: rgba(255,0,51,.14); border-color: rgba(255,0,51,.45); color: #ff8fa3; }
.lbtn:disabled { opacity: .45; cursor: not-allowed; }
.lbtnrow { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; }

.linput, .lselect {
  padding: 9px 12px; border-radius: 9px;
  background: var(--surface2); color: var(--text);
  border: 1px solid var(--border2); outline: none; font-size: 13.5px;
}
.linput:focus, .lselect:focus { border-color: var(--accent); }
.linput::placeholder { color: var(--muted2); }

.lcard {
  background: var(--surface); border: 1px solid var(--border);
  border-radius: var(--radius); padding: 18px 20px; margin: 14px 0;
}
.lcard.transparent { background: transparent; border: none; padding: 0; }
.lsub-title {
  font-size: 12.5px; font-weight: 700; color: var(--muted);
  letter-spacing: .6px; text-transform: uppercase;
  margin: 0 0 12px; padding-bottom: 7px; border-bottom: 1px solid var(--border);
}
.lgrid { display: grid; gap: 14px; }
.g2 { grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); }
.g3 { grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); }
.g4 { grid-template-columns: repeat(auto-fit, minmax(170px, 1fr)); }

.lstat {
  background: var(--surface2); border: 1px solid var(--border);
  border-radius: 10px; padding: 12px 14px; text-align: center; min-width: 90px;
}
.lstat b { display: block; font-size: 19px; font-weight: 800; }
.lstat span { font-size: 10.5px; color: var(--muted2); text-transform: uppercase; letter-spacing: .5px; }

.lchip {
  display: inline-flex; align-items: center; gap: 6px;
  background: var(--surface2); border: 1px solid var(--border);
  padding: 4px 11px; border-radius: 999px; font-size: 12px; color: var(--muted);
}
.lchip.ok { color: var(--ok); border-color: rgba(43,166,64,.4); }
.lchip.err { color: var(--err); border-color: rgba(255,82,82,.4); }
.lchip.blue { color: var(--blue); border-color: rgba(62,166,255,.4); }
.lchip.warm { color: var(--warn); border-color: rgba(245,166,35,.4); }

.lout {
  background: var(--surface2); border: 1px solid var(--border);
  border-radius: 10px; padding: 13px 15px; font-size: 13.5px;
  max-height: 420px; overflow: auto; white-space: pre-wrap; word-break: break-word;
  line-height: 1.55; color: #d6d6d6;
}
.lout.err { color: var(--err); }
.mono { font-family: "Cascadia Code", Consolas, "Courier New", monospace; }
.lempty { color: var(--muted2); text-align: center; padding: 40px 0; font-size: 14px; }
.lnote {
  background: rgba(62,166,255,.07); border: 1px solid rgba(62,166,255,.25);
  color: #bcd9f2; border-radius: 10px; padding: 11px 15px;
  font-size: 13px; line-height: 1.6;
}
.lwarn {
  background: rgba(245,166,35,.07); border: 1px solid rgba(245,166,35,.3);
  color: #f2ddb8; border-radius: 10px; padding: 11px 15px; font-size: 13px; line-height: 1.6;
}

/* kaydırıcılı aralık girdileri */
input[type=range] { accent-color: var(--accent); cursor: pointer; }

/* segment seçici */
.lseg { display: inline-flex; background: var(--surface2); border: 1px solid var(--border2); border-radius: 999px; padding: 3px; gap: 2px; }
.lseg button {
  border: none; background: transparent; color: var(--muted);
  padding: 6px 14px; border-radius: 999px; cursor: pointer; font-size: 12.5px; font-weight: 600;
}
.lseg button.on { background: var(--accent); color: #fff; }

/* anahtar/kelime çipleri */
.kw {
  display: inline-flex; align-items: baseline; gap: 6px;
  background: var(--surface2); border: 1px solid var(--border);
  padding: 4px 10px; border-radius: 8px; margin: 3px; cursor: pointer;
  color: var(--text); transition: border .15s, background .15s;
}
.kw:hover { border-color: var(--accent); background: var(--surface3); }
.kw b { font-weight: 700; }
.kw i { font-style: normal; color: var(--muted2); font-size: 11px; }

/* vurgulanan arama eşleşmeleri */
mark { background: rgba(255,0,51,.35); color: #ffe3e9; border-radius: 3px; padding: 0 2px; }
mark.cur { background: var(--accent); color: #fff; }

/* ---------------- oynatıcı alanları ---------------- */
.pwrap {
  position: relative; width: 100%; aspect-ratio: 16/9;
  background: #000; border-radius: 14px; overflow: hidden;
  box-shadow: var(--shadow);
}
.pwrap iframe, .pwrap video { position: absolute; inset: 0; width: 100%; height: 100%; border: 0; }
.pwrap .poffline {
  position: absolute; inset: 0; display: flex; flex-direction: column; gap: 8px;
  align-items: center; justify-content: center; color: var(--muted);
  font-size: 13.5px; text-align: center; padding: 20px;
}

/* zaman çizgisi (olay işaretçileri) */
.ptimeline {
  position: relative; height: 26px; margin-top: 10px;
  background: var(--surface2); border: 1px solid var(--border);
  border-radius: 8px; cursor: pointer;
}
.ptimeline .fill { position: absolute; left: 0; top: 0; bottom: 0; background: linear-gradient(90deg, rgba(255,0,51,.55), rgba(255,0,51,.25)); border-radius: 8px 0 0 8px; pointer-events: none; }
.ptimeline .dot { position: absolute; top: 50%; width: 4px; height: 4px; margin: -2px 0 0 -2px; border-radius: 50%; background: rgba(241,241,241,.4); pointer-events: none; }
.ptimeline .dot.hot { background: rgba(255,140,160,.85); }
.ptimeline .tip {
  position: absolute; bottom: 30px; transform: translateX(-50%); max-width: 320px;
  background: var(--surface3); border: 1px solid var(--border2); color: var(--text);
  padding: 7px 10px; border-radius: 8px; font-size: 12px; line-height: 1.45;
  box-shadow: var(--shadow); pointer-events: none; z-index: 5;
}

/* ---------------- transkript listeleri ---------------- */
.trlist {
  overflow: auto; border: 1px solid var(--border);
  background: var(--surface); border-radius: 12px; padding: 10px 6px;
  scroll-behavior: smooth;
}
.trline {
  display: flex; gap: 10px; padding: 7px 12px; border-radius: 9px;
  font-size: 14px; line-height: 1.55; cursor: pointer; transition: background .12s;
}
.trline:hover { background: var(--surface2); }
.trline .t {
  flex-shrink: 0; font-size: 12px; color: var(--muted2);
  font-family: "Cascadia Code", Consolas, monospace; padding-top: 2px;
}
.trline.active { background: rgba(255,0,51,.13); box-shadow: inset 3px 0 0 var(--accent); }
.trline.active .t { color: var(--accent2); }
.trline .x { flex: 1; word-break: break-word; }
.trline .side { color: var(--muted); }
.trline.match { background: rgba(62,166,255,.09); }

/* ---------------- sinematik altyazı bindirmesi ---------------- */
.ccwrap { position: relative; }
.ccover {
  position: absolute; left: 50%; transform: translateX(-50%);
  width: 90%; text-align: center; z-index: 4;
  transition: bottom .2s, font-size .15s;
  pointer-events: none;
}
.ccover .ccbox {
  display: inline-block; border-radius: 8px; padding: 6px 14px;
  font-weight: 600; line-height: 1.4; text-shadow: 0 1px 3px rgba(0,0,0,.9);
  color: #fff; background: rgba(8,8,8,.62);
}
.ccover .w { transition: color .12s; }
.ccover .w.sung { color: var(--accent2); }

/* ---------------- duygu/pasta (conic) ---------------- */
.pie {
  width: 150px; height: 150px; border-radius: 50%; margin: 0 auto;
  background: conic-gradient(var(--ok) 0 40%, var(--err) 40% 60%, var(--surface3) 60% 100%);
  display: flex; align-items: center; justify-content: center;
}
.pie .hole {
  width: 96px; height: 96px; border-radius: 50%; background: var(--surface);
  display: flex; flex-direction: column; align-items: center; justify-content: center;
  font-size: 12px; color: var(--muted);
}
.pie .hole b { font-size: 18px; color: var(--text); }
.legend { display: flex; flex-direction: column; gap: 7px; font-size: 13.5px; }
.legend .li { display: flex; align-items: center; gap: 9px; }
.legend .sw { width: 11px; height: 11px; border-radius: 3px; }

/* ---------------- yorum kartları ---------------- */
.cmt {
  display: flex; gap: 12px; padding: 11px 13px; border-radius: 11px;
  background: var(--surface); border: 1px solid var(--border);
}
.cmt .cav {
  width: 36px; height: 36px; border-radius: 50%; flex-shrink: 0;
  background: var(--surface3); object-fit: cover;
}
.cmt .cbody { flex: 1; min-width: 0; }
.cmt .chead { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; }
.cmt .cauthor { font-weight: 700; font-size: 13px; }
.cmt .cdate { color: var(--muted2); font-size: 11.5px; }
.cmt .ctext { margin: 4px 0 5px; font-size: 13.5px; line-height: 1.5; white-space: pre-wrap; word-break: break-word; }
.cmt .cfoot { display: flex; gap: 12px; color: var(--muted); font-size: 12px; align-items: center; }
.tagmini { font-size: 10.5px; padding: 1px 8px; border-radius: 999px; font-weight: 700; }
.tagmini.pos { background: rgba(43,166,64,.14); color: var(--ok); }
.tagmini.neg { background: rgba(255,82,82,.14); color: var(--err); }
.tagmini.neu { background: var(--surface3); color: var(--muted); }

/* ---------------- karşılaştırma tablosu ---------------- */
.cmptable { width: 100%; border-collapse: collapse; font-size: 13px; }
.cmptable th {
  text-align: left; color: var(--muted2); font-size: 11px; text-transform: uppercase;
  letter-spacing: .5px; padding: 9px 10px; border-bottom: 1px solid var(--border);
  cursor: pointer; user-select: none; white-space: nowrap;
}
.cmptable th:hover { color: var(--text); }
.cmptable th.sorted { color: var(--accent2); }
.cmptable td { padding: 9px 10px; border-bottom: 1px solid #232323; vertical-align: middle; }
.cmptable tr:hover td { background: var(--surface); }
.cellbar { height: 4px; border-radius: 4px; background: var(--surface3); margin-top: 4px; overflow: hidden; }
.cellbar > div { height: 100%; background: linear-gradient(90deg, var(--accent), #ff5e3a); }

/* ---------------- komut paleti (/10) ---------------- */
.palwrap {
  position: fixed; inset: 0; z-index: 200; display: none;
  background: rgba(0,0,0,.55); backdrop-filter: blur(3px);
  align-items: flex-start; justify-content: center; padding-top: 12vh;
}
.palwrap.open { display: flex; }
.pal {
  width: min(640px, 92vw); background: var(--surface);
  border: 1px solid var(--border2); border-radius: 14px; overflow: hidden;
  box-shadow: 0 18px 60px rgba(0,0,0,.6);
}
.pal input {
  width: 100%; padding: 15px 18px; font-size: 15.5px;
  background: var(--surface2); color: var(--text); border: 0; outline: none;
  border-bottom: 1px solid var(--border);
}
.pal .plist { max-height: 46vh; overflow: auto; padding: 6px; }
.pal .pitem {
  display: flex; align-items: center; gap: 11px;
  padding: 10px 13px; border-radius: 9px; cursor: pointer; font-size: 14px;
}
.pal .pitem .ph { margin-left: auto; color: var(--muted2); font-size: 11.5px; white-space: nowrap; }
.pal .pitem.sel { background: rgba(255,0,51,.14); box-shadow: inset 2px 0 0 var(--accent); }
.pal .psec { font-size: 10.5px; color: var(--muted2); text-transform: uppercase; letter-spacing: .6px; padding: 8px 13px 3px; }

/* ---------------- dock / sekme panelleri ---------------- */
.dock { display: flex; flex-direction: column; gap: 0; }
.dock .dtabs { display: flex; gap: 4px; flex-wrap: wrap; padding-bottom: 10px; }
.dock .dtab {
  padding: 8px 15px; border-radius: 999px; cursor: pointer; font-size: 13px; font-weight: 600;
  color: var(--muted); border: 1px solid transparent; user-select: none;
  display: inline-flex; gap: 7px; align-items: center;
}
.dock .dtab:hover { background: var(--surface2); color: var(--text); }
.dock .dtab.on { background: rgba(255,0,51,.12); color: #ff8fa3; border-color: rgba(255,0,51,.4); }
.dock .dbody { min-height: 200px; }
.dpanel[hidden] { display: none; }

/* ---------------- klip A-B ---------------- */
.abchip { font-family: "Cascadia Code", Consolas, monospace; font-weight: 800; }

/* ---------------- toast ---------------- */
#toast-box { position: fixed; right: 22px; bottom: 22px; z-index: 300; display: flex; flex-direction: column; gap: 8px; }
.toast {
  background: var(--surface3); border: 1px solid var(--border2);
  border-left: 4px solid var(--accent);
  padding: 12px 18px; border-radius: 10px; font-size: 13.5px; max-width: 380px;
  box-shadow: var(--shadow); animation: lfade .2s ease;
}
.toast.ok { border-left-color: var(--ok); }
.toast.err { border-left-color: var(--err); }
@keyframes lfade { from { opacity: 0; transform: translateY(6px); } to { opacity: 1; transform: none; } }

/* ---------------- yükleme iskeleti ---------------- */
.skel { color: var(--muted2); font-size: 13.5px; display: flex; align-items: center; gap: 10px; padding: 8px 2px; }
.spin {
  width: 15px; height: 15px; border-radius: 50%; flex-shrink: 0;
  border: 2px solid var(--surface3); border-top-color: var(--accent);
  animation: lspin .8s linear infinite;
}
@keyframes lspin { to { transform: rotate(360deg); } }

/* ---------------- klavye yardım tablosu ---------------- */
.kbd-tbl { display: grid; grid-template-columns: auto 1fr; gap: 6px 16px; font-size: 13px; }
.kbd-tbl kbd {
  background: var(--surface3); border: 1px solid var(--border2);
  border-bottom-width: 2px; border-radius: 6px; padding: 2px 8px;
  font-family: "Cascadia Code", Consolas, monospace; font-size: 11.5px;
}

@media (max-width: 760px) {
  .lhero, .lmain { padding-left: 14px; padding-right: 14px; }
  .labnav { padding: 8px 12px; }
}
)asset_lab_css";

/* lab/lab.js — 16201 bayt */
static const char *const ASSET_LAB_JS =
    R"asset_lab_js(/* Panel Lab — ortak yardımcılar (vanilla JS, bağımlılık yok)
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
)asset_lab_js";

/* lab/hub.html — 2911 bayt */
static const char *const ASSET_LAB_HUB =
    R"asset_lab_hub(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Panel Lab — 10 deney</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.labgrid { display: grid; grid-template-columns: repeat(auto-fill, minmax(280px, 1fr)); gap: 16px; margin-top: 8px; }
.labcard {
  position: relative; display: block; text-decoration: none; color: var(--text);
  background: var(--surface); border: 1px solid var(--border); border-radius: 16px;
  padding: 20px 20px 18px; overflow: hidden; transition: transform .15s, border-color .15s, box-shadow .15s;
}
.labcard:hover { transform: translateY(-3px); border-color: rgba(255,0,51,.45); box-shadow: 0 10px 30px rgba(255,0,51,.12); }
.labcard .num {
  position: absolute; right: 14px; top: 10px; font-size: 44px; font-weight: 900;
  color: rgba(255,255,255,.045); letter-spacing: -2px;
}
.labcard .ico { font-size: 26px; margin-bottom: 10px; }
.labcard .tt { font-weight: 800; font-size: 16px; margin-bottom: 6px; }
.labcard .td { color: var(--muted); font-size: 13px; line-height: 1.55; }
.labcard .link { color: var(--accent2); font-size: 12.5px; margin-top: 10px; font-weight: 700; }
.hubhero { text-align: center; padding: 46px 20px 8px; max-width: 900px; margin: 0 auto; }
.hubhero h1 { font-size: 34px; font-weight: 900; margin: 8px 0 8px; }
.hubhero h1 span { color: var(--accent); }
.hubhero p { color: var(--muted); font-size: 14.5px; line-height: 1.6; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="hubhero">
  <h1>PANEL <span>LAB</span></h1>
  <p>YouTube Panel'in <b>10 deney sayfası</b>: oynatıcı senkronu, çift dil transkripti, arama-analiz, sinematik altyazı,
     canlı dublaj, AI atölyesi, yorum zekası, künye radarı, klip fabrikası ve komuta merkezi.
     Her sayfa panelin <b>gerçek API'leriyle</b> çalışır — <code>/1/</code> … <code>/10/</code> arası.</p>
</header>

<main class="lmain">
  <div class="labgrid" id="labgrid"></div>
  <div class="lnote" style="margin-top:20px">
    💡 Adres çubuğuna <b>http://127.0.0.1:8766/1/</b> … <b>/10/</b> yazarak da doğrudan gidebilirsin.
    Ana panel: <a href="/">http://127.0.0.1:8766/</a>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
L.nav(0);
document.getElementById("labgrid").innerHTML = L.LABS.map(([n, title, ico, desc]) =>
  `<a class="labcard" href="/${n}/"><span class="num">${n}</span>
    <div class="ico">${ico}</div>
    <div class="tt">${L.esc(title)}</div>
    <div class="td">${L.esc(desc)}</div>
    <div class="link">/${n}/ → aç</div></a>`).join("");
</script>
</body>
</html>
)asset_lab_hub";

/* lab/1.html — 14348 bayt */
static const char *const ASSET_LAB_1 =
    R"asset_lab_1(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>1 · Senkron Oynatıcı — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.pgrid { display: grid; grid-template-columns: minmax(340px, 1.25fr) minmax(300px, 1fr); gap: 18px; align-items: start; }
@media (max-width: 1000px) { .pgrid { grid-template-columns: 1fr; } }
.trhead { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; margin-bottom: 10px; }
.trhead .mini { flex: 1; min-width: 140px; padding: 8px 14px; }
.pctl { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; margin-top: 12px; }
.pstatus { display: flex; gap: 14px; align-items: center; flex-wrap: wrap; margin-top: 10px; font-size: 13px; color: var(--muted); }
.rate-chip { font-weight: 800; color: var(--accent2); }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Senkron <span>Oynatıcı</span> <span class="lchip">Lab 1</span></h1>
  <p class="lsub">Video + zaman damgalı transkript aynı ekranda: cümleye tıkla → video o saniyeye atlar.
     Video oynarken okunan cümle otomatik vurgulanır ve kaydırılır. Hız (0.25×–2×), kalite önerisi, klavye kısayolları.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">

<div id="boot" class="lcard"><div class="skel"><span class="spin"></span> video ve transkript bekleniyor…</div></div>

<div id="stage" hidden>
  <div class="pgrid">
    <div>
      <div class="pwrap" id="player"></div>
      <div class="ptimeline" id="timeline" title="cümle işaretçileri — tıkla: o saniyeye atla">
        <div class="fill" id="tl-fill"></div>
      </div>
      <div class="pctl">
        <button class="lbtn small" id="c-back10" title="J · 10 sn geri">⏪ 10</button>
        <button class="lbtn small" id="c-back5" title="← · 5 sn geri">◀ 5</button>
        <button class="lbtn accent" id="c-play" title="K / Boşluk">▶ Oynat</button>
        <button class="lbtn small" id="c-fwd5" title="→ · 5 sn ileri">5 ▶</button>
        <button class="lbtn small" id="c-fwd10" title="L · 10 sn ileri">10 ⏩</button>
        <select class="lselect" id="c-rate" title="oynatma hızı">
          <option value="0.25">0.25×</option><option value="0.5">0.5×</option><option value="0.75">0.75×</option>
          <option value="1" selected>1×</option><option value="1.25">1.25×</option><option value="1.5">1.5×</option>
          <option value="1.75">1.75×</option><option value="2">2×</option>
        </select>
        <select class="lselect" id="c-quality" title="kalite önerisi (YouTube izin verirse uygular)">
          <option value="auto">kalite: otomatik</option>
          <option value="tiny">144p</option><option value="small">240p</option><option value="medium">360p</option>
          <option value="large">480p</option><option value="hd720">720p</option><option value="hd1080">1080p</option>
        </select>
        <button class="lbtn small" id="c-full" title="F · tam ekran">⛶ Tam ekran</button>
      </div>
      <div class="pstatus">
        <span class="mono" id="s-time">00:00 / --:--</span>
        <span>hız: <b class="rate-chip" id="s-rate">1×</b></span>
        <span id="s-state" class="lchip">hazır</span>
        <div class="spacer" style="flex:1"></div>
        <button class="lbtn small" id="c-copyline" title="şu an okunan cümleyi + zaman linkini kopyala">📋 Bu cümleyi kopyala</button>
        <button class="lbtn small ghost" id="c-help">⌨ Kısayollar</button>
      </div>
      <div class="lcard" id="helpbox" hidden>
        <div class="lsub-title">Klavye kısayolları</div>
        <div class="kbd-tbl">
          <kbd>Boşluk / K</kbd><span>oynat / duraklat</span>
          <kbd>J / L</kbd><span>10 sn geri / ileri</span>
          <kbd>← / →</kbd><span>5 sn geri / ileri</span>
          <kbd>&lt; / &gt;</kbd><span>hızı azalt / artır</span>
          <kbd>C</kbd><span>transkript panelini kapat / aç</span>
          <kbd>F</kbd><span>tam ekran</span>
          <kbd>/</kbd><span>transkript aramasına odaklan</span>
        </div>
      </div>
    </div>

    <div>
      <div class="trhead">
        <input class="linput mini" id="t-filter" placeholder="🔍 transkriptte ara…">
        <select class="lselect" id="t-lang" title="altyazı parçası"></select>
        <select class="lselect" id="t-translate" title="YouTube otomatik çevirisi"></select>
        <button class="lbtn small accent" id="t-reload">↻ Yükle</button>
        <a class="lbtn small" id="t-srt" title="bu dilde SRT indir">⬇ SRT</a>
      </div>
      <div class="trlist" id="t-list" style="height: 480px"><div class="lempty">transkript bekleniyor…</div></div>
      <div style="margin-top:8px; font-size:12px; color:var(--muted2)" id="t-info"></div>
    </div>
  </div>
</div>

</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, videoId, loadTranscript, listTranscripts, fillLangSelectors,
        srtFrom, download, copy, toast, nav, videoBar, makePlayer, store } = L;
nav(1);

let VID = "", events = [], player = null, playerReady = false, curIdx = -1, timer = null, durMs = 0;

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid1", "");
if (savedVid) load(savedVid); else document.getElementById("boot").innerHTML =
  `<div class="lempty">👆 Bir video linki veya ID gir — örnek: <b>jNQXAC9IVRw</b> (Me at the zoo)</div>`;

async function load(raw) {
  const vid = videoId(raw);
  const boot = document.getElementById("boot");
  document.getElementById("stage").hidden = true;
  if (!vid) { boot.hidden = false; boot.innerHTML = `<div class="lout err">geçerli bir video ID'si çözümlenemedi</div>`; return; }
  VID = vid; store.set("vid1", vid);
  boot.hidden = false; boot.innerHTML = `<div class="skel"><span class="spin"></span> video açılıyor + transkript çekiliyor…</div>`;

  // oynatucuyu hazırla (hata olsa da devam — transkript tek başına da çalışır)
  let playerOk = true;
  if (!player) {
    try { player = await makePlayer("player", vid, { onReady: onReady }); }
    catch { playerOk = false; }
  } else { try { player.loadVideoById(vid); playerReady = false; } catch { playerOk = false; } }

  // dil seçicileri
  const langSel = document.getElementById("t-lang");
  const trSel = document.getElementById("t-translate");
  fillLangSelectors(vid, langSel, trSel);

  // transkripti çek
  try {
    const d = await loadTranscript(vid, {
      lang: langSel.value || undefined, translate: trSel.value || undefined,
    });
    events = d.events;
    document.getElementById("t-info").textContent =
      `✓ ${events.length} parça · kaynak: ${d.source} · dil: ${d.lang}` +
      (d.translatedTo ? ` → çeviri: ${d.translatedTo}` : "") + (d.title ? ` · ${d.title}` : "");
    renderList();
    document.getElementById("stage").hidden = false;
    boot.hidden = true;
    if (!playerOk) toast("oynatıcı yok — transkript modunda çalışıyorsun", "err");
  } catch (e) {
    boot.hidden = true;
    document.getElementById("stage").hidden = false;
    document.getElementById("t-list").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
    toast("transkript alınamadı", "err");
  }
}

function renderList() {
  const box = document.getElementById("t-list");
  if (!events.length) { box.innerHTML = `<div class="lempty">bu videoda transkript yok (ya da çekilemedi)</div>`; return; }
  box.innerHTML = events.map((e, i) =>
    `<div class="trline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
  box.querySelectorAll(".trline").forEach(el => el.onclick = () => {
    const i = +el.dataset.i;
    seekTo(events[i].start_ms / 1000);
    setActive(i, true);
  });
  curIdx = -1;
  // zaman çizgisi noktaları
  const tl = document.getElementById("timeline");
  tl.querySelectorAll(".dot").forEach(d => d.remove());
  const last = events.length ? events[events.length - 1].start_ms : 0;
  const total = Math.max(durMs, last + 4000);
  for (const e of events) {
    const d = document.createElement("div");
    d.className = "dot";
    d.style.left = (e.start_ms / total * 100) + "%";
    tl.appendChild(d);
  }
}

function onReady(p) {
  playerReady = true;
  durMs = (p.getDuration() || 0) * 1000;
  if (timer) clearInterval(timer);
  timer = setInterval(tick, 220);
  updatePlayBtn();
}

function tick() {
  if (!playerReady || !player || !player.getCurrentTime) return;
  const tMs = player.getCurrentTime() * 1000;
  document.getElementById("s-time").textContent =
    fmtClock(tMs) + " / " + fmtClock(durMs || 0);
  const f = document.getElementById("tl-fill");
  if (durMs) f.style.width = Math.min(100, tMs / durMs * 100) + "%";
  // aktif cümle
  let idx = -1;
  for (let i = 0; i < events.length; i++) {
    const end = events[i].start_ms + Math.max(events[i].dur_ms || 0, 1200);
    if (tMs >= events[i].start_ms - 150 && tMs <= end + 400) idx = i;
  }
  if (idx !== curIdx) setActive(idx, true);
  updatePlayBtn();
}

function setActive(i, scroll) {
  curIdx = i;
  const box = document.getElementById("t-list");
  box.querySelectorAll(".trline.active").forEach(el => el.classList.remove("active"));
  const el = box.querySelector(`.trline[data-i="${i}"]`);
  if (el) {
    el.classList.add("active");
    if (scroll) el.scrollIntoView({ block: "nearest", behavior: "smooth" });
  }
}

function seekTo(sec) {
  if (player && player.seekTo) { try { player.seekTo(sec, true); } catch {} }
}
function updatePlayBtn() {
  let playing = false;
  try { playing = playerReady && player.getPlayerState && player.getPlayerState() === 1; } catch {}
  document.getElementById("c-play").textContent = playing ? "⏸ Duraklat" : "▶ Oynat";
  document.getElementById("s-state").textContent = playing ? "oynuyor" : "durakladı";
}

/* ---------- kontroller ---------- */
function togglePlay() {
  if (!playerReady) { toast("oynatıcı henüz hazır değil", "err"); return; }
  try {
    const st = player.getPlayerState();
    if (st === 1) player.pauseVideo(); else player.playVideo();
  } catch {}
}
function nudge(sec) { if (!playerReady) return; try { seekTo(Math.max(0, player.getCurrentTime() + sec)); } catch {} }
function setRate(r) {
  const sel = document.getElementById("c-rate");
  sel.value = r;
  document.getElementById("s-rate").textContent = r + "×";
  if (playerReady && player.setPlaybackRate) { try { player.setPlaybackRate(+r); } catch {} }
}
document.getElementById("c-play").onclick = togglePlay;
document.getElementById("c-back10").onclick = () => nudge(-10);
document.getElementById("c-back5").onclick = () => nudge(-5);
document.getElementById("c-fwd5").onclick = () => nudge(5);
document.getElementById("c-fwd10").onclick = () => nudge(10);
document.getElementById("c-rate").onchange = e => setRate(e.target.value);
document.getElementById("c-quality").onchange = e => {
  const q = e.target.value;
  if (q !== "auto" && playerReady && player.setPlaybackQuality) {
    try { player.setPlaybackQuality(q); toast("kalite önerisi gönderildi: " + q.toUpperCase() +
      " — YouTube kabul ederse uygular (tarayıcı oynatıcısında garanti değildir)", "ok"); } catch {}
  }
};
document.getElementById("c-full").onclick = () => {
  const w = document.querySelector(".pwrap");
  if (document.fullscreenElement) document.exitFullscreen();
  else if (w.requestFullscreen) w.requestFullscreen();
};
document.getElementById("c-help").onclick = () => {
  const h = document.getElementById("helpbox"); h.hidden = !h.hidden;
};
document.getElementById("c-copyline").onclick = () => {
  if (curIdx < 0 || !events[curIdx]) { toast("henüz bir cümle okunmuyor", "err"); return; }
  const e = events[curIdx];
  copy(`"${e.text}" — ${L.ytLink(VID, e.start_ms / 1000)}`);
};
document.getElementById("t-reload").onclick = () => { if (VID) load(VID); };
document.getElementById("t-srt").onclick = () => {
  if (!events.length) { toast("transkript yok", "err"); return; }
  const lang = document.getElementById("t-lang").value || "orijinal";
  download(`${VID}_${lang}.srt`, srtFrom(events), "text/plain");
};

/* transkript filtre */
document.getElementById("t-filter").oninput = L.debounce(() => {
  const q = document.getElementById("t-filter").value.toLocaleLowerCase("tr-TR");
  document.querySelectorAll("#t-list .trline").forEach(el => {
    el.style.display = (!q || el.textContent.toLocaleLowerCase("tr-TR").includes(q)) ? "" : "none";
  });
}, 120);

/* zaman çizgisi tıklama */
document.getElementById("timeline").onclick = (ev) => {
  const tl = ev.currentTarget;
  const r = tl.getBoundingClientRect();
  const frac = Math.min(1, Math.max(0, (ev.clientX - r.left) / r.width));
  const total = Math.max(durMs, events.length ? events[events.length - 1].start_ms + 4000 : 0);
  seekTo(frac * total / 1000);
};

/* klavye */
document.addEventListener("keydown", (e) => {
  const tag = (e.target.tagName || "").toLowerCase();
  if (tag === "input" || tag === "select" || tag === "textarea") return;
  switch (e.key) {
    case " ": case "k": case "K": e.preventDefault(); togglePlay(); break;
    case "j": case "J": nudge(-10); break;
    case "l": case "L": nudge(10); break;
    case "ArrowLeft": e.preventDefault(); nudge(-5); break;
    case "ArrowRight": e.preventDefault(); nudge(5); break;
    case "<": { const i = document.getElementById("c-rate").selectedIndex; if (i > 0) setRate(document.getElementById("c-rate").options[i-1].value); break; }
    case ">": { const s = document.getElementById("c-rate"); const i = s.selectedIndex; if (i < s.options.length - 1) setRate(s.options[i+1].value); break; }
    case "c": case "C": { const l = document.getElementById("t-list"); l.parentElement.hidden = !l.parentElement.hidden; break; }
    case "f": case "F": document.getElementById("c-full").click(); break;
    case "/": e.preventDefault(); document.getElementById("t-filter").focus(); break;
  }
});
</script>
</body>
</html>
)asset_lab_1";

/* lab/2.html — 12929 bayt */
static const char *const ASSET_LAB_2 =
    R"asset_lab_2(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>2 · Çift Dil Transkripti — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.dual { display: grid; grid-template-columns: 1fr 1fr; gap: 0; border: 1px solid var(--border); border-radius: 12px; overflow: hidden; }
.dcol { overflow: auto; height: 520px; background: var(--surface); }
.dcol.first { border-right: 1px solid var(--border); }
.dhead {
  position: sticky; top: 0; z-index: 2; display: flex; gap: 8px; align-items: center;
  padding: 10px 14px; background: var(--surface2); border-bottom: 1px solid var(--border);
  font-size: 13px; font-weight: 700;
}
.dhead .lang { color: var(--accent2); }
.drow { display: grid; grid-template-columns: 52px 1fr; gap: 8px; padding: 8px 12px; cursor: pointer; transition: background .12s; }
.drow:hover { background: var(--surface2); }
.drow.active { background: rgba(255,0,51,.12); }
.drow .t { font-size: 11.5px; color: var(--muted2); font-family: "Cascadia Code", Consolas, monospace; padding-top: 2px; }
.drow .x { font-size: 13.8px; line-height: 1.55; }
.merged .drow { grid-template-columns: 52px 1fr 1fr; }
.merged .drow .x2 { color: #d9d0e8; font-size: 13.8px; line-height: 1.55; }
.bar-head { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; margin-bottom: 12px; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Çift Dil <span>Transkripti</span> <span class="lchip">Lab 2</span></h1>
  <p class="lsub">Aynı videonun transkriptini <b>iki dilde</b> yan yana gör: orijinal parça + YouTube otomatik çevirisi
     (veya doğrudan başka dildeki parça). Satıra tıkla → mini oynatıcı o saniyeye atlar. İki dili de SRT olarak indir.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="lcard">
    <div class="bar-head">
      <span class="lsub-title" style="margin:0; border:0; flex-basis:100%">Parça seçimi</span>
      <select class="lselect" id="a-lang"></select>
      <select class="lselect" id="a-translate"></select>
      <button class="lbtn accent" id="a-load">⇄ İkisini birlikte çek</button>
      <span class="lchip" id="a-src" hidden></span>
    </div>
    <div class="lbtnrow" style="margin-top:10px">
      <div class="lseg" id="viewmode">
        <button data-v="dual" class="on">Yan yana</button>
        <button data-v="merged">Kaynaşık</button>
        <button data-v="onlyb">Yalnız B</button>
      </div>
      <button class="lbtn small" id="sync-scroll" title="A kolonunda kaydırınca B de kayar">🔗 Senkron kaydırma: AÇIK</button>
      <input class="linput" id="search" placeholder="🔍 her iki dilde ara…" style="min-width:200px">
      <div style="flex:1"></div>
      <button class="lbtn small" id="exp-a">⬇ SRT (A)</button>
      <button class="lbtn small" id="exp-b">⬇ SRT (B)</button>
      <button class="lbtn small" id="exp-p">⬇ Paralel TXT</button>
      <button class="lbtn small" id="copy-all">📋 Tümünü kopyala</button>
    </div>
  </div>

  <div id="playermount" class="pwrap" style="max-width:520px; margin: 0 0 14px" hidden></div>

  <div id="stage">
    <div class="dual" id="dual">
      <div class="dcol first" id="colA">
        <div class="dhead"><span class="lang">A</span><span id="head-a">orijinal</span></div>
        <div class="lempty">yükleniyor…</div>
      </div>
      <div class="dcol" id="colB">
        <div class="dhead"><span class="lang">B</span><span id="head-b">çeviri</span></div>
        <div class="lempty">yükleniyor…</div>
      </div>
    </div>
    <div id="info" style="margin-top:8px; font-size:12px; color:var(--muted2)"></div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, videoId, loadTranscript, listTranscripts, fillLangSelectors,
        srtFrom, download, copy, toast, nav, videoBar, makePlayer, store, debounce } = L;
nav(2);

let VID = "", A = null, B = null, pairs = [], player = null, playerReady = false, curPair = -1, timer = null;
let syncScroll = true, viewMode = "dual", infoText = "", headAText = "orijinal", headBText = "çeviri";

const bar = videoBar(document.getElementById("vbar"), { onGo: init });
const aLang = document.getElementById("a-lang");
const aTr = document.getElementById("a-translate");
const savedVid = store.get("vid2", "");
if (savedVid) init(savedVid); else document.getElementById("stage").innerHTML =
  `<div class="lempty">👆 bir video gir — örnek: <b>dQw4w9WgXcQ</b> (Rick Astley)</div>`;

async function init(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid2", vid);
  document.getElementById("stage").innerHTML = `<div class="skel"><span class="spin"></span> altyazı parçaları listeleniyor…</div>`;
  await fillLangSelectors(vid, aLang, aTr);
  await fetchBoth();
}

async function fetchBoth() {
  if (!VID) return;
  const stage = document.getElementById("stage");
  stage.innerHTML = `<div class="skel"><span class="spin"></span> iki transkript birlikte çekiliyor…</div>`;
  try {
    const optsA = { lang: aLang.value || undefined };           // A: orijinal parça
    const trB = aTr.value;                                       // B: çeviri ya da farklı dil
    const optsB = trB ? { lang: aLang.value || undefined, translate: trB } : {};
    const [da, db] = await Promise.all([
      loadTranscript(VID, optsA),
      trB ? loadTranscript(VID, optsB) : Promise.resolve(null),
    ]);
    A = da; B = db;
    if (!trB) {
      // B seçilmediyse: TR parça varsa onu, yoksa İngilizce çeviriyi dene
      try { B = await loadTranscript(VID, { translate: "tr" }); }
      catch { try { B = await loadTranscript(VID, { translate: "en" }); } catch { B = null; } }
    }
    if (!B) toast("B kolu için çeviri alınamadı — yalnız A gösteriliyor", "err");
    pairs = align(A.events, B ? B.events : []);
    headAText = `orijinal · ${A.lang}` + (A.title ? ` · ${A.title.slice(0, 46)}` : "");
    headBText = B ? `çeviri · ${B.lang}${B.translatedTo ? " → " + B.translatedTo : ""}` : "—";
    infoText =
      `✓ A: ${A.events.length} parça (${A.source})` + (B ? ` · B: ${B.events.length} parça (${B.source})` : "") +
      ` · hizalama: ${pairs.length} satır`;
    document.getElementById("a-src").hidden = false;
    document.getElementById("a-src").textContent = `A: ${A.lang} → B: ${B ? (B.translatedTo || B.lang) : "?"}`;
    buildStage();
    if (!player) startMiniPlayer();
  } catch (e) {
    stage.innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
  }
}

// A ve B olaylarını zaman yakınlığıyla hizalar (aynı indis varsa doğrudan eşler)
function align(aEvents, bEvents) {
  if (!bEvents.length) return aEvents.map(e => ({ a: e, b: null }));
  const out = [];
  let j = 0;
  for (const a of aEvents) {
    let best = null, bestD = Infinity;
    for (let k = Math.max(0, j - 2); k < Math.min(bEvents.length, j + 6); k++) {
      const d = Math.abs(bEvents[k].start_ms - a.start_ms);
      if (d < bestD) { bestD = d; best = k; }
    }
    if (best != null && bestD <= 2500) { out.push({ a, b: bEvents[best] }); j = best + 1; }
    else out.push({ a, b: null });
  }
  return out;
}

function buildStage() {
  const stage = document.getElementById("stage");
  const mkRow = (p, i) => {
    const t = fmtClock(p.a.start_ms);
    if (viewMode === "merged")
      return `<div class="drow" data-i="${i}"><span class="t">${t}</span>
        <span class="x">${esc(p.a.text)}</span><span class="x x2">${p.b ? esc(p.b.text) : "—"}</span></div>`;
    if (viewMode === "onlyb")
      return `<div class="drow" data-i="${i}"><span class="t">${t}</span><span class="x">${p.b ? esc(p.b.text) : "—"}</span></div>`;
    return null;
  };
  if (viewMode === "dual") {
    stage.innerHTML = `
      <div class="dual">
        <div class="dcol first" id="colA">
          <div class="dhead"><span class="lang">A</span><span>${esc(headAText)}</span></div>
          ${pairs.map((p, i) => `<div class="drow" data-i="${i}"><span class="t">${fmtClock(p.a.start_ms)}</span><span class="x">${esc(p.a.text)}</span></div>`).join("")}
        </div>
        <div class="dcol" id="colB">
          <div class="dhead"><span class="lang">B</span><span>${esc(headBText)}</span></div>
          ${pairs.map((p, i) => `<div class="drow" data-i="${i}"><span class="t">${fmtClock(p.a.start_ms)}</span><span class="x">${p.b ? esc(p.b.text) : "—"}</span></div>`).join("")}
        </div>
      </div>
      <div id="info" style="margin-top:8px; font-size:12px; color:var(--muted2)">${esc(infoText)}</div>`;
    // senkron kaydırma
    const ca = document.getElementById("colA"), cb = document.getElementById("colB");
    let lock = false;
    ca.addEventListener("scroll", () => {
      if (!syncScroll || lock) return; lock = true;
      cb.scrollTop = ca.scrollTop * (cb.scrollHeight - cb.clientHeight) / Math.max(1, ca.scrollHeight - ca.clientHeight);
      setTimeout(() => lock = false, 60);
    });
  } else {
    stage.innerHTML = `
      <div class="dual merged" id="dual">
        <div class="dcol">
          <div class="dhead"><span class="lang">A+B</span><span>kaynaşık görünüm</span></div>
          ${pairs.map(mkRow).filter(Boolean).join("")}
        </div>
      </div>
      <div id="info" style="margin-top:8px; font-size:12px; color:var(--muted2)">${esc(infoText)}</div>`;
  }
  // tıkla → mini oynatıcıda o saniyeye atla
  stage.querySelectorAll(".drow").forEach(el => {
    el.onclick = () => {
      const i = +el.dataset.i;
      if (playerReady && player.seekTo) { try { player.seekTo(pairs[i].a.start_ms / 1000, true); player.playVideo(); } catch {} }
      stage.querySelectorAll(".drow.active").forEach(x => x.classList.remove("active"));
      el.classList.add("active");
    };
  });
}

function startMiniPlayer() {
  const m = document.getElementById("playermount");
  m.hidden = false;
  makePlayer(m, VID, {
    onReady: (p) => {
      playerReady = true;
      if (timer) clearInterval(timer);
      timer = setInterval(() => {
        if (!playerReady) return;
        let tMs = 0; try { tMs = p.getCurrentTime() * 1000; } catch { return; }
        let idx = -1;
        for (let i = 0; i < pairs.length; i++)
          if (tMs >= pairs[i].a.start_ms - 150) idx = i;
        if (idx !== curPair) {
          curPair = idx;
          document.querySelectorAll("#stage .drow.active").forEach(x => x.classList.remove("active"));
          const el = document.querySelector(`#stage .drow[data-i="${idx}"]`);
          if (el) { el.classList.add("active"); el.scrollIntoView({ block: "nearest" }); }
        }
      }, 250);
    },
  }).then(p => { player = p; }).catch(() => { m.hidden = true; });
}

/* ---------- kontroller ---------- */
document.getElementById("a-load").onclick = fetchBoth;
document.getElementById("viewmode").querySelectorAll("button").forEach(b => b.onclick = () => {
  viewMode = b.dataset.v;
  document.querySelectorAll("#viewmode button").forEach(x => x.classList.toggle("on", x === b));
  buildStage();
});
document.getElementById("sync-scroll").onclick = (e) => {
  syncScroll = !syncScroll;
  e.currentTarget.textContent = `🔗 Senkron kaydırma: ${syncScroll ? "AÇIK" : "KAPALI"}`;
  e.currentTarget.classList.toggle("on", syncScroll);
};
document.getElementById("search").oninput = debounce(applySearch, 130);
function applySearch() {
  const q = document.getElementById("search").value.toLocaleLowerCase("tr-TR");
  document.querySelectorAll("#stage .drow").forEach(el => {
    el.style.display = (!q || el.textContent.toLocaleLowerCase("tr-TR").includes(q)) ? "" : "none";
  });
}

/* dışa aktarma */
document.getElementById("exp-a").onclick = () => {
  if (!A) { toast("A kolu yok", "err"); return; }
  download(`${VID}_${A.lang}.srt`, srtFrom(A.events));
};
document.getElementById("exp-b").onclick = () => {
  if (!B) { toast("B kolu yok — B dilini seçip yeniden çek", "err"); return; }
  download(`${VID}_${B.translatedTo || B.lang}.srt`, srtFrom(B.events));
};
document.getElementById("exp-p").onclick = () => {
  if (!A) return;
  const txt = pairs.map(p =>
    `[${fmtClock(p.a.start_ms)}]\nA: ${p.a.text}\nB: ${p.b ? p.b.text : "—"}`).join("\n\n");
  download(`${VID}_paralel.txt`, txt);
};
document.getElementById("copy-all").onclick = () => {
  if (!A) { toast("yüklenmedi", "err"); return; }
  copy(pairs.map(p => `${fmtClock(p.a.start_ms)}  ${p.a.text}\n${p.b ? "                     " + p.b.text : ""}`).join("\n"));
};
</script>
</body>
</html>
)asset_lab_2";

/* lab/3.html — 12443 bayt */
static const char *const ASSET_LAB_3 =
    R"asset_lab_3(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>3 · Transkript Arama & Analiz — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.searchrow { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; margin-bottom: 14px; }
.searchrow input { flex: 1; min-width: 240px; }
.kwbar { display: flex; align-items: center; gap: 10px; margin: 4px 0; cursor: pointer; padding: 3px 6px; border-radius: 8px; }
.kwbar:hover { background: var(--surface2); }
.kwbar .w { width: 130px; font-size: 13px; font-weight: 600; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.kwbar .bar { flex: 1; height: 8px; background: var(--surface3); border-radius: 6px; overflow: hidden; }
.kwbar .bar > div { height: 100%; background: linear-gradient(90deg, var(--accent), #ff7a4d); border-radius: 6px; }
.kwbar .c { width: 40px; text-align: right; color: var(--muted); font-size: 12px; }
.dmap { display: flex; align-items: flex-end; gap: 2px; height: 90px; margin-top: 10px; }
.dmap .b { flex: 1; min-width: 3px; background: var(--surface3); border-radius: 2px 2px 0 0; cursor: pointer; transition: background .15s; }
.dmap .b:hover { background: var(--accent2); }
.mrow { display: flex; gap: 10px; padding: 7px 12px; border-radius: 9px; cursor: pointer; transition: background .12s; }
.mrow:hover { background: var(--surface2); }
.mrow .t { font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; color: var(--accent2); flex-shrink: 0; padding-top: 2px; }
.mrow .x { font-size: 13.8px; line-height: 1.5; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Transkript <span>Arama & Analiz</span> <span class="lchip">Lab 3</span></h1>
  <p class="lsub">Zaman damgalı transkriptin tam metin araması: eşleşmeler listesi, önceki/sonraki gezinme, tıkla-atla linkleri.
     Ayrıca kelime sıklığı, konuşma hızı (WPM), zaman yoğunluğu haritası ve en çok geçen anahtar kelimeler.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="searchrow">
    <input class="linput" id="q" placeholder="🔍 transkriptte ara — kelime, cümle, ifade…">
    <button class="lbtn" id="q-prev">↑ Önceki</button>
    <button class="lbtn" id="q-next">↓ Sonraki</button>
    <span class="lchip blue" id="q-count">0 eşleşme</span>
    <div style="flex:1"></div>
    <button class="lbtn small" id="exp-srt">⬇ SRT</button>
    <button class="lbtn small" id="exp-txt">⬇ Zamanlı TXT</button>
    <button class="lbtn small" id="exp-csv">⬇ Eşleşmeler CSV</button>
  </div>

  <div id="stats" class="lgrid g4"></div>

  <div class="lgrid g2" style="margin-top: 4px">
    <div class="lcard">
      <div class="lsub-title">Anahtar kelimeler (durak sözcükler ayıklanmış)</div>
      <div id="kws"><div class="lempty">video bekleniyor…</div></div>
    </div>
    <div>
      <div class="lcard">
        <div class="lsub-title">Zaman yoğunluğu (10 sn kovaları — tıkla: o ana link kopyala)</div>
        <div class="dmap" id="dmap"></div>
        <div style="display:flex; justify-content:space-between; font-size:11px; color:var(--muted2); margin-top:6px">
          <span>00:00</span><span id="dmap-mid"></span><span id="dmap-end">--:--</span>
        </div>
      </div>
      <div class="lcard">
        <div class="lsub-title">Eşleşmeler <span id="m-title" style="color:var(--accent2); text-transform:none"></span></div>
        <div id="matches" style="max-height: 420px; overflow:auto"><div class="lempty">arama kutusuna bir şey yaz…</div></div>
      </div>
    </div>
  </div>

  <div class="lcard">
    <div class="lsub-title">Tam transkript (cümleye tıkla → zaman linkini kopyala)</div>
    <div class="trlist" id="full" style="height: 460px"><div class="lempty">video bekleniyor…</div></div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, fmtN, videoId, loadTranscript, srtFrom, download, copy,
        toast, nav, videoBar, store, debounce, tokenize, wordFreq, densityMap, ytLink } = L;
nav(3);

let VID = "", events = [], kwList = [], matches = [], matchPos = -1;

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid3", "");
if (savedVid) load(savedVid); else renderStats(); // boş durum

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid3", vid);
  document.getElementById("full").innerHTML = `<div class="skel"><span class="spin"></span> transkript çekiliyor…</div>`;
  try {
    const d = await loadTranscript(vid, {});
    events = d.events;
    renderStats();
    renderKeywords();
    renderDmap();
    renderFull();
    document.getElementById("m-title").textContent = d.title ? "· " + d.title.slice(0, 60) : "";
    toast(`${events.length} parça yüklendi ✓`, "ok");
  } catch (e) {
    document.getElementById("full").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
    document.getElementById("kws").innerHTML = `<div class="lempty">—</div>`;
  }
}

/* ---------- istatistikler ---------- */
function renderStats() {
  const box = document.getElementById("stats");
  if (!events.length) { box.innerHTML = `<div class="lempty" style="grid-column:1/-1">👆 bir video gir — istatistikler burada görünecek</div>`; return; }
  const last = events[events.length - 1];
  const totalMs = Math.max(last.start_ms + (last.dur_ms || 0), 1000);
  const words = events.flatMap(e => tokenize(e.text));
  const uniq = new Set(words).size;
  const wpm = Math.round(words.length / (totalMs / 60000));
  const longest = events.reduce((a, b) => (b.text.length > a.text.length ? b : a), events[0]);
  const stat = (b, s) => `<div class="lstat"><b>${b}</b><span>${s}</span></div>`;
  box.innerHTML =
    stat(fmtClock(totalMs), "toplam süre") +
    stat(fmtN(events.length), "cümle/parça") +
    stat(fmtN(words.length), "kelime") +
    stat(fmtN(uniq), "benzersiz kelime") +
    stat(fmtN(wpm), "kelime/dk (WPM)") +
    stat(fmtClock(longest.start_ms), "en uzun cümle anı") +
    stat(fmtN(longest.text.length), "en uzun cümle (krk)") +
    stat(fmtN(Math.round(words.length / events.length)), "ort. kelime/cümle");
}

/* ---------- anahtar kelimeler ---------- */
function renderKeywords() {
  const box = document.getElementById("kws");
  const tokens = events.flatMap(e => tokenize(e.text));
  const freq = wordFreq(tokens, 3);
  kwList = [...freq.entries()].sort((a, b) => b[1] - a[1]).slice(0, 22);
  const max = kwList.length ? kwList[0][1] : 1;
  if (!kwList.length) { box.innerHTML = `<div class="lempty">yeterli kelime yok</div>`; return; }
  box.innerHTML = kwList.map(([w, c]) =>
    `<div class="kwbar" data-w="${esc(w)}"><span class="w">${esc(w)}</span>
      <span class="bar"><div style="width:${(c / max * 100).toFixed(1)}%"></div></span><span class="c">${c}</span></div>`).join("");
  box.querySelectorAll(".kwbar").forEach(el => el.onclick = () => {
    document.getElementById("q").value = el.dataset.w;
    runSearch();
  });
}

/* ---------- zaman yoğunluğu ---------- */
function renderDmap() {
  const map = document.getElementById("dmap");
  const dens = densityMap(events, 10000);
  const max = Math.max(1, ...dens);
  const totalMs = events.length ? events[events.length - 1].start_ms + 4000 : 0;
  document.getElementById("dmap-end").textContent = fmtClock(totalMs);
  document.getElementById("dmap-mid").textContent = fmtClock(totalMs / 2);
  map.innerHTML = dens.map((n, i) =>
    `<div class="b" data-t="${i * 10}" style="height:${Math.max(6, n / max * 100)}%" title="${fmtClock(i * 10000)} — ${n} cümle"></div>`).join("");
  map.querySelectorAll(".b").forEach(el => el.onclick = () => {
    copy(ytLink(VID, +el.dataset.t));
  });
}

/* ---------- tam transkript ---------- */
function renderFull() {
  const box = document.getElementById("full");
  box.innerHTML = events.map((e, i) =>
    `<div class="trline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
  box.querySelectorAll(".trline").forEach(el => el.onclick = () => {
    const e = events[+el.dataset.i];
    copy(`"${e.text}" — ${ytLink(VID, e.start_ms / 1000)}`);
  });
}

/* ---------- arama ---------- */
const qEl = document.getElementById("q");
qEl.addEventListener("input", debounce(runSearch, 140));
qEl.addEventListener("keydown", e => { if (e.key === "Enter") stepMatch(e.shiftKey ? -1 : 1); });
document.getElementById("q-prev").onclick = () => stepMatch(-1);
document.getElementById("q-next").onclick = () => stepMatch(1);

function runSearch() {
  const q = qEl.value.trim();
  matches = []; matchPos = -1;
  if (!q || !events.length) {
    document.getElementById("q-count").textContent = "0 eşleşme";
    document.getElementById("matches").innerHTML = `<div class="lempty">arama kutusuna bir şey yaz…</div>`;
    renderFull();
    return;
  }
  const qLow = q.toLocaleLowerCase("tr-TR");
  events.forEach((e, i) => {
    const low = e.text.toLocaleLowerCase("tr-TR");
    if (low.includes(qLow)) matches.push(i);
  });
  document.getElementById("q-count").textContent = fmtN(matches.length) + " eşleşme";
  // tam listede vurgula
  document.querySelectorAll("#full .trline").forEach(el => {
    const e = events[+el.dataset.i];
    el.classList.toggle("match", e.text.toLocaleLowerCase("tr-TR").includes(qLow));
    el.querySelector(".x").innerHTML = esc(e.text).replace(
      new RegExp(q.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "gi"), m => `<mark>${m}</mark>`);
  });
  // eşleşme listesi
  const mbox = document.getElementById("matches");
  if (!matches.length) { mbox.innerHTML = `<div class="lempty">eşleşme yok — başka bir ifade dene</div>`; return; }
  mbox.innerHTML = matches.map(i => {
    const e = events[i];
    const hx = esc(e.text).replace(
      new RegExp(q.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "gi"), m => `<mark>${m}</mark>`);
    return `<div class="mrow" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${hx}</span></div>`;
  }).join("");
  mbox.querySelectorAll(".mrow").forEach(el => el.onclick = () => {
    const e = events[+el.dataset.i];
    copy(ytLink(VID, e.start_ms / 1000));
  });
  if (matches.length) stepMatch(1, true);
}

function stepMatch(dir, silent) {
  if (!matches.length) return;
  matchPos = (matchPos + dir + matches.length) % matches.length;
  const i = matches[matchPos];
  const line = document.querySelector(`#full .trline[data-i="${i}"]`);
  if (line) {
    document.querySelectorAll("#full .trline.active").forEach(x => x.classList.remove("active"));
    line.classList.add("active");
    line.scrollIntoView({ block: "center", behavior: "smooth" });
    const mark = line.querySelector("mark");
    document.querySelectorAll("#full mark.cur").forEach(x => x.classList.remove("cur"));
    if (mark) mark.classList.add("cur");
  }
  const mrow = document.querySelector(`#matches .mrow[data-i="${i}"]`);
  if (mrow) mrow.scrollIntoView({ block: "nearest" });
  if (!silent) toast(`eşleşme ${matchPos + 1}/${matches.length}`);
}

/* ---------- dışa aktarma ---------- */
document.getElementById("exp-srt").onclick = () => {
  if (!events.length) { toast("transkript yok", "err"); return; }
  download(`${VID || "transkript"}.srt`, srtFrom(events));
};
document.getElementById("exp-txt").onclick = () => {
  if (!events.length) return;
  download(`${VID || "transkript"}_zamanli.txt`,
    events.map(e => `[${fmtClock(e.start_ms)}] ${e.text}`).join("\n"));
};
document.getElementById("exp-csv").onclick = () => {
  if (!matches.length) { toast("önce arama yap", "err"); return; }
  const q = qEl.value.replace(/"/g, '""');
  const rows = [["saniye", "zaman", "metin"].join(";")].concat(
    matches.map(i => [Math.round(events[i].start_ms / 1000), fmtClock(events[i].start_ms),
      '"' + events[i].text.replace(/"/g, '""') + '"'].join(";")));
  download(`${VID}_eslesmeler_${q.replace(/\s+/g, "_")}.csv`, rows.join("\n"), "text/csv");
};
</script>
</body>
</html>
)asset_lab_3";

/* lab/4.html — 12509 bayt */
static const char *const ASSET_LAB_4 =
    R"asset_lab_4(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>4 · Sinematik Mod — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.cinema { max-width: 1020px; margin: 0 auto; }
.ccctl { display: flex; gap: 14px; flex-wrap: wrap; align-items: center; font-size: 13px; color: var(--muted); }
.ccctl label { display: flex; gap: 8px; align-items: center; }
.hideui { opacity: 0; transition: opacity .4s; }
.cinema:hover .ccctl, .cinema.showui .ccctl { opacity: 1; }
.poslow { bottom: 34px; } .posmid { bottom: 46%; } .poshigh { top: 34px; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Sinematik <span>Mod</span> <span class="lchip">Lab 4</span></h1>
  <p class="lsub">Kendi altyazı bindirmemiz: YouTube'un altyazısı yerine panel transkriptinden çizilen, tamamen sana ayar uyan
     CC katmanı. Yazı boyutu, konum, opaklık, arka plan… ve <b>karaoke modu</b>: kelime kelime okunan kelimeler renklenir.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="cinema" id="cinema">
    <div class="pwrap ccwrap" id="player"></div>
    <div class="ccover poslow" id="cc">
      <div class="ccbox" id="ccbox" style="font-size:22px">altyazı burada görünecek…</div>
    </div>
    <div class="ptimeline" id="timeline"><div class="fill" id="tl-fill"></div></div>
    <div class="pctl" style="display:flex; gap:8px; flex-wrap:wrap; align-items:center; margin-top:12px">
      <button class="lbtn small" id="c-back">◀ 5</button>
      <button class="lbtn accent" id="c-play">▶ Oynat</button>
      <button class="lbtn small" id="c-fwd">5 ▶</button>
      <select class="lselect" id="c-rate">
        <option value="0.5">0.5×</option><option value="0.75">0.75×</option><option value="1" selected>1×</option>
        <option value="1.25">1.25×</option><option value="1.5">1.5×</option><option value="2">2×</option>
      </select>
      <button class="lbtn small" id="c-hide" title="arayüzü 5 sn sakla (H)">🕶 Arayüzü sakla</button>
      <div style="flex:1"></div>
      <button class="lbtn small" id="c-copy">📋 Bu repliği kopyala</button>
    </div>
  </div>

  <div class="lcard" style="max-width:1020px; margin-left:auto; margin-right:auto">
    <div class="lsub-title">Altyazı ayarları</div>
    <div class="lgrid g3">
      <div class="lcard transparent" style="margin:0">
        <div class="ccctl" style="flex-direction:column; align-items:flex-start; gap:12px">
          <label>Dil <select class="lselect" id="t-lang"></select></label>
          <label>Çeviri <select class="lselect" id="t-translate"></select></label>
          <button class="lbtn small accent" id="t-reload">↻ Altyazıyı yeniden çek</button>
          <span class="lchip" id="t-info">hazır</span>
        </div>
      </div>
      <div class="lcard transparent" style="margin:0">
        <div class="ccctl" style="flex-direction:column; align-items:flex-start; gap:12px">
          <label>Boyut <input type="range" id="s-size" min="14" max="44" value="22"> <b id="v-size" class="mono">22px</b></label>
          <label>Opaklık <input type="range" id="s-op" min="20" max="100" value="100"> <b id="v-op" class="mono">100%</b></label>
          <label>Genişlik <input type="range" id="s-w" min="40" max="100" value="90"> <b id="v-w" class="mono">90%</b></label>
        </div>
      </div>
      <div class="lcard transparent" style="margin:0">
        <div class="ccctl" style="flex-direction:column; align-items:flex-start; gap:12px">
          <label>Konum
            <div class="lseg" id="s-pos">
              <button data-p="poslow" class="on">alt</button>
              <button data-p="posmid">orta</button>
              <button data-p="poshigh">üst</button>
            </div>
          </label>
          <label>Arka plan
            <div class="lseg" id="s-bg">
              <button data-b="0.62" class="on">yumuşak</button>
              <button data-b="0.9">koyu</button>
              <button data-b="0">yok</button>
            </div>
          </label>
          <label class="chk" style="gap:8px; cursor:pointer">
            <input type="checkbox" id="s-karaoke" checked style="accent-color:var(--accent); width:16px; height:16px">
            🎤 karaoke modu (kelime kelime renklenir)
          </label>
        </div>
      </div>
    </div>
    <div class="lnote" style="margin-top:12px">
      💡 <b>H</b> arayüzü saklar, <b>Boşluk</b> oynatır, <b>← →</b> 5 sn atlar, <b>[ ]</b> hızı değiştirir.
      Altyazı bindirmesi YouTube iframe'inin ÜZERİNE çizilir — YouTube kendi CC'sini kapatıp bizimkini kullanır.
    </div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, videoId, loadTranscript, fillLangSelectors, copy, toast,
        nav, videoBar, makePlayer, store, ytLink } = L;
nav(4);

let VID = "", events = [], player = null, playerReady = false, curIdx = -1, timer = null, durMs = 0;
let cfg = store.get("cc4", { size: 22, op: 100, w: 90, pos: "poslow", bg: 0.62, karaoke: true });

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid4", "");
if (savedVid) load(savedVid); else document.getElementById("ccbox").textContent =
  "👆 bir video gir — altyazı bindirmesi hazır olunca burada görünecek";

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid4", vid);
  const langSel = document.getElementById("t-lang");
  const trSel = document.getElementById("t-translate");
  document.getElementById("t-info").textContent = "transkript çekiliyor…";
  try {
    const d = await loadTranscript(vid, {
      lang: langSel.value || undefined, translate: trSel.value || undefined,
    });
    events = d.events;
    document.getElementById("t-info").textContent = `✓ ${events.length} parça · ${d.lang}` +
      (d.translatedTo ? " → " + d.translatedTo : "");
    curIdx = -1;
  } catch (e) {
    events = [];
    document.getElementById("t-info").textContent = "hata";
    toast(e.message, "err");
  }
  if (!player) {
    try {
      player = await makePlayer("player", vid, { onReady: onReady, cc: false });
    } catch { /* oynatıcı yok — altyazı yine gösterilir */ }
  } else {
    try { player.loadVideoById(vid); } catch {}
  }
  await fillLangSelectors(vid, langSel, trSel);
}

function onReady(p) {
  playerReady = true;
  durMs = (p.getDuration() || 0) * 1000;
  if (timer) clearInterval(timer);
  timer = setInterval(tick, 100);
  updatePlayBtn();
}
function updatePlayBtn() {
  let playing = false;
  try { playing = playerReady && player.getPlayerState && player.getPlayerState() === 1; } catch {}
  document.getElementById("c-play").textContent = playing ? "⏸ Duraklat" : "▶ Oynat";
}

function tick() {
  if (!playerReady || !player || !player.getCurrentTime) return;
  const tMs = player.getCurrentTime() * 1000;
  document.getElementById("s-time") && (document.getElementById("s-time").textContent = fmtClock(tMs));
  if (durMs) document.getElementById("tl-fill").style.width = Math.min(100, tMs / durMs * 100) + "%";
  let idx = -1;
  for (let i = 0; i < events.length; i++) {
    const e = events[i];
    if (tMs >= e.start_ms - 120 && tMs <= e.start_ms + Math.max(e.dur_ms || 0, 1400) + 300) idx = i;
  }
  if (idx !== curIdx) renderCC(idx, tMs);
  else if (idx >= 0 && cfg.karaoke) karaokePaint(idx, tMs);
  updatePlayBtn();
}

function renderCC(idx, tMs) {
  curIdx = idx;
  const box = document.getElementById("ccbox");
  if (idx < 0 || !events[idx]) {
    box.textContent = "";
    box.dataset.i = "";
    return;
  }
  const e = events[idx];
  box.dataset.i = idx;
  if (cfg.karaoke) {
    const words = e.text.split(/\s+/);
    box.innerHTML = words.map(w => `<span class="w">${esc(w)}</span>`).join(" ");
  } else {
    box.textContent = e.text;
  }
  karaokePaint(idx, tMs);
}

function karaokePaint(idx, tMs) {
  const box = document.getElementById("ccbox");
  const e = events[idx];
  if (!e || +box.dataset.i !== idx) return;
  const dur = Math.max(e.dur_ms || 0, 1200);
  const frac = Math.min(1, Math.max(0, (tMs - e.start_ms) / dur));
  const spans = box.querySelectorAll(".w");
  const upto = Math.floor(frac * spans.length);
  spans.forEach((s, i) => s.classList.toggle("sung", i < upto));
}

/* ---------- kontroller ---------- */
function togglePlay() {
  if (!playerReady) { toast("oynatıcı hazır değil", "err"); return; }
  try { player.getPlayerState() === 1 ? player.pauseVideo() : player.playVideo(); } catch {}
}
function nudge(sec) { if (playerReady) { try { player.seekTo(Math.max(0, player.getCurrentTime() + sec), true); } catch {} } }
document.getElementById("c-play").onclick = togglePlay;
document.getElementById("c-back").onclick = () => nudge(-5);
document.getElementById("c-fwd").onclick = () => nudge(5);
document.getElementById("c-rate").onchange = e => { if (playerReady) { try { player.setPlaybackRate(+e.target.value); } catch {} } };
document.getElementById("c-copy").onclick = () => {
  if (curIdx < 0 || !events[curIdx]) { toast("şu an replik yok", "err"); return; }
  const e = events[curIdx];
  copy(`"${e.text}" — ${ytLink(VID, e.start_ms / 1000)}`);
};
document.getElementById("t-reload").onclick = () => { if (VID) load(VID); };
document.getElementById("timeline").onclick = (ev) => {
  const r = ev.currentTarget.getBoundingClientRect();
  const frac = Math.min(1, Math.max(0, (ev.clientX - r.left) / r.width));
  if (durMs) nudge(frac * durMs / 1000 - (playerReady ? player.getCurrentTime() : 0));
};
let hideT = null;
document.getElementById("c-hide").onclick = () => hideUI();
function hideUI() {
  const c = document.getElementById("cinema");
  c.classList.add("hideui");
  clearTimeout(hideT);
  hideT = setTimeout(() => c.classList.remove("hideui"), 6000);
}

function applyCfg() {
  const cc = document.getElementById("cc"), box = document.getElementById("ccbox");
  cc.style.width = cfg.w + "%";
  cc.style.bottom = ""; cc.style.top = "";
  cc.className = "ccover " + cfg.pos;
  box.style.fontSize = cfg.size + "px";
  box.style.opacity = (cfg.op / 100).toFixed(2);
  box.style.background = cfg.bg > 0 ? `rgba(8,8,8,${cfg.bg})` : "transparent";
  document.getElementById("v-size").textContent = cfg.size + "px";
  document.getElementById("v-op").textContent = cfg.op + "%";
  document.getElementById("v-w").textContent = cfg.w + "%";
  document.querySelectorAll("#s-pos button").forEach(b => b.classList.toggle("on", b.dataset.p === cfg.pos));
  document.querySelectorAll("#s-bg button").forEach(b => b.classList.toggle("on", +b.dataset.b === +cfg.bg));
  document.getElementById("s-karaoke").checked = !!cfg.karaoke;
  store.set("cc4", cfg);
}
document.getElementById("s-size").oninput = e => { cfg.size = +e.target.value; applyCfg(); };
document.getElementById("s-op").oninput = e => { cfg.op = +e.target.value; applyCfg(); };
document.getElementById("s-w").oninput = e => { cfg.w = +e.target.value; applyCfg(); };
document.querySelectorAll("#s-pos button").forEach(b => b.onclick = () => { cfg.pos = b.dataset.p; applyCfg(); });
document.querySelectorAll("#s-bg button").forEach(b => b.onclick = () => { cfg.bg = +b.dataset.b; applyCfg(); });
document.getElementById("s-karaoke").onchange = e => { cfg.karaoke = e.target.checked; applyCfg(); };
applyCfg();

document.addEventListener("keydown", (e) => {
  const tag = (e.target.tagName || "").toLowerCase();
  if (tag === "input" || tag === "select" || tag === "textarea") return;
  switch (e.key) {
    case " ": case "k": case "K": e.preventDefault(); togglePlay(); break;
    case "ArrowLeft": e.preventDefault(); nudge(-5); break;
    case "ArrowRight": e.preventDefault(); nudge(5); break;
    case "h": case "H": hideUI(); break;
    case "[": { const s = document.getElementById("c-rate"); if (s.selectedIndex > 0) { s.selectedIndex--; s.onchange({ target: s }); } break; }
    case "]": { const s = document.getElementById("c-rate"); if (s.selectedIndex < s.options.length - 1) { s.selectedIndex++; s.onchange({ target: s }); } break; }
  }
});
</script>
</body>
</html>
)asset_lab_4";

/* lab/5.html — 14868 bayt */
static const char *const ASSET_LAB_5 =
    R"asset_lab_5(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>5 · Dublaj Laboratuvarı — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.dubgrid { display: grid; grid-template-columns: minmax(320px, 1.1fr) minmax(300px, 1fr); gap: 18px; align-items: start; }
@media (max-width: 980px) { .dubgrid { grid-template-columns: 1fr; } }
.vrow { display: flex; gap: 10px; align-items: center; margin: 9px 0; font-size: 13px; color: var(--muted); flex-wrap: wrap; }
.vrow b.val { color: var(--text); font-family: "Cascadia Code", Consolas, monospace; font-size: 12.5px; min-width: 44px; }
.dubline { padding: 7px 12px; border-radius: 9px; font-size: 13.8px; line-height: 1.5; display: flex; gap: 10px; cursor: pointer; }
.dubline:hover { background: var(--surface2); }
.dubline.now { background: rgba(255,0,51,.13); box-shadow: inset 3px 0 0 var(--accent); }
.dubline.now .t { color: var(--accent2); }
.dubline .t { font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; color: var(--muted2); flex-shrink: 0; padding-top: 2px; }
.dubline .x { flex: 1; }
.indicator { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; }
.dot-live { width: 10px; height: 10px; border-radius: 50%; background: var(--ok); animation: lspin2 1s infinite; }
@keyframes lspin2 { 50% { opacity: .35; } }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Dublaj <span>Laboratuvarı</span> <span class="lchip">Lab 5</span></h1>
  <p class="lsub">İstediğin videoya <b>canlı Türkçe dublaj</b> önizlemesi: panelin zaman kodlu transkript + çeviri motorundan
     gelen cümleler, tarayıcının sinir sesleriyle videoyla senkron okunur. Orijinal sesin ses seviyesini kıs, dublaj sesini seç,
     hızını ayarla. Bu, sunucu tarafı boru hattının (transkript → çeviri → TTS) tarayıcıdaki küçük bir provasıdır.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="lnote" style="margin-bottom:14px">
    🗣️ <b>Nasıl çalışır?</b> Transkript (zaman kodlu) → çeviri → her cümle kendi zaman aralığında seslendirilir.
    Sunucu tarafında aynı mimari <b>Edge-TTS</b> (ücretsiz, sinir sesleri: tr-TR-Ahmet, tr-TR-Emel) ya da
    <b>ElevenLabs</b> kalitesinde bir TTS ile çalışır; burada sıfır kurulumla deneyebilmen için tarayıcı sesleri kullanılıyor.
    Ses kalitesi işletim sistemine göre değişir — Windows/Edge'te "Microsoft" sesleri en iyisidir.
  </div>

  <div class="dubgrid">
    <div>
      <div class="pwrap" id="player"></div>
      <div class="lbtnrow" style="margin-top:12px">
        <button class="lbtn accent" id="d-start">🎙️ Dublajı başlat</button>
        <button class="lbtn" id="d-pause" disabled>⏸ Duraklat</button>
        <button class="lbtn danger" id="d-stop" disabled>⏹ Dublajı durdur</button>
        <span class="lchip" id="d-state">hazır</span>
      </div>
      <div class="lcard">
        <div class="lsub-title">Ses ayarları</div>
        <div class="vrow"><span style="min-width:130px">Dublaj sesi</span>
          <select class="lselect" id="v-voice" style="flex:1; min-width:200px"></select>
          <button class="lbtn small" id="v-refresh">↻</button></div>
        <div class="vrow"><span style="min-width:130px">Konuşma hızı</span>
          <input type="range" id="v-rate" min="0.5" max="1.8" step="0.05" value="1" style="flex:1">
          <b class="val" id="v-rate-v">1.00×</b></div>
        <div class="vrow"><span style="min-width:130px">Ses perdesi</span>
          <input type="range" id="v-pitch" min="0.5" max="1.8" step="0.05" value="1" style="flex:1">
          <b class="val" id="v-pitch-v">1.00</b></div>
        <div class="vrow"><span style="min-width:130px">Dublaj ses seviyesi</span>
          <input type="range" id="v-vol" min="0" max="100" value="100" style="flex:1">
          <b class="val" id="v-vol-v">100%</b></div>
        <div class="vrow"><span style="min-width:130px">Orijinal ses</span>
          <input type="range" id="v-orig" min="0" max="100" value="12" style="flex:1">
          <b class="val" id="v-orig-v">12%</b>
          <button class="lbtn small" id="v-mute">🔇 Orijinali kıs</button></div>
        <div class="vrow"><span style="min-width:130px">Senkron kaydırma</span>
          <input type="range" id="v-off" min="-5" max="5" step="0.25" value="0" style="flex:1">
          <b class="val" id="v-off-v">0,00 sn</b></div>
        <label class="vrow" style="cursor:pointer"><input type="checkbox" id="v-autofit" checked style="accent-color:var(--accent)">
          hız otomatik uysun (cümle süresine göre)</label>
        <div class="lbtnrow"><button class="lbtn small" id="v-test">🔊 Ses testi</button>
          <span style="font-size:12px; color:var(--muted2)">Dublaj oynarken cümleler aşağıda vurgulanır — tıklayıp atla.</span></div>
      </div>
    </div>

    <div>
      <div class="lbtnrow" style="margin-bottom:10px">
        <select class="lselect" id="t-lang"></select>
        <select class="lselect" id="t-translate"></select>
        <button class="lbtn small accent" id="t-reload">↻ Metni çek</button>
        <span class="lchip" id="t-info">—</span>
      </div>
      <div class="trlist" id="t-list" style="height: 520px"><div class="lempty">video + transkript bekleniyor…</div></div>
    </div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, videoId, loadTranscript, fillLangSelectors, toast, nav, videoBar,
        makePlayer, store, srtFrom, download } = L;
nav(5);

let VID = "", events = [], player = null, playerReady = false, timer = null;
let dubbing = false, dubPaused = false, curIdx = -1, lastSpoken = -1;
let cfg = store.get("dub5", { rate: 1, pitch: 1, vol: 100, orig: 12, off: 0, autofit: true, voice: "" });

if (!("speechSynthesis" in window)) {
  document.querySelector(".lmain").insertAdjacentHTML("afterbegin",
    `<div class="lwarn">⚠️ Bu tarayıcı SpeechSynthesis desteklemiyor — Chrome/Edge dene.</div>`);
}
const synth = window.speechSynthesis;

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid5", "");
if (savedVid) load(savedVid);

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid5", vid);
  stopDub();
  document.getElementById("t-list").innerHTML = `<div class="skel"><span class="spin"></span> çevrilen transkript çekiliyor…</div>`;
  const langSel = document.getElementById("t-lang");
  const trSel = document.getElementById("t-translate");
  try {
    const d = await loadTranscript(vid, {
      lang: langSel.value || undefined,
      translate: trSel.value || undefined,
    });
    events = d.events;
    document.getElementById("t-info").textContent = `✓ ${events.length} parça · ${d.lang}` +
      (d.translatedTo ? " → " + d.translatedTo : "");
    document.getElementById("t-list").innerHTML = events.map((e, i) =>
      `<div class="dubline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
    document.querySelectorAll(".dubline").forEach(el => el.onclick = () => {
      const e = events[+el.dataset.i];
      if (playerReady) { try { player.seekTo(e.start_ms / 1000, true); player.playVideo(); } catch {} }
    });
  } catch (e) {
    events = [];
    document.getElementById("t-list").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
  }
  if (!player) {
    makePlayer("player", vid, {
      onReady: (p) => {
        playerReady = true;
        try { p.setVolume(cfg.orig); } catch {}
        document.getElementById("v-orig-v").textContent = cfg.orig + "%";
        document.getElementById("v-orig").value = cfg.orig;
        if (timer) clearInterval(timer);
        timer = setInterval(tick, 200);
      },
    }).then(p => { player = p; }).catch(() => {});
  } else {
    try { player.loadVideoById(vid); } catch {}
  }
  fillLangSelectors(vid, langSel, trSel);
}

/* ---------- ses listesi ---------- */
function refreshVoices() {
  const sel = document.getElementById("v-voice");
  const voices = synth ? synth.getVoices() : [];
  if (!voices.length) { sel.innerHTML = `<option value="">ses bulunamadı — tekrar dene</option>`; return; }
  const sorted = voices.slice().sort((a, b) => {
    const at = a.lang.startsWith("tr"), bt = b.lang.startsWith("tr");
    if (at !== bt) return bt - at;
    return a.name.localeCompare(b.name);
  });
  sel.innerHTML = sorted.map(v =>
    `<option value="${esc(v.name)}" ${v.lang.startsWith("tr") ? "style=color:var(--ok)" : ""}>` +
    `${esc(v.name)} — ${esc(v.lang)}${v.localService ? "" : " ☁"}</option>`).join("");
  if (cfg.voice && voices.some(v => v.name === cfg.voice)) sel.value = cfg.voice;
  else { const tr = sorted.find(v => v.lang.startsWith("tr")); if (tr) sel.value = tr.name; }
}
if (synth) { refreshVoices(); synth.onvoiceschanged = refreshVoices; }
document.getElementById("v-refresh").onclick = refreshVoices;

/* ---------- dublaj motoru ---------- */
function pickVoice() {
  const name = document.getElementById("v-voice").value;
  const voices = synth.getVoices();
  return voices.find(v => v.name === name) || voices.find(v => v.lang.startsWith("tr")) || voices[0] || null;
}
function speakEvent(i) {
  if (!synth || i < 0 || !events[i]) return;
  const e = events[i];
  let rate = cfg.rate;
  if (cfg.autofit && e.dur_ms > 800) {
    const estSec = e.text.length / 14.5;            // 1× hızda ~14,5 krk/sn (TR)
    const fit = estSec / (e.dur_ms / 1000);         // hedef: cümle süresine sığdır
    rate = Math.min(1.8, Math.max(0.6, cfg.rate * fit));
  }
  const u = new SpeechSynthesisUtterance(e.text);
  const v = pickVoice();
  if (v) { u.voice = v; u.lang = v.lang; }
  u.rate = rate; u.pitch = cfg.pitch; u.volume = cfg.vol / 100;
  u.onstart = () => setIndicator("konuşuyor", true);
  u.onend = () => setIndicator(dubbing ? "bekliyor" : "hazır", false);
  synth.cancel();
  synth.speak(u);
  lastSpoken = i;
  const el = document.querySelector(`.dubline[data-i="${i}"]`);
  if (el) el.scrollIntoView({ block: "nearest", behavior: "smooth" });
}
function setIndicator(txt, live) {
  const s = document.getElementById("d-state");
  s.innerHTML = live ? `<span class="dot-live"></span> ${esc(txt)}` : esc(txt);
}

function tick() {
  if (!playerReady || !player || !player.getCurrentTime) return;
  const tMs = player.getCurrentTime() * 1000 + cfg.off * 1000;
  let idx = -1;
  for (let i = 0; i < events.length; i++) {
    const e = events[i];
    if (tMs >= e.start_ms - 100 && tMs <= e.start_ms + Math.max(e.dur_ms || 0, 1300) + 350) idx = i;
  }
  if (idx !== curIdx) {
    curIdx = idx;
    document.querySelectorAll(".dubline.now").forEach(x => x.classList.remove("now"));
    const el = document.querySelector(`.dubline[data-i="${idx}"]`);
    if (el) el.classList.add("now");
    if (dubbing && !dubPaused && idx >= 0) speakEvent(idx);
  }
  // video durakladıysa dublaj da duraklar
  if (dubbing && synth) {
    let st = -1; try { st = player.getPlayerState(); } catch {}
    if (st === 2 && !dubPaused) { synth.pause(); dubPaused = true; setIndicator("video durakladı", false); }
    else if (st === 1 && dubPaused) { synth.resume(); dubPaused = false; setIndicator("konuşuyor", true); }
    else if (st === 0 && lastSpoken >= 0) { stopDub(); toast("video bitti — dublaj durdu"); }
  }
}

function startDub() {
  if (!events.length) { toast("önce transkript çek", "err"); return; }
  if (!playerReady) { toast("oynatıcı hazır değil (internet?)", "err"); return; }
  dubbing = true; dubPaused = false;
  document.getElementById("d-start").disabled = true;
  document.getElementById("d-pause").disabled = false;
  document.getElementById("d-stop").disabled = false;
  try { player.playVideo(); } catch {}
  if (curIdx >= 0) speakEvent(curIdx);
  setIndicator("konuşuyor", true);
}
function pauseDub() {
  if (!dubbing) return;
  if (dubPaused) { synth.resume(); dubPaused = false; document.getElementById("d-pause").textContent = "⏸ Duraklat"; setIndicator("konuşuyor", true); }
  else { synth.pause(); dubPaused = true; document.getElementById("d-pause").textContent = "▶ Devam"; setIndicator("durduruldu", false); }
}
function stopDub() {
  dubbing = false; dubPaused = false;
  if (synth) synth.cancel();
  document.getElementById("d-start").disabled = false;
  document.getElementById("d-pause").disabled = true;
  document.getElementById("d-pause").textContent = "⏸ Duraklat";
  document.getElementById("d-stop").disabled = true;
  setIndicator("hazır", false);
}
document.getElementById("d-start").onclick = startDub;
document.getElementById("d-pause").onclick = pauseDub;
document.getElementById("d-stop").onclick = stopDub;

/* ---------- ayar kontrolleri ---------- */
const bind = (id, key, fmt, scale) => {
  const el = document.getElementById(id);
  el.value = cfg[key];
  const out = document.getElementById(id + "-v");
  const upd = () => {
    cfg[key] = +el.value;
    if (out) out.textContent = fmt(cfg[key]);
    store.set("dub5", cfg);
    if (key === "orig" && playerReady) { try { player.setVolume(cfg.orig); } catch {} }
  };
  el.oninput = upd; upd();
};
bind("v-rate", "rate", v => v.toFixed(2) + "×");
bind("v-pitch", "pitch", v => v.toFixed(2));
bind("v-vol", "vol", v => v + "%");
bind("v-orig", "orig", v => v + "%");
bind("v-off", "off", v => (v >= 0 ? "+" : "") + v.toFixed(2).replace(".", ",") + " sn");
document.getElementById("v-autofit").checked = !!cfg.autofit;
document.getElementById("v-autofit").onchange = e => { cfg.autofit = e.target.checked; store.set("dub5", cfg); };
document.getElementById("v-voice").onchange = e => { cfg.voice = e.target.value; store.set("dub5", cfg); };
document.getElementById("v-mute").onclick = () => {
  cfg.orig = cfg.orig > 0 ? 0 : 12;
  const el = document.getElementById("v-orig");
  el.value = cfg.orig; el.oninput({ target: el });
};
document.getElementById("v-test").onclick = () => {
  if (!synth) { toast("bu tarayıcıda ses yok", "err"); return; }
  const u = new SpeechSynthesisUtterance("Merhaba! Ben dublaj sesin. Bu bir senkron testi.");
  const v = pickVoice(); if (v) { u.voice = v; u.lang = v.lang; }
  u.rate = cfg.rate; u.pitch = cfg.pitch; u.volume = cfg.vol / 100;
  synth.cancel(); synth.speak(u);
};
document.getElementById("t-reload").onclick = () => { if (VID) load(VID); };
</script>
</body>
</html>
)asset_lab_5";

/* lab/6.html — 21670 bayt */
static const char *const ASSET_LAB_6 =
    R"asset_lab_6(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>6 · AI Atölyesi — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.toolgrid { display: grid; grid-template-columns: repeat(auto-fill, minmax(430px, 1fr)); gap: 16px; }
.tool {
  background: var(--surface); border: 1px solid var(--border); border-radius: 14px;
  padding: 18px 20px; display: flex; flex-direction: column; gap: 10px;
}
.tool .th { display: flex; align-items: center; gap: 11px; }
.tool .ti {
  width: 40px; height: 40px; border-radius: 11px; flex-shrink: 0;
  background: linear-gradient(135deg, rgba(255,0,51,.22), rgba(255,0,51,.05));
  border: 1px solid rgba(255,0,51,.3); display: flex; align-items: center; justify-content: center; font-size: 19px;
}
.tool .tt { font-weight: 800; font-size: 15px; }
.tool .td { color: var(--muted); font-size: 12.8px; line-height: 1.5; }
.tool .tout {
  background: var(--surface2); border: 1px solid var(--border); border-radius: 10px;
  padding: 12px 14px; font-size: 13.5px; line-height: 1.6; max-height: 340px; overflow: auto; display: none;
}
.tool .tout.show { display: block; }
.tool .trow { display: flex; gap: 8px; }
.sline { display: flex; gap: 10px; padding: 5px 0; }
.sline .st { font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; color: var(--accent2); cursor: pointer; flex-shrink: 0; }
.sline .sx { font-size: 13.5px; }
.qcard { border: 1px solid var(--border); border-radius: 10px; padding: 10px 13px; margin: 7px 0; background: var(--surface); }
.qcard .qq { font-size: 13.8px; margin-bottom: 7px; }
.qcard .qo { display: flex; flex-wrap: wrap; gap: 7px; }
.qcard .qo span {
  padding: 4px 12px; border-radius: 999px; background: var(--surface2); border: 1px solid var(--border2); font-size: 12.5px;
}
.qcard .qo span.ok { border-color: var(--ok); color: var(--ok); }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>AI <span>Atölyesi</span> <span class="lchip">Lab 6</span></h1>
  <p class="lsub">Video transkriptinden <b>6 üretici araç</b> — hepsi panelin verisiyle, tarayıcıda anında çalışır:
     özet, YouTube bölüm listesi (00:00 formatında yapıştır!), anahtar kelimeler, sosyal medya paylaşımları, SEO etiketleri, soru-cevap testi.
     Yani "transkript çekerken aynı anda içerik de üret".</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div id="status" class="lcard"><div class="skel"><span class="spin"></span> video bekleniyor…</div></div>

  <div class="toolgrid" id="tools" hidden>
    <!-- ÖZET -->
    <div class="tool">
      <div class="th"><div class="ti">📝</div><div><div class="tt">Video Özeti</div><div class="td">Anahtar kelime yoğunluğuna göre en önemli cümleler, zaman sırasıyla + atlama linkleri</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="summary">✨ Üret</button>
        <button class="lbtn small" data-dl="summary">⬇ .md</button>
        <button class="lbtn small" data-cp="summary">📋 Kopyala</button></div>
      <div class="tout" id="out-summary"><div class="lempty">üret de…</div></div>
    </div>

    <!-- BÖLÜM -->
    <div class="tool">
      <div class="th"><div class="ti">🧩</div><div><div class="tt">YouTube Bölümleri</div><div class="td">Sessizlik boşlukları + konu kelimelerinden bölüm listesi — video açıklamasına yapıştır, YouTube bölüm çubuğu oluşur</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="chapters">✨ Üret</button>
        <button class="lbtn small" data-dl="chapters">⬇ .txt</button>
        <button class="lbtn small" data-cp="chapters">📋 Kopyala</button></div>
      <div class="tout" id="out-chapters"><div class="lempty">üret de…</div></div>
    </div>

    <!-- ANAHTAR KELİME -->
    <div class="tool">
      <div class="th"><div class="ti">🔑</div><div><div class="tt">Anahtar Kelimeler</div><div class="td">Tekrar sayısına göre kelime ve ikili öbekler + hashtag önerileri</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="keywords">✨ Üret</button>
        <button class="lbtn small" data-cp="keywords">📋 Kopyala</button></div>
      <div class="tout" id="out-keywords"><div class="lempty">üret de…</div></div>
    </div>

    <!-- SOSYAL -->
    <div class="tool">
      <div class="th"><div class="ti">📣</div><div><div class="tt">Sosyal Paylaşım Paketi</div><div class="td">X gönderisi (280 krk), X zinciri, LinkedIn gönderisi, WhatsApp özeti — künye sayılarıyla</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="social">✨ Üret</button>
        <button class="lbtn small" data-dl="social">⬇ .txt</button></div>
      <div class="tout" id="out-social"><div class="lempty">üret de…</div></div>
    </div>

    <!-- SEO -->
    <div class="tool">
      <div class="th"><div class="ti">🏷️</div><div><div class="tt">SEO Etiketleri</div><div class="td">YouTube etiket alanına yapıştırılacak virgüllü liste + başlık önerisi</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="seo">✨ Üret</button>
        <button class="lbtn small" data-cp="seo">📋 Kopyala</button></div>
      <div class="tout" id="out-seo"><div class="lempty">üret de…</div></div>
    </div>

    <!-- QUIZ -->
    <div class="tool">
      <div class="th"><div class="ti">❓</div><div><div class="tt">Soru-Cevap Testi</div><div class="td">Ana cümlelerden boşluk doldurma soruları (3 seçenek) + cevap anahtarı ve zaman linkleri</div></div></div>
      <div class="trow"><button class="lbtn small accent" data-gen="quiz">✨ Üret</button>
        <button class="lbtn small" data-dl="quiz">⬇ .txt</button></div>
      <div class="tout" id="out-quiz"><div class="lempty">üret de…</div></div>
    </div>
  </div>

  <div class="lbtnrow" id="allrow" hidden>
    <button class="lbtn accent" id="gen-all">🚄 Hepsini üret (6/6)</button>
    <button class="lbtn" id="dl-all">⬇ Tümü tek .md dosyası</button>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, fmtN, fmtK, videoId, loadTranscript, loadKunye, srtFrom, download,
        copy, toast, nav, videoBar, store, tokenize, wordFreq, ytLink } = L;
nav(6);

let VID = "", events = [], meta = null, results = {};

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid6", "");
if (savedVid) load(savedVid);
else document.getElementById("status").innerHTML =
  `<div class="lempty">👆 bir video gir — 6 araç birden hazır olacak (örnek: <b>UF8uR6Z6KLc</b>)</div>`;

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid6", vid);
  const st = document.getElementById("status");
  st.innerHTML = `<div class="skel"><span class="spin"></span> transkript + künye çekiliyor…</div>`;
  st.hidden = false;
  document.getElementById("tools").hidden = true;
  document.getElementById("allrow").hidden = true;
  const [trRes, knRes] = await Promise.allSettled([
    loadTranscript(vid, {}),
    loadKunye(vid),
  ]);
  if (trRes.status === "rejected") {
    st.innerHTML = `<div class="lout err">${esc(trRes.reason.message)}</div>`;
    return;
  }
  events = trRes.value.events;
  meta = knRes.status === "fulfilled" ? knRes.value.meta : {};
  const views = meta.views ? ` · ${fmtN(meta.views)} görüntülenme` : "";
  st.innerHTML = `<div class="lchip ok">✓ ${events.length} parça yüklendi</div>
    <div class="lchip blue">${esc((meta.title || trRes.value.title || vid).slice(0, 72))}${views}</div>`;
  document.getElementById("tools").hidden = false;
  document.getElementById("allrow").hidden = false;
  toast("6 araç hazır — hepsini birden de üretebilirsin", "ok");
}

/* ------------------------------------------------ ortak hesaplar */
function kwStats() {
  const tokens = events.flatMap(e => tokenize(e.text));
  const freq = wordFreq(tokens, 3);
  const bigrams = new Map();
  for (const e of events) {
    const ws = tokenize(e.text);
    for (let i = 0; i < ws.length - 1; i++) {
      const bg = ws[i] + " " + ws[i + 1];
      if (ws[i].length < 3 || ws[i + 1].length < 3) continue;
      bigrams.set(bg, (bigrams.get(bg) || 0) + 1);
    }
  }
  return { tokens, freq, bigrams: [...bigrams.entries()].filter(x => x[1] >= 3).sort((a, b) => b[1] - a[1]) };
}

/* ------------------------------------------------ 1) ÖZET */
function genSummary() {
  const { freq } = kwStats();
  const maxF = Math.max(1, ...freq.values());
  const scored = events.map((e, i) => {
    const ws = tokenize(e.text);
    if (!ws.length) return { i, s: 0 };
    let s = 0;
    for (const w of ws) s += (freq.get(w) || 0) / maxF;
    s /= Math.sqrt(ws.length);
    if (e.text.length < 40 || e.text.length > 320) s *= 0.55;   // aşırı kısa/uzun cümle
    if (i < events.length * 0.12) s *= 1.18;                      // açılış bonusu
    return { i, s };
  }).sort((a, b) => b.s - a.s).slice(0, Math.min(7, Math.max(3, Math.round(events.length / 25))));
  const picked = scored.map(x => x.i).sort((a, b) => a - b);
  results.summary = picked.map(i => {
    const e = events[i];
    return { t: fmtClock(e.start_ms), sec: Math.round(e.start_ms / 1000), text: e.text };
  });
  document.getElementById("out-summary").classList.add("show");
  document.getElementById("out-summary").innerHTML =
    `<div style="color:var(--muted); font-size:12px; margin-bottom:6px">${results.summary.length} cümle seçildi — zaman damgasına tıkla: video linki kopyalanır</div>` +
    results.summary.map(s => `<div class="sline"><span class="st" data-t="${s.sec}">${s.t}</span><span class="sx">${esc(s.text)}</span></div>`).join("");
  bindTimes("#out-summary");
}
function bindTimes(sel) {
  document.querySelectorAll(sel + " .st").forEach(el => el.onclick = () => copy(ytLink(VID, +el.dataset.t)));
}

/* ------------------------------------------------ 2) BÖLÜMLER */
function genChapters() {
  const gaps = [];   // 8 sn üstü boşluklar = bölüm sınırı
  for (let i = 1; i < events.length; i++) {
    const prevEnd = events[i - 1].start_ms + (events[i - 1].dur_ms || 0);
    if (events[i].start_ms - prevEnd > 8000) gaps.push(i);
  }
  // en az 3 bölge olsun; yoksa eşit dilim (max ~6 dk)
  let bounds = [0];
  const total = events.length ? events[events.length - 1].start_ms + 4000 : 0;
  if (gaps.length >= 2) bounds = [0, ...gaps];
  else {
    const n = Math.max(2, Math.min(6, Math.ceil(total / 360000)));
    for (let k = 1; k < n; k++) {
      const t = total * k / n;
      let bi = events.findIndex(e => e.start_ms > t);
      if (bi < 0) bi = events.length - 1;
      bounds.push(bi);
    }
  }
  bounds = [...new Set(bounds)].sort((a, b) => a - b);
  const chs = [];
  for (let b = 0; b < bounds.length; b++) {
    const i0 = bounds[b], i1 = b + 1 < bounds.length ? bounds[b + 1] : events.length;
    const seg = events.slice(i0, Math.min(i1, i0 + 8));
    const f = wordFreq(seg.flatMap(e => tokenize(e.text)), 4);
    const top = [...f.entries()].sort((x, y) => y[1] - x[1]).slice(0, 2).map(x => x[0]);
    let name = top.join(" · ");
    if (!name) name = seg[0] ? seg[0].text.split(/[.,!?]/)[0].slice(0, 40) : "bölüm";
    name = name[0].toLocaleUpperCase("tr-TR") + name.slice(1);
    chs.push({ ms: events[i0].start_ms, name });
  }
  if (chs.length && chs[0].ms > 0) chs.unshift({ ms: 0, name: "Giriş" });  // YouTube 0:00 ister
  results.chapters = chs;
  document.getElementById("out-chapters").classList.add("show");
  document.getElementById("out-chapters").innerHTML =
    `<div style="color:var(--muted); font-size:12px; margin-bottom:6px">video açıklamasına yapıştır → YouTube bölüm çubuğu oluşur</div>` +
    `<pre class="mono" style="margin:0; white-space:pre-wrap; font-size:13px">` +
    esc(chs.map(c => `${ytChapterTs(c.ms)} ${c.name}`).join("\n")) + `</pre>`;
}
// YouTube bölüm biçimi: 0:00 · 0:11 · 11:23 · 1:02:03 (ilk satır MUTLAKA 0:00)
function ytChapterTs(ms) {
  const s = Math.max(0, Math.floor(ms / 1000));
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = s % 60;
  if (h) return `${h}:${String(m).padStart(2, "0")}:${String(x).padStart(2, "0")}`;
  return `${m}:${String(x).padStart(2, "0")}`;
}

/* ------------------------------------------------ 3) ANAHTAR KELİMELER */
function genKeywords() {
  const { freq, bigrams } = kwStats();
  const top = [...freq.entries()].sort((a, b) => b[1] - a[1]).slice(0, 24);
  const tags = top.slice(0, 18).map(x => x[0]);
  const tagsB = bigrams.slice(0, 8).map(x => x[0]);
  results.keywords = { top, bigrams: tagsB, tags: [...tags, ...tagsB],
    hashtags: tags.slice(0, 10).map(w => "#" + w.replace(/[^a-zA-Z0-9çğıöşüÇĞİÖŞü]/g, "")) };
  document.getElementById("out-keywords").classList.add("show");
  document.getElementById("out-keywords").innerHTML =
    `<div style="margin-bottom:10px">` + top.map(([w, c]) =>
      `<span class="kw"><b>${esc(w)}</b><i>${c}</i></span>`).join("") + `</div>` +
    `<div style="color:var(--muted); font-size:12.5px; margin:8px 0 4px">ikili öbekler</div>` +
    (tagsB.length ? tagsB.map(b => `<span class="kw"><b>${esc(b)}</b></span>`).join("") : "—") +
    `<div style="color:var(--muted); font-size:12.5px; margin:10px 0 4px">hashtag</div>` +
    results.keywords.hashtags.map(h => `<span class="kw"><b>${esc(h)}</b></span>`).join("");
}

/* ------------------------------------------------ 4) SOSYAL */
function genSocial() {
  if (!results.summary) genSummary();
  const title = meta.title || (events[0] ? events[0].text.slice(0, 80) : "video");
  const ch = (meta.channel && meta.channel.name) || "?";
  const views = meta.views, likes = meta.likes;
  const dur = events.length ? fmtClock(events[events.length - 1].start_ms + 3000) : "--:--";
  const s1 = results.summary[0], s2 = results.summary[1] || results.summary[0];
  const link = ytLink(VID, 0);
  const k = fmtK(views), lk = fmtK(likes);
  const parts = [];
  parts.push(["X GÖNDERİSİ (≤280 krk)",
    `${title.slice(0, 120)}\n\n▶ ${link}\n${s1 ? `“${s1.text.slice(0, 90)}…”` : ""}` +
    (likes ? `\n👍 ${lk} beğeni` : "")]);
  parts.push(["X ZİNCİRİ (3 gönderi)",
    `1/ ${title.slice(0, 90)} — ${ch} kanalından\n\n${link}\n\n` +
    `2/ ${s1 ? "“" + s1.text.slice(0, 200) + "”" : ""}\n(${s1 ? fmtClock(s1.sec * 1000) : ""})\n\n` +
    `3/ ${s2 ? "“" + s2.text.slice(0, 200) + "”" : ""}\nDetaylar videoda ▶ ${link}`]);
  parts.push(["LINKEDIN",
    `${title}\n\n${ch} kanalında ${dur} uzunluğunda${views ? ` ${k} görüntülenme alan` : ""} bir video.\n\n` +
    (s1 ? `Videodan çıkan ana mesaj: “${s1.text.slice(0, 180)}”\n\n` : "") +
    `Sizin takeaway'iniz ne olurdu?\n\n▶ ${link}`]);
  parts.push(["WHATSAPP ÖZETİ",
    `🎬 *${title.slice(0, 90)}*\n${ch}${views ? " · " + k + " 👁" : ""}${likes ? " · " + lk + " 👍" : ""}\n\n` +
    (results.summary || []).slice(0, 3).map(s => `• ${s.text.slice(0, 120)}`).join("\n") +
    `\n\n▶ ${link}`]);
  results.social = parts.map(p => p.join("\n")).join("\n\n" + "─".repeat(46) + "\n\n");
  document.getElementById("out-social").classList.add("show");
  document.getElementById("out-social").innerHTML =
    parts.map(([h, b]) => `<div style="margin-bottom:12px"><div class="lsub-title" style="margin:0 0 6px">${esc(h)}</div>` +
    `<pre class="mono" style="margin:0; white-space:pre-wrap; font-size:12.5px; color:#d6d6d6">${esc(b)}</pre></div>`).join("");
}

/* ------------------------------------------------ 5) SEO */
function genSeo() {
  if (!results.keywords) genKeywords();
  const tWords = tokenize((meta.title || "")).filter(w => !L.STOPWORDS.has(w)).slice(0, 6);
  const tags = [...new Set([...tWords, ...results.keywords.tags, ...results.keywords.tags.slice(0, 6)])]
    .slice(0, 22).join(", ");
  const baseTitle = meta.title || (events[0] ? events[0].text.slice(0, 70) : "Video");
  results.seo = { tags, titles: [
    baseTitle.slice(0, 96),
    (baseTitle.slice(0, 76) + " | Tam Rehber").slice(0, 96),
    (baseTitle.slice(0, 68) + " — " + (results.keywords.tags[0] || "inceleme") + " 2026").slice(0, 96),
  ] };
  document.getElementById("out-seo").classList.add("show");
  document.getElementById("out-seo").innerHTML =
    `<div class="lsub-title" style="margin:0 0 6px">etiketler (kopyala → YouTube etiket alanı)</div>` +
    `<div class="lout mono" style="max-height:110px">${esc(tags)}</div>` +
    `<div class="lsub-title" style="margin:14px 0 6px">başlık önerileri</div>` +
    results.seo.titles.map((t, i) => `<div style="font-size:13.5px; margin:4px 0">${i + 1}. ${esc(t)} <i style="color:var(--muted2)">(${t.length} krk)</i></div>`).join("");
}

/* ------------------------------------------------ 6) QUIZ */
function genQuiz() {
  if (!results.keywords) genKeywords();
  const pool = results.keywords.tags.filter(w => w.length >= 4);
  const cands = events
    .map((e, i) => ({ e, i }))
    .filter(x => x.e.text.length > 60 && x.e.text.length < 260 &&
      pool.some(w => new RegExp("\\b" + w.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\b", "i").test(x.e.text)))
    .sort((a, b) => b.e.text.length - a.e.text.length);
  const chosen = [];
  const usedIdx = new Set();
  for (const c of cands) {
    if (chosen.length >= 6) break;
    if (usedIdx.has(c.i)) continue;
    const w = pool.find(w => new RegExp("\\b" + w.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\b", "i").test(c.e.text));
    if (!w) continue;
    const distract = pool.filter(x => x !== w && !c.e.text.toLowerCase().includes(x)).slice(0, 12);
    if (distract.length < 2) continue;
    const opts = [w, distract[Math.floor(Math.random() * distract.length)],
      distract[Math.floor(Math.random() * distract.length)]].filter((v, idx, arr) => arr.indexOf(v) === idx);
    if (opts.length < 3) continue;
    chosen.push({ text: c.e.text.replace(new RegExp("\\b" + w.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "\\b", "i"), "______"),
      answer: w, opts: opts.sort(() => Math.random() - 0.5), t: Math.round(c.e.start_ms / 1000) });
    usedIdx.add(c.i);
  }
  results.quiz = chosen;
  document.getElementById("out-quiz").classList.add("show");
  document.getElementById("out-quiz").innerHTML = chosen.length ? chosen.map((q, i) =>
    `<div class="qcard"><div class="qq">${i + 1}. ${esc(q.text)} <span class="st mono" data-t="${q.t}" style="color:var(--accent2); cursor:pointer; font-size:11.5px">(${fmtClock(q.t * 1000)})</span></div>` +
    `<div class="qo">${q.opts.map(o => `<span class="${o === q.answer ? "ok" : ""}">${esc(o)}</span>`).join("")}</div></div>`).join("") +
    `<div style="color:var(--muted); font-size:12px; margin-top:6px">yeşil = doğru cevap</div>`
    : `<div class="lempty">bu video için uygun cümle bulunamadı</div>`;
  bindTimes("#out-quiz");
}

/* ------------------------------------------------ üretici/kopyalayıcı bağla */
const GENS = { summary: genSummary, chapters: genChapters, keywords: genKeywords,
               social: genSocial, seo: genSeo, quiz: genQuiz };
document.querySelectorAll("[data-gen]").forEach(b => b.onclick = () => {
  if (!events.length) { toast("önce video yükle", "err"); return; }
  GENS[b.dataset.gen]();
});
document.querySelectorAll("[data-cp]").forEach(b => b.onclick = () => {
  const k = b.dataset.cp;
  if (!results[k]) { toast("önce üret", "err"); return; }
  if (k === "keywords") copy(results.keywords.tags.join(", "));
  else if (k === "seo") copy(results.seo.tags);
  else if (k === "summary") copy(results.summary.map(s => `[${s.t}] ${s.text}`).join("\n"));
  else copy(String(results[k]));
});
document.querySelectorAll("[data-dl]").forEach(b => b.onclick = () => {
  const k = b.dataset.dl;
  if (!results[k]) { toast("önce üret", "err"); return; }
  let txt = "";
  if (k === "chapters") txt = results.chapters.map(c => `${fmtClock(c.ms)} ${c.name}`).join("\n");
  else if (k === "summary") txt = results.summary.map(s => `[${s.t}] ${s.text}`).join("\n");
  else txt = String(results[k]);
  download(`${VID}_${k}.txt`, txt);
});
document.getElementById("gen-all").onclick = () => Object.values(GENS).forEach(fn => fn());
document.getElementById("dl-all").onclick = () => {
  if (!Object.keys(results).length) { toast("önce 'hepsini üret' yap", "err"); return; }
  const md = [`# ${(meta.title || VID)}`, "", `- Video: ${ytLink(VID, 0)}`,
    `- Kanal: ${(meta.channel || {}).name || "?"}`, "", "## Özet", "",
    (results.summary || []).map(s => `- **[${s.t}]** ${s.text}`).join("\n"), "",
    "## Bölümler", "", (results.chapters || []).map(c => `- ${fmtClock(c.ms)} ${c.name}`).join("\n"), "",
    "## Anahtar kelimeler", "", (results.keywords ? results.keywords.tags.join(", ") : "—"), "",
    "## SEO etiketleri", "", (results.seo ? results.seo.tags : "—"), "",
    "## Sosyal paket", "", "```", (results.social || "—"), "```", "",
    "## Quiz", "", (results.quiz || []).map((q, i) =>
      `${i + 1}. ${q.text}\n   Seçenekler: ${q.opts.join(" / ")}  → Cevap: ${q.answer} (${fmtClock(q.t * 1000)})`).join("\n"), ""].join("\n");
  download(`${VID}_ai_atolyesi.md`, md, "text/markdown");
};
</script>
</body>
</html>
)asset_lab_6";

/* lab/7.html — 19481 bayt */
static const char *const ASSET_LAB_7 =
    R"asset_lab_7(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>7 · Yorum Zekası — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.jobbar { display: flex; gap: 12px; align-items: center; flex-wrap: wrap; }
.jobbar .jobtitle { font-weight: 700; font-size: 14.5px; }
.wcloud { line-height: 2.3; text-align: center; }
.wcloud .w { cursor: pointer; margin: 2px; transition: color .15s; }
.wcloud .w:hover { color: var(--accent2); }
.cfilter { display: flex; gap: 8px; flex-wrap: wrap; align-items: center; margin-bottom: 10px; }
.clist { display: flex; flex-direction: column; gap: 8px; max-height: 640px; overflow: auto; padding-right: 4px; }
.rankrow { display: flex; gap: 10px; align-items: center; padding: 6px 8px; border-radius: 9px; cursor: pointer; }
.rankrow:hover { background: var(--surface2); }
.rankrow .ri { font-size: 11px; color: var(--muted2); width: 18px; font-weight: 800; }
.rankrow .rn { flex: 1; font-size: 13px; min-width: 0; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.rankrow .rv { color: var(--muted); font-size: 12px; white-space: nowrap; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Yorum <span>Zekası</span> <span class="lchip">Lab 7</span></h1>
  <p class="lsub">Panelin gerçek yorum motoruyla (duraklat/durdur/kaldığı yerden devam) yorumları çeker,
     <b>akarken aynı anda</b> analiz eder: duygu analizi (TR+EN sözlük), en beğenilenler, en aktif yorumcular,
     kelime bulutu, soru/link/uzun yorum filtreleri, CSV dışa aktarma.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="lcard">
    <div class="lsub-title">Yorum çekme ayarları</div>
    <div class="jobbar">
      <select class="lselect" id="j-sort" title="sıralama">
        <option value="newest">en yeni</option><option value="top">en popüler</option><option value="both">ikisi</option>
      </select>
      <input class="linput" id="j-max" type="number" value="3000" min="10" style="width:120px" title="hedef yorum sayısı">
      <input class="linput" id="j-threads" type="number" value="8" min="1" max="64" style="width:80px" title="zincir">
      <input class="linput" id="j-replies" type="number" value="0" min="0" style="width:80px" title="her üst yorumun yanıtları (0=çekme)">
      <button class="lbtn accent big" id="j-start">💬 Yorumları çekmeyi başlat</button>
      <button class="lbtn" id="j-pause" hidden>⏸ Duraklat</button>
      <button class="lbtn danger" id="j-stop" hidden>⏹ Durdur</button>
      <button class="lbtn" id="j-resume" hidden>▶ Kaldığı yerden devam</button>
    </div>
    <div id="j-progwrap" hidden style="margin-top:12px">
      <div class="jobbar" style="margin-bottom:8px">
        <span class="lchip blue" id="j-state">çalışıyor</span>
        <span class="lchip" id="j-count">0 yorum</span>
        <span class="lchip" id="j-speed">0/sn</span>
        <span style="flex:1"></span>
        <a class="lbtn small" id="j-jsonl">⬇ JSONL</a>
      </div>
      <div class="progress" style="height:8px; background:var(--surface3); border-radius:999px; overflow:hidden">
        <div id="j-bar" style="height:100%; width:0%; background:linear-gradient(90deg,var(--accent),#ff5e3a); transition:width .3s"></div>
      </div>
      <div style="font-size:12px; color:var(--muted2); margin-top:6px" id="j-status">başlatılıyor…</div>
    </div>
  </div>

  <div class="lgrid g2" id="dash" hidden>
    <div class="lcard">
      <div class="lsub-title">Duygu analizi</div>
      <div style="display:flex; gap:26px; align-items:center; flex-wrap:wrap">
        <div class="pie" id="pie">
          <div class="hole"><b id="pie-total">0</b><span>yorum</span></div>
        </div>
        <div class="legend">
          <div class="li"><span class="sw" style="background:var(--ok)"></span> pozitif <b id="lg-pos">0</b></div>
          <div class="li"><span class="sw" style="background:var(--err)"></span> negatif <b id="lg-neg">0</b></div>
          <div class="li"><span class="sw" style="background:var(--surface3)"></span> nötr <b id="lg-neu">0</b></div>
          <div class="li" style="color:var(--muted2); font-size:12.5px">skor = sözlük + emoji (TR/EN)</div>
        </div>
      </div>
    </div>
    <div class="lcard">
      <div class="lsub-title">En beğenilen yorumlar</div>
      <div id="top-likes"><div class="lempty">—</div></div>
    </div>
  </div>

  <div class="lgrid g2" id="dash2" hidden>
    <div class="lcard">
      <div class="lsub-title">En aktif yorumcular</div>
      <div id="top-authors"><div class="lempty">—</div></div>
    </div>
    <div class="lcard">
      <div class="lsub-title">Kelime bulutu (durak sözcükler ayıklanmış)</div>
      <div class="wcloud" id="wcloud"><div class="lempty">—</div></div>
    </div>
  </div>

  <div class="lcard" id="listcard" hidden>
    <div class="lsub-title">Yorum akışı</div>
    <div class="cfilter">
      <input class="linput" id="f-q" placeholder="🔍 yorumlarda ara…" style="flex:1; min-width:200px">
      <div class="lseg" id="f-sent">
        <button data-s="all" class="on">hepsi</button><button data-s="pos">😎 pozitif</button>
        <button data-s="neu">😐 nötr</button><button data-s="neg">😠 negatif</button>
      </div>
      <button class="lbtn small on" id="f-qonly">❓ sadece sorular</button>
      <button class="lbtn small" id="f-links" title="link içerenler">🔗 linkliler</button>
      <span class="lchip" id="f-count">0 gösteriliyor</span>
      <div style="flex:1"></div>
      <button class="lbtn small" id="f-csv">⬇ CSV</button>
      <button class="lbtn small" id="f-copy">📋 Tümünü kopyala</button>
    </div>
    <div class="clist" id="clist"><div class="lempty">yorum bekleniyor…</div></div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtN, fmtK, videoId, toast, nav, videoBar, store, debounce,
        startJob, jobStatus, jobControl, tokenize, wordFreq } = L;
nav(7);

let VID = "", jobId = "", since = 0, comments = [], timer = null, jobMeta = null;
let fSent = "all", fQOnly = false, fLinks = false;

videoBar(document.getElementById("vbar"), { onGo: (raw) => {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid7", vid);
}});

/* ---------------------------------------------------------- duygu sözlüğü */
const POS = new Set(("harika müthiş süper güzel iyi harikaydı bayıldım sevdim beğendim efsane kral bravo tebrikler " +
  "teşekkür sağol sağolsun emeğinize emeği helal başarılı kaliteli mükemmel perfect etkileyici ilham verici " +
  "keyif aldım zevkle izledim favori sevdim mutlu oldum muhteşem fevkalade profesyonel şahane dolu dolu " +
  "devam kesinlikle tavsiye abone oldum beğendim aydınlatıcı açıklayıcı net anlaşılır faydalı " +
  "great good awesome amazing love loved best perfect excellent beautiful nice thanks thank helpful " +
  "legend goat fire cool brilliant wonderful clear informative subscribe liked").split(/\s+/));
const NEG = new Set(("kötü berbat rezalet sıkıcı yanlış saçma berbat hata bozuk yetersiz üzücü berbatımı " +
  "sevmedim beğenmedim hayal kırıklığı beklemediğim zaman kaybı berbat ötesi sıkıcıydı cahilce " +
  "kopya çalıntı boşa gereksiz aptalca iğrenç facia fiyasko başarısız yalan yanlış bilgi uydurma " +
  "clickbait tık tuzağı başlık tuzağı reklam dolu yavaş berbat ses kalitesi kötü görüntü kötü " +
  "bad worst terrible awful boring wrong hate dislike stupid waste trash garbage poor lie " +
  "clickbait disappointing useless annoying").split(/\s+/));
const NEGATORS = new Set("değil değil asla hiç yok yalnız ama fakat ancak".split(" "));
const EMOJI_POS = /[\u{1F600}-\u{1F64F}\u2764\u{1F495}-\u{1F49F}\u{1F389}\u{1F44F}\u{1F64C}\u{1F525}\u{1F44D}\u2B50\u{1F31F}]/gu;
const EMOJI_NEG = /[\u{1F621}\u{1F620}\u{1F44E}\u{1F4A9}\u{1F616}\u{1F625}\u{1F62D}\u{1F624}]/gu;

function sentiment(text) {
  let score = 0;
  const toks = tokenize(text);
  for (let i = 0; i < toks.length; i++) {
    const w = toks[i];
    let v = 0;
    if (POS.has(w)) v = 1; else if (NEG.has(w)) v = -1;
    if (v !== 0) {
      for (let k = Math.max(0, i - 3); k < i; k++) if (NEGATORS.has(toks[k])) v = -v;
      score += v;
    }
  }
  const p = (text.match(EMOJI_POS) || []).length;
  const n = (text.match(EMOJI_NEG) || []).length;
  score += Math.min(3, p) - Math.min(3, n);
  return score > 0 ? "pos" : score < 0 ? "neg" : "neu";
}

/* ---------------------------------------------------------- beğeni ayrıştırıcı */
function parseLikes(s) {
  let t = String(s == null ? "" : s).replace(/[\s\u00a0]/g, "");
  const m = t.match(/^([\d.,]+)(B|K|Mn|Mr|M)?$/i);
  if (!m) return 0;
  let n = m[1]; const suf = (m[2] || "").toLowerCase();
  let num;
  if (n.includes(",") && n.includes(".")) {
    const last = Math.max(n.lastIndexOf(","), n.lastIndexOf("."));
    num = parseFloat(n.slice(0, last).replace(/[.,]/g, "") + "." + n.slice(last + 1));
  } else if (n.includes(",")) {
    const p = n.split(",");
    num = (p.length > 1 && p[1].length === 3 && !suf) ? parseInt(p.join(""), 10) : parseFloat(n.replace(/,/g, "."));
  } else if (n.includes(".")) {
    const p = n.split(".");
    num = (p.length > 1 && p[1].length === 3 && !suf) ? parseInt(p.join(""), 10) : parseFloat(n);
  } else num = parseInt(n, 10);
  if (!isFinite(num)) return 0;
  if (suf === "b" || suf === "k") num *= 1e3;
  else if (suf === "mn" || suf === "m" || suf === "mr") num *= 1e6;
  return Math.round(num) || 0;
}

/* ---------------------------------------------------------- iş başlat */
document.getElementById("j-start").onclick = async () => {
  if (!VID) { toast("önce video gir", "err"); return; }
  const p = {
    type: "comments", videos: [VID],
    sort: document.getElementById("j-sort").value,
    max: parseInt(document.getElementById("j-max").value) || 3000,
    threads: parseInt(document.getElementById("j-threads").value) || 8,
    replies: parseInt(document.getElementById("j-replies").value) || 0,
  };
  const r = await startJob(p);
  if (!r.ok) { toast("başlatılamadı: " + (r.error || "?"), "err"); return; }
  jobId = r.id; since = 0; comments = []; jobMeta = null;
  document.getElementById("j-jsonl").href = "/api/job/file?id=" + encodeURIComponent(jobId) + "&kind=jsonl";
  showProgress(true);
  toast("yorum çekme başladı — analiz akarken güncellenir", "ok");
  if (timer) clearInterval(timer);
  poll(); timer = setInterval(poll, 1200);
};

async function poll() {
  if (!jobId) return;
  let r;
  try { r = await jobStatus(jobId, since); } catch { return; }
  if (!r.ok) { stopPoll(); document.getElementById("j-status").textContent = "iş bulunamadı"; return; }
  jobMeta = r.meta;
  if (r.lines && r.lines.trim()) {
    for (const line of r.lines.split("\n")) {
      if (!line.trim()) continue;
      try { comments.push(JSON.parse(line)); } catch {}
    }
    since += r.tail.returned;
    renderAll();
  }
  const m = r.meta, c = m.counters || {};
  document.getElementById("j-count").textContent = fmtN(c.total || comments.length) + " yorum";
  document.getElementById("j-speed").textContent = (c.per_sec || 0) + "/sn";
  document.getElementById("j-status").textContent = m.status_text || "";
  document.getElementById("j-bar").style.width =
    (c.target ? Math.min(100, c.total / c.target * 100) : Math.min(100, c.total / 30)) + "%";
  setJobButtons(m.state);
  if (m.state !== "running" && m.state !== "paused") { stopPoll(); document.getElementById("j-bar").style.width = "100%"; }
}
function stopPoll() { if (timer) clearInterval(timer); timer = null; }
function setJobButtons(state) {
  const running = state === "running", paused = state === "paused";
  document.getElementById("j-pause").hidden = !running;
  document.getElementById("j-stop").hidden = !running && !paused;
  document.getElementById("j-resume").hidden = state !== "stopped";
  const el = document.getElementById("j-state");
  el.textContent = { running: "çalışıyor", paused: "duraklatıldı", done: "tamamlandı", stopped: "durduruldu", error: "hata" }[state] || state;
  el.className = "lchip " + (state === "running" ? "blue" : state === "done" ? "ok" : state === "error" ? "err" : "warm");
}
function showProgress(on) {
  document.getElementById("j-progwrap").hidden = !on;
  document.getElementById("dash").hidden = !on;
  document.getElementById("dash2").hidden = !on;
  document.getElementById("listcard").hidden = !on;
}
document.getElementById("j-pause").onclick = async () => { await jobControl(jobId, "pause"); poll(); };
document.getElementById("j-stop").onclick = async () => { await jobControl(jobId, "stop"); poll(); };
document.getElementById("j-resume").onclick = async () => {
  const r = await startJob({ type: "comments", videos: [VID], resume_from: jobId,
    sort: document.getElementById("j-sort").value });
  if (!r.ok) { toast("devam edilemedi: " + (r.error || "?"), "err"); return; }
  jobId = r.id; stopPoll(); poll(); timer = setInterval(poll, 1200);
  toast("kaldığı yerden devam ediliyor", "ok");
};

/* ---------------------------------------------------------- analiz + render */
const renderAll = debounce(renderNow, 700);
function renderNow() {
  if (!comments.length) return;
  // duygu
  const counts = { pos: 0, neg: 0, neu: 0 };
  for (const c of comments) { c._sent = sentiment(c.text); counts[c._sent]++; }
  const total = comments.length;
  const pct = k => (counts[k] / total * 100);
  document.getElementById("pie").style.background =
    `conic-gradient(var(--ok) 0 ${pct("pos")}%, var(--err) ${pct("pos")}% ${pct("pos") + pct("neg")}%, var(--surface3) ${pct("pos") + pct("neg")}% 100%)`;
  document.getElementById("pie-total").textContent = fmtN(total);
  document.getElementById("lg-pos").textContent = fmtN(counts.pos);
  document.getElementById("lg-neg").textContent = fmtN(counts.neg);
  document.getElementById("lg-neu").textContent = fmtN(counts.neu);

  // en beğenilenler
  const top = comments.slice().sort((a, b) => parseLikes(b.likes) - parseLikes(a.likes)).slice(0, 8);
  document.getElementById("top-likes").innerHTML = top.map((c, i) =>
    `<div class="rankrow" data-i="c${comments.indexOf(c)}"><span class="ri">${i + 1}</span>
     <span class="rn">${esc(c.text.slice(0, 90))}…</span><span class="rv">👍 ${esc(c.likes)} · ${esc(c.author)}</span></div>`).join("");
  bindRank("#top-likes");

  // en aktif yorumcular
  const authors = new Map();
  for (const c of comments) {
    const a = authors.get(c.author) || { n: 0, likes: 0 };
    a.n++; a.likes += parseLikes(c.likes);
    authors.set(c.author, a);
  }
  const topA = [...authors.entries()].sort((x, y) => y[1].n - x[1].n || y[1].likes - x[1].likes).slice(0, 8);
  document.getElementById("top-authors").innerHTML = topA.map(([name, a], i) =>
    `<div class="rankrow"><span class="ri">${i + 1}</span><span class="rn">${esc(name)}</span>
     <span class="rv">${a.n} yorum · 👍 ${fmtN(a.likes)}</span></div>`).join("");

  // kelime bulutu
  const freq = wordFreq(comments.flatMap(c => tokenize(c.text)), 3);
  const topW = [...freq.entries()].sort((a, b) => b[1] - a[1]).slice(0, 42);
  const maxF = topW.length ? topW[0][1] : 1;
  document.getElementById("wcloud").innerHTML = topW.map(([w, f]) =>
    `<span class="w" data-w="${esc(w)}" style="font-size:${(11 + (f / maxF) * 15).toFixed(1)}px; opacity:${(0.55 + (f / maxF) * 0.45).toFixed(2)}">${esc(w)}</span>`).join(" ");
  document.querySelectorAll("#wcloud .w").forEach(el => el.onclick = () => {
    document.getElementById("f-q").value = el.dataset.w;
    renderList();
  });

  renderList();
}
function bindRank(sel) {
  document.querySelectorAll(sel + " .rankrow").forEach(el => el.onclick = () => {
    const i = +el.dataset.i.slice(1);
    const node = document.querySelector(`#clist .cmt[data-c="${i}"]`);
    if (node) node.scrollIntoView({ behavior: "smooth", block: "center" });
  });
}

function renderList() {
  const q = document.getElementById("f-q").value.toLocaleLowerCase("tr-TR");
  const box = document.getElementById("clist");
  const view = [];
  for (let i = 0; i < comments.length; i++) {
    const c = comments[i];
    if (q && !String(c.text).toLocaleLowerCase("tr-TR").includes(q)) continue;
    if (fSent !== "all" && c._sent !== fSent) continue;
    if (fQOnly && !c.text.includes("?")) continue;
    if (fLinks && !/https?:\/\//.test(c.text)) continue;
    view.push(i);
    if (view.length >= 300) break;
  }
  document.getElementById("f-count").textContent = `${view.length} / ${fmtN(comments.length)} gösteriliyor`;
  box.innerHTML = view.map(i => {
    const c = comments[i];
    const tag = { pos: ["pos", "😎 pozitif"], neg: ["neg", "😠 negatif"], neu: ["neu", "😐 nötr"] }[c._sent || "neu"];
    return `<div class="cmt" data-c="${i}">
      <img class="cav" src="${esc(c.author_avatar || "")}" onerror="this.style.visibility='hidden'">
      <div class="cbody">
        <div class="chead"><span class="cauthor">${esc(c.author || "?")}</span>
          ${c.verified ? '<span class="tagmini pos">✓</span>' : ""}
          ${c.parent ? '<span class="tagmini neu">yanıt</span>' : ""}
          <span class="cdate">${esc(c.published || "")}</span>
          <span class="tagmini ${tag[0]}">${tag[1]}</span></div>
        <div class="ctext">${esc(c.text)}</div>
        <div class="cfoot"><span>👍 ${esc(c.likes || "0")}</span>
          ${c.replies ? `<span>💬 ${esc(c.replies)}</span>` : ""}
          <a href="https://www.youtube.com/watch?v=${esc(c.video)}" target="_blank" rel="noopener">↗ video</a></div>
      </div></div>`;
  }).join("") || `<div class="lempty">filtreye uyan yorum yok</div>`;
}

document.getElementById("f-q").addEventListener("input", debounce(renderList, 150));
document.querySelectorAll("#f-sent button").forEach(b => b.onclick = () => {
  fSent = b.dataset.s;
  document.querySelectorAll("#f-sent button").forEach(x => x.classList.toggle("on", x === b));
  renderList();
});
document.getElementById("f-qonly").onclick = (e) => {
  fQOnly = !fQOnly; e.currentTarget.classList.toggle("on", fQOnly); renderList();
};
document.getElementById("f-links").onclick = (e) => {
  fLinks = !fLinks; e.currentTarget.classList.toggle("on", fLinks); renderList();
};

/* CSV */
document.getElementById("f-csv").onclick = () => {
  if (!comments.length) { toast("yorum yok", "err"); return; }
  const q = document.getElementById("f-q").value;
  const rows = [["yazar", "metin", "begeni", "tarih", "duygu"].join(";")].concat(
    comments.map(c => [c.author || "", '"' + String(c.text || "").replace(/"/g, '""') + '"',
      parseLikes(c.likes), c.published || "", c._sent].join(";")));
  download(`${VID || "yorumlar"}_analiz${q ? "_" + q : ""}.csv`, rows.join("\n"), "text/csv");
};
document.getElementById("f-copy").onclick = () => {
  if (!comments.length) { toast("yorum yok", "err"); return; }
  copy(comments.map(c => `${c.author} (${c.likes}): ${c.text}`).join("\n"));
};
</script>
</body>
</html>
)asset_lab_7";

/* lab/8.html — 12902 bayt */
static const char *const ASSET_LAB_8 =
    R"asset_lab_8(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>8 · Video Radar — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.addrow { display: flex; gap: 10px; flex-wrap: wrap; }
.addrow input { flex: 1; min-width: 280px; }
.vcards { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 14px; }
.vc { background: var(--surface); border: 1px solid var(--border); border-radius: 14px; overflow: hidden; display: flex; flex-direction: column; }
.vc .vthumb { position: relative; aspect-ratio: 16/9; background: #111; }
.vc .vthumb img { width: 100%; height: 100%; object-fit: cover; display: block; }
.vc .vbody { padding: 12px 14px; flex: 1; display: flex; flex-direction: column; gap: 8px; }
.vc .vt { font-weight: 700; font-size: 14px; line-height: 1.35; display: -webkit-box; -webkit-line-clamp: 2; -webkit-box-orient: vertical; overflow: hidden; }
.vc .vcstats { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 6px; }
.vc .vcstats .lstat { background: var(--surface2); border: 1px solid var(--border); border-radius: 8px; padding: 6px 4px; text-align: center; }
.vc .vcstats b { display: block; font-size: 14.5px; }
.vc .vcstats span { font-size: 9.5px; color: var(--muted2); text-transform: uppercase; letter-spacing: .4px; }
.vc .vfoot { display: flex; gap: 6px; flex-wrap: wrap; align-items: center; margin-top: auto; }
.vc .del { margin-left: auto; cursor: pointer; color: var(--muted2); border: none; background: none; font-size: 15px; }
.vc .del:hover { color: var(--err); }
.probe { margin-top: 10px; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Video <span>Radar</span> <span class="lchip">Lab 8</span></h1>
  <p class="lsub">Birden çok videonun künyesini <b>paralel</b> çek, yan yana karşılaştır: izlenme, beğeni, beğeni oranı,
     yorum sayısı, etkileşim skoru. Her video için beğeni erişim sondajı. Sıralanabilir karşılaştırma tablosu + CSV.</p>
</header>

<main class="lmain">
  <div class="lcard">
    <div class="lsub-title">Video ekle (link / ID — virgülle birden çok)</div>
    <div class="addrow">
      <input class="linput" id="add-in" placeholder="ör. jNQXAC9IVRw, dQw4w9WgXcQ ya da https://youtu.be/…"
             autocomplete="off" spellcheck="false">
      <button class="lbtn accent big" id="add-btn">➕ Ekle</button>
      <button class="lbtn" id="add-demo">🎲 Örnek üçlü ekle</button>
      <span class="lchip" id="add-count">0 video</span>
      <div style="flex:1"></div>
      <button class="lbtn small" id="cmp-csv">⬇ Karşılaştırma CSV</button>
      <button class="lbtn small danger" id="cmp-clear">🗑 Tümünü sil</button>
    </div>
  </div>

  <div class="vcards" id="cards"></div>

  <div class="lcard" id="tablecard" hidden>
    <div class="lsub-title">Karşılaştırma tablosu (sütun başlığına tıkla: sırala)</div>
    <div style="overflow:auto">
      <table class="cmptable" id="table">
        <thead><tr>
          <th data-k="title" class="sorted">başlık</th>
          <th data-k="views">izlenme</th>
          <th data-k="likes">beğeni</th>
          <th data-k="likeRatio">beğeni %</th>
          <th data-k="comments">yorum ~</th>
          <th data-k="dur">süre</th>
          <th data-k="eng">etkileşim /1B</th>
          <th>sondaj</th>
        </tr></thead>
        <tbody id="tbody"></tbody>
      </table>
    </div>
    <div class="lnote" style="margin-top:10px">
      <b>Etkileşim skoru</b> = (beğeni + yorum) / izlenme × 1000 → "her 1000 izlenmede kaç etkileşim".
      Beğeni % = beğeni / izlenme. Yorum sayısı YouTube künyesinden yaklaşık gelir ("~").
    </div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtN, fmtK, fmtClock, videoId, loadKunye, likesProbe, download, copy,
        toast, nav, store } = L;
nav(8);

let vids = store.get("radar8", []);   // [videoId]
let info = {};                         // vid -> {meta, state}
let sortKey = "title", sortDir = 1;

const inp = document.getElementById("add-in");
document.getElementById("add-btn").onclick = addFromInput;
inp.addEventListener("keydown", e => { if (e.key === "Enter") addFromInput(); });
document.getElementById("add-demo").onclick = () => { add(["jNQXAC9IVRw", "dQw4w9WgXcQ", "UF8uR6Z6KLc"]); };
document.getElementById("cmp-clear").onclick = () => { vids = []; info = {}; store.set("radar8", []); render(); };
document.getElementById("cmp-csv").onclick = exportCsv;
document.querySelectorAll("#table th[data-k]").forEach(th => th.onclick = () => {
  if (sortKey === th.dataset.k) sortDir = -sortDir;
  else { sortKey = th.dataset.k; sortDir = 1; }
  document.querySelectorAll("#table th").forEach(x => x.classList.toggle("sorted", x.dataset.k === sortKey));
  renderTable();
});

function addFromInput() {
  const raw = inp.value.trim();
  if (!raw) { toast("video linki/ID gir", "err"); return; }
  const ids = raw.split(/[\s,;\n]+/).map(videoId).filter(Boolean);
  if (!ids.length) { toast("geçerli video ID'si çözümlenemedi", "err"); return; }
  inp.value = "";
  add(ids);
}
function add(ids) {
  const fresh = [];
  for (const v of ids) if (!vids.includes(v)) { vids.push(v); fresh.push(v); }
  store.set("radar8", vids);
  render();
  fetchAll(fresh);
}
function fetchAll(ids) {
  for (const vid of ids) {
    info[vid] = { state: "loading" };
    loadKunye(vid)
      .then(r => { info[vid] = { state: "ok", meta: r.meta, thumb: r.thumb }; })
      .catch(e => { info[vid] = { state: "err", err: e.message }; })
      .finally(render);
  }
}

/* ---------- kartlar ---------- */
function likeRatio(m) { return m.views && m.likes ? m.likes / m.views * 100 : null; }
function engagement(m) {
  if (!m.views) return null;
  const cm = m.comment_count || 0;
  return ((m.likes || 0) + cm) / m.views * 1000;
}
function fmtRatio(v) { return v == null ? "?" : (v < 0.01 ? v.toFixed(3) : v.toFixed(2)) + "%"; }

function render() {
  const box = document.getElementById("cards");
  document.getElementById("add-count").textContent = vids.length + " video";
  if (!vids.length) {
    box.innerHTML = `<div class="lempty" style="grid-column:1/-1">henüz video yok — yukarıdan ekle ya da 🎲 örnek üçlüyü dene</div>`;
    document.getElementById("tablecard").hidden = true;
    return;
  }
  box.innerHTML = vids.map(vid => {
    const it = info[vid];
    if (!it || it.state === "loading")
      return `<div class="vc"><div class="vthumb" style="display:flex; align-items:center; justify-content:center">
        <span class="spin"></span></div>
        <div class="vbody"><div class="vt" style="color:var(--muted2)">${vid} — künye çekiliyor…</div></div></div>`;
    if (it.state === "err")
      return `<div class="vc"><div class="vthumb" style="display:flex; align-items:center; justify-content:center; color:var(--err)">✕</div>
        <div class="vbody"><div class="vt" style="color:var(--err)">${vid} — alınamadı</div>
        <div style="font-size:12px; color:var(--muted2)">${esc(it.err || "")}</div></div></div>`;
    const m = it.meta, ch = m.channel || {};
    return `<div class="vc" data-v="${vid}">
      <div class="vthumb"><img src="https://i.ytimg.com/vi/${vid}/hqdefault.jpg" loading="lazy"
        onerror="this.src='https://i.ytimg.com/vi/${vid}/mqdefault.jpg'"></div>
      <div class="vbody">
        <div class="vt" title="${esc(m.title || "")}">${esc(m.title || vid)}</div>
        <div style="font-size:12.5px; color:var(--muted)">${esc(ch.name || "?")}${ch.subscribers_text ? " · " + esc(ch.subscribers_text) : ""}</div>
        <div class="vcstats">
          <div class="lstat"><b>${m.views != null ? fmtK(m.views) : "?"}</b><span>izlenme</span></div>
          <div class="lstat"><b>${m.likes != null ? fmtK(m.likes) : "?"}</b><span>beğeni</span></div>
          <div class="lstat"><b>${m.comment_count != null ? fmtK(m.comment_count) : "?"}</b><span>yorum ~</span></div>
        </div>
        <div style="display:flex; gap:8px; flex-wrap:wrap; font-size:12px; color:var(--muted2)">
          <span class="lchip">❤️ ${fmtRatio(likeRatio(m))}</span>
          <span class="lchip">⚡ ${engagement(m) != null ? fmtK(Math.round(engagement(m))) : "?"} /1B</span>
          ${m.duration_seconds ? `<span class="lchip">⏱ ${fmtClock(m.duration_seconds * 1000)}</span>` : ""}
        </div>
        <div class="vfoot">
          <button class="lbtn small" data-probe="${vid}">👍 Beğeni sondajı</button>
          <a class="lbtn small ghost" target="_blank" href="https://www.youtube.com/watch?v=${vid}">↗ aç</a>
          <button class="del" data-del="${vid}" title="listeden çıkar">✕</button>
        </div>
        <div class="probe" id="probe-${vid}" hidden></div>
      </div></div>`;
  }).join("");

  box.querySelectorAll("[data-del]").forEach(b => b.onclick = () => {
    vids = vids.filter(v => v !== b.dataset.del);
    delete info[b.dataset.del];
    store.set("radar8", vids);
    render();
  });
  box.querySelectorAll("[data-probe]").forEach(b => b.onclick = () => runProbe(b.dataset.probe));
  renderTable();
}

/* ---------- tablo ---------- */
function renderTable() {
  const rows = vids.map(vid => {
    const it = info[vid];
    if (!it || it.state !== "ok") return null;
    const m = it.meta;
    return {
      vid, title: m.title || vid, views: m.views || 0, likes: m.likes || 0,
      likeRatio: likeRatio(m) || 0, comments: m.comment_count || 0,
      dur: m.duration_seconds || 0, eng: engagement(m) || 0,
    };
  }).filter(Boolean);
  document.getElementById("tablecard").hidden = !rows.length;
  if (!rows.length) return;
  rows.sort((a, b) => {
    const x = a[sortKey], y = b[sortKey];
    if (typeof x === "string") return x.localeCompare(y, "tr") * sortDir;
    return (x - y) * sortDir;
  });
  const maxV = Math.max(...rows.map(r => r.views), 1);
  const maxL = Math.max(...rows.map(r => r.likes), 1);
  const maxC = Math.max(...rows.map(r => r.comments), 1);
  const maxE = Math.max(...rows.map(r => r.eng), 1);
  const bar = (v, max) => `<div class="cellbar"><div style="width:${Math.min(100, v / max * 100)}%"></div></div>`;
  document.getElementById("tbody").innerHTML = rows.map(r => `<tr>
    <td style="max-width:340px"><b>${esc(r.title.slice(0, 58))}</b>${r.title.length > 58 ? "…" : ""}</td>
    <td>${fmtN(r.views)}${bar(r.views, maxV)}</td>
    <td>${fmtN(r.likes)}${bar(r.likes, maxL)}</td>
    <td>${fmtRatio(r.likeRatio)}</td>
    <td>${r.comments ? "~" + fmtN(r.comments) : "?"}${bar(r.comments, maxC)}</td>
    <td>${r.dur ? fmtClock(r.dur * 1000) : "?"}</td>
    <td>${fmtN(Math.round(r.eng))}${bar(r.eng, maxE)}</td>
    <td><button class="lbtn small" data-probe="${r.vid}">sondaj</button></td>
  </tr>`).join("");
  document.querySelectorAll("#tbody [data-probe]").forEach(b => b.onclick = () => runProbe(b.dataset.probe));
}

/* ---------- beğeni sondajı ---------- */
async function runProbe(vid) {
  const box = document.getElementById("probe-" + vid);
  if (!box) return;
  box.hidden = false;
  box.innerHTML = `<div class="skel"><span class="spin"></span> beğeni erişimi sondajlanıyor…</div>`;
  try {
    const r = await likesProbe([vid]);
    if (!r.ok) throw new Error(r.error || "sondaj başarısız");
    const rep = (r.report || "").trim().split("\n").slice(-14).join("\n");
    box.innerHTML = `<div class="lout mono" style="max-height:260px; font-size:12px">${esc(rep)}</div>` +
      (r.proof_file ? `<div style="font-size:11.5px; color:var(--muted2); margin-top:4px">kanıt dosyası kaydedildi</div>` : "");
  } catch (e) {
    box.innerHTML = `<div class="lout err" style="font-size:12.5px">${esc(e.message)}</div>`;
  }
}

/* ---------- CSV ---------- */
function exportCsv() {
  const rows = vids.map(vid => info[vid] && info[vid].state === "ok" ? info[vid].meta : null).filter(Boolean);
  if (!rows.length) { toast("tablo boş", "err"); return; }
  const head = ["video_id", "baslik", "kanal", "izlenme", "begeni", "begeni_orani_%", "yorum~", "sure_sn", "etkilesim_1B"].join(";");
  const out = [head].concat(rows.map(m => [
    m.video_id, '"' + String(m.title || "").replace(/"/g, '""').slice(0, 120) + '"',
    '"' + ((m.channel || {}).name || "") + '"',
    m.views || 0, m.likes || 0, likeRatio(m) ? likeRatio(m).toFixed(3) : "",
    m.comment_count || 0, m.duration_seconds || 0,
    engagement(m) ? Math.round(engagement(m)) : "",
  ].join(";")));
  download("video_radar_karsilastirma.csv", out.join("\n"), "text/csv");
}

render();
</script>
</body>
</html>
)asset_lab_8";

/* lab/9.html — 16023 bayt */
static const char *const ASSET_LAB_9 =
    R"asset_lab_9(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>9 · Klip Fabrikası — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.clipgrid { display: grid; grid-template-columns: minmax(340px, 1.15fr) minmax(300px, 1fr); gap: 18px; align-items: start; }
@media (max-width: 980px) { .clipgrid { grid-template-columns: 1fr; } }
.abrow { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; margin-top: 12px; }
.abbox {
  display: inline-flex; align-items: center; gap: 8px;
  border: 1px solid var(--border2); border-radius: 10px; padding: 7px 12px;
  background: var(--surface2); font-size: 13px;
}
.trline.markA { box-shadow: inset 3px 0 0 var(--blue); background: rgba(62,166,255,.08); }
.trline.markB { box-shadow: inset 3px 0 0 var(--ok); background: rgba(43,166,64,.08); }
.trline.inAB { background: rgba(255,0,51,.07); }
.trline.markA.inAB { background: linear-gradient(90deg, rgba(62,166,255,.12), rgba(255,0,51,.07)); }
.qrow { display: flex; gap: 10px; padding: 9px 12px; border: 1px solid var(--border); border-radius: 10px;
  background: var(--surface); margin-bottom: 8px; align-items: flex-start; }
.qrow .qt { color: var(--accent2); font-family: "Cascadia Code", Consolas, monospace; font-size: 12px; cursor: pointer; flex-shrink: 0; }
.qrow .qx { font-size: 13.5px; flex: 1; line-height: 1.5; }
.qrow .qa { display: flex; flex-direction: column; gap: 5px; }
.dlbar { height: 7px; background: var(--surface3); border-radius: 999px; overflow: hidden; margin-top: 8px; }
.dlbar > div { height: 100%; background: linear-gradient(90deg, var(--accent), #ff5e3a); transition: width .4s; }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Klip <span>Fabrikası</span> <span class="lchip">Lab 9</span></h1>
  <p class="lsub">Video + transkriptten klip üret: <b>A→B döngüsü</b> (cümleye tıkla ya da zaman gir), paylaşım linki,
     embed kodu, klip SRT'si, alıntı koleksiyonu (Markdown çıktılı) — ve videoyu kalitesiyle indir.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="clipgrid">
    <div>
      <div class="pwrap" id="player"></div>
      <div class="abrow">
        <span class="abbox" title="döngü başlangıcı">A <b class="abchip" id="ab-a" style="color:var(--blue)">--:--</b>
          <button class="lbtn small" data-set="A">⏱ şu anı A yap</button></span>
        <span class="abbox" title="döngü sonu">B <b class="abchip" id="ab-b" style="color:var(--ok)">--:--</b>
          <button class="lbtn small" data-set="B">⏱ şu anı B yap</button></span>
        <button class="lbtn accent" id="ab-loop">🔁 Döngüyü başlat</button>
        <span class="lchip" id="ab-info" hidden>0 tur · 0,0 sn</span>
      </div>
      <div class="abrow">
        <input class="linput" id="ab-in" placeholder="mm:ss ya da sn — A gir, sonra B" style="width:180px">
        <button class="lbtn small" data-set-in="A">→ A</button>
        <button class="lbtn small" data-set-in="B">→ B</button>
        <button class="lbtn small danger" id="ab-clear">temizle</button>
      </div>

      <div class="lcard">
        <div class="lsub-title">Paylaş ve çıkar</div>
        <div class="lbtnrow">
          <button class="lbtn small" id="sh-link">🔗 Zaman linki (A'dan)</button>
          <button class="lbtn small" id="sh-embed">📦 Embed kodu (A→B)</button>
          <button class="lbtn small" id="sh-quote">💬 A→B alıntısı (Markdown)</button>
          <button class="lbtn small" id="sh-srt">⬇ Klip SRT (A→B)</button>
          <button class="lbtn small" id="sh-addq">⭐ Bu klipi alıntılara ekle</button>
        </div>
      </div>

      <div class="lcard">
        <div class="lsub-title">Videoyu indir (kalite seç → gerçek dosya)</div>
        <div class="lbtnrow">
          <select class="lselect" id="dl-q">
            <option value="best">en iyi</option><option value="1080">1080p</option>
            <option value="720">720p</option><option value="360">360p</option><option value="240">240p</option>
          </select>
          <label class="lchip" style="cursor:pointer"><input type="checkbox" id="dl-a" style="accent-color:var(--accent)"> yalnız ses</label>
          <button class="lbtn accent" id="dl-go">⬇ İndirmeyi başlat</button>
          <span class="lchip" id="dl-state" hidden>sürüyor…</span>
        </div>
        <div class="dlbar" id="dl-bar" hidden><div style="width:0%"></div></div>
        <div id="dl-out" style="margin-top:8px"></div>
      </div>
    </div>

    <div>
      <div class="lbtnrow" style="margin-bottom:10px">
        <span class="lchip blue">tık = oynat · 1. tık A ayarlar, sonra B için tıkla</span>
        <span class="lchip" id="t-info">—</span>
      </div>
      <div class="trlist" id="t-list" style="height: 470px"><div class="lempty">video + transkript bekleniyor…</div></div>
    </div>
  </div>

  <div class="lcard">
    <div class="lsub-title">⭐ Alıntı koleksiyonu <span id="q-count" class="lchip" style="margin-left:8px">0</span></div>
    <div id="qlist"><div class="lempty">henüz alıntı yok — transkriptte cümlelere tıkla ya da "bu klipi alıntılara ekle"</div></div>
    <div class="lbtnrow" style="margin-top:10px">
      <button class="lbtn" id="q-md">⬇ Tümü Markdown</button>
      <button class="lbtn" id="q-copy">📋 Markdown kopyala</button>
      <button class="lbtn small danger" id="q-clear">🗑 Temizle</button>
    </div>
  </div>
</main>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtClock, parseClock, videoId, loadTranscript, srtFrom, download, copy, toast,
        nav, videoBar, makePlayer, store, startJob, jobStatus, ytLink } = L;
nav(9);

let VID = "", events = [], player = null, playerReady = false, timer = null;
let A = null, B = null, loopOn = false, loops = 0, tClicks = 0;
let quotes = store.get("quotes9", []);

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid9", "");
if (savedVid) load(savedVid);

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid9", vid);
  A = B = null; loops = 0; tClicks = 0; loopOn = false;
  updAB();
  document.getElementById("t-list").innerHTML = `<div class="skel"><span class="spin"></span> transkript çekiliyor…</div>`;
  try {
    const d = await loadTranscript(vid, {});
    events = d.events;
    document.getElementById("t-info").textContent = `✓ ${events.length} parça · ${d.lang}`;
    document.getElementById("t-list").innerHTML = events.map((e, i) =>
      `<div class="trline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
    document.querySelectorAll(".trline").forEach(el => el.onclick = () => onSentence(+el.dataset.i));
  } catch (e) {
    events = [];
    document.getElementById("t-list").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
  }
  if (!player) {
    makePlayer("player", vid, { onReady: (p) => {
      playerReady = true;
      if (timer) clearInterval(timer);
      timer = setInterval(tick, 180);
    }}).then(p => { player = p; }).catch(() => {});
  } else { try { player.loadVideoById(vid); } catch {} }
}

function onSentence(i) {
  const e = events[i];
  if (!e) return;
  // oynat
  if (playerReady) { try { player.seekTo(e.start_ms / 1000, true); player.playVideo(); } catch {} }
  // A/B işaretleme: ilk tık A, ikinci tık B
  if (tClicks === 0 || (A != null && B != null)) { A = e.start_ms; B = null; tClicks = 1; }
  else { B = e.start_ms + Math.max(e.dur_ms || 0, 1500); if (B <= A) { const t = A; A = e.start_ms; B = t; } tClicks = 2; }
  updAB();
}

function tick() {
  if (!playerReady || !player || !player.getCurrentTime) return;
  const t = player.getCurrentTime() * 1000;
  if (loopOn && A != null && B != null && t >= B - 60) {
    loops++;
    try { player.seekTo(A / 1000, true); } catch {}
    updAB();
  }
  // aralıktaki cümleleri işaretle (oynatıcıdan bağımsız da çalışır)
  markAB();
}

function markAB() {
  if (A == null || !events.length) return;
  document.querySelectorAll(".trline").forEach(el => {
    const e = events[+el.dataset.i];
    const inAB = B == null ? e.start_ms >= A : (e.start_ms >= A - 1 && e.start_ms < B);
    el.classList.toggle("inAB", inAB);
    el.classList.toggle("markA", Math.abs(e.start_ms - A) < 1);
    el.classList.toggle("markB", B != null && Math.abs(e.start_ms + Math.max(e.dur_ms || 0, 0) - B) < 900);
  });
}

function updAB() {
  const ea = document.getElementById("ab-a"), eb = document.getElementById("ab-b");
  ea.textContent = A != null ? fmtClock(A) : "--:--";
  eb.textContent = B != null ? fmtClock(B) : "--:--";
  const info = document.getElementById("ab-info");
  if (A != null && B != null) {
    info.hidden = false;
    info.textContent = `${loops} tur · ${((B - A) / 1000).toFixed(1).replace(".", ",")} sn`;
  } else info.hidden = true;
  document.getElementById("ab-loop").classList.toggle("on", loopOn);
  document.getElementById("ab-loop").textContent = loopOn ? "⏹ Döngüyü durdur" : "🔁 Döngüyü başlat";
  markAB();
}

/* ---- A/B kontrolleri ---- */
document.querySelectorAll("[data-set]").forEach(b => b.onclick = () => {
  if (!playerReady) { toast("oynatıcı hazır değil", "err"); return; }
  const t = player.getCurrentTime() * 1000;
  if (b.dataset.set === "A") { A = Math.max(0, t); if (B != null && B <= A) B = null; }
  else { B = t; if (A == null) A = 0; }
  tClicks = 2; updAB();
});
document.querySelectorAll("[data-set-in]").forEach(b => b.onclick = () => {
  const v = parseClock(document.getElementById("ab-in").value) * 1000;
  if (isNaN(v)) { toast("mm:ss ya da saniye gir", "err"); return; }
  if (b.dataset.setIn === "A") { A = v; if (B != null && B <= A) B = null; }
  else { B = v; if (A == null || A >= B) A = 0; }
  tClicks = 2; updAB();
  if (playerReady) { try { player.seekTo(v / 1000, true); } catch {} }
});
document.getElementById("ab-loop").onclick = () => {
  if (A == null || B == null) { toast("önce A ve B'yi ayarla", "err"); return; }
  loopOn = !loopOn; loops = 0; updAB();
  if (loopOn && playerReady) { try { player.seekTo(A / 1000, true); player.playVideo(); } catch {} }
  toast(loopOn ? `döngü: ${fmtClock(A)} → ${fmtClock(B)}` : "döngü kapandı");
};
document.getElementById("ab-clear").onclick = () => { A = B = null; loops = 0; tClicks = 0; loopOn = false; updAB(); };

/* ---- paylaş / çıkar ---- */
document.getElementById("sh-link").onclick = () => {
  if (A == null) { toast("A ayarlanmadı", "err"); return; }
  copy(ytLink(VID, A / 1000));
};
document.getElementById("sh-embed").onclick = () => {
  if (A == null || B == null) { toast("A ve B gerekli", "err"); return; }
  copy(`<iframe width="560" height="315" src="https://www.youtube.com/embed/${VID}?start=${Math.floor(A / 1000)}&end=${Math.floor(B / 1000)}" title="klip" frameborder="0" allow="accelerometer; autoplay; clipboard-write; encrypted-media; picture-in-picture" allowfullscreen></iframe>`);
};
document.getElementById("sh-quote").onclick = () => { const md = clipMarkdown(); if (md) copy(md); };
document.getElementById("sh-srt").onclick = () => {
  if (A == null || B == null) { toast("A ve B gerekli", "err"); return; }
  const clip = events.filter(e => e.start_ms >= A - 1 && e.start_ms < B);
  if (!clip.length) { toast("bu aralıkta cümle yok", "err"); return; }
  download(`${VID}_klip_${fmtClock(A).replace(/:/g, "-")}.srt`, srtFrom(clip));
};
document.getElementById("sh-addq").onclick = () => {
  const md = clipMarkdown();
  if (!md) return;
  quotes.push({ vid: VID, md, t: A || 0 });
  store.set("quotes9", quotes);
  renderQuotes();
  toast("alıntıya eklendi ⭐", "ok");
};
function clipMarkdown() {
  if (A == null) { toast("A ayarlanmadı — cümleye tıkla ya da A zamanını gir", "err"); return null; }
  const end = B != null ? B : (events.length ? events[events.length - 1].start_ms + 3000 : A + 3000);
  const seg = events.filter(e => e.start_ms >= A - 1 && e.start_ms < end);
  const text = seg.map(e => e.text).join(" ") || "—";
  return `> ${text}\n\n— [${fmtClock(A)}](${ytLink(VID, A / 1000)})`;
}

/* ---- alıntılar ---- */
function renderQuotes() {
  const box = document.getElementById("qlist");
  document.getElementById("q-count").textContent = quotes.length;
  if (!quotes.length) {
    box.innerHTML = `<div class="lempty">henüz alıntı yok — transkriptte cümlelere tıkla ya da "bu klipi alıntılara ekle"</div>`;
    return;
  }
  box.innerHTML = quotes.slice().reverse().map((q, idx) => {
    const i = quotes.length - 1 - idx;
    return `<div class="qrow"><span class="qt" data-i="${i}">[${fmtClock(q.t)}]</span>
      <span class="qx">${esc(q.md.replace(/^> /, "").split("\n")[0].slice(0, 220))}</span>
      <span class="qa"><button class="lbtn small" data-cp="${i}">📋</button>
      <button class="lbtn small danger" data-del="${i}">✕</button></span></div>`;
  }).join("");
  box.querySelectorAll("[data-cp]").forEach(b => b.onclick = () => copy(quotes[+b.dataset.cp].md));
  box.querySelectorAll("[data-del]").forEach(b => b.onclick = () => {
    quotes.splice(+b.dataset.del, 1); store.set("quotes9", quotes); renderQuotes();
  });
  box.querySelectorAll(".qt").forEach(b => b.onclick = () => {
    const q = quotes[+b.dataset.i];
    load(q.vid);
  });
}
document.getElementById("q-md").onclick = () => {
  if (!quotes.length) { toast("alıntı yok", "err"); return; }
  download("alintilar.md", "# Video alıntıları\n\n" + quotes.map(q => q.md).join("\n\n") + "\n", "text/markdown");
};
document.getElementById("q-copy").onclick = () => {
  if (!quotes.length) { toast("alıntı yok", "err"); return; }
  copy(quotes.map(q => q.md).join("\n\n"));
};
document.getElementById("q-clear").onclick = () => { quotes = []; store.set("quotes9", []); renderQuotes(); };
renderQuotes();

/* ---- indirme işi ---- */
let dlTimer = null;
document.getElementById("dl-go").onclick = async () => {
  if (!VID) { toast("önce video yükle", "err"); return; }
  const p = { type: "download", video: VID, quality: document.getElementById("dl-q").value,
              audio_only: document.getElementById("dl-a").checked };
  const r = await startJob(p);
  if (!r.ok) { toast("indirme başlamadı: " + (r.error || "?"), "err"); return; }
  const st = document.getElementById("dl-state"), bar = document.getElementById("dl-bar");
  st.hidden = false; bar.hidden = false;
  if (dlTimer) clearInterval(dlTimer);
  const poll = async () => {
    const s = await jobStatus(r.id, 0);
    if (!s.ok) return;
    const m = s.meta;
    st.textContent = m.state === "running" ?
      `${(m.bytes_done / 1048576).toFixed(1)} / ${(m.bytes_total / 1048576).toFixed(1)} MB` :
      ({ done: "bitti ✓", stopped: "durduruldu", error: "hata" }[m.state] || m.state);
    if (m.bytes_total) bar.firstElementChild.style.width = Math.min(100, m.bytes_done / m.bytes_total * 100) + "%";
    if (m.state === "done") {
      clearInterval(dlTimer);
      document.getElementById("dl-out").innerHTML =
        `<div class="lbtnrow"><a class="lbtn accent small" href="/api/job/file?id=${encodeURIComponent(r.id)}&kind=out" target="_blank">🎬 Dosyayı oynat / indir</a>
         <a class="lbtn small" href="/api/job/file?id=${encodeURIComponent(r.id)}&kind=jsonl">🧾 iş dosyası</a></div>`;
      toast("indirme tamamlandı ✓", "ok");
    }
    if (m.state !== "running" && m.state !== "paused") clearInterval(dlTimer);
  };
  poll(); dlTimer = setInterval(poll, 1500);
};
</script>
</body>
</html>
)asset_lab_9";

/* lab/10.html — 24386 bayt */
static const char *const ASSET_LAB_10 =
    R"asset_lab_10(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>10 · Komuta Merkezi — Panel Lab</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="/lab.css">
<style>
.cmdgrid { display: grid; grid-template-columns: minmax(340px, 1.1fr) minmax(360px, 1fr); gap: 16px; align-items: start; }
@media (max-width: 1000px) { .cmdgrid { grid-template-columns: 1fr; } }
.statusstrip {
  position: fixed; left: 0; right: 0; bottom: 0; z-index: 90;
  display: flex; gap: 16px; align-items: center; flex-wrap: wrap;
  padding: 8px 20px; background: rgba(15,15,15,.95); border-top: 1px solid var(--border);
  font-size: 12.5px; color: var(--muted); backdrop-filter: blur(8px);
}
.statusstrip b { color: var(--text); }
.statusstrip .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--ok); display: inline-block; animation: lspin 1s infinite; }
.statusstrip .dot.idle { background: var(--surface3); animation: none; }
body { padding-bottom: 52px; }
.trline.k { background: rgba(62,166,255,.1); }
</style>
</head>
<body>
<div class="labnav" id="labnav"></div>

<header class="lhero">
  <h1>Komuta <span>Merkezi</span> <span class="lchip">Lab 10</span></h1>
  <p class="lsub">Her şey bir arada: oynatıcı + transkript + çeviri + arama + yorumlar + künye — hepsi <b>aynı anda</b>,
     arkada işler dönerken öndekini kullanmaya devam edersin. <kbd style="background:var(--surface3);border-radius:6px;padding:1px 7px">Ctrl</kbd>+<kbd style="background:var(--surface3);border-radius:6px;padding:1px 7px">K</kbd> komut paleti her şeyi yönetir.</p>
  <div class="lsearch" id="vbar"></div>
</header>

<main class="lmain">
  <div class="cmdgrid">
    <div>
      <div class="pwrap" id="player"></div>
      <div class="lbtnrow" style="margin-top:12px">
        <button class="lbtn small" id="p-b10">⏪ 10</button>
        <button class="lbtn accent" id="p-play">▶ Oynat</button>
        <button class="lbtn small" id="p-f10">10 ⏩</button>
        <select class="lselect" id="p-rate">
          <option value="0.5">0.5×</option><option value="1" selected>1×</option>
          <option value="1.5">1.5×</option><option value="2">2×</option>
        </select>
        <button class="lbtn" id="p-pal">⌘ Paleti aç <span style="color:var(--muted2); font-size:11px">Ctrl+K</span></button>
      </div>
    </div>

    <div class="dock">
      <div class="dtabs" id="dtabs">
        <div class="dtab on" data-t="tr">📝 Transkript</div>
        <div class="dtab" data-t="cev">🌐 Çeviri</div>
        <div class="dtab" data-t="ara">🔍 Arama</div>
        <div class="dtab" data-t="yor">💬 Yorumlar</div>
        <div class="dtab" data-t="kun">📋 Künye</div>
      </div>
      <div class="dbody">
        <div class="dpanel" id="dp-tr">
          <div class="lbtnrow" style="margin-bottom:10px">
            <select class="lselect" id="tr-lang"></select>
            <button class="lbtn small accent" id="tr-load">↻ Yükle</button>
            <span class="lchip" id="tr-info">—</span>
          </div>
          <div class="trlist" id="tr-list" style="height: 400px"><div class="lempty">video bekleniyor…</div></div>
        </div>

        <div class="dpanel" id="dp-cev" hidden>
          <div class="lbtnrow" style="margin-bottom:10px">
            <select class="lselect" id="cev-lang">
              <option value="tr">Türkçe'ye çevir</option><option value="en">İngilizce'ye çevir</option>
              <option value="de">Almanca'ya çevir</option><option value="es">İspanyolca'ya çevir</option>
              <option value="ar">Arapça'ya çevir</option>
            </select>
            <button class="lbtn small accent" id="cev-load">🌐 Çeviriyi yükle</button>
            <span class="lchip" id="cev-info">—</span>
          </div>
          <div class="trlist" id="cev-list" style="height: 400px"><div class="lempty">çeviri bekleniyor…</div></div>
          <div class="lbtnrow" style="margin-top:8px"><button class="lbtn small" id="cev-srt">⬇ SRT</button>
            <span style="font-size:12px;color:var(--muted2)">orijinal + çeviri birlikte kaydırılır</span></div>
        </div>

        <div class="dpanel" id="dp-ara" hidden>
          <div class="lbtnrow" style="margin-bottom:10px">
            <input class="linput" id="ara-q" placeholder="🔍 transkriptte ara…" style="flex:1">
            <button class="lbtn small" id="ara-prev">↑</button>
            <button class="lbtn small" id="ara-next">↓</button>
            <span class="lchip" id="ara-n">0</span>
          </div>
          <div class="trlist" id="ara-list" style="height: 400px"><div class="lempty">transkript yükleyince ara</div></div>
        </div>

        <div class="dpanel" id="dp-yor" hidden>
          <div class="lbtnrow" style="margin-bottom:10px">
            <select class="lselect" id="yor-sort"><option value="newest">en yeni</option><option value="top">en popüler</option></select>
            <input class="linput" id="yor-max" type="number" value="1000" min="10" style="width:100px" title="hedef">
            <button class="lbtn small accent" id="yor-start">💬 Çek (arkada)</button>
            <button class="lbtn small" id="yor-stop" hidden>⏹ Durdur</button>
          </div>
          <div id="yor-state" style="font-size:12.5px; color:var(--muted2); margin-bottom:8px">—</div>
          <div class="trlist" id="yor-list" style="height: 360px"><div class="lempty">yorumlar burada canlı akacak — bu sırada diğer sekmeleri kullan!</div></div>
        </div>

        <div class="dpanel" id="dp-kun" hidden>
          <div class="lbtnrow" style="margin-bottom:10px">
            <button class="lbtn small accent" id="kun-load">📋 Künyeyi çek</button>
            <span class="lchip" id="kun-src">—</span>
          </div>
          <div id="kun-body"><div class="lempty">künye bekleniyor…</div></div>
        </div>
      </div>
    </div>
  </div>
</main>

<div class="statusstrip">
  <span><span class="dot idle" id="st-dot"></span> <b id="st-state">hazır</b></span>
  <span>⏱ <b id="st-time">00:00</b></span>
  <span>📝 <b id="st-tr">—</b></span>
  <span>🌐 <b id="st-cev">—</b></span>
  <span>💬 <b id="st-yor">—</b></span>
  <span id="st-last" style="margin-left:auto; color:var(--muted2)">—</span>
</div>

<div class="palwrap" id="palwrap">
  <div class="pal">
    <input id="pal-in" placeholder="komut yaz… (ör: hız 1.5, çevir tr, yorum çek, video: jNQXAC9IVRw, lab 5)" autocomplete="off">
    <div class="plist" id="pal-list"></div>
  </div>
</div>
<div id="toast-box"></div>
<script src="/lab.js"></script>
<script>
"use strict";
const { $, esc, fmtN, fmtClock, videoId, loadTranscript, listTranscripts, fillLangSelectors,
        loadKunye, srtFrom, download, copy, toast, nav, videoBar, makePlayer, store,
        startJob, jobStatus, jobControl, ytLink } = L;
nav(10);

let VID = "", events = [], cevEvents = [], player = null, playerReady = false, timer = null;
let yorJob = null, yorSince = 0, yorTimer = null, yorComments = [], curIdx = -1;

videoBar(document.getElementById("vbar"), { onGo: load });
const savedVid = store.get("vid10", "");
if (savedVid) load(savedVid); else setStatus("video bekleniyor");

function setStatus(t, busy) {
  document.getElementById("st-state").textContent = t;
  document.getElementById("st-dot").className = "dot" + (busy ? "" : " idle");
}
function lastAction(t) { document.getElementById("st-last").textContent = t; }

async function load(raw) {
  const vid = videoId(raw);
  if (!vid) { toast("geçerli video ID'si değil", "err"); return; }
  VID = vid; store.set("vid10", vid);
  setStatus("yükleniyor…", true);
  if (!player) {
    makePlayer("player", vid, { onReady: (p) => {
      playerReady = true;
      if (timer) clearInterval(timer);
      timer = setInterval(tick, 220);
    }}).then(p => { player = p; }).catch(() => {});
  } else { try { player.loadVideoById(vid); } catch {} }
  document.getElementById("tr-list").innerHTML = `<div class="skel"><span class="spin"></span> transkript çekiliyor…</div>`;
  try {
    const d = await loadTranscript(vid, {});
    events = d.events;
    document.getElementById("tr-info").textContent = `✓ ${events.length} · ${d.lang}`;
    document.getElementById("st-tr").textContent = `${events.length} parça`;
    renderTr();
    lastAction("transkript yüklendi");
  } catch (e) {
    events = [];
    document.getElementById("tr-list").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
    document.getElementById("st-tr").textContent = "hata";
  }
  fillLangSelectors(vid, document.getElementById("tr-lang"), null);
  setStatus(VID ? "hazır" : "video bekleniyor");
}
function renderTr() {
  document.getElementById("tr-list").innerHTML = events.map((e, i) =>
    `<div class="trline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
  document.querySelectorAll("#tr-list .trline").forEach(el => el.onclick = () => {
    const e = events[+el.dataset.i];
    if (playerReady) { try { player.seekTo(e.start_ms / 1000, true); player.playVideo(); } catch {} }
  });
  syncCev();
}
function tick() {
  if (!playerReady || !player || !player.getCurrentTime) return;
  const tMs = player.getCurrentTime() * 1000;
  document.getElementById("st-time").textContent = fmtClock(tMs);
  let idx = -1;
  for (let i = 0; i < events.length; i++) {
    const e = events[i];
    if (tMs >= e.start_ms - 150 && tMs <= e.start_ms + Math.max(e.dur_ms || 0, 1300) + 350) idx = i;
  }
  if (idx !== curIdx) {
    curIdx = idx;
    document.querySelectorAll("#tr-list .trline.active").forEach(x => x.classList.remove("active"));
    const el = document.querySelector(`#tr-list .trline[data-i="${idx}"]`);
    if (el) { el.classList.add("active"); el.scrollIntoView({ block: "nearest" }); }
    syncCev(idx);
  }
  let playing = false; try { playing = player.getPlayerState() === 1; } catch {}
  document.getElementById("p-play").textContent = playing ? "⏸ Duraklat" : "▶ Oynat";
  setStatus(playing ? "oynuyor" : "durakladı", playing);
}
function syncCev(idx) {
  if (!cevEvents.length) return;
  const i = idx != null && idx >= 0 ? idx : curIdx;
  if (i < 0) return;
  const e = cevEvents[Math.min(i, cevEvents.length - 1)];
  const el = document.querySelector(`#cev-list .trline`);
  if (e && el) {
    document.querySelectorAll("#cev-list .trline.active").forEach(x => x.classList.remove("active"));
    const target = document.querySelector(`#cev-list .trline[data-i="${Math.min(i, cevEvents.length - 1)}"]`);
    if (target) { target.classList.add("active"); target.scrollIntoView({ block: "nearest" }); }
  }
}

/* ---------------- sekme yönetimi ---------------- */
document.querySelectorAll("#dtabs .dtab").forEach(t => t.onclick = () => showTab(t.dataset.t));
function showTab(name) {
  document.querySelectorAll("#dtabs .dtab").forEach(x => x.classList.toggle("on", x.dataset.t === name));
  document.querySelectorAll(".dpanel").forEach(p => p.hidden = p.id !== "dp-" + name);
}
document.addEventListener("keydown", e => {
  if (e.altKey && e.key >= "1" && e.key <= "5") {
    e.preventDefault();
    showTab(["tr", "cev", "ara", "yor", "kun"][+e.key - 1]);
  }
});

/* ---------------- transport ---------------- */
function togglePlay() { if (playerReady) { try { player.getPlayerState() === 1 ? player.pauseVideo() : player.playVideo(); } catch {} } }
function nudge(s) { if (playerReady) { try { player.seekTo(Math.max(0, player.getCurrentTime() + s), true); } catch {} } }
document.getElementById("p-play").onclick = togglePlay;
document.getElementById("p-b10").onclick = () => nudge(-10);
document.getElementById("p-f10").onclick = () => nudge(10);
document.getElementById("p-rate").onchange = e => { if (playerReady) { try { player.setPlaybackRate(+e.target.value); } catch {} } };
document.getElementById("tr-load").onclick = () => {
  if (!VID) return;
  loadTranscript(VID, { lang: document.getElementById("tr-lang").value || undefined })
    .then(d => { events = d.events; renderTr(); toast("transkript yenilendi", "ok"); });
};

/* ---------------- çeviri ---------------- */
document.getElementById("cev-load").onclick = async () => {
  if (!VID) { toast("önce video", "err"); return; }
  const lang = document.getElementById("cev-lang").value;
  document.getElementById("cev-list").innerHTML = `<div class="skel"><span class="spin"></span> ${lang} çevirisi çekiliyor…</div>`;
  try {
    const d = await loadTranscript(VID, { translate: lang });
    cevEvents = d.events;
    document.getElementById("cev-info").textContent = `✓ ${d.lang} → ${d.translatedTo || lang}`;
    document.getElementById("st-cev").textContent = `→ ${d.translatedTo || lang}`;
    document.getElementById("cev-list").innerHTML = cevEvents.map((e, i) =>
      `<div class="trline" data-i="${i}"><span class="t">${fmtClock(e.start_ms)}</span><span class="x">${esc(e.text)}</span></div>`).join("");
    lastAction("çeviri yüklendi: " + (d.translatedTo || lang));
  } catch (e) {
    document.getElementById("cev-list").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
  }
};
document.getElementById("cev-srt").onclick = () => {
  if (!cevEvents.length) { toast("çeviri yok", "err"); return; }
  download(`${VID}_${document.getElementById("cev-lang").value}.srt`, srtFrom(cevEvents));
};

/* ---------------- arama ---------------- */
let araMatches = [], araPos = -1;
function runAra() {
  const q = document.getElementById("ara-q").value.trim().toLocaleLowerCase("tr-TR");
  const list = document.getElementById("ara-list");
  araMatches = []; araPos = -1;
  if (!q || !events.length) {
    document.getElementById("ara-n").textContent = "0";
    list.innerHTML = `<div class="lempty">${events.length ? "arama yaz…" : "transkript yükle…"}</div>`;
    return;
  }
  events.forEach((e, i) => { if (e.text.toLocaleLowerCase("tr-TR").includes(q)) araMatches.push(i); });
  document.getElementById("ara-n").textContent = araMatches.length + "";
  list.innerHTML = araMatches.length ? araMatches.map(i =>
    `<div class="trline" data-i="${i}"><span class="t">${fmtClock(events[i].start_ms)}</span><span class="x">${esc(events[i].text)}</span></div>`).join("")
    : `<div class="lempty">eşleşme yok</div>`;
  document.querySelectorAll("#ara-list .trline").forEach(el => el.onclick = () => {
    const e = events[+el.dataset.i];
    if (playerReady) { try { player.seekTo(e.start_ms / 1000, true); player.playVideo(); } catch {} }
  });
  if (araMatches.length) stepAra(1);
}
function stepAra(d) {
  if (!araMatches.length) return;
  araPos = (araPos + d + araMatches.length) % araMatches.length;
  const i = araMatches[araPos];
  const el = document.querySelector(`#ara-list .trline[data-i="${i}"]`);
  if (el) el.scrollIntoView({ block: "center", behavior: "smooth" });
  const src = document.querySelector(`#tr-list .trline[data-i="${i}"]`);
  if (src) { src.scrollIntoView({ block: "center", behavior: "smooth" });
    document.querySelectorAll("#tr-list .trline.k").forEach(x => x.classList.remove("k"));
    src.classList.add("k"); }
}
document.getElementById("ara-q").addEventListener("input", L.debounce(runAra, 140));
document.getElementById("ara-prev").onclick = () => stepAra(-1);
document.getElementById("ara-next").onclick = () => stepAra(1);

/* ---------------- yorumlar (arkada) ---------------- */
document.getElementById("yor-start").onclick = async () => {
  if (!VID) { toast("önce video", "err"); return; }
  const r = await startJob({ type: "comments", videos: [VID],
    sort: document.getElementById("yor-sort").value,
    max: parseInt(document.getElementById("yor-max").value) || 1000, threads: 8 });
  if (!r.ok) { toast("yorum işi başlamadı: " + (r.error || "?"), "err"); return; }
  yorJob = r.id; yorSince = 0; yorComments = [];
  document.getElementById("yor-stop").hidden = false;
  setStatus("yorumlar arkada çekiliyor", true);
  lastAction("yorum işi başladı");
  if (yorTimer) clearInterval(yorTimer);
  const poll = async () => {
    if (!yorJob) return;
    let s; try { s = await jobStatus(yorJob, yorSince); } catch { return; }
    if (!s.ok) { clearInterval(yorTimer); return; }
    if (s.lines && s.lines.trim()) {
      for (const line of s.lines.split("\n")) {
        if (!line.trim()) continue;
        try { yorComments.push(JSON.parse(line)); } catch {}
      }
      yorSince += s.tail.returned;
      renderYor();
    }
    const m = s.meta, c = m.counters || {};
    document.getElementById("yor-state").textContent =
      `${m.state} · ${fmtN(c.total || 0)} yorum · ${(c.per_sec || 0)}/sn · ${m.status_text || ""}`;
    document.getElementById("st-yor").textContent = `${c.total || 0} yorum`;
    if (m.state !== "running" && m.state !== "paused") {
      clearInterval(yorTimer); yorJob = null;
      document.getElementById("yor-stop").hidden = true;
      setStatus("hazır"); lastAction("yorum işi bitti: " + (c.total || 0));
    }
  };
  poll(); yorTimer = setInterval(poll, 1300);
  toast("yorumlar arkada çekiliyor — sen bu arada diğer işlerine bak", "ok");
};
document.getElementById("yor-stop").onclick = async () => {
  if (yorJob) { await jobControl(yorJob, "stop"); }
};
function renderYor() {
  const top = yorComments.slice(-400);
  document.getElementById("yor-list").innerHTML = top.slice().reverse().map(c =>
    `<div class="trline" style="cursor:default">
      <span class="x"><b style="color:var(--text)">${esc(c.author || "?")}</b>
      <span style="color:var(--muted2); font-size:11px">👍 ${esc(c.likes || "0")}</span><br>${esc(String(c.text || "").slice(0, 300))}</span></div>`).join("");
}

/* ---------------- künye ---------------- */
document.getElementById("kun-load").onclick = async () => {
  if (!VID) { toast("önce video", "err"); return; }
  document.getElementById("kun-body").innerHTML = `<div class="skel"><span class="spin"></span> künye çekiliyor…</div>`;
  try {
    const r = await loadKunye(VID);
    const m = r.meta, ch = m.channel || {};
    document.getElementById("kun-src").textContent = (m.sources || []).join(", ");
    const row = (k, v) => `<span class="k" style="color:var(--muted); font-weight:600">${k}</span><span class="v" style="word-break:break-word">${v}</span>`;
    document.getElementById("kun-body").innerHTML = `
      <div style="display:grid; grid-template-columns:130px 1fr; gap:8px 14px; font-size:13.5px">
      ${row("Başlık", esc(m.title || "?"))}
      ${row("Kanal", esc(ch.name || "?") + (ch.subscribers_text ? " · " + esc(ch.subscribers_text) : ""))}
      ${row("Tarih", esc(m.date || m.upload_date || "?"))}
      ${row("İzlenme", m.views != null ? fmtN(m.views) : "?")}
      ${row("Beğeni", m.likes != null ? fmtN(m.likes) : "?")}
      ${row("Yorum ~", m.comment_count != null ? "~" + fmtN(m.comment_count) : "?")}
      ${row("Süre", m.duration_seconds ? fmtClock(m.duration_seconds * 1000) : "?")}
      ${row("Link", `<a href="${ytLink(VID, 0)}" target="_blank">YouTube'da aç ↗</a>`)}
      </div>`;
    lastAction("künye yüklendi");
  } catch (e) {
    document.getElementById("kun-body").innerHTML = `<div class="lout err">${esc(e.message)}</div>`;
  }
};

/* ---------------- komut paleti ---------------- */
const palwrap = document.getElementById("palwrap"), palIn = document.getElementById("pal-in");
let palSel = 0, palItems = [];

const CMDS = [
  { s: "Oynat / Duraklat", h: "boşluk", fn: togglePlay },
  { s: "10 sn geri", h: "J", fn: () => nudge(-10) },
  { s: "10 sn ileri", h: "L", fn: () => nudge(10) },
  { s: "Hız: 1×", fn: () => setRate("1") }, { s: "Hız: 1.5×", fn: () => setRate("1.5") },
  { s: "Hız: 2×", fn: () => setRate("2") }, { s: "Hız: 0.5×", fn: () => setRate("0.5") },
  { s: "Transkripti yeniden yükle", fn: () => { if (VID) load(VID); } },
  { s: "Türkçe'ye çevir", fn: () => { document.getElementById("cev-lang").value = "tr"; document.getElementById("cev-load").click(); showTab("cev"); } },
  { s: "İngilizce'ye çevir", fn: () => { document.getElementById("cev-lang").value = "en"; document.getElementById("cev-load").click(); showTab("cev"); } },
  { s: "Şu anki zamanda link kopyala", fn: () => { if (playerReady) { let t = 0; try { t = player.getCurrentTime(); } catch {} copy(ytLink(VID, t)); } else copy(ytLink(VID, 0)); } },
  { s: "Şu anki cümleyi kopyala", fn: () => { if (curIdx >= 0 && events[curIdx]) { const e = events[curIdx]; copy(`"${e.text}" — ${ytLink(VID, e.start_ms / 1000)}`); } else toast("cümle yok", "err"); } },
  { s: "Yorumları çek (arkada)", fn: () => { showTab("yor"); document.getElementById("yor-start").click(); } },
  { s: "Yorum işini durdur", fn: () => document.getElementById("yor-stop").click() },
  { s: "Künyeyi göster", fn: () => { showTab("kun"); document.getElementById("kun-load").click(); } },
  { s: "Sekme: Transkript", h: "Alt+1", fn: () => showTab("tr") },
  { s: "Sekme: Çeviri", h: "Alt+2", fn: () => showTab("cev") },
  { s: "Sekme: Arama", h: "Alt+3", fn: () => showTab("ara") },
  { s: "Sekme: Yorumlar", h: "Alt+4", fn: () => showTab("yor") },
  { s: "Sekme: Künye", h: "Alt+5", fn: () => showTab("kun") },
];
L.LABS.forEach(([n, title]) => CMDS.push({
  s: `Lab ${n}: ${title} sayfasını aç`, fn: () => location.href = "/" + n + "/",
}));
CMDS.push({ s: "Ana panele dön", fn: () => location.href = "/" });

function setRate(r) {
  document.getElementById("p-rate").value = r;
  document.getElementById("p-rate").onchange({ target: document.getElementById("p-rate") });
  toast("hız: " + r + "×");
}

function openPal() { palwrap.classList.add("open"); palIn.value = ""; renderPal(""); palIn.focus(); }
function closePal() { palwrap.classList.remove("open"); }
document.getElementById("p-pal").onclick = openPal;
palwrap.addEventListener("click", e => { if (e.target === palwrap) closePal(); });
document.addEventListener("keydown", e => {
  if ((e.ctrlKey || e.metaKey) && (e.key === "k" || e.key === "K")) { e.preventDefault(); openPal(); return; }
  if (!palwrap.classList.contains("open")) {
    if (e.key === " ") { const t = (e.target.tagName || "").toLowerCase(); if (t !== "input" && t !== "select") { e.preventDefault(); togglePlay(); } }
    if (e.key === "j" || e.key === "J") nudge(-10);
    if (e.key === "l" || e.key === "L") nudge(10);
    return;
  }
  if (e.key === "Escape") closePal();
  if (e.key === "ArrowDown") { e.preventDefault(); palSel = Math.min(palItems.length - 1, palSel + 1); paintPal(); }
  if (e.key === "ArrowUp") { e.preventDefault(); palSel = Math.max(0, palSel - 1); paintPal(); }
  if (e.key === "Enter") { e.preventDefault(); const it = palItems[palSel]; if (it) { closePal(); it.fn(); } }
});

function renderPal(query) {
  // video: <ID> — BÜYÜK/küçük harf duyarlı (YouTube ID'leri hassastır;
  // tr-TR lowercaseda 'I'→'ı' olduğundan ID önce, lowercaseden ÖNCE yakalanır)
  const vm = String(query).match(/^video[:\s]*([A-Za-z0-9_-]{11})\s*$/);
  palItems = [];
  if (vm)
    palItems.push({ s: `Videoyu aç: ${vm[1]}`, h: "değiştir", fn: () => { document.getElementById("lvideo").value = vm[1]; load(vm[1]); } });
  const q = String(query).toLocaleLowerCase("tr-TR");
  for (const c of CMDS) {
    const hay = c.s.toLocaleLowerCase("tr-TR");
    if (!q || hay.includes(q) || isSubseq(q, hay)) palItems.push(c);
  }
  palItems = palItems.slice(0, 12);
  palSel = 0;
  paintPal();
}
function isSubseq(q, hay) {
  let i = 0;
  for (const ch of hay) { if (ch === q[i]) i++; if (i === q.length) return true; }
  return false;
}
function paintPal() {
  document.getElementById("pal-list").innerHTML = palItems.map((c, i) =>
    `<div class="pitem ${i === palSel ? "sel" : ""}" data-i="${i}">${esc(c.s)}<span class="ph">${esc(c.h || "")}</span></div>`).join("")
    || `<div class="lempty">komut yok</div>`;
  document.querySelectorAll("#pal-list .pitem").forEach(el => el.onclick = () => {
    const it = palItems[+el.dataset.i]; closePal(); it.fn();
  });
}
palIn.addEventListener("input", () => renderPal(palIn.value));
</script>
</body>
</html>
)asset_lab_10";

#endif // YTPANEL_ASSETS_H
