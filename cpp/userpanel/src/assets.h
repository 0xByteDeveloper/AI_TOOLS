/* assets.h — ÜRETİLMİŞ dosya (tools/embed_assets.py).
 * HTML kontrol paneli kaynakları EXE'ye gömülüdür.
 * Değiştirmek için html/ içinde düzenle ve bu scripti yeniden çalıştır.
 */
#ifndef YTPANEL_ASSETS_H
#define YTPANEL_ASSETS_H

/* index.html — 24675 bayt */
static const char *const ASSET_INDEX_HTML =
    R"asset_index_html(<!DOCTYPE html>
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
    <a class="btn ghost" href="/lab" title="10 deney sayfası: senkron oynatıcı, çift dil, dublaj, AI atölyesi, komuta merkezi…">🧪 Lab</a>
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
</body>
</html>
)asset_index_html";

/* app.js — 68302 bayt */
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

/* lab/lab.js — 16192 bayt */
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
        <div><div class="lt">PANEL LAB</div><div class="ls">userpanel v1.3.0 · 10 deney</div></div>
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
