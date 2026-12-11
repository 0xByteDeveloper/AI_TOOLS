# GithubEater — GitHub'da uç modlarla repo arama + kod arama + devasa yorum çekme + SUPERMOD (yüz binlerce repo indir/satır satır analiz/projene kat)

YouTube_Video'daki "sınırları zorla, mod'la, ölç" zihniyetinin **GitHub API
uyarlaması**: GitHub'un tüm resmi/ölçülmüş duvarları (1000 arama tavanı, 30.000
liste tavanı, 30/DK arama havuzu, trickle-hang) tek tek canlı ölçüldü ve her biri
için **kırıcı mod** kodlandı. Sıfır bağımlılık (yalnız python3 stdlib).

Dokümanlar: **[GITHUB_LIMITS.md](GITHUB_LIMITS.md)** (canlı ölçülmüş sınır/endpoint
haritası — her satırda kanıt) · **[BENCHMARKS.md](BENCHMARKS.md)** (MOD evrim
çizelgesi + ölçülmüş hızlar) · **[SUPERMOD.md](SUPERMOD.md)** (SUPERMOD
HARDCORE_EAT çağrı protokolü + 100.000 repo canlı kanıtı + yeni sohbette birebir
tekrar için kopyala-yapıştır prompt) · **[CLIENTLESS_SNIPER.md](CLIENTLESS_SNIPER.md)**
(oyun clientless nişancı rehberi: %100 oyun garantili sorgular + tuzaklar) ·
**[SKILL.md](SKILL.md)** (ajan talimatı)

| Araç | Ne yapar | Ölçülmüş hız |
|---|---|---|
| `gh_rate_probe.py` | Limit sondası: havuz tablosu + 1000 tavanı + 30K liste tavanı + ETag ücretsizlik + GraphQL maliyet kanıtları — **tek turda yeniden üretir** | tam tur ~2 dk |
| `gh_repo_search.py` | **REPO ARAMA + TAVAN KIRICI**: `--mode classic` 1000'de ölür (kanıt), `--mode window` zaman+yıldız pencere bölmesiyle sınırsız | `stars:>500` Python: **4.852 tekil / 49 istek / 252 sn** (klasik 1000'de durur) |
| `gh_code_search.py` | **CODE arama**: AND (`--and`) + **istemci-tarafı OR** (`--or` — API'de OR yok) + dosya arama (`--filename/--path/--language/--extension/--repo/--org`) | 2 OR sorgusu → 68 tekil dosya |
| `gh_clientless.py` | **DERİN kod arama (MOD-9)**: 1000 tavanını `language:`×`extension:`×`size:`(REKÜRSİF ikili bölme) fragmentasyonuyla KIRAR + oyun clientless nişancı preset'i + bacak-başı checkpoint + 7,5sn istek-bazlı pacing | `clientless` evreni 25.536 → **14.894 vuruş/6.820 repo**; preset: 7.549/3.899 |
| `gh_sniper_filter.py` | **Sniper filtresi**: 'clientless' = oyun botu VE clientless VPN/RDP — puanlamayla ayırır (+2 oyun adı, +1 bot/packet, -3 vpn/rdp) | oyun MASTER: **3.287 vuruş/1.428 oyun repo'su** |
| `gh_comments_fast.py` | **DEVASA yorum çekimi** (YouTube 100K-300K muadili): `--mode rest` = global akış ~100/sn ama 30.000 tavan; `--mode graphql` = imleç yürüyüşü **SINIRSIZ** + trickle-hang'e hard-deadline + otomatik sayfa küçültme; `--expand-org` = org'ın TÜM repoları | REST: **10.000 @ 103/sn** · GraphQL: **40.594 @ 75,3/sn — 30K tavanı aşıldı** (205 yorum/istek) |
| `gh_raw_fetch.py` | **KOTA-DIŞI dosya çeker** (raw CDN — token bile gerekmez): ağaç listesi + 16 thread toplu indirme + glob filtre | **41-46 dosya/sn, 0 hata** (flask 236/236) |
| `gh_watch.py` | **ÜCRETSİZ izleme**: ETag 304 kota düşürmez — 100 kaynağı saatlerce 0 kota ile izle | 12 istek → 11 tanesi bedava 304 |
| `gh_parallel_fetch.py` | **ÇOK BAĞLANTILI indirme (MOD-10)**: HTTP Range × N thread tek büyük dosya için; release asset + raw CDN'de 0 kota | **119,8 MB/sn (8 bağlantı)** — tek akışın 4,4 katı (ölçüm: MDM'den de hızlı) |
| `gh_lib.py` **GH_PROXY** | **BLOK-FALLBACK (MOD-11)**: `GH_PROXY=socks5h://…` (WARP) veya `http://…` (Opera) → GithubEater'in TÜM araçları tek değişkenle Net_VPN'in tarayıcısız VPN'lerinden çalışır | API 200 OK VPN'den · yağmuru **21 dosya/sn** · paralel indirme **1,9 MB/sn** |
| `gh_turbo.py` | **TURBO-MAX REPO ÇEKİCİ (MOD-12/13)**: GraphQL search 1 puan/istek × 100 repo × N paralel walker × özyinelemeli stars:/created: bölme; **otomatik işçi geri-çekilmesi** (403 ikincil limitte 8'e iner) · **token havuzu** (GH_TOKENS: N token = N × 142/sn) · **README yağmuru v2** (keep-alive: 776/sn sondaj, 18,8×) · **--rain** (keşif+README İNDİRME tek komut) + oyun filtresi | **keşif 141,8 repo/sn sürekli** (tek token tavanı, kanıtlı) · patlama 266/sn · uçtan uca **21.278 repo + 309 MB README / 470 sn** (eski akışın 2,1×'i, 3 komut yerine 1) |
| `gh_hardcore.py` | **HARDCORE_EAT (MOD-14)**: MD koleksiyonundan havuz çıkarır (969K/13,5sn) → N paralel codeload tarball (0 API puanı, keep-alive) → bellekte satır satır analiz (30 teknik SIMD str.count + fonksiyon/snippet hasadı + puanlama) → katalog + CAPTCHA_COZUCU projesi sentezler; **kısmi analiz** (12 MB tavanda kesik tarball'ın indirilen kısmı değerlendirilir — sıfır israf); crash-safe resume | **100.000 repo / ~2 saat** · **14,2 repo/sn · 289,5K satır/sn · 42,8 MB/sn sürekli** · 2,04 G satır · 87,9 GB kod · 25.961 snippet · 0 hata (%99,6 canlı) |
| `gh_combo_probe.py` | **Kombinasyon kesinlik sondası**: aday sorguların oyun yüzdesini ölçer (TIER-A: %100) | 35 sorgu / 6,4 dk — `clientless l2` %0,6, `tibia` %13 ölçüldü |
| `gh_frag_probe.py` | **Fragman sondası**: `text-match+json` ile vuruşun DOSYA İÇERİĞİNDEKİ bağlamını çeker (elle denetim kanıtı) | 41 sorgu, 1.100+ satır kanıt |
| `gh_combo_audit.py` | **Kesinlik denetimi**: elle onaylı oyun listesi + ekosistem/bağlam kuralları → sorgu başına oyun % tablosu | 625 repo elle denetlendi (226 oyun kararı) |
| `gh_repos_readme.py` | **repo+readme TEK SATIR listesi**: sniper çıktısını repo başına indirger, README yolunu raw CDN HEAD sondasıyla ücretsiz bulur | 1.428 repo → 1.278 README bulundu (0 kota) |

## Hızlı başlangıç

```bash
export GITHUB_TOKEN=ghp_...        # (public veri için token şart değil ama havuz 60/sa→5000/sa)

# 1) Tüm duvarları tek turda kendin ölç (kanıtlar canlı üretilir)
python3 gh_rate_probe.py

# 2) Repo arama: klasik mod tavana çarpar, pencere modu KIRAR
python3 gh_repo_search.py "language:Python stars:>500" --mode classic
python3 gh_repo_search.py "language:Python stars:>500" --mode window --budget 80

# 2-TURBO) AŞIRI HIZLI repo çekimi (MOD-13 — 141,8 repo/sn sürekli / 266 patlama):
python3 gh_turbo.py --q "language:Python stars:>500" -o results/py500      # 21K repo ~2,5 dk
python3 gh_turbo.py --q "language:Python stars:>500" --workers 8 --rain -o results/py500_rain  # + README'ler İNDİR (309 MB / 470 sn)
python3 gh_turbo.py --preset clientless-games --game-filter -o results/oyun  # oyun ailesi ~51 sn
GH_TOKENS="tok1 tok2" python3 gh_turbo.py --q "..." --workers 16 -o results/n   # N token = N × 142/sn

# 2-HARDCORE) 100 BİNLERCE repoyu İNDİR + satır satır ANALİZ et + projeye kat (MOD-14):
python3 gh_hardcore.py -o results/hardcore_captcha --sample 100000 --workers 24
#   ↳ tek komut: 26 MD→969K havuz → 100K seç → indir → analiz → katalog+proje
#   ↳ ölçüm: 100.000 repo / ~2 saat / 2,04 G satır / 298,8 GB / 0 API puanı (2 çekirdek)
python3 gh_hardcore.py --phase run --smoke 100 -o results/hardcore_captcha       # hız testi
python3 gh_hardcore.py --phase report -o results/hardcore_captcha                # sadece rapor
python3 gh_hardcore.py --phase run -o results/hardcore_captcha                    # kaldığı yerden

# 3) Kod arama: AND / OR / dosya
python3 gh_code_search.py --and "SELECT" "JOIN" --language sql
python3 gh_code_search.py --or "BEGIN RSA" "BEGIN OPENSSH" --filename authorized_keys

# DERİN kod arama (1000 tavanını kırarak) + oyun nişancısı:
python3 gh_clientless.py --deep clientless --enrich -o results/clientless_all
python3 gh_clientless.py --preset clientless-games --enrich --stars -o results/clientless_games
python3 gh_sniper_filter.py --from results/clientless_games.jsonl

# 4) Dev yorum çekimi (kubernetes: 100K+ yorum var)
python3 gh_comments_fast.py kubernetes/kubernetes --mode rest   --limit 30000 --out k8s_rest.jsonl
python3 gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 60000 --out k8s_gql.jsonl
python3 gh_comments_fast.py --expand-org kubernetes --mode graphql --limit 100000

# 5) Kota-dışı dosya indirme + ücretsiz izleme
python3 gh_raw_fetch.py pallets/flask --include "*.py" --threads 16
python3 gh_watch.py repos/pallets/flask/releases --interval 30 --loop

# 5b) Büyük dosyayı 4,4× hızla indir (çok bağlantılı range; misterdownloadmanager'dan hızlı)
python3 gh_parallel_fetch.py <release-asset-url> -t 8

# 5d) GitHub BLOKLARSA → tarayıcısız VPN fallback (MOD-11, BENCHMARKS §11):
python3 ../Net_VPN/warp_vpn.py serve 1080 &        # WARP (socks5h)
GH_PROXY=socks5h://127.0.0.1:1080 python3 gh_repo_search.py "..." --mode window
python3 ../Net_VPN/opera_vpn.py serve 18080 EU &   # ya da Opera (http CONNECT)
GH_PROXY=http://127.0.0.1:18080 python3 gh_parallel_fetch.py <url> -t 8

# 5c) Oyun clientless AVI: %100 oyun sorguları + readme listesi (CLIENTLESS_SNIPER.md)
python3 gh_frag_probe.py -q "clientless joymax" "clientless rsbot" "clientless silkroadsecurity"
python3 gh_combo_audit.py                          # oyun % tablosu
python3 gh_repos_readme.py                         # repo | readme | açıklama (tek satır/repo)

# 6) EKSTREM MODLAR
export GH_TOKENS="ghp_token1,ghp_token2,ghp_token3"   # token havuzu: N kat kota,
python3 gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 100000  # rotasyon otomatik
git clone --filter=blob:none --depth 1 --no-checkout https://github.com/kubernetes/kubernetes.git
# → 32.119 dosyalık ağaç envanteri 1,3 sn / 1,5 MB'da, kota 0 (reçete: GITHUB_LIMITS §5b)
```

## Duvar haritası (özet — tamamı GITHUB_LIMITS.md'de kanıtlı)

| Duvar | Ölçüm | Kırıcı mod |
|---|---|---|
| Arama 1000 sonuç tavanı | sayfa 11 → 422 | `--mode window`: zaman+yıldız bölme (tek gün 17.959 sonuç → bant bölmesi) |
| KOD arama 1000 tavanı | total=25.536, tek sorgu 1000'de ölür | `gh_clientless.py`: dil×uzantı×boyut fragmentasyonu (14.894 vuruş) |
| Liste 10.000 / 30.000 tavanı | sayfa 100 → 422 (issues), 301 → 422 (comments) | `--mode graphql`: imleç yürüyüşü sınırsız (GitHub'ın 422 mesajı tarifi: "cursor based pagination kullanın") |
| search 30/DK, code_search 10/DK | canlı sayaç | istek-bazlı 7,5sn pacing (8/DK güvenli marj — sprint = 403 yapışkan ceza, ölçüm: 7+ dk) |
| GraphQL trickle-hang (50-issue sayfa ∞) | 25 issue=9,2 sn · 50 issue=asla dönmez | hard-deadline (thread+join+soket kapatma) + otomatik sayfa küçültme |
| GraphQL ikincil limit (4-5 paralel kanal) | 403 + retry-after, ceza yapışkan | 2 yürüyücü + uyu/devam; MOD-13: keşifte 12/16 worker 8'den YAVAŞ (115/125 vs 141,8/sn) → otomatik geri-çekilme (403'te işçi 8'e) |
| core 5.000/saat | — | graphql AYRI havuz (+5.000) + raw CDN (kota-dışı) + ETag 304 (bedava) |
| raw CDN yumuşak kısması (IP bazlı, MOD-13) | ~100K+ istek/IP → hız 221→56/sn, bulunma %99→%55 **SAHTE 404** | ikinci geçiş (soğuma + yeniden) kodda otomatik; sürekli akışta 128 thread |

## YouTube_Video ile aynı aile

| YouTube (TEST_RESULTS/SPEEDMODS) | GithubEater karşılığı |
|---|---|
| `mod_5` `--pace`/`--wall-sleep` duvar-farkında tempo | `gh_lib.py` havuz izleme + reset-farkında uyku + istek-bazlı 7,5sn pacing (MOD-9 dersi: sayfalar-arası uyku yetmez — bacak sınırlarında istekler 0sn aralıkla patlar) |
| `mod_8` arama pencere genişletme (613 → 13.055) | `gh_repo_search --mode window` (1000 → 4.852+) · `gh_clientless --deep` (1000 → 14.894) |
| `mod_3` çok zincir keep-alive | REST 100/sn + 2 GraphQL yürüyücü |
| checkpoint/kesintisiz devam | `gh_watch.py` ETag delta (304 = bedava) + `gh_clientless.py` bacak-başı checkpoint |
| kota çoğaltma (IP rotasyonu) | token havuzu (her token kendi 10K/saat çift havuzu) |

## Sonuç veri setleri (`results/`)

- `clientless_GAMES_MASTER.txt` — **oyun clientless birleşim veri seti:
  3.287 vuruş / 1.428 repo** (repo | dosya | [skor ★yıldız] açıklama)
- `clientless_games.{jsonl,txt}` — preset koşusu (7.549 vuruş / 3.899 repo)
- `clientless_all.{jsonl,txt}` — derin evren (14.894 vuruş / 6.820 repo;
  1000 tavanı kırılmış) + `_sniper.txt` / `_noise.txt` ayrık dosyaları
- `clientless_probes.json` — sorgu evreni sondaj verileri
- `clientless_GAMES_REPOS.txt` — **repo başına TEK SATIR: repo | README |
  [skor ★yıldız] açıklama** (1.428 satır; readme yolu raw CDN'den ücretsiz)
- `combo_audit.json` / `frag_probe.jsonl` / `manual_adjudication.json` —
  kesinlik ölçümü: 40 sorgu, 625 repo elle denetimi (TIER-A kanıtları:
  joymax/rsbot/silkroadsecurity/azerothcore/d2bs/oasisbot/xigncode %100)
- `k8s_gql_60k.jsonl` — 60.029 yorumluk GraphQL duvar-kırma kanıtı
  (125,6/sn — mod_2'nin 40.594 @ 75,3/sn kanıtının 2. ölçümü)
