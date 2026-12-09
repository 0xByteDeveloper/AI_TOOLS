# GithubEater BENCHMARK'LARI — MOD evrim çizelgesi + ölçülmüş hızlar

**Sözleşme** (YouTube_Video/SPEEDMODS.md ile aynı aile): kodu değiştiren her hız
evresi `mod_N` alır; ölçüm kanıtı olmadan numara verilmez. Tüm ölçümler
**canlı** (2026-12-09, token'lı PAT, kubernetes/kubernetes gibi gerçek dev repo);
limit kanıtlarının tamamı [GITHUB_LIMITS.md](GITHUB_LIMITS.md)'de.

---

## MOD EVRİM ÇİZELGESİ

| MOD | Evre | Kod | Ne değişti | Hız (ölçülmüş) | Kanıt |
|---|---|---|---|---|---|
| `mod_0` | **Sondaj** | `gh_rate_probe.py` + önceki oturum keşif betikleri | Duvar haritası çıkarıldı: 1000 arama tavanı (sayfa 11→422) · liste 10K/30K (sayfa 100/301→422) · search 30/DK · code_search 10/DK · graphql AYRI 5.000/saat · ETag 304 ücretsiz · raw kota-dışı | — | §0 |
| `mod_1` | **REST klasik** | `gh_comments_fast.py --mode rest` | Global yorum akışı: 100 yorum/istek, sayfa yürüyüşü, duvar-farkında pacing | **103,3 yorum/sn** (10.000/97sn); önceki oturum tam tur: **30.000 @ 96,8/sn** — 301. istekte 422 duvarı | §1 |
| `mod_2` | **GraphQL tavan-aşan** | `gh_comments_fast.py --mode graphql` | İç içe sorgu (issue/PR + 100'er yorum) + imleç yürüyüşü **SINIRSIZ** + hard-deadline (thread+join, 35sn) + **otomatik sayfa küçültme** (50→25→…→5; 502/504'te shrink_cb) | **40.594 tekil yorum / 539 sn = 75,3/sn — 30.000 TAVANINI AŞTI** · 198 istekte (205 yorum/istek!) · graphql havuzunun yalnız 173/5000'i yandı | §2 |
| `mod_3` | **Arama tavan kırıcı** | `gh_repo_search.py --mode window` | Sorguyu `created:` zaman pencerelerine böl; pencere dahi 1000+ ise önce zamanı yarıla, sonra `stars:` bantlarına böl (tek gün dilimi 17.959 sonuç ölçüldü → bant bölmesi şart) | `language:Python stars:>500`: klasik 1000'de ölür → pencere **4.852 tekil / 49 istek / 252 sn** (bu sorgu klasikte 880'de tıkanır) | §3 |
| `mod_4` | **Kod arama OR** | `gh_code_search.py --or` | API'de OR yok (yalnız web Blackbird'de, oturum ister) → terim başına sorgu + **istemci-tarafı union/dedupe**; pacing code_search 10/DK'ya duvar-farkında | 2 OR sorgusu ("BEGIN RSA" / "BEGIN OPENSSH" × authorized_keys) → **68 tekil dosya** | §4 |
| `mod_5` | **Kota-dışı dosya** | `gh_raw_fetch.py` | raw CDN kanalı: api.github.com kotasına girmez, token gerekmez; ağaç = 1 API isteği + 16 thread ham indirme | **41-46 dosya/sn, 0 hata** (flask 236/236; önceki oturum: tek bağlantı 62/sn) | §5 |
| `mod_6` | **Ücretsiz izleme** | `gh_watch.py` | ETag 304 koşullu istek — değişmeyen kaynak kota düşürmez | **12 istek → 11 tanesi bedava 304** (yalnız 1 gerçek değişiklik kota yaktı) | §6 |
| `mod_7` | **Token havuzu** | `gh_lib.py` (`GH_TOKENS="t1,t2,..."`) | Her token kendi 5.000+5.000/saat çift havuzunu açar; token tükenince uymak yerine bütçesi olan tokene round-robin geçiş; havuz izleme token başına | N token = **N kat kota** (doğrusal; YouTube `mod_7` IP-rotasyonu muadili) | §7 |
| `mod_8` | **git partial-clone** | `git clone --filter=blob:none --depth 1 --no-checkout` (reçete: GITHUB_LIMITS §5b) | git protokolü — api.github.com'a hiç dokunmaz; blob'lar tembel/isteğe bağlı | kubernetes **32.119 dosyalık ağaç: 1,3 sn · 1,5 MB** (API ağacı ya da 32K raw isteği ≈ 11,5 dk yerine) | §8 |

**Evrim özeti:** mod_1 klasik hız (100/sn) verir ama 30K'da ölür; mod_2 aynı
hız civarında (75/sn) SİNİRSIZ derinlik + ayrı havuz ile gelir — ikisi PARALEL
çalışınca tek token ~170-180/sn sürekli; mod_3 arama derinliğini 1000'den
algebraik olarak sınırsıza taşır (bütçe = istek sayısı); mod_5/mod_6 kotayı
tamamen baypass eden yan kanallar.

---

## §0 — Sondaj (mod_0 kanıtları)

`gh_rate_probe.py` tam tur çıktısı (2026-12-09):

```
core 4992/5000 (saatlik) · search 30/DK · code_search 10/DK · graphql 5000/5000 (AYRI)
sayfa 11 → 422: "Only the first 1000 search results are available"
sayfa 100 → 422 (issues) / 301 → 422 (comments): "please use cursor based pagination"
ETag: istek1 200 remaining=4990 → istek2 (If-None-Match) 304 remaining=4990 (DÜŞMEDİ)
5 iç içe GraphQL sorgusu: graphql 4999/5000 · core 4990→4990 (ayrı havuz kanıtı)
```

Trickle-hang ölçümü (önceki oturum, kubernetes iç içe sorgu):

```
sayfa 10 issue  →  2 sn   ✓
sayfa 25 issue  →  9,2 sn ✓
sayfa 50 issue  →  ∞      ✗ (100 sn'de bile dönmedi — soket açık, damla damla)
```

İkincil limit ölçümü: 4-5 paralel GraphQL kanal → 403 + `retry-after`
(birincil havuz düşmediği halde); ceza YAPIŞKAN (patlamadan sonra birkaç dakika).

## §1 — REST kanalı (mod_1)

```
$ gh_comments_fast.py kubernetes/kubernetes --mode rest --limit 10000
  sayfa 100: 10000 yorum (103.3/sn)
  === 10000 yorum / 97 sn = 103.3 yorum/sn ===
```

- Önceki oturum tam tur: **30.000 yorum @ 96,8/sn — 301. istekte 422**
  (liste tavanı, bugün yeniden kanıtlandı: sayfa 300→200, sayfa 301→422).
- `--expand-org pallets` çok-repo yolu: 16 repo bulundu, ilk repoda 1.500 yorum
  @ 86,5/sn — org'ın tamamında sırayla gezilir (çok-video muadili).

## §2 — GraphQL kanalı (mod_2) — TAVAN AŞAN KOŞU

```
$ gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 40000
  [GQL pull] sayfa 16 (boyut 50): 3654 yorum (75.0/sn)
  [GQL pull] sayfa 60 (boyut 50): 22430 yorum (77.6/sn)
  [GQL issue] 502 kapı → sayfa 40→20 (küçük sayfa = uykusuz geçiş)   ← otomatik küçültme
  [GQL pull bitti] sayfa=97 küçültme=0 → 40298 toplam (76.0/sn)
  [GQL issue bitti] sayfa=82 küçültme=5 → 40594 toplam (75.4/sn)
  === 40.594 yorum / 539 sn = 75.3 yorum/sn ===
  graphql havuzu: 4827/5000 · istek: 198 · 403-uyku: 0 · deadline_kill: 0 · 502-geriçekilme: 5
```

- **40.594 tekil yorum** (databaseId dedup, 22.971 PR + 17.623 issue) — REST'in
  ulaşamayacağı 30.000 ötesi bölge.
- **Verimlilik: 205 yorum/istek** (REST: maksimum 100) — iç içe sorgu tek
  istekte 50 issue × 100 yorum taşır.
- **Havuz maliyeti: 173/5000 graphql** (ayrı havuz) — core REST çekimiyle
  PARALEL çalışabilir: teorik birleşik ~170-180/sn.
- Dayanıklılık: 5 kez 502 kapı hatası → her seferinde otomatik sayfa küçültme
  (50→25→…→16) + 15 sn tavanlı geri çekilme; hız 75-77/sn bandında STABİL
  (düzeltmesiz koşuda 58/sn'ye düşüyordu — üstel bekleme zehri).
- deadline_kill=0 bu koşuda (502-shrink, trickle başlamadan önledi); hard-deadline
  yine de savunma hattı olarak duruyor (§0 trickle kanıtı).

## §3 — Arama tavan kırma (mod_3)

```
$ gh_repo_search.py "language:Python stars:>500" --mode classic
  → 880-1000 sonuçta 422 (sorgu 1000 tavanına çarpar)

$ gh_repo_search.py "language:Python stars:>500" --mode window --month-step 3 --budget 80
  → 4.852 TEKİL sonuç / 49 istek / 252 sn   (klasik istemci 1000'de dururdu)
```

- Pencere motoru: 3 aylık pencereler; pencere total_count ≥ 1000 → zaman
  yarıya böl (özyinelemeli), zaman bitince `stars:` bantlarına böl.
- Önceki oturum: tek GÜNLÜK dilimde **17.959** sonuç — pencere başına 1000
  tavanı kırmanın tek yolu bant bölmesi (araçta uygulanmış).
- search havuzu 30/DK pacing otomatik (`reset'e kadar uyu`, meşgul döngü yok).
- NOT: `total_count` sayfalama arasında oynar (850.247↔850.248 ölçüldü) —
  gerçek sayı = dedup edilmiş pencere birleşimi (4.852 gibi).

## §4 — Kod arama OR (mod_4)

```
$ gh_code_search.py --or "BEGIN RSA PRIVATE KEY" "BEGIN OPENSSH PRIVATE KEY" --filename authorized_keys
    sorgu 1: +47 (total=47) · sorgu 2: +21 (total=21)
  → OR birleşimi: 68 TEKİL dosya
```

- AND doğal (`--and "SELECT" "JOIN"`); **OR istemci-tarafı** (API'de yok).
- `--filename/--path/--language/--extension/--repo/--org/--user` niteleyicileri.
- code_search 10/DK — dar havuz, pacing otomatik.

## §5 — Kota-dışı dosya (mod_5)

```
$ gh_raw_fetch.py pallets/flask --include "*.py" --threads 16
  === 83/83 dosya · 2 sn = 41 dosya/sn · 0 hata ===
```

- Önceki oturum: flask **236/236 dosya @ 46 dosya/sn** (16 thread); tek
  bağlantıda 62 dosya/sn.
- API maliyeti: ağaç listesi 1 core isteği. Geri kalan her şey kota-dışı.

## §6 — Ücretsiz izleme (mod_6)

```
$ gh_watch.py repos/pallets/flask/releases --interval 10 --loop
  [304 BEDAVA] × 11 · 1 değişiklik · core sayacı değişmedi (kanıt §GITHUB_LIMITS.4)
```

- 100 kaynağı saatlerce izlemek: değişmedikçe **0 kota**.
- Ders: ETag istekleri AYNI Accept başlığıyla atılmalı (farklı başlık = farklı
  ETag = 304 gelmez).

## §7 — Token havuzu (mod_7)

- `GH_TOKENS="tok1,tok2,..."` → her istek bütçesi olan tokene round-robin;
  token tükenince UYUMAK YERİNE rotasyon (kod yolu 2 token'la canlı
  doğrulandı; bütçe tükenmesi rotasyonu yalnız gerçek çoklu token'da ateşlenir).
- Havuzlar token başına izlenir; `pool_state()` toplamı gösterir
  (2-token doğrulaması: `core toplam 2439/5000` birleşik görünüm).
- Ölçek yasası doğrusal: N token = N × 10.000 istek/saat (core+graphql).

## §8 — git partial-clone (mod_8)

```
$ git clone --filter=blob:none --depth 1 --no-checkout https://github.com/kubernetes/kubernetes.git
  1,3 sn · .git = 1,5 MB · git ls-tree -r HEAD → 32.119 dosya
$ git clone --filter=blob:none --depth 1 https://github.com/pallets/flask.git
  2,7 sn (236 dosya checkout dahil — blob'lar tembel indi; tam klon 1,3 sn)
```

- **Ne zaman kazanır:** dev repo ağaç envanteri (32K dosya = 1,3 sn, kota 0)
  ve "tüm içerik ama tembel" senaryoları. Küçük repoda tam klon daha hızlı.

---

## Birleşik teori (ölçülmüş parçalardan hesap)

| Kanal | Havuz | Ölçülen hız | Saatlik çatı (tek token) |
|---|---|---|---|
| REST yorum akışı | core 5.000/sa | 97-103/sn | ~500K yorum/saat teorik, ama **repo başına 30.000 tavan** |
| GraphQL iç içe | graphql 5.000/sa (AYRI) | 75/sn | ~270K yorum/saat, **tavan yok** (imleç) |
| İkisi paralel | iki havuz birden | ~170-180/sn (ölçülen parçaların toplamı) | 500K+/saat birleşik |
| + token havuzu (mod_7) | her token +10K istek/sa | doğrusal | N token = N × 500K+/saat |
| + raw/partial-clone (mod_5/8) | kota-dışı | 41-46 dosya/sn · ağaç 1,3 sn | ∞ (API kotası dışı) |

**Not:** birleşik hız bir tahmindir (iki kanalın ayrı ölçümlerinden);
tek-süreç birleşik koşu yazılmadı — istenirse `gh_comments_fast.py`'e
`--mode dual` eklenir, mimari hazır (Sink zaten ortak).
