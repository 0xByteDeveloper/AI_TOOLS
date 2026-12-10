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
  raw CDN dosya indirme (41-46 dosya/sn, token'sız), ETag 304 ücretsiz
  değişiklik izleme, token havuzu (N token = N kat kota), çok bağlantılı
  indirme (119,8 MB/sn) ve GH_PROXY blok-fallback (WARP/Opera tarayıcısız
  VPN'lerinden çalışma). Tüm duvarlar canlı ölçüldü (GITHUB_LIMITS.md)
  ve MOD'landı (BENCHMARKS.md). Sıfır bağımlılık (socks5 proxy için
  isteğe bağlı pysocks).
sürüm: 1.5.0
---

# SKILL — GithubEater (ajan talimatı)

## Ne zaman kullan

- Kullanıcı GitHub'da **repo aramak** istiyorsa (ve sonuç sayısı >1000 olabilirse)
  → önce `gh_turbo.py --q "..."` (MOD-12: 141,8 repo/sn, 0 hata; GraphQL
  search 1 puan/istek — search havuzuna dokunmaz). Yavaş REST kanalı
  (`gh_repo_search.py --mode window`) yalnız turbo yetmezse.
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

## Kurulum (sıfır bağımlılık)

```bash
export GITHUB_TOKEN=ghp_...   # opsiyonel ama şiddetle önerilir (60/sa → 5.000/sa)
python3 gh_rate_probe.py      # önce duvarları kendin ölç (~2 dk, kanıtlar canlı üretilir)
```

## Komut desenleri

```bash
# REPO ARAMA — TURBO (MOD-12: 141,8 repo/sn ölçüm; eski preset 2,5/sn)
python3 gh_turbo.py --q "language:Python stars:>500" -o results/py500
python3 gh_turbo.py --preset clientless-games --game-filter -o results/oyun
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

## Ölçümler

Tüm hız iddiaları `BENCHMARKS.md`'de MOD evrim çizelgesi + kanıtlarla;
limit kanıtları `GITHUB_LIMITS.md`'de. Yeni bir hız evresi eklersen
(numaralandırma sözleşmesi YouTube_Video/SPEEDMODS.md ile aynı: `mod_N` =
kod değiştiren evre, kanıt olmadan numara yok) ölç, sonra yaz.
