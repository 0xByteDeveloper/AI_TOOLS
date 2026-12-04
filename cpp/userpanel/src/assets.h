/* assets.h — ÜRETİLMİŞ dosya (tools/embed_assets.py).
 * HTML kontrol paneli kaynakları EXE'ye gömülüdür.
 * Değiştirmek için html/ içinde düzenle ve bu scripti yeniden çalıştır.
 */
#ifndef YTPANEL_ASSETS_H
#define YTPANEL_ASSETS_H

/* index.html — 23248 bayt */
static const char *const ASSET_INDEX_HTML =
    R"index_html(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>YouTube Panel — Yönetim Merkezi</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23f03'/%3E%3Cpath d='M13 10l10 6-10 6z' fill='white'/%3E%3C/svg%3E">
<link rel="stylesheet" href="style.css">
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
    <a class="btn ghost" href="#isler">İşler</a>
  </div>
</header>

<div class="layout">
<nav class="sidebar" id="nav">
  <a href="#arama" class="nav-item active" data-page="arama"><span class="ico">🔍</span> Arama</a>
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
  <p class="muted">Aynı iş yükünü TÜM hız modlarında koş, kendi makinende hangi modun kaç sonuç/sn verdiğini gör. Parmak izli ve VPN'li modlar <b>otomatik hazırlanır</b> (warp-cli varsa otomatik bağlanır, yoksa not düşer) — sonuç her koşuda kaydedilir.</p>

  <div class="panel">
    <div class="subtitle">İş yükü</div>
    <div class="grid3">
      <div class="fgroup"><label>Ölçülecek işlem</label>
        <select id="bm-workload"><option value="search">arama</option><option value="comments">yorumlar</option></select></div>
      <div class="fgroup" style="grid-column: span 2"><label id="bm-target-label">Sorgu</label>
        <input id="bm-target-input" type="text" value="youtube" placeholder="aranacak sorgu"></div>
      <div class="fgroup"><label id="bm-target-num-label">Hedef sonuç (arama)</label>
        <input id="bm-target" type="number" value="120" min="10"></div>
      <div class="fgroup"><label>Dil (hl)</label><input id="bm-lang" type="text" value="tr"></div>
      <div class="fgroup"><label>Bu iş için proxy (boş = genel ayar)</label>
        <input id="bm-proxy" type="text" placeholder="mod_6 VPN yoksa bu proxy'yi dener"></div>
    </div>

    <div class="subtitle">Modlar (hepsi işaretli = tüm modlarda benchmark)</div>
    <div class="modgrid" id="bm-modes">
      <div class="modcard on" data-mode="mod_1"><div class="mico">🐢</div><div><div class="mname">mod_1 · temel</div><div class="mdesc">tek zincir · gecikmesiz · parite UA</div></div></div>
      <div class="modcard on" data-mode="mod_2"><div class="mico">⏱️</div><div><div class="mname">mod_2 · gecikmeli</div><div class="mdesc">0,05 sn aralık (yumuşatma optimumu)</div></div></div>
      <div class="modcard on" data-mode="mod_3"><div class="mico">🧵</div><div><div class="mname">mod_3 · çoklu</div><div class="mdesc">8 paralel zincir</div></div></div>
      <div class="modcard on" data-mode="mod_4"><div class="mico">🎭</div><div><div class="mname">mod_4 · parmak izli</div><div class="mdesc">her istekte farklı tarayıcı kimliği</div></div></div>
      <div class="modcard on" data-mode="mod_5"><div class="mico">🚦</div><div><div class="mname">mod_5 · pace'li</div><div class="mdesc">10 istek/sn tavan + 403 uykusu</div></div></div>
      <div class="modcard on" data-mode="mod_6"><div class="mico">🛰️</div><div><div class="mname">mod_6 · VPN'li</div><div class="mdesc">warp-cli otomatik bağlan → ölç → eski hal</div></div></div>
      <div class="modcard on" data-mode="mod_7"><div class="mico">🚀</div><div><div class="mname">mod_7 · kombin</div><div class="mdesc">parmak izi + 8 zincir + 15/sn pace</div></div></div>
    </div>

    <div class="btnrow" style="margin-top:14px">
      <button class="btn accent big" id="bm-run">▶ Tüm modları koş</button>
      <span class="muted" style="font-size:12.5px">Her mod ayrı koşulur, saniye/sonuç/hız canlı tabloda akar; bitince panel_jobs/benchmarks/ altına kaydedilir.</span>
    </div>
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
</body>
</html>
)index_html";

/* app.js — 66355 bayt */
static const char *const ASSET_APP_JS =
    R"app_js(/* YouTube Panel — uygulama katmanı (vanilla JS, bağımlılık yok) */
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
      stats = [["indirilen", fmtBytes(m.bytes_done)], ["toplam", m.bytes_total ? fmtBytes(m.bytes_total) : "?"], ["süre", fmtElapsed(m.elapsed)]];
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
        $(`#jr-${t.id}`).insertAdjacentHTML("beforeend",
          `<div class="dlfile">📦 <a href="/api/job/file?id=${t.id}&kind=out" download>⬇ ${esc(m.out_file || "dosya")} indir (${fmtBytes(m.bytes_done)})</a></div>`);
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
const PAGES = ["arama", "video", "kanal", "indir", "baglanti", "benchmark", "isler"];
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
        <td><b>${fmtN((j.counters || {}).total || 0)}</b>${j.youtube_estimate ? ' <span class="vbadge">YT ~' + fmtK(j.youtube_estimate) + "</span>" : ""}</td>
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
// iş yükü seçimi: arama ↔ yorumlar (etiket/placeholder/hedef değişir)
$("#bm-workload").onchange = (e) => {
  const wl = e.target.value;
  $("#bm-target-label").textContent = wl === "comments" ? "Video (link ya da ID)" : "Sorgu";
  $("#bm-target-input").placeholder = wl === "comments" ? "https://youtu.be/… ya da video ID" : "aranacak sorgu";
  $("#bm-target-num-label").textContent = wl === "comments" ? "Hedef yorum" : "Hedef sonuç (arama)";
  if (!$("#bm-target").dataset.touched) $("#bm-target").value = wl === "comments" ? 300 : 120;
};
$("#bm-target").oninput = (e) => { e.target.dataset.touched = "1"; };
// mod kartları: tıkla → seç/kaldır (hepsi seçili = tüm modlarda koş)
$$("#bm-modes .modcard").forEach(c => c.onclick = () => c.classList.toggle("on"));

$("#bm-run").onclick = async () => {
  const wl = $("#bm-workload").value;
  const targetVal = $("#bm-target-input").value.trim();
  if (!targetVal) { toast(wl === "comments" ? "video gir" : "sorgu gir", "err"); return; }
  const modes = $$("#bm-modes .modcard.on").map(c => c.dataset.mode).filter(Boolean);
  if (!modes.length) { toast("en az bir mod seç", "err"); return; }
  const p = {
    type: "benchmark",
    workload: wl,
    query: wl === "search" ? targetVal : "",
    video: wl === "comments" ? targetVal : "",
    target: parseInt($("#bm-target").value) || (wl === "comments" ? 300 : 120),
    lang: $("#bm-lang").value.trim() || "tr",
    proxy: $("#bm-proxy").value.trim(),
    modes: modes.join(","),
  };
  const r = await api("/api/job/start", p);
  if (!r.ok) { toast("benchmark başlatılamadı: " + (r.error || "?"), "err"); return; }
  toast(`benchmark başladı — ${modes.length} mod sırayla koşuluyor`, "ok");
  const view = new JobView(r.id, $("#bm-jobmount"), { type: "benchmark" });
  APP.views.set(r.id, view);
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
)app_js";

/* style.css — 19533 bayt */
static const char *const ASSET_STYLE_CSS =
    R"style_css(/* YouTube Panel — koyu tema, kırmızı vurgu */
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
)style_css";

#endif // YTPANEL_ASSETS_H
