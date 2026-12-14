---
ad: GithubEater
aciklama: >-
  GitHub'da uç modlarla veri çekme skill'i: repo arama (1000 sonuç tavanını
  ZAMAN+YILDIZ PENCERE BÖLMESİYLE KIRAN motor — kanıt: 4.852 tekil/49 istek),
  kod arama (AND + istemci-tarafı OR + dosya arama), DERİN kod arama
  (1000 tavanını language×extension×size fragmentasyonuyla KIRAN motor —
  kanıt: clientless evreni 25.536 dosyadan 14.894 vuruş/6.820 repo),
  oyun clientless nişancı preset'i + sniper filtresi (oyun botu vs
  clientless VPN), DEVASA issue/PR yorum çekimi (REST ~100/sn ama 30.000
  liste tavanı; GraphQL imleç yürüyüşü SINIRSIZ + trickle-hang'e
  hard-deadline + otomatik sayfa küçültme; org'ın tüm repoları), kota-dışı
  raw CDN dosya indirme (keep-alive README yağmuru: 776 repo/sn sondaj,
  18,8×; --rain ile keşif+indirme TEK komutta 21.278 repo + 309 MB /
  470 sn), keşif tavanı haritalandı (tek token sürekli 141,8 repo/sn —
  403 ikincil limit kanıtı; kısa evren patlaması 266/sn; otomatik
  işçi geri-çekilmesi; N token = N × 142/sn GH_TOKENS havuzu), ETag 304
  ücretsiz değişiklik izleme, çok bağlantılı indirme (119,8 MB/sn) ve
  GH_PROXY blok-fallback (WARP/Opera tarayıcısız VPN'lerinden çalışma),
  ve SUPERMOD: HARDCORE_EAT (MOD-14, gh_hardcore.py) — yüz binlerce
  repoyu TEK komutta indirip satır satır analiz edip kendi projene katan
  motor (kanıt: 100.000 repo / 2,04 G satır / 87,9 GB kod / ~2 saat /
  298,8 GB indirme / 0 API puanı / %99,6 canlı; yeni oturumda birebir
  tekrar için SUPERMOD.md çağrı protokolü). Tüm duvarlar canlı ölçüldü
  (GITHUB_LIMITS.md) ve MOD'landı (BENCHMARKS.md). Sıfır bağımlılık
  (socks5 proxy için isteğe bağlı pysocks).
sürüm: 1.7.1
---

# SKILL — GithubEater (ajan talimatı)

## Ne zaman kullan

- **SUPERMOD görevi**: yüz binlerce repoyu İNDİRİP satır satır/kelime
  kelime/algoritma algoritma analiz edip yöntemleri ve kaynak kodları
  KENDİ projemize katmamı istiyorsa ("100.000 repo indir, analiz et,
  captcha çözücü yap" gibi) → `gh_hardcore.py` (MOD-14). Çağrı
  protokolü, kanıt değerleri ve ön şartlar: **SUPERMOD.md** — yeni
  sohbetlerde o dosyadaki kopyala-yapıştır prompt'u kullanılır.
- Kullanıcı GitHub'da **repo aramak** istiyorsa (ve sonuç sayısı >1000 olabilirse)
  → önce `gh_turbo.py --q "..."` (MOD-13: tek token sürekli 141,8 repo/sn;
  kısa evren patlaması 266/sn). Yavaş REST kanalı (`gh_repo_search.py
  --mode window`) yalnız turbo yetmezse.
- **Kod içinde arama** istiyorsa (terimler AND, birden çok terim OR, dosya
  adı/dil/uzantı filtresi) → `gh_code_search.py`
- Kod aramada **1000+ sonuç / TAM evren** istiyorsa → `gh_clientless.py
  --deep <terim>` (üç eksenli fragmentasyon + checkpoint)
- **Oyun/MMORPG clientless** projeleri avlamak istiyorsa → `gh_clientless.py
  --preset clientless-games --enrich --stars` sonra `gh_sniper_filter.py`
  (oyun botu vs clientless VPN ayrımı)
- Bir repo/org'un **issue/PR yorumlarını** çekmek istiyorsa (10K, 100K+)
  → `gh_comments_fast.py` (≤30K: `--mode rest`; daha fazlası/TÜMÜ: `--mode graphql`)
- Repo **dosyalarını toplu indirmek** istiyorsa (kota yakmadan) → `gh_raw_fetch.py`
- Bir kaynağı (release/commit/issue) **sürekli izlemek** istiyorsa → `gh_watch.py`
- GitHub'ın **limitlerini/neden tıkandığını** sorgularsa → `gh_rate_probe.py` çalıştır,
  kanıtla birlikte `GITHUB_LIMITS.md`'yi göster
- GitHub **IP-bloku** bastırırsa (403'ler sürüyor, yapışkan ceza) →
  `../Net_VPN/warp_vpn.py serve 1080 &` sonra TÜM araçlara
  `GH_PROXY=socks5h://127.0.0.1:1080` ver (MOD-11; Opera:
  `http://127.0.0.1:18080`). VPN kota tükenişini ÇÖZMEZ (kota token'a
  bağlı) — yalnız IP-bazlı blokları aşar

## HIZ SEÇİM TABLOSU (hangi mod ne kadar hızlı — hepsi canlı ölçüm)

| İstenen | Komut | Ölçülen hız |
|---|---|---|
| En hızlı repo KEŞFİ (büyük evren, tek token) | `gh_turbo.py --q "..." --workers 8` | **141,8 repo/sn sürekli** (tek token tavanı) |
| Kısa evren PATLAMASI | `gh_turbo.py --q "..." --workers 16` (otomatik geri-çekilme) | 266 repo/sn ilk ~60 sn |
| N kat hızlı keşif (N token varsa) | `GH_TOKENS="t1 t2 .." gh_turbo.py --q "..." --workers N*8` | N × 141,8 repo/sn |
| Repo + README'iyle birlikte İNDİR | `gh_turbo.py --q "..." --rain` | 21.278 repo + 309 MB README / 470 sn · TEK komut |
| Sadece README URL'leri | `gh_turbo.py --q "..."` (readme v2 otomatik) | sondaj 776 repo/sn (2K dilim) |
| Kod içinde arama | `gh_code_search.py` / `gh_clientless.py --deep` | (MOD-8/9, değişmedi) |
| Yorum çekimi | `gh_comments_fast.py` | REST ~100/sn · GraphQL sınırsız |
| Toplu dosya indirme | `gh_raw_fetch.py` | 62 dosya/sn · tek repo |
| **100K'larca repo İNDİR+ANALİZ** (tek komut, satır satır) | `gh_hardcore.py --sample 100000 --workers 24` | **14,2 repo/sn · 289,5K satır/sn sürekli** (2 çekirdek; 100K repo ≈ 2 saat) |
| MD koleksiyonundan havuz çıkarma | `gh_hardcore.py --phase ingest` | 26 MD / 130 MB / 13,5 sn → 969K repo |

**Keşif hızının 3 katmanı (MOD-13 kanıtı):** ① GraphQL search 1 puan/istek
(REST 30/DK havuzuna dokunmaz) = 500K repo/sa/token keşif bütçesi;
② worker'lar gecikmeyi paralel katlar AMA ~9-16 eşzamanlı aramada GitHub
403 ikincil limiti (retry-after=60) duvarı iner — 12/16 worker ölçümde
141,8'den YAVAŞ; ③ duvarı aşmanın tek yolu token havuzu (GH_TOKENS).

## Kurulum (sıfır bağımlılık)

```bash
export GITHUB_TOKEN=ghp_...   # opsiyonel ama şiddetle önerilir (60/sa → 5.000/sa)
python3 gh_rate_probe.py      # önce duvarları kendin ölç (~2 dk, kanıtlar canlı üretilir)
```

## Komut desenleri

```bash
# REPO ARAMA — TURBO-MAX (MOD-13; MOD-12 keşfi + yağmur v2 + token havuzu)
python3 gh_turbo.py --q "language:Python stars:>500" -o results/py500
# uçtan uca TEK komut: keşif + 21.155 README indirme (309 MB / 470 sn):
python3 gh_turbo.py --q "language:Python stars:>500" --workers 8 --rain -o results/py500_rain
python3 gh_turbo.py --preset clientless-games --game-filter -o results/oyun
# N token = N × 142/sn keşif (GH_TOKENS veya --tokens-file, satır başına 1):
GH_TOKENS="tok1 tok2" python3 gh_turbo.py --q "..." --workers 16 -o results/n
# yavaş yol (REST pencere modu):
python3 gh_repo_search.py "language:Python stars:>500" --mode window --budget 80

# KOD ARAMA
python3 gh_code_search.py --and "SELECT" "JOIN" --language sql
python3 gh_code_search.py --or "BEGIN RSA PRIVATE KEY" "BEGIN OPENSSH PRIVATE KEY" --filename authorized_keys
python3 gh_code_search.py "def connect" --filename client.py --language python

# DERİN KOD ARAMA — 1000 tavanını KIRAN fragmentasyon (MOD-9)
python3 gh_clientless.py --deep clientless --enrich -o results/clientless_all
# oyun/MMORPG clientless nişancısı (MOD-9 preset):
python3 gh_clientless.py --preset clientless-games --enrich --stars -o results/clientless_games
# oyun botu vs clientless VPN ayrımı (sniper puanlama):
python3 gh_sniper_filter.py --from results/clientless_games.jsonl

# DEV YORUM (YouTube 100K-300K yorum muadili)
python3 gh_comments_fast.py kubernetes/kubernetes --mode rest --limit 30000 --out y.jsonl
python3 gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 100000 --out y.jsonl
python3 gh_comments_fast.py --expand-org kubernetes --mode graphql --limit 200000

# DOSYA (kota-dışı)
python3 gh_raw_fetch.py pallets/flask --include "*.py" --threads 16 --out-dir flask_files

# İZLEME (304 bedava)
python3 gh_watch.py repos/pallets/flask/releases --interval 30 --loop

# BÜYÜK DOSYA (çok bağlantılı, 4,4×) + BLOK-FALLBACK VPN (MOD-10/11)
python3 gh_parallel_fetch.py <release-asset-url> -t 8
GH_PROXY=socks5h://127.0.0.1:1080 python3 gh_repo_search.py "..." --mode window

# HARDCORE_EAT (MOD-14) — 100 BİNLERCE repo İNDİR + satır satır ANALİZ + projeye kat
#   ↳ kanıt değerleri, ön şartlar, kopyala-yapıştır çağrı prompt'u: SUPERMOD.md
python3 gh_hardcore.py -o results/hardcore_captcha --sample 100000 --workers 24
#   ↳ tek komut: MD havuzu → 100K seç → indir → analiz → katalog+CAPTCHA_COZUCU
python3 gh_hardcore.py --phase run --smoke 100 -o results/hardcore_captcha   # hız testi
python3 gh_hardcore.py --phase run -o results/hardcore_captcha              # kaldığı yerden
python3 gh_hardcore.py --phase report -o results/hardcore_captcha           # sadece rapor
```

## Dikkat edilecekler (ölçülmüş duvarlar — GITHUB_LIMITS.md)

1. **`--mode graphql`'de trickle-hang var:** GitHub ağır iç içe sayfayı (50 issue ×
   bodyText'li yorumlar) sonsuz damla damla gönderebilir. Araç istek başına
   hard-deadline (35 sn) + otomatik sayfa küçültme yapar — `gh_lib.py`'nin bu
   davranışını kaldırma.
2. **GraphQL ikincil limiti yapışkan:** 3+ paralel GraphQL kanalı açma
   (varsayılan 2 yürüyücü güvenli); 403 gelirse uyu+devam otomatik.
3. **search 30/DK, code_search 10/DK:** pacing otomatik, ama `--budget` ile
   istek sayısını sınırlamak kibarlıktır.
4. **ETag isteklerinde Accept başlığını değiştirme:** farklı başlık = farklı ETag
   = 304 gelmez = kota yakılır.
5. **raw CDN token'sız çalışır** ve kota-dışıdır; API'de yalnız ağaç listesi 1
   istek yakar. 100K+ dosyada ağaç `truncated` döner → klasör bazlı yürü.
6. **403'ün iki yüzü:** primary (kota bitti, `x-ratelimit-remaining` gerçek)
   vs secondary (kötüye kullanım; başlıklar YALAN söyler — `remaining: 0`
   derken gerçek havuz dolu olabilir). gh_lib ikincil 403'ü havuza YAZMAZ;
   blok sürüyorsa GH_PROXY VPN kademesine geç.
7. **Worker sayısını büyütmek keşfi HIZLANDIRMAZ (MOD-13 kanıtı):** 12/16
   worker, 8 worker'dan YAVAŞ ölçüldü (115/125 vs 141,8 repo/sn) — GitHub
   403 ikincil limiti (retry-after=60) ceza süresiyle kazancı yer. Araç
   otomatik geri-çekilir (403 → işçi hedefi 8'e); BÜYÜK evrende bilerek
   `--workers 8` ver. Üstü: token havuzu (GH_TOKENS) — N × bağımsız limit.
8. **raw CDN yumuşak kısması IP bazlıdır ve SAHTE 404 döndürür**
   (MOD-13): ~100K+ sürekli istek sonrası hız 221 → 56 repo/sn, bulunma
   %99 → %55. 429/403 dönmez (hist yalnız {200,404}). Çare kodda: ikinci
   geçiş (soğuma + yeniden). 256 thread yalnız KISA örneklemde (513/sn);
   sürekli akışta 128 güvenilir. GitHub arama havuzu (30/DK) ve raw CDN
   tamamen AYRI kapılardır — birbirini etkilemez.
9. **README sondajı keep-alive olmalı** (MOD-13): urllib istek başına yeni
   TLS açar (41 repo/sn) — RawProber kalıcı bağlantıyla 776/sn (18,8×).
10. **sre mega-alternasyon tuzağı (MOD-14 kanıtı):** N pattern'i TEK regex
   `(?:a|b|…×40)`'de birleştirmek sre motorunda her pozisyonda tüm dalları
   denetler — 4,7 MB dosyada 11,2 sn (30 ayrı findall 1,23 sn = 9× DAHA
   HIZLI). Kesin çözüm: pattern'leri DÜZ LITERAL listesine çevir + her birini
   `str.count()` ile say (SIMD/memchr) → aynı iş 0,31 sn (**36×**).
11. **Kesik tarball = çöp DEĞİL, veri (MOD-14):** boyut tavanına takılan
   tarball'ı atmak yerine indirilen kısmı analiz et — `tarfile r|gz` akış
   modu üye üye okur, akış sonundaki ReadError'da şimdiye kadarki TÜM
   dosyalar zaten sayılmıştır. 12 MB tavan + kısmi analiz = sıfır bayt israf
   (100K repoda 298,8 GB'nın tamamı analize döndü).
12. **Çok süreç = hız DEĞİL (MOD-14 kanıtı):** codeload per-IP ~43-47 MB/sn
   tavanı + 2 çekirdek CPU'da 2 paralel süreç (24+24w) 13,0 repo/sn — tek
   sürecin 16,1'inin ALTINDA. Ölçek IP/token havuzuyla gelir, süreç çoğaltmakla değil.

## Ölçümler

Tüm hız iddiaları `BENCHMARKS.md`'de MOD evrim çizelgesi + kanıtlarla;
limit kanıtları `GITHUB_LIMITS.md`'de; kanal ekonomisi + en verimli
araştırma reçetesi `VERIMLI_ARASTIRMA_RAPORU.md`'de. Yeni bir hız evresi
eklersen
(numaralandırma sözleşmesi YouTube_Video/SPEEDMODS.md ile aynı: `mod_N` =
kod değiştiren evre, kanıt olmadan numara yok) ölç, sonra yaz.
