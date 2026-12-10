# GITHUB_LIMITS — GitHub API sınır ve uç nokta haritası (CANLI ÖLÇÜM)

**Tüm satırlar gerçek isteklerle ölçüldü** (2026-12-09 sondaj turları; token'lı
PAT). Bu dosya `GithubEater` araçlarının mimarisinin *neden böyle* olduğunu
gerekçelendirir. Ölçüm aracı: `gh_rate_probe.py` (her bölümü kendin yeniden
koş). YouTube tarafındaki `TEST_RESULTS.md` zihniyeti: kanıt olmadan sayı yok.

---

## 1) HAVUZ HARİTASI — /rate_limit kaynak tablosu (canlı)

| Havuz | Limit | Reset | Not |
|---|---|---|---|
| `core` | **5.000 / saat** | saatlik | REST'in ana havuzu |
| `search` | **30 / DK** | dakikalık | repo/issue/kullanıcı arama |
| `code_search` | **10 / DK** | dakikalık | kod arama (AYRI, daha dar) |
| `graphql` | **5.000 / saat** | saatlik | **core'dan BAĞIMSIZ** (kanıt §6) |
| `audit_log` | 1.750 / saat | saatlik | org denetim günlüğü |

Sondaj çıktısı (2026-12-09):

```
kaynak                kalan  limit  reset(sn)
code_search              10     10        59
core                   4992   5000      3433
graphql                5000   5000      3599
search                   30     30        59
```

**Pratik anlamı:** core + graphql = **toplam 10.000 istek/saat** çift kanal;
search 30/DK = 1.800/saat; kod araması 600/saat. Çoklu token = doğrusal çarpan
(hesap başına ayrı havuz).

## 2) ARAMA 1000 SONUÇ TAVANI (kanıt)

`search/repositories` sayfa yürüyüşü (per_page=100):

```
sayfa 10: 200, 100 sonuç
sayfa 11: HTTP 422 → "Only the first 1000 search results are available"
```

- Tavan **sorgu başına 1000** — sorgu değişirse tavan sıfırdan başlar.
- **Kırıcı reçete** (önceki oturumda geliştirildi, `gh_repo_search.py --mode window`):
  sorguyu `created:YYYY-AA-GG..YYYY-AA-GG` zaman pencerelerine böl; pencere
  dahi 1000'i aşarsa önce zamanı yarıla, sonra `stars:` bantlarına böl.
  Tek günlük dilimde bile **17.959** sonuç ölçüldü → yıldız bandı bölmesi şart.
- **Canlı kanıt (bu repo):** `language:Python stars:>500` → klasik mod 1000'de
  tıkanır; pencere modu **4.852 tekil / 49 istek / 252 sn** topladı (BENCHMARKS §2).

## 3) LİSTE SAYFALAMA TAVANI — page parametresi (kanıt, endpoint'e göre değişir!)

`page=` offset sayfalaması büyük veri kümelerinde 422 verir. Tavanlar
ikili aramayla ölçüldü (kubernetes/kubernetes, per_page=100):

| Endpoint | Son çalışan sayfa | Tavan | 422 mesajı |
|---|---|---|---|
| `/issues?state=all` | **99** (9.900 öğe) | ~10.000 | *"Pagination with the page parameter is not supported for large datasets, please use cursor based pagination"* |
| `/issues/comments` (global akış) | **300** (30.000 öğe) | **30.000** | aynı mesaj |
| `/commits` | ≥100 (test edildi) | — | — |

- GitHub'ın mesajı tarifi kendisi veriyor: **"cursor based pagination kullanın"**
  → GraphQL imleç yürüyüşü tam olarak bu (kanıt §6: sınırsız derinlik).
- `gh_comments_fast.py --mode rest` 30.000 yorumda duvara çarpar (mod_1 ölçümü:
  **30.000 yorum @ 96,8-103/sn, 301. istekte 422**); `--mode graphql` tavanı AŞAR.

## 4) ETag 304 = ÜCRETSİZ (kanıt)

Aynı kaynak, `If-None-Match`:

```
istek 1: 200, ETag="94bb9b83…", core remaining=4990
istek 2 (If-None-Match): HTTP 304, core remaining=4990   ← DÜŞMEDİ
```

- **304 kota düşürmez.** Değişmeyen kaynakları saatlerce izlemek bedava
  (`gh_watch.py`).
- PÜF NOKASI (önceki oturum dersi): ETag **Accept başlığına duyarlı** —
  farklı `Accept` ile atılan istek farklı ETag üretir, 304 gelmez.
  Aynı kaynak için hep aynı başlık setini kullan.

## 5) raw.githubusercontent.com — KOTA-DIŞI KANAL (canlı)

- `api.github.com` kotasına **girmez** — token bile gerekmez (public repo).
- Ölçüm (bu oturum, flask, `gh_raw_fetch.py`): **236/236 dosya, 16 thread =
  41-46 dosya/sn, 0 hata** (tek bağlantıda 62 dosya/sn).
- Tek API maliyeti ağaç listesi: `git/trees/{ref}?recursive=1` = **1 core isteği**.
- 100K+ dosyalık ağaçta `truncated: true` dönebilir → klasör bazlı yürüyüş gerekir.

### 5b) git partial-clone — tam-repo için kota-dışı uç mod (canlı ölçüm)

`git clone --filter=blob:none --depth 1 --no-checkout` (git protokolü,
api.github.com'a hiç dokunmaz):

```
kubernetes (32.119 dosya): ağaç envanteri  1,3 sn · 1,5 MB .git
flask (236 dosya): blob'lu checkout dahil  2,7 sn (tam klon: 1,3 sn)
```

- **32 bin dosyalık ağaç 1,5 MB'da**: API `git/trees` (truncate riskli) ya
  da 32K raw isteği (~11,5 dk @ 46/sn) yerine 1,3 saniye.
- Blob'lar (`git checkout` / `git show HEAD:dosya`) İSTEĞE BAĞLI ve yine
  kota-dışı iner — "hepsini istiyorum ama şimdi değil" için tasarlanmış.
- Küçük repoda tam klon daha hızlı (flask 1,3 sn < 2,7 sn) — partial'ın
  alanı DEV repo + tembel blob.

## 5c) TOKEN HAVUZU — kota çoğaltma (YouTube mod_7 IP-rotasyonu muadili)

- Her token **kendi 5.000 core + 5.000 graphql/saat** çift havuzuna sahiptir
  → N token = N kat kota, doğrusal.
- `gh_lib.py` uygulanmış hali: `GH_TOKENS="tok1,tok2,..."` (virgülle) veya
  `GH(tokens=[...])` — token tükenince UYUMAK YERİNE bütçesi olan tokene
  round-robin geçilir; hepsi bitince en erken reset beklenir.
- Havuzlar **token başına** izlenir; `pool_state()` toplam görünüm verir.

### 5d) raw CDN yumuşak kısması — IP bazlı, SAHTE 404 (MOD-13 canlı ölçüm)

- **Duvar:** tek IP'den ~100K+ sürekli raw isteği sonrası hız **221 → 56
  repo/sn**'ye düşer VE bulunma **%99 → %55**'e çöker — 429/403 DÖNMEZ,
  durum histogramı yalnız {200, 404}: **sahte 404'ler**. Kota kanalıyla
  ilgisizdir (IP bazlı); dakikalar içinde gevşer (kanıt: soğumuş 5K dilim
  taze sondajda %99 / 221 repo/sn).
- **Tatlı noktalar (ölçüm):** HEAD sondaj 128 thread; GET indirme kısa
  örneklemde 256 (513 repo/sn), sürekli akışta 128 (85-97, güvenilir).
  256 thread 20K+ sürekli akışta düşürür (%78 bulunma).
- **Çare (gh_turbo'da otomatik):** ikinci geçiş — bulunamayanlar uyarlamalı
  soğuma (5-30sn) sonrası 32 thread'le yeniden (oyun presetinde +26 kurtarma).
- **Keep-alive şart:** urllib istek başına yeni TLS açar (41 repo/sn);
  kalıcı bağlantı 776 repo/sn sondaj (18,8×) — `RawProber` (MOD-13).
- `HEAD` dal referansı geçerlidir (`/owner/repo/HEAD/README.md` → 200):
  varsayılan dalı bilmeden tek atış — [main, master, HEAD] sırası yerine
  HEAD önce → en kötü durum 24 deneme yerine 8.

## 6) GRAPHQL — süper kanal (üç kanıt)

**a) AYRI havuz:** GraphQL istekleri core'u düşürmez.

```
5 iç içe sorgu sonrası: graphql 4999/5000 · core önce→sonra: 4990→4990
```

**b) Dev iç içe sorgu ~1 puan:** tek istekte 25 issue + her biri 100 yorum
düğümü = binlerce satır tek istekte taşınır. REST aynı veri için 25+ istek yakar.

**c) TRICKLE-HANG (kritik keşif):** ağır iç içe sayfa (50 issue × ~30 yorum,
bodyText'li) **hiç dönmez** — GitHub yanıtı damla damla gönderir, bağlantı
açık kalır. Ölçüm (kubernetes):

```
sayfa 10 issue  →  2 sn   ✓
sayfa 25 issue  →  9,2 sn ✓
sayfa 50 issue  →  ∞      ✗ hiç dönmedi (100 sn'de bile)
```

**Reçete (`gh_comments_fast.py`):** istek başına **HARD-DEADLINE** (arka plan
thread + join(timeout); aşılırsa soket kapatılır → trickle ölür) +
**otomatik sayfa küçültme** (50 → 25 → … → min 5) + hızlı sayfalarda kademeli
büyütme. Kırılganlık kanıtlandı; çözüm ölçüldü.

## 7) GRAPHQL İKİNCİL LİMİT (ölçülmüş duvar)

- 4-5 paralel GraphQL kanalı → **403 + `retry-after`** (birincil havuz düşmediği
  halde!). Ceza **yapışkan**: patlamadan sonra bile birkaç dakika 403 gelir.
- **502 kapı hatası:** ağır sorgularda ara sıra; üstel geri çekilme (5s → 10s
  → …) ile geçer.
- Reçete: varsayılan **2 yürüyücü** (issues + pulls ayrı connection), uyu+devam
  (min 60s), patlama başlangıcında 1 sn kaydırmalı başlatma.

## 8) ARAMA HAVUZU DAVRANIŞI (canlı)

- `search` 30/DK: reset dakikalik, sayaç gerçek zamanlı düşer (`19/30 (reset 6s)`).
- `total_count` sayfalama arasında oynar (850.247 → 850.248 ölçüldü) —
  **toplam sayıyı kesin sayma**: pencere toplamlarının dedup'ı gerçek cevaptır.
- Kod aramasında OR/regex **YOK** (yalnız web Blackbird, oturum ister):
  API'de **istemci-tarafı OR** = terim başına sorgu + client union
  (`gh_code_search.py --or`, ölçüm: 68 tekil dosya 2 sorgudan).

### 8b) code_search İKİNCİL LİMİTİ — pacing dersi (canlı, 2026-12-09 akşam koşusu)

- 10/DK havuzuna **sprint** (ardışık hızlı istek) → **403 + Retry-After**;
  ceza **YAPIŞKAN**: ceza kutusunda erken istek cezayı YENİLİYOR (ölçülen en
  uzun ceza **7+ dk**; /rate_limit uçtan bakınca birincil havuz 10/10 DOLU
  görünür — ikincil ceza orada GÖRÜNMEZ, ayrı mekanizma!)
- Sayfalar-arası uyku YETMEZ: bacak/silime sınırlarında istekler 0sn aralıkla
  patlar (1 sayfalık bacak = 0 uyku) → **İSTEK BAZLI küresel pacing** gerekli
- 6,0sn = tam 10/DK → pencere taşması yine duvara çarptırır; **7,5sn =
  8/DK güvenli marj = cezasız sürekli akış** (`gh_clientless.py`
  `CODE_SEARCH_PACE`, koşu boyunca 41 ikincil uyku eksiksik uyundu, 0 kilitlenme)

### 8c) KOD ARAMA 1000 TAVANINI KIRMA — fragmentasyon ekseni ve SINIRI (canlı)

- Kod aramada tarih niteleyicisi (`created:`/`pushed:`) YOK → repo aramanın
  pencere yöntemi uygulanamaz; eksenler: `language:` × `extension:` ×
  `size:` (byte aralığı)
- **REKÜRSİF ikili bölme şart:** sabit boyut aralığı 1000+ kalanda Kayıp
  veriyor (ölçüm: markdown.md 8KB+ dilimi 2.452 → sabit aralık 1.452
  kaybediyordu; ikili bölme 512B tabanına kadar iner)
- **SINIR — aynı-boyut fork kümesi:** c.c 37.501-38.438B aralığında bile
  1.039 sonuç (aynı dosyanın binlerce kopyası) — boyut ekseninden ASLA
  ayrılamaz → tavanın kalıcı olduğu dilim kalır
- Sonuç: `clientless` (total 25.536) → **14.894 vuruş / 6.820 repo**
  (`gh_clientless.py --deep`, 387 istek, ~2 saat)

## 9) GÜNLÜK TAVAN TAHMİNİ (hesap)

Tek token, tek saatte teorik çatı: core 5.000 + graphql 5.000 = **10.000
istek/saat**. REST yorum kanalı 100 yorum/istek → 500.000 yorum/saat teorik;
ama liste tavanı 30.000/repository (§3) → **gerçek derinlik yalnız GraphQL'de**
(imleç yürüyüşü sınırsız). Çoklu token = doğrusal ölçek.

## 10) Özet reçete tablosu

| Görev | Doğru kanal | Neden |
|---|---|---|
| Repo arama, 1000+ sonuç | `gh_repo_search --mode window` | 1000 tavanı pencere bölmesiyle kırılır (§2) |
| Kod arama, 1000+ / TAM evren | `gh_clientless.py --deep` | dil×uzantı×boyut fragmentasyonu (§8c) |
| Oyun clientless avı | `gh_clientless.py --preset clientless-games` + `gh_sniper_filter.py` | oyun-adı bacakları + readme kanalı + puanlama (§8b, BENCHMARKS §9) |
| Kod arama AND | `gh_code_search --and` | tek sorgu, AND doğal |
| Kod arama OR | `gh_code_search --or` | API'de OR yok → istemci union (§8) |
| Yorum ≤30K | `gh_comments_fast --mode rest` | ~100/sn, basit |
| Yorum >30K / TÜMÜ | `gh_comments_fast --mode graphql` | imleç sınırsız + ayrı havuz (§3, §6) |
| Dosya içeriği toplu | `gh_raw_fetch` | kota-dışı (§5) |
| Değişiklik izleme | `gh_watch` | 304 bedava (§4) |
| Limit durum sağılığı | `gh_rate_probe` | tüm kanıtları tek turda yeniden üretir |

## 12. BLOK-FALLBACK: tarayıcısız VPN merdiveni (2026-12-10 ölçüm)

GitHub IP-bazlı blok bastığında (yapışkan ikincil-limit cezası, 403'ler
sürerken) tüm GithubEater araçları `GH_PROXY` ile Net_VPN'in tarayıcısız
VPN'lerinden çalışır — kod değişikliği yok (BENCHMARKS §11 kanıtları):

| Kademe | VPN | GH_PROXY | Ölçülen |
|---|---|---|---|
| 1 | **WARP** (`warp_vpn.py serve 1080`, wireproxy) | `socks5h://127.0.0.1:1080` | API 200 OK (ilk +3,2sn, keep-alive 0,32sn) · yağmuru 21 dosya/sn · 8-bağlantılı indirme 1,9 MB/sn |
| 2 | **Opera** (`opera_vpn.py serve 18080 EU`) | `http://127.0.0.1:18080` | API 200 OK (~1,9sn) — oturum bayatlarsa `register` ~1sn |
| 3 | **Hola** (`hola_vpn.py serve 18086 us`) | `http://127.0.0.1:18086` | 47 ülke; API blokluysa `--bootstrap opera` |

Dersler (canlı):
- Token KOTA'SI IP'ye değil token'a bağlı → VPN kota tükenişini çözmez
  (çare: `GH_TOKENS` havuzu, mod_7); VPN yalnızca gecikme ekler.
- WARP çıkışı PAYLAŞIMLI Cloudflare IP'si → anonim 60/saat havuzu çoktan
  yakılmış olabilir (ölçüm: `used 60/60`) — token'la çalışınca önemsiz.
- WARP 16-thread patlamada stall olabilir → yeniden başlat + 8 thread.
- İkincil-403 başlıkları YALAN söyler (`remaining: 0` der, gerçek 1834/5000
  ölçüldü) → gh_lib artık 403-ikincil yanıtını havuza YAZMAZ.
