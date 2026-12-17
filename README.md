# AI_TOOLS

AI ajanlarının (GLM, Claude, GPT vb.) **kod yazmadan** kullanabileceği hazır
araç kütüphanesi. Her aracın kendi klasöründe: araç kodu + ajanı kullanmayı
öğreten `SKILL.md` + insan için `README.md` bulunur.

Bir ajan bu repoyu kullanırken: ilgili aracın `SKILL.md` dosyasını oku,
araç dosyasını indir (`raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/<KLASOR>/<DOSYA>`),
kullanıcıdan gerekiyorsa kimlik bilgisini/token'ı al ve çalıştır.

**C++ portları:** TÜM araçlar ayrıca C++'ta mevcut ([cpp/](cpp/) — `make` ile
20 ikilik; aynı CLI bayrakları + aynı çıktılar). Ölçüm: yorum **3,0x**, kanal
videoları **2,4x** daha hızlı, arama eşit (ağ tavanı). Dikkat: OpenSSL
flavor'lı libcurl bağlayın (GnuTLS ~0,5 sn/istek ceza yiyor — Kapalı Kapılar
12, ayrıntı [cpp/README_C++.md](cpp/README_C++.md)).

## Araçlar

| Klasör | Araç | Amaç |
|---|---|---|
| [Cloud_Yandex](Cloud_Yandex/) | `yandex_tool.py` | Yandex Disk: yükle / indir / listele, klasör, isim değiştir, sil, çöp kutusu, publish, OAuth |
| [Cloud_Google](Cloud_Google/) | `gdrive_tool.py` | Google Drive: yükle / indir / listele, klasör, isim değiştir, taşı, sil, çöp kutusu — cookie→token mint (OAuth ekranı yok) |
| [YouTube_Transcript](YouTube_Transcript/) | `youtube_transcript.py` | YouTube transkripti: metin/SRT/VTT/JSON, diller, çeviri — 4 katmanlı backend + içerik-seviyesi aday düşürme + `--proxy` |
| [YouTube_Video](YouTube_Video/) | `youtube_data.py` + `youtube_comments.py` + `youtube_comments_fast.py` + `youtube_download.py` + `youtube_search.py` + `youtube_search_fast.py` + `youtube_likes_probe.py` | **Künye** (başlık, açıklama, kanal, tarih, beğeni, görüntülenme, TOPLAM YORUM SAYISI, kapak — proxy'siz çalışır) + **yorumlar** ("En Popüler"/"Son Yorumlar" sıralaması, 20 yorum/istek sayfalama, yanıtlar, hız/limit istatistikleri) + **FAST yorumlar v1.1** (keep-alive + çok thread + çok video: tek zincir 262 yorum/sn, 24 thread 5.434/sn — kanıt: 661K yorum/17,5 dk; `--pace` duvar-altı hız tavanı + `--wall-sleep` 403 soğuma uykusu ile 1M tek IP ≈ 26 dk duvarsız) + **video/ses indirme** (2026 n-challenge + GVS PO Token reçetesi: yt-dlp+EJS+bgutil zinciri otomatik) + **arama** (curl-seri `youtube_search.py` + FAST v1.1.0: `--expand single/pairs/triples` = 27/110/311 pencere/sorgu + `--procs` çok süreç — tek sorgu 613 → 13.055 tekil, 5 sorgu 40K/3,3 dk, duvar yok) + **beğenenler (liker) listesi sondajı** (ölçümlü KAPALI KAPI: YouTube sayı verir, kimlik hiçbir uçtan vermez — kanıt TEST_RESULTS §17); hız yöntemleri kataloğu: [SPEEDMODS.md](YouTube_Video/SPEEDMODS.md); ölçümler: [BENCHMARK_yorumlar.md](YouTube_Video/BENCHMARK_yorumlar.md) |
| [Net_Stealth](Net_Stealth/) | `identity.py` + `stealth_get.py` | Bota benzemeyen istekler: tutarlı tarayıcı kimliği + Chrome TLS taklidi (curl_cffi) + `--check` öz-diyagnosti + açık kaynak rehberi (GUIDE.md) |
| [GithubEater](GithubEater/) | `gh_lib.py` + `gh_repo_search.py` + `gh_code_search.py` + `gh_clientless.py` + `gh_sniper_filter.py` + `gh_comments_fast.py` + `gh_raw_fetch.py` + `gh_watch.py` + `gh_rate_probe.py` | **GITHUB UÇ MOD SKİLL'İ — YouTube yorum çeker sınırları zorlama zihniyetinin GitHub uyarlaması.** Duvarlar CANLI ÖLÇÜLDÜ (kanıtlı: [GITHUB_LIMITS.md](GithubEater/GITHUB_LIMITS.md), ölçüm aracı `gh_rate_probe.py`): arama 1000 sonuç tavanı (sayfa 11→422) · liste 10K/30K tavanı (sayfa 100/301→422) · search 30/DK · code_search 10/DK · graphql AYRI 5.000/saat · ETag 304=ÜCRETSİZ · raw CDN kota-dışı. **Kırıcı MOD'lar:** `--mode window` = zaman+yıldız pencere bölmesi (kanıt: `language:Python stars:>500` → **4.852 tekil/49 istek/252 sn**, klasik 1000'de ölür) · kod arama AND + **istemci-tarafı OR** (API'de OR yok) · **mod_9 clientless derin motor** (`gh_clientless.py`: `language:`×`extension:`×`size:` REKÜRSİF fragmentasyon + oyun-adı OR bacakları + readme kanalı + bacak-başı checkpoint + 7,5sn pacing — kanıt: `clientless` evreni 25.536 dosya → **14.894 vuruş/6.820 repo**, tek sorgu 1000'de ölür; oyun nişancısı: **3.287 vuruş/1.428 oyun repo'su**, sniper filtresi oyun botu vs clientless VPN/RDP ayrımı) · dev yorum: REST ~100/sn (30K tavan) → **GraphQL imleç SINIRSIZ: 40.594 yorum @ 75,3/sn** (aynı repoda 2. kanıt: **60.029 @ 125,6/sn**; hard-deadline trickle-hang reçetesi + otomatik sayfa küçültme; 205 yorum/istek) + `--expand-org` · **mod_7 TOKEN HAVUZU** (`GH_TOKENS=t1,t2,...` — N token = N kat kota, tükenince uymak yerine rotasyon) · **mod_8 partial-clone** (kubernetes 32K dosyalık ağaç: 1,3 sn/1,5 MB, kota 0) · `gh_raw_fetch` 41-46 dosya/sn token'sız · `gh_watch` ETag delta bedava. Ölçümler: [BENCHMARKS.md](GithubEater/BENCHMARKS.md) (mod_0→mod_9 evrim çizelgesi); sıfır bağımlılık (stdlib) |
| [Browser_Stealth](Browser_Stealth/) | `stealth_browser.py` | **BOT SANILMAYAN TARAYICI** — AI ajanının browser'da bot sanılma problemi üç katmanda kapatılır: (1) motor: gerçek Google Chrome (dpkg -x, root yok) + Xvfb'de **headed** (headless UA'sında `HeadlessChrome` yazar + `userAgentData` yok olur → BotD anında yakalar; `headless=new` bile yakalanıyor — test edildi) + 5 motor: **patchright** (varsayılan; Runtime.enable sızıntısı yok), **camoufox** (Firefox, C++ seviyesinde parmak izi; **7/7 TAMAM**), nodriver (saf CDP), chrome (DIY: init script yamaları — webdriver descriptor override'ının kendisi tespit ediliyor, dersi GUIDE'da), playwright (baz); (2) parmak izi: BrowserForge (milyonlarca gerçek ziyaretçiden UA+platform+ekran+dil+GPU; **UA sürümü gerçek binary'ye eşitlenir** — 156/158 çelişkisi bot sinyali) + WebGL/cores yaması + saat dilimi çıkış IP'sinden; (3) IP: `--proxy` → WARP (AS13335, hosting=FALSE; Opera VPN datacenter işaretli çıkıyor — test edildi), WebRTC STUN proxy bypass'ı `disable_non_proxied_udp` ile kapatılır. 8 sitelik tespit süiti (`check`): sannysoft 57 satır, BotD, BrowserScan, tls.peet JA4, ipwho ASN, CreepJS, iphey, pixelscan. Kullanım: `check --engine camoufox --proxy socks5://127.0.0.1:1080` (kazanan), `open URL --text -`, `eval URL "JS"`. Rehber: [GUIDE.md](Browser_Stealth/GUIDE.md) |
| [Net_VPN](Net_VPN/) | `ip_check.py` + `proxy_test.py` + `vpngate.py` + `opera_vpn.py` + `hola_vpn.py` + `warp_vpn.py` | IP/ASN/datacenter teşhisi + proxy listesi testi + VPN Gate sunucuları (`--proxy` bootstrap) + **Opera VPN ağı (üyeliksiz, rootsuz; YouTube geçer)** + **Hola ağı KURULMADAN (47 ülke, canlı 6/6 doğrulandı)** + **Cloudflare WARP: saf Python kayıt + wireproxy — SINIRSIZ, üyeliksiz, YouTube dahil (65 dil + 4,5 saatlik transkript canlı kanıtı)** + WARP rehberi |
| [GLM_Manager](GLM_Manager/) | `glm_manager.py` | **chat.z.ai hesap yöneticisi (AI_TOOLS'un kendi platformu!)**: hesaba giriş — token (JWT) VEYA 30 günlük `__Secure-owui_refresh` cookie'si, biten token'ı otomatik yenileme (z.ai'nin Aralık 2026'da eklediği `X-WebUI-CSRF` koruması aşıldı — zai-orchestrator v2.14.1'nin bilmediği) · sohbet TAM dökümü kronolojik: Thought Process + Ran N Commands + Plan + ekler (txt/md/json, 151 mesaj/11,2 MB canlı) · dosyalar: görev üretimi (`storage/versions` — 4,9 MB exe birebir), workspace ağacı (`web-dev ls-tree`), sohbet ekleri (`files/{id}`, soğuk OSS ısınma retry) · **sandbox kurtarma**: sıfırlanmış/uyuyan pod'u `workspaces/up` ile diriltip dosyalarını geri getir — 35 gün önce sıfırlanmış sandbox canlı testte 34 dosyayla kurtarıldı · kota, modeller, arşiv, arama. 12 gerçek hesapla uçtan uca doğrulandı (TEST_RESULTS §28) |
| [a/text_to_voice](a/text_to_voice/) + [cpp/text_to_voice](cpp/text_to_voice/) | `text_to_voice.py` + `text_to_voice` (C++ ikiliği) | **METİN→SES (TTS) MEGA ARAÇ** — 12 motor, S-tier sıralamalı + ASR-WER kalite kanıtlı. **Anahtarsız S-tier:** Microsoft Edge Nöral (315 ses/75 dil, TR: Ahmet+Emel; ham WebSocket + Sec-MS-GEC v2) — panel v1.5.2 dublaj çekirdeği. **Anahtarlı ücretsiz kota:** Gemini TTS (130+ dil, stil kontrolü), Groq Orpheus (EN/AR), ElevenLabs (10k kredi/ay), **v1.1.0: Google Cloud TTS (WaveNet/Chirp3, 1M karakter/ay; TR WaveNet A-E) + Deepgram Aura-2 ($200 kredi; EN)**. Anahtarsız yedekler: ttsmp3 (Polly Filiz TR), Google klasik TTS, eSpeak-NG (çevrimdışı); Python ayrıca yerel Piper (TR) + Kokoro (EN). auto: edge → gtranslate → ttsmp3 → espeak. **Dil listesi: [a/text_to_voice/LANGUAGES.md](a/text_to_voice/LANGUAGES.md) (75 dil/315 ses tablosu dahil). ChatGPT ücretsiz sesli sohbet API olarak AÇIK DEĞİL; OpenAI TTS ücretli (~$15/1M karakter)** |
| [a/text_translate](a/text_translate/) + [cpp/text_translate](cpp/text_translate/) | `text_translate.py` + `text_translate` (C++ ikiliği) | **ÇEVİRİ (TRANSLATE) MEGA ARAÇ** — 5 motor, en iyiden kötüsüne sıralı, round-trip kalite kanıtlı. **`google` = Chrome'un çeviri motoru, TARAYICISIZ** (translate_a gtx; 249 dil + otomatik dil algılama + sözlük + alternatif + okunuş) — kullanıcının "Chrome'daki çeviriyi browsersiz yap" isteğinin yanıtı. `deepl` (API Free 500.000 karakter/ay), `mymemory` (anahtarsız ~5k kelime/gün), `libretranslate` (self-host Docker SINIRSIZ), `apertium` (kural tabanlı, 133 canlı çift). auto zinciri: google → mymemory → deepl → libretranslate → apertium; `--detect`, `--file`, `--json`, `--dict`, `--translit`, `--proxy` (WARP; verimerkezi IP captcha çözümü), `--speak` (çevir + text_to_voice ile SESLENDİR). Canlı kanıt: 15/15 (Python; TR→EN→TR benzerlik 0.92) + 10/10 (C++) |
| [a/youtube_godmod](a/youtube_godmod/) + [cpp/youtube_godmod](cpp/youtube_godmod/) | `godmod.py` + `youtube_godmod` (C++ ikiliği) | **GODMOD ENGINE — YouTube trend/tahmin motoru. SIFIR AI/ML** — saf matematik: Theil-Sen eğri (V=C·t^β) + MAD z-skor + P(top %10) tablosu (Laplace + PAVA izotonik) + **iki-snapshot Δviews GERÇEK hız ölçümü** + TF-IDF anahtar kelime matrisi + benzerlik + **ağırlık kendini güçlendirme** (koordinat tırmanışı, 2441 değerlendirme) + işe yaramaz öneri dedektörü (6 bayrak). Kanıt (535 video/12 küme, 2026-12-06): küme içi skor↔izlenme Spearman **0.78→0.82**; skor@t0 ↔ 391 çift GERÇEK t0→t1 hızı **ρ=0.79**. Dürüstlük denetimi: [DURUST_DENETIM.md](a/youtube_godmod/DURUST_DENETIM.md) |
| [cpp/userpanel](cpp/userpanel/) | `cpp/userpanel/youtube_panel` (tek ikilik) | **YÖNETİM PANELİ v1.8.1 — C++ sunucu + gömülü HTML UI** (zai-orchestrator modeli). **🏷️ ETİKET MOTORU** (yeni sekme — KONU: 'oyun adı' ara → en iyi N videonun GERÇEK etiketleri (player keywords; watch-sayfası yedeği) → DEĞER skoru = kullanım% × log10(10+medyan hız) × çeşitlilik, YAYGIN/NİŞ↑/ZAYIF bayrakları, kanıt videolar, 📋 top-20 kopyala + 🔥 CANLI: trenddeki videoların etiketleri) + **🤖 AI ANALİZ** (yeni sekme — OPİSYONEL OpenAI-uyumlu uç: Z.ai GLM / OpenAI; v1.8.1: Ollama seçeneği KALDIRILDI — kullanıcı isteği: 'onu kaldıracak PC'm yok, AI bulutta; anahtar YALNIZ sunucuda, tarayıcıya asla dönmez; algoritma ölçer, AI yorumlar; keşif kartından '🤖 AI'a sor' bağlamı) + **🎯 GODMOD ENGINE sekmesi** (tarama işi + analiz + GERÇEK Δviews; `engine.hpp` CLI ile paylaşımlı) + **🔎 KEŞİF v2.0 — 5-FAKTÖRLÜ ŞEFFAF SKOR** (kullanıcı raporu: "'2026' konusunda video yap" kartı ANLAMSIZDI → tohumdaki '2026' çıkarıldı, SAF RAKAM/YIL asla konu değil, TEK KANAL spam reddi, 2-3 kelimeli öbekler 'gta 6', kategori kelimesi konuyu YUTAMAZ + ×0.6 ceza, UTF-8 Türkçe tokenizer 'seçim' kopmuyor, kod-noktası uzunluk kapısı 'ın' eki düşer, TR/EN bölge seçimi: 've/bir/ile' dil-ayrıcı tohumlar Türk yüklemelerini getirir, kartta NEDEN BU KONU: skor=kanıt×momentum×özgüllük×çeşitlilik×özgünlük kırılımı) + 🔬 MOTOR SAĞLAMASI: 32 sentetik kontrol (yeni: 2026 reddi, tek kanal reddi, momentum sıralaması, kategori konuyu yutamaz, Türkçe tokenizer) + 📕 TAHMİN DEFTERİ (1 hafta günlük doğrulama: TUTTU/TUTMADI) + ISI sıralı 'ŞUNU YAP: X konusunda video yap — <tarih>' eylem planı + kanıt videolar + P(top%10) + yayın saati. Çalıştır → `http://127.0.0.1:8765/` |


## Arastirma

| Klasör | İçerik |
|---|---|
| [Arastirma/_GLM](Arastirma/_GLM/) | **GLM sohbet arşivi + proje panosu** — 13 hesabın tamamından (12'si dolu, `Hesap 13` boş) 898 sohbet / 10.664 mesaj / 05.08.2025–17.12.2026 aralığı, `GLM_Manager` ile `__Secure-owui_refresh` üzerinden çekildi. `index.html` panosu: hesap → proje → tıklanabilir chat linki (`chat.z.ai/chat/<id>`), 27 proje ailesi (MVPimguiForm, Metin2 C++ araçları, FuncFinder/RTTI/PDB, DLL enjeksiyon kiti, UniversalObfuscator, koruma/lisans, pipe/heartbeat, Metin2 Web 3D MMORPG, z.ai orkestratör, AI_TOOLS repo araştırmaları, Arena.ai otomasyonu…), çok hesaplı projeler katkı veren hesaplarla işaretli, canlı arama. Tam dökümler (Thought Process + Ran commands dahil) **şifreli RAR**'da (`glm_sohbet_arsivi.part1/2.rar`, RAR5 `-hp` başlık+veri AES; parola repoda tutulmaz). |

**Canlı test raporu:** [TEST_RESULTS.md](TEST_RESULTS.md) — 2026-12-01'den beri
Alibaba HK datacenter IP'den birebir denendi (28 bölüm): hangi araç/arka plan çalışıyor
(65 dil TED transkripti proxy ile; Opera EU/AM ile TR çeviri; WARP ile 4,5
saatlik tam transkript; `next` uç noktasıyla proxy'siz künye + 2000 yorum/0
hata; n-challenge+PO Token reçetesiyle video/ses indirme; 300.013 yorum 0 hata;
661.392 yorum/17,5 dk fast araçla; parmak izi rotasyonu 403 duvarını
atlatamıyor — duvar (IP × uç nokta) durum bazlı), hangisi çalışmıyor
(yt-dlp ham hâliyle ve youtube-transcript-api proxy'siz bot engelli; 14 araç
bug'ı test sırasında bulundu ve düzeltildi).

Sıradaki araç önerileri: [ROADMAP.md](ROADMAP.md) — arama, web-okuyucu, medya indirme,
Telegram teslimatı, Wayback ve dahası (doğrulanmış kaynaklarla).

## AI klasörü (a/)

`a/` — ajanların/AI'ın doğrudan kullanacağı Python araçları:
- `a/text_to_voice` (metin→ses; 12 motor)
- `a/text_translate` (metin→çeviri; 5 motor)
- `a/youtube_godmod` (YouTube trend/tahmin motoru; sıfır AI/ML)

Gerekiyorsa anahtar, ortam değişkeninden de okunur (`GEMINI_API_KEY`,
`GROQ_API_KEY`, `ELEVENLABS_API_KEY`, `OPENAI_API_KEY`,
`DEEPGRAM_API_KEY`, `GOOGLECLOUD_API_KEY`, `DEEPL_API_KEY`).

## Yeni araç ekleme kuralı

- Klasör adı: `<Servis>_<İşlev>` (örn. `Cloud_Yandex`, `Mail_Gmail`)
- İçerik: tek dosyalık, sıfır bağımlılıklı CLI + `SKILL.md` (ajan talimatı)
  + `README.md` (insan dokümanı) + varsa kimlik dosyalarını hariç tutan
  `.gitignore`
