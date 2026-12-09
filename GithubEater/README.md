# GithubEater — GitHub'da uç modlarla repo arama + kod arama + devasa yorum çekme

YouTube_Video'daki "sınırları zorla, mod'la, ölç" zihniyetinin **GitHub API
uyarlaması**: GitHub'un tüm resmi/ölçülmüş duvarları (1000 arama tavanı, 30.000
liste tavanı, 30/DK arama havuzu, trickle-hang) tek tek canlı ölçüldü ve her biri
için **kırıcı mod** kodlandı. Sıfır bağımlılık (yalnız python3 stdlib).

Dokümanlar: **[GITHUB_LIMITS.md](GITHUB_LIMITS.md)** (canlı ölçülmüş sınır/endpoint
haritası — her satırda kanıt) · **[BENCHMARKS.md](BENCHMARKS.md)** (MOD evrim
çizelgesi + ölçülmüş hızlar) · **[SKILL.md](SKILL.md)** (ajan talimatı)

| Araç | Ne yapar | Ölçülmüş hız |
|---|---|---|
| `gh_rate_probe.py` | Limit sondası: havuz tablosu + 1000 tavanı + 30K liste tavanı + ETag ücretsizlik + GraphQL maliyet kanıtları — **tek turda yeniden üretir** | tam tur ~2 dk |
| `gh_repo_search.py` | **REPO ARAMA + TAVAN KIRICI**: `--mode classic` 1000'de ölür (kanıt), `--mode window` zaman+yıldız pencere bölmesiyle sınırsız | `stars:>500` Python: **4.852 tekil / 49 istek / 252 sn** (klasik 1000'de durur) |
| `gh_code_search.py` | **CODE arama**: AND (`--and`) + **istemci-tarafı OR** (`--or` — API'de OR yok) + dosya arama (`--filename/--path/--language/--extension/--repo/--org`) | 2 OR sorgusu → 68 tekil dosya |
| `gh_comments_fast.py` | **DEVASA yorum çekimi** (YouTube 100K-300K muadili): `--mode rest` = global akış ~100/sn ama 30.000 tavan; `--mode graphql` = imleç yürüyüşü **SINIRSIZ** + trickle-hang'e hard-deadline + otomatik sayfa küçültme; `--expand-org` = org'ın TÜM repoları | REST: **10.000 @ 103/sn** · GraphQL: **40.594 @ 75,3/sn — 30K tavanı aşıldı** (205 yorum/istek) |
| `gh_raw_fetch.py` | **KOTA-DIŞI dosya çeker** (raw CDN — token bile gerekmez): ağaç listesi + 16 thread toplu indirme + glob filtre | **41-46 dosya/sn, 0 hata** (flask 236/236) |
| `gh_watch.py` | **ÜCRETSİZ izleme**: ETag 304 kota düşürmez — 100 kaynağı saatlerce 0 kota ile izle | 12 istek → 11 tanesi bedava 304 |

## Hızlı başlangıç

```bash
export GITHUB_TOKEN=ghp_...        # (public veri için token şart değil ama havuz 60/sa→5000/sa)

# 1) Tüm duvarları tek turda kendin ölç (kanıtlar canlı üretilir)
python3 gh_rate_probe.py

# 2) Repo arama: klasik mod tavana çarpar, pencere modu KIRAR
python3 gh_repo_search.py "language:Python stars:>500" --mode classic
python3 gh_repo_search.py "language:Python stars:>500" --mode window --budget 80

# 3) Kod arama: AND / OR / dosya
python3 gh_code_search.py --and "SELECT" "JOIN" --language sql
python3 gh_code_search.py --or "BEGIN RSA" "BEGIN OPENSSH" --filename authorized_keys

# 4) Dev yorum çekimi (kubernetes: 100K+ yorum var)
python3 gh_comments_fast.py kubernetes/kubernetes --mode rest   --limit 30000 --out k8s_rest.jsonl
python3 gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 60000 --out k8s_gql.jsonl
python3 gh_comments_fast.py --expand-org kubernetes --mode graphql --limit 100000

# 5) Kota-dışı dosya indirme + ücretsiz izleme
python3 gh_raw_fetch.py pallets/flask --include "*.py" --threads 16
python3 gh_watch.py repos/pallets/flask/releases --interval 30 --loop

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
| Liste 10.000 / 30.000 tavanı | sayfa 100 → 422 (issues), 301 → 422 (comments) | `--mode graphql`: imleç yürüyüşü sınırsız (GitHub'ın 422 mesajı tarifi: "cursor based pagination kullanın") |
| search 30/DK, code_search 10/DK | canlı sayaç | duvar-farkında pacing (reset'e kadar uyku, meşgul döngü yok) |
| GraphQL trickle-hang (50-issue sayfa ∞) | 25 issue=9,2 sn · 50 issue=asla dönmez | hard-deadline (thread+join+soket kapatma) + otomatik sayfa küçültme |
| GraphQL ikincil limit (4-5 paralel kanal) | 403 + retry-after, ceza yapışkan | 2 yürüyücü + uyu/devam |
| core 5.000/saat | — | graphql AYRI havuz (+5.000) + raw CDN (kota-dışı) + ETag 304 (bedava) |

## YouTube_Video ile aynı aile

| YouTube (TEST_RESULTS/SPEEDMODS) | GithubEater karşılığı |
|---|---|
| `mod_5` `--pace`/`--wall-sleep` duvar-farkında tempo | `gh_lib.py` havuz izleme + reset-farkında uyku |
| `mod_8` arama pencere genişletme (613 → 13.055) | `gh_repo_search --mode window` (1000 → 4.852+) |
| `mod_3` çok zincir keep-alive | REST 100/sn + 2 GraphQL yürüyücü |
| checkpoint/kesintisiz devam | `gh_watch.py` ETag delta (304 = bedava) |
| kota çoğaltma (IP rotasyonu) | token havuzu (her token kendi 10K/saat çift havuzu) |
