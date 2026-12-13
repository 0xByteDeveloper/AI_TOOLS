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
| `mod_9` | **Derin kod arama + sniper** | `gh_clientless.py` + `gh_sniper_filter.py`: `language:`×`extension:`×`size:`(REKÜRSİF ikili bölme) fragmentasyon + oyun-adı OR bacakları + readme kanalı + bacak-başı checkpoint + istek-bazlı 7,5sn pacing | `clientless` evreni 25.536 dosya → **14.894 vuruş / 6.820 repo** (tek sorgu 1000'de ölür); oyun sniper: **3.287 vuruş / 1.428 oyun repo'su**; k8s GraphQL 2. kanıt: **60.029 @ 125,6/sn** | §9 |
| `mod_10` | **Çok bağlantılı indirme** | `gh_parallel_fetch.py` (HTTP Range × N thread, pwrite-tarzı parça yazma) + misterdownloadmanager CLI incelemesi | 106 MB release asset: **119,8 MB/sn (8 bağlantı)** vs tek akış 27,3 — **4,4×**; 0 kota (release/raw CDN API dışı) | §10 |
| `mod_11` | **Blok-fallback VPN merdiveni** | `GH_PROXY` (`gh_lib.py` + `gh_parallel_fetch.py`): GitHub IP-bloklarında Net_VPN'in tarayıcısız VPN'lerine (WARP socks5h / Opera http) otomatik geçiş | API: WARP 200 OK (+3,2sn ilk, **+0,2sn keep-alive**) · dosya yağmuru WARP: **21 dosya/sn** · paralel indirme WARP: **1,9 MB/sn** (tek akış VPN'de 0,3) | §11 |
| `mod_12` | **TURBO repo çekici** | `gh_turbo.py`: GraphQL search **1 puan/istek** (search havuzuna dokunmaz!) × 100 repo/istek × 8 paralel keep-alive walker × stars:→created: özyinelemeli bölme × skaler-alan keşfi (birleşik alan 2× yavaşlatır) + kota-dışı readme sondası | **21.266 repo / 150 sn = 141,8 repo/sn · 0 hata** (eski preset 2,5/sn = **56,7×**); oyun ailesi 26 dk → **60 sn** | §12 |
| `mod_13` | **TURBO-MAX: tavan haritası + yağmur v2** | `gh_turbo.py`: **otomatik işçi geri-çekilmesi** (403 ikincil limitte 8'e) · **token havuzu** (GH_TOKENS: N × 142/sn) · **README yağmuru v2** (RawProber keep-alive: 776/sn sondaj) · **--rain** tek-komut keşif+İNDİRME · ikinci geçiş (sahte-404 kurtarma) | keşif tavanı KANITLANDI: 8w=141,8/sn (12w=115, 16w=125 — 403 retry-after=60) · patlama 24w=**266/sn** (ilk 60sn) · sondaj **41,4→776,7/sn = 18,8×** · uçtan uca **21.278 repo + 309 MB README / 470 sn** (2,1×, 3 komut→1) | §13 |
| `mod_14` | **HARDCORE_EAT: 100K repo satır satır** | `gh_hardcore.py`: MD koleksiyonu→havuz (ingest) · codeload tarball ×24 keep-alive (0 API puanı) · **SIMD str.count analiz motoru** (30 teknik; sre mega-alternasyon tuzağı çözüldü: 36×) · **kısmi analiz** (kesik tarball = sıfır israf) · crash-safe resume · katalog+CAPTCHA_COZUCU sentez | **100.000 repo / ~2 saat** · **14,2 repo/sn · 289.485 satır/sn · 42,8 MB/sn** · 2,04 G satır · 87,9 GB kod · 25.961 snippet · **0 hata (%99,6 canlı)** | §14 |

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

**2. bağımsız ölçüm (mod_9 oturumu, 2026-12-09 akşam):** 25-issue güvenli
sayfa boyutu + 60+ yorumlu issue'lar için catch-up sorguları ile
**60.029 yorum / 478 sn = 125,6/sn** — 30K tavanının tam 2 katı, durduran
GitHub değil `--limit 60000`'imiz (`results/k8s_gql_60k.jsonl`, 42 MB,
323 istek, 0 hard-timeout, 0 ikincil uyku). Sayfa boyutunun 25'e
sabitlenmesi trickle riskini baştan elemiş; hız 75,3 → 125,6/sn'ye çıktı.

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

---

## §9 — Derin kod arama + clientless sniper (mod_9 kanıtları)

### §9.1 Sorgu evreni sondajı (`results/clientless_probes.json`)

| Sorgu | total_count | Not |
|---|---|---|
| `clientless` | **25.536** | tam evren (tek sorgu = 1000'de ölür) |
| `clientless filename:readme` | 1.032 | proje KENDİNİ tanıtıyor kanalı |
| `clientless bot` | 12.992 | oyun DIŞI gürültü ağırlıklı |
| `clientless game` | 4.824 | bağlam bacağı |
| `clientless mmorpg` | **26** | lazer keskinlik (ama dar) |
| `clientless sro` | 1.916 | Silkroad — tavan aşımı → kırılıyor |
| `clientless l2` | 4.976 | Lineage 2 — tavan aşımı |
| `clientless new world` | 5.416 | tavan aşımı |
| dil dilimleri | cpp 492 · csharp 1.068 · **python 1.304** · **c 1.612** · **ts 1.166** · go 985 … | fragmentasyon eksenleri |

### §9.2 MOD-9 fragmentasyon — tavan kırma kanıtı (`gh_clientless.py --deep clientless`)
- **14.894 benzersiz (repo,path) vuruşu — 6.820 benzersiz repo** (~2 saat,
  387 istek, `results/clientless_all.jsonl` 8,7 MB) — tek sorgunun
  **1000**'ine karşı **14,9× derinlik**; uzantı karışımı: c=2.177 ·
  md=1.673 · py=1.518 · ts=1.311 · cs=962 · go=945…
- Eksen zinciri: `language:` (44 dil) → `extension:` → `size:` REKÜRSİF
  ikili bölme (ölçüm: markdown.md 8KB+ dilimi 2.452'ydi; sabit aralık
  1.452'sini kaybediyordu → ikili bölme tamanına iner)
- **Ölçülen YENİ DERS — aynı-boyut fork kümesi:** c.c 37.501-38.438B
  aralığında bile 1.039 sonuç; aynı dosyanın binlerce kopyası boyut
  ekseninden ASLA ayrılamaz → 512B tabanında kabul (evrenin kalan
  ~%42'si böyle kümelerde)

### §9.3 Preset koşusu — `--preset clientless-games`
- 23 oyun-adı bacağı (OR-birleşim) + 2 bağlam bacağı + readme kanalı:
  **7.549 vuruş / 3.899 repo** (~26 dk, ~210 istek)
- 8 bacak 1000 tavanını aştı → her biri otomatik `language:` kırılımına
  girdi (sro 1.920 · l2 4.976 · new world 5.416 · mu 3.004 · poe 1.170 ·
  game 4.824 · conquer · cabal)
- Bağlam bacağının **%92'si** oyun bacaklarında zaten vardı
  (`game` 4.824 → yalnız 368 yeni) — nişancı bacak setinin kapsama
  kanıtı
- Zenginleştirme: 2.451/3.899 repo açıklaması arama yanıtına GÖMÜLÜ
  (0 istek) + 600 README raw CDN'den (0 kota) + yıldızlar core'dan

### §9.4 Sniper filtresi — oyun botu vs clientless VPN (`gh_sniper_filter.py`)
"clientless" GitHub'da İKİ evrede yaşar: oyun botu VE uzak-erişim
(clientless VPN/RDP — tarayıcıdan erişim). Puanlama: oyun adı/mmorpg
=+2, bot/packet=+1, vpn/rdp/gateway=-3:

- Preset koşusu: **2.112 oyun vuruşu / 895 oyun repo'su** (685 güçlü
  işaretli); 5.437 gürültü vuruşu ayrı dosyada
- Derin koşu: 2.195 vuruş / 891 repo
- **MASTER BİRLEŞİM** (`results/clientless_GAMES_MASTER.txt`):
  **3.287 oyun vuruşu / 1.428 oyun repo'su** — satır biçimi:
  `github.com/o/r | github.com/o/r/path/dosya | [S3 ★155] açıklama`
- Tepe örnekler: WoWChat (clientless WoW Discord botu ★155),
  mc_aiplayer (Minecraft AI oyuncu ★142), DarkEmu (Silkroad
  emülatörü), xBot-WinForms (vSRO bot), SilkroadSecurityJS

### §9.5 code_search pacing dersi (canlı ölçülen)
- 10/DK havuzuna sprint → **403 + yapışkan Retry-After**; ölçülen en
  uzun ceza **7+ dk**; ceza kutusunda erken istek cezayı YENİLİYOR
- Sayfalar-arası uyku YETMEZ: bacak/silime sınırlarında istekler
  0sn aralıkla patlar → **İSTEK BAZLI küresel pacing** gerekli
- 6,0sn = tam 10/DK → pencere taşması yine duvara çarptırır;
  **7,5sn = 8/DK güvenli marj = cezasız sürekli akış** (koşu boyunca
  41 ikincil uyku eksiksik uyundu, 0 kilitlenme)

## §10 — Hızlı indirme (mod_10 kanıtları)

### §10.1 Denek: misterdownloadmanager (kullanıcı önerisi)

`anefzaoui/misterdownloadmanager` (MDM v0.5.2, Rust + egui, "IDM'den hızlı"):
tar.gz 21,4 MB @ 9,7 MB/sn (tek akış) indirildi, **headless CLI çalışıyor**
(`misterdownloadmanager-cli get <url> -o <hedef> -c <bağlantı>`; `--cli`
modunda GUI hiç açılmıyor — "no window, no instance, no crash log").
Özellikler: 1-128 bağlantı, `--mirror` (aynı dosyanın ÇOK adresten
paralel çekimi), proxy/DNS/network-adapter seçimi, bütçe-farkında.
MDM kendi iddiasını doğruladı: 8 bağlantı tek akışın 3,9 katı.

### §10.2 İndirme matrisi (106,3 MB release asset, objects.githubusercontent.com)

| Yöntem | Bağlantı | Süre | Hız | ×tek akış |
|---|---|---|---|---|
| curl tek akış | 1 | 3,89 sn | 27,3 MB/sn | 1,0× |
| misterdownloadmanager | 8 | 1,01 sn | **105,7 MB/sn** | **3,9×** |
| misterdownloadmanager | 16 | 1,51 sn | 70,6 MB/sn | 2,6× |
| misterdownloadmanager | 64 | 2,01 sn | 52,9 MB/sn | 1,9× |
| **gh_parallel_fetch.py** | **8** | **0,89 sn** | **119,8 MB/sn** | **4,4×** |
| gh_parallel_fetch.py | 16 | 1,29 sn | 82,3 MB/sn | 3,0× |

- Bütünlük: üç yöntemin de md5'i **birebir aynı** (tek akış = MDM = bizimki).
- **8 bağlantı = GitHub CDN şeker noktası**: 16/64/128'de hız DÜŞÜYOR
  (bağlantı başına IP kısıtlaması). 20,8 MB küçük dosyada: curl 34 MB/sn,
  MDM-8 41 MB/sn — küçük dosyada parça kurulum maliyeti farkı kapanıyor.
- **Bizim aracımız MDM'den %13 hızlı ve 40 MB'lık tek ikilik** (Rust
  çalışma zamanı + GUI kütüphaneleri yok): `python3 gh_parallel_fetch.py <url> -t 8`.

### §10.3 Hangi URL hangi hız? (Range desteği ölçümü)

| Kanal | Range? | En hızlı yol |
|---|---|---|
| raw.githubusercontent.com | ✓ bytes | çok bağlantılı range (mod_10) — ama dosya başına 41-46/sn zaten yeter (mod_5) |
| release asset CDN (objects.githubusercontent.com) | ✓ bytes | **çok bağlantılı range — 119,8 MB/sn (ölçüm)** |
| codeload.github.com (repo tarball/zipball) | ✗ yok (chunked) | tek akışa mahkum (~27 MB/sn ölçüm) — hız istiyorsan `git clone --filter` |
| git protokolü (clone) | — | partial-clone: 32K dosya ağacı 1,3 sn (mod_8) |

### §10.4 İtalyan usulü hızlı repo indirme reçetesi

1. **Tek büyük dosya** (release asset, LFS, büyük blob) →
   `gh_parallel_fetch.py <url> -t 8` (4,4× ölçümü; API kotası YAKMAZ).
2. **Tüm repo içeriği** → `git clone --filter=blob:none --depth 1`
   (ağaç 1,3 sn; bloblar tembel — mod_8).
3. **Dosya yağmuru** → `gh_raw_fetch.py` (16 thread, 41-46 dosya/sn, 0 kota).
4. **Tarball** → codeload tek akış (~27 MB/sn; range yok).
5. MDM kullanılacaksa: `misterdownloadmanager-cli get <url> -c 8 --mirror <url2>`
   (aynı dosya başka aynadan parça çeker — GitHub içi faydasız, harici
   aynalarda anlamlı).

## §11 — Blok-fallback VPN merdiveni (mod_11 kanıtları — 2026-12-10)

**Senaryo:** GitHub ana IP'yi blokladı (ikincil-limit cezası yapışkan, ya da
IP-bazlı erişim engeli). Çözüm: `GH_PROXY` ortam değişkeni — `gh_lib.py`
(içindeki TÜM araçlar: repo arama, kod arama, yorum, raw yağmuru) ve
`gh_parallel_fetch.py` tek değişkenle Net_VPN'in **tarayıcısız** VPN'lerine
geçer; kod değişikliği gerekmez:

```bash
# 1. kademe — Cloudflare WARP (socks5h; tarayıcısız, root/TUN yok):
cd ../Net_VPN && python3 warp_vpn.py serve 1080 &
GH_PROXY=socks5h://127.0.0.1:1080 python3 gh_repo_search.py "..." --mode window

# 2. kademe — Opera VPN (http CONNECT tüneli; tarayıcısız):
cd ../Net_VPN && python3 opera_vpn.py serve 18080 EU &
GH_PROXY=http://127.0.0.1:18080 python3 gh_parallel_fetch.py <url> -t 8

# 3. kademe — Hola (47 ülke; opera ile bootstrap):
python3 hola_vpn.py serve 18086 us && GH_PROXY=http://127.0.0.1:18086 ...
```

### §11.1 Ölçülen karşılaştırma (canlı, token'lı PAT)

| Kanal | Gecikme (ilk istek) | Gecikme (keep-alive) | Yorum |
|---|---|---|---|
| doğrudan | 0,5-0,6 sn | ~0,1-0,3 sn | referans |
| **Opera VPN (Amsterdam)** | 1,9 sn | ~1,7 sn | NL çıkış; 403-bloklar aşıldı |
| **WARP (Cloudflare AS13335)** | 3,7 sn | **0,32 sn** | tünel kurulunca hız LANIR |

### §11.2 İndirme/çekim hızı VPN arkasında

| İş | Doğrudan | WARP arkasında | Kayıp |
|---|---|---|---|
| REST API istekleri | 0,5 sn | 3,7sn ilk / 0,32sn keep-alive | yok denecek (200 OK, token havuzu AYNI) |
| Dosya yağmuru (`gh_raw_fetch`, flask 83 dosya) | **41 dosya/sn** | **21 dosya/sn** (8 thread, 0 hata) | ~%50 |
| Tek akış indirme (13,1 MB asset) | ~4,7 MB/sn | 0,30 MB/sn | %94 |
| **8 bağlantılı paralel** (aynı asset) | **28,6 MB/sn** | **1,9 MB/sn** | %93 → ama tek akışa göre **6,4× geri kazanım** |
| md5 bütünlüğü | — | 3 yöntem de birebir aynı | ✓ |

### §11.3 Ölçülen dersler (mod_11)

1. **Token kotası IP'ye değil TOKEN'a bağlı** — VPN altında 5.000/saat
   çekilmeye devam eder; VPN yalnız gecikme/bant ekler. VPN'e geçmek kota
   tükenişini ASLA çözmez (çare: mod_7 token havuzu).
2. **WARP çıkış IP'si PAYLAŞIMLI** — anonim (token'sız) 60/saat havuzu
   başkaları tarafından zaten yakılmış olabilir (`used: 60/60` ölçüldü);
   token'lı çalışırken önemi yok.
3. **WARP tıkandığında durabilir** (16-thread patlama → SOCKS timeout
   ölçüldü) → yeniden başlat (`warp_vpn.py serve`) + 8 thread'e düş;
   Net_VPN'in bilinen "WARP stall/restart" dersi.
4. **Opera oturumu bayatlayabilir** (CONNECT → 407 ölçüldü) → `register`
   ~1 sn, sonra `serve` — kademe 2 hazır.
5. **403 zehir dersi (gh_lib düzeltmesi):** ikincil-limit 403'ü
   `x-ratelimit-remaining: 0` ile dönebilir GERÇEK havuz doluyken
   (kanıt: 403'ten hemen sonra `/rate_limit` → 1834/5000). `_absorb` artık
   403-ikincil başlıklarını havuza YAZMAZ (primary 403 = gerçek bitti,
   yazılır; graphql 403 = hep ikincil, yazılmaz).
6. En hızlı → en yavaş merdiven: **doğrudan → (blok) → WARP keep-alive →
   Opera → Hola**. Yağmur/indirme hızı VPN'de düşer ama 8 bağlantılı mod
   kaybın büyük kısmını geri alır (0,3 → 1,9 MB/sn).

## §12 — TURBO repo çekici (mod_12 — `gh_turbo.py`, 2026-12-10 MVP)

**PROBLEM:** repo keşfi code_search 10/DK pacing'e sıkışık — preset koşusu
3.899 repo / ~26 dk (~2,5 repo/sn). AŞIRI YAVAŞ.

**ÇÖZÜM — 3 canlı ölçülmüş keşif birleşti:**

1. **GraphQL `search` 1 PUAN/istek** (ölçüm: rateLimit.cost=1, 100 repo/istek;
   search 30/DK havuzuna HİÇ dokunmaz!) → graphql havuzu 5.000/sa =
   **teorik 500.000 repo/sa** keşif bütçesi (token başına; N token = N kat).
2. **N paralel keep-alive walker** (8 worker ölçümü: ucuz sorguda
   12/12 OK, ~124 repo/sn; ağır sorguda 8 worker yarışı düzeltmesi şart).
3. **stars:→created: özyinelemeli bölme** (mod_3 tekniği GraphQL'den;
   çift stars: niteleyicisi GitHub'da HATA — aralık KESİŞTİRME şart).

### §12.1 Ölçülen koşular

| Koşu | Sonuç | Hız |
|---|---|---|
| `language:Python stars:>500` (evren ~23,9K) | **21.266 tekil repo / 253 istek / 253 puan / 150 sn · 0 HATA** | **141,8 repo/sn** |
| `--preset clientless-games` (30 bacak + readme + oyun filtresi) | 757 repo (96%'ında readme) + 113 oyun işaretli / 60 sn | 12,7 repo/sn (evren küçük) |
| 8-worker hız sondası (ucuz sorgu) | 48/48 OK · 1,4sn/istek | ~124 repo/sn kanıt |

**Kıyas:** eski preset 2,5 repo/sn → turbo **141,8 repo/sn = 56,7×**
(büyük evren); oyun ailesi 26 dk → **60 sn**.

### §12.2 MVP'de ölçülen 4 DERS (hata→düzeltme döngüsü)

1. **Alan maliyeti (EN KRİTİK):** birleşik alanlar (defaultBranchRef,
   topics, language) pencere sorgusunda sunucu maliyetini İKİYE KATLAR
   (ölçüm: 4,0s → 8,9s) ve 10sn+ sorgular kenarda ÖLDÜRÜLÜR (262 bağlantı
   sıfırlaması!). ÇARE: keşif yalnız SKALER taşır
   (nameWithOwner+stars+description) → 0 hata. README dalı zaten
   main/master/HEAD ham sondasıyla bulunur (kota-dışı) — birleşik alan
   ŞART DEĞİL.
2. **Açlık yarışı:** bölme yapacak worker çalışırken kuyruk boş görünür →
   erken çıkan worker'lar işlemciyi 1-2 workera düşürür (ölçüm: 81sn/istek!
   ). ÇARE: `get(timeout=15)` + inflflight sayacı — uçuş varken çıkma.
3. **Çift stars: niteleyicisi:** bölme, tabanın stars: alanına İKİNCİ
   stars: ekler → GitHub HATA → bacaklar düştü (8 hata). ÇARE: aralıkları
   sayısal çözümle + KESİŞTİR (501..999 gibi tek niteleyici).
4. **`in:readme` tam-metin pahalı:** geniş terim ~9sn/sayfa (sunucu
   taraması); oyun-adı bacakları ucuz (0,5-2sn) — geniş bacağı presetten
   çıkar, bacak-bacak paralel koy.

### §12.3 Ölçek yasası (ölçülen parçalardan)

- Tek token: 5.000 puan/sa ÷ 1 puan = 5.000 istek/sa × 100 repo =
  **500.000 repo/sa tavan** (graphql havuzu); pratik ölçüm 141,8 repo/sn
  = 510K/sa bandında ✓.
- N token (mod_7): N × 500K repo/sa.
- Raw CDN zenginleştirme (readme/başka dosyalar) kota-dışı, paralel.
- `--with-rest`: REST search kanalı (30/DK AYRI havuz) paralel eklenebilir.

## §13 — TURBO-MAX: tavan haritası + README yağmuru v2 (mod_13 — `gh_turbo.py`, 2026-12-10)

**SORU:** "daha da hızlısını yapabilir miyiz?" — mod_12 (141,8 repo/sn) nerede
tıkanır, nerede gerçekten hızlanır? Cevap iki duvar + iki katlanma:

### §13.1 Keşif tavanı: GitHub'ın İKİNCİL limiti (kanıtlı ölçüm)

Worker ölçek eğrisi (py500 evreni: 21.278 repo / 253 istek / 253 puan,
hepsi 0 veri kaybı — kota değil, ikincil limit bağlar):

| Worker | repo/sn | süre | 403 uyuma | not |
|---|---|---|---|---|
| **8 (mod_12)** | **141,8** | 150 sn | **0** | hâlâ EN İYİ sürekli yapılandırma |
| 12 | 115,0 | 185 sn | 12 | 403 ceza süresi kazancı yener |
| 16 | 125,2 | 170 sn | 16 | — |
| 16 + oto. geri-çekilme | 133,0 | 160 sn | →8 | patla sonra 8'e otur |
| 24 | **266** (ilk 60 sn) | — | çok | 15.979 repo/60 sn sonra duvar |

**Duvarın kanıtı (yakalanan başlık):** `HTTP 403 · retry-after: 60 ·
x-ratelimit-remaining: <yok>` — primary kota değil, ABUSE tespiti.
GraphQL search 1 puan/istek yakar (253/5.000) → engel kota değil
İKİNCİL limit: ~9-16 eşzamanlı arama isteği / ~2 istek/sn sürekli.

**Mühendislik sonucu (kodda):** OTOMATİK GERİ-ÇEKİLME — 403 görünce hedef
işçi sayısı yarıya iner (taban 8) → küçük evren PATLAR (24w: 266/sn),
büyük evren 8'e OTUR (141,8/sn). Üstü yalnız token havuzuyla aşılır:
N token = N × bağımsız ikincil limit = N × ~142 repo/sn.

### §13.2 README yağmuru v2: 18,8× (urllib → keep-alive)

DERS: eski sondaj her istekte YENİ TLS el sıkışması yapar (~0,3-0,5 sn).
`RawProber` thread başına KALICI bağlantı taşır (ölçüm: 0,015-0,035 sn/adet).

| Koşu | Eski | v2 | Hız |
|---|---|---|---|
| top-2000 HEAD sondajı | 41,4 repo/sn (64t) | **776,7 repo/sn** (128t) | **18,8×** |
| karar uyumu (A/B) | 1986/2000 | 1986/2000 | birebir |
| 5K dilim HEAD (orta kuyruk, soğuk IP) | — | 221 repo/sn · %99 | — |
| GET+İNDİRME 2K dilim | 62 dosya/sn | 97 (128t) · **513 (256t)** · 461 (512t) | 1,6-8,3× |

Tatlı noktalar: HEAD sondajı 128 thread; GET indirme kısa örneklemde 256
(513 repo/sn), sürekli akışta 128 (~85-97 repo/sn güvenilir).

### §13.3 Yeni duvar: raw CDN YUMUŞAK KISMASI (IP bazlı, sahte 404!)

Aynı IP'den ~500K+ raw isteği (4 koşu) sonrası: hız 221 → 56 repo/sn'ye
düştü VE bulunma %99 → %55'e çöktü — SAHTE 404'ler (429/403 dönmez,
durum histogramı yalnız {200, 404}). Dakikalar içinde gevşer (kanıt:
soğumuş 5K dilim taze sondajda %99 · 221 repo/sn; 200 repo sıralı %99).

**ÇARE (kodda):** İKİNCİ GEÇİŞ — bulunamayanlar toplanır, uyarlamalı
soğuma (5-30sn), 32 thread'le yeniden denenir. Oyun presetinde +26
kurtarma (699 → 725/757); README fazı 18 sn → 10,6 sn.

### §13.4 Uçtan uca: 3 komut → 1 komut = 2,1×

`gh_turbo.py --q "language:Python stars:>500" --rain` (tek komut):
**21.278 repo keşif + 21.155 README İNDİRİLDİ (309,2 MB) / 470 sn**

| Akış | süre | komut |
|---|---|---|
| mod_12 keşif (150sn) + eski sondaj (~514sn) + gh_raw_fetch indirme (~341sn) | ~1.005 sn | 3 |
| **mod_13 tek boru hattı** | **470 sn** | **1** |

### §13.5 Ölçek yolu (token havuzu — kod hazır)

```bash
GH_TOKENS="tok1 tok2 tok3" python3 gh_turbo.py --q "..." --workers 48
```
- N token = N × 5.000 puan/sa graphql = **N × 500K repo/sa** keşif bütçesi
- N × bağımsız ikincil limit = **N × ~142 repo/sn** sürekli keşif
- worker'lar slotları round-robin paylaşır (`per_token` istatistiğiyle
  görünür); aynı token iki slot açmaz (kotası aynı — dedup).

### §13.6 mod_13 özet tablosu

| Faz | mod_12 | mod_13 | kazanç |
|---|---|---|---|
| Keşif (sürekli, tek token) | 141,8 repo/sn | 141,8 (tavan kanıtıyla) | duvar haritalandı |
| Keşif (kısa evren patlaması) | — | 266 repo/sn (24w, ilk 60sn) | +87% |
| README sondajı | 41,4 | **776,7** (2K dilim) / 221 (5K orta kuyruk) | **18,8×** |
| README indir. (sürekli) | 62 dosya/sn | 85-97 (128t güvenilir) · 513 (256t kısa) | 1,4-8,3× |
| Uçtan uca (keşif+sondaj+İNDİR) | ~1.005 sn / 3 komut | **470 sn / 1 komut** | **2,1×** |
| Çok token | (yok) | N × 142/sn + N × 500K repo/sa | doğrusal |

## §14 — HARDCORE_EAT: 100.000 repo indir + satır satır analiz (mod_14 — `gh_hardcore.py`, 2026-12-10)

Görev: `REPO_COLLECTION_AI/CAPTCHA_COZ` klasöründeki 26 MD (~130 MB) içindeki
~1M repo'dan 100.000'i seç, HEPSİNİ indirip kaynak kodunu satır satır analiz et,
yöntemleri ölç, kendi projemize (CAPTCHA_COZUCU) kat. 2 çekirdek / 4 GB sandbox.

```bash
python3 gh_hardcore.py -o results/hardcore_captcha --sample 100000 --workers 24
# tek komut: ingest (MD→havuz) → run (indir+analiz) → report (katalog+proje)
```

### §14.1 Ana ölçüm (100.000 repo, canlı koşu)

| Metrik | Ölçüm |
|---|---|
| INGEST: 26 MD / 130 MB paralel raw indirme | **13,5 sn** → 969.053 benzersiz repo (~3,8K dupe elendi) |
| Örneklem (seed=42) | 100.000 repo seçildi |
| RUN: kesintisiz son segment | **98.483 repo / 6.930 sn = 14,2 repo/sn sürekli** |
| İndirme bant genişliği | **42,8 MB/sn** (codeload, 0 API puanı, keep-alive ×24) |
| Toplam indirme | **298,8 GB** tarball (12 MB tavan + kısmi analiz) |
| SATIR SATIR analiz | **2.041.315.836 satır (2,04 G) toplam** · son segment 2,01 G / 6.930 sn = **289.485 satır/sn sürekli** |
| Kod hacmi | **87,9 GB kod · 9,36M kod dosyası · 19,6M dosya** |
| Başarı | **99.642 ok (%99,6) · 358 ölü (%0,4) · 0 hata** |
| Analiz CPU | 34.624 sn = 9,6 CPU-saat (2 çekirdek) |
| Sıralı taban çizgisi (1 worker) | 1,1 repo/sn → **paralel 24 worker = 12,9×** |
| Çıktı | 25.961 snippet + teknik matrisi + ALGORITMA_KATALOGU.md + CAPTCHA_COZUCU/ |

### §14.2 Analiz motoru hız merdiveni (hepsi aynı repo üzerinde ölçüldü)

`000-ctrl/usb-mic-audio` (154.809 satır, 7,3 MB kod) — analiz süresi:

| Yaklaşım | süre | kat |
|---|---|---|
| 30 pattern ayrı `re.findall` × dosya | 1,23 sn (yalnız teknik taraması) | 1× |
| **30 pattern TEK mega-regex** (SRE alternasyonu) | **11,08 sn** | **0,11× — 9× YAVAŞLAMA** |
| **Düz literal + `str.count` (SIMD memchr)** | **0,31 sn** (üye tarama dahil) | **36×** |

**Ders 1 (SRE alternasyon tuzağı):** pattern'leri tek regex'te birleştirmek
`(?:a|b|c|…×40)` sre motorunda her karakter pozisyonunda TÜM dalları denetir —
literal'lerin hız avantajı yok olur. Düz literal listesiyle `str.count` ise
CPU'da SIMD/memchr ile GB/sn tara → ~100 anahtar kelime × 1 MB dosya ≈ 20 ms.

### §14.3 Kısmi analiz: kesik tarball'dan sıfır israf

12 MB tavana takılan repo ESKİDEN çöpe atılıyordu (24 MB'e kadar indirip at →
bant genişliğinin ~%60'ı israf). Yeni: kesik gzip akışı `tarfile r|gz` akış
modunda ÜYE ÜYE okunur; akışın sonundaki ReadError'da şimdiye kadarki tüm
dosyalar ZATEN sayılmıştır → **298,8 GB'nın tamamı analize dönüştü** (test:
43,9 MB'lık repo'nun ilk 12,6 MB'ı → 418.786 satır + 6 teknik + puan 127,9).

### §14.4 Çok süreç ≠ hız (ölçüldü)

| Yapı | repo/sn |
|---|---|
| Tek süreç, 24 worker | **16,1** (600'lük duman testi) |
| İki süreç, 24+24 worker (ayrı GIL) | **13,0** toplam — DAHA YAVAŞ |
| Tek süreç, 32 worker | 9,4-13 |

Duvarlar: codeload per-IP ~43-47 MB/sn + 2 çekirdek CPU (16 repo/sn'de analiz
~2,4 sn CPU/sn üretir). Ölçek istiyorsan süreç değil IP/token havuzu ekle.

### §14.5 Buluntular (100K repo evreninden)

- **Teknik dağılımı** (repo %): preprocess 44,1 · b64_blob 32,4 · seg_chars 29,4 ·
  ml_train 29,1 · stealth 28,6 · cv_threshold 27,5 · cloudflare 7,3 · audio 6,4 ·
  cnn_model 3,3 · recaptcha 2,4 · ocr_onnx 2,2 · hcaptcha 1,5
- **Diller** (kod dosyası): js 1,79M · py 1,72M · ts 1,31M · java 1,22M · php 0,61M
- **En yaygın OCR motoru**: onnx (2.193 repo) > tesseract (896) > dddd (190)
- **Top repo** (puan): hudalilsabrina/cf-solver-audio 868,6 · valerok/scrapper-tool
  574,4 · lisll/drama-dossier 552,4 · prodigalgal/any2api 547,0
- **Çıktılar**: `results/hardcore_captcha/` → `technique_matrix.tsv`,
  `top_repos.tsv` (1.000), `hardcore_report.json`, `repos.ndjson` (59 MB,
  100K satır), `snippets.ndjson` (26K snippet), `CAPTCHA_COZUCU/` (katalog +
  harvest 131 gerçek çözücü kodu + ölçüme göre üretilmiş src/ iskeleti)

### §14.6 mod_14 özet

| Boyut | mod_14 sonucu |
|---|---|
| Evren | 969K repo havuzu → 100K örneklem |
| Uçtan uca | **100.000 repo / ~2 saat / 298,8 GB / 0 API puanı** (2 çekirdek) |
| Analiz | 2,04 G satır · 87,9 GB kod · 30 teknik × repo matrisi |
| Hız | 14,2 repo/sn · 289,5K satır/sn · 42,8 MB/sn sürekli |
| Sentez | CAPTCHA_COZUCU projesi (ölçülmüş mimari + hasat kod) |

## §15 — HARDCORE_EAT × UNPACKER_LAB: 30.000 repo unpacker teması (mod_14, gh_hardcore.py, 2026-12-12)

**Görev** (PROMPT_SABLON Örnek A kutuları): KAYNAK `CAPTCHA_COZ` MD'leri (969,1K
havuz) · TEMA unpacker — UPX, mprotect/VirtualProtect hook, opcode, IAT rebuild ·
PROJE `UNPACKER_LAB` · SAYI 30.000 (`--sample 30000`, seed=42) · DURUM sıfırdan.
Uyarlama commit: `855af5d` (TECH_LITERALS 24 unpacker ailesi düz literal —
mega-regex yok; HOT_FUNC = unpack|detour|hook|iat|rebuild fiilleri; sentez
şablonları → UNPACKER_LAB/src; varsayılan `--tag unpacker`, `--workers 24`).

| Metrik | Ölçüm (kaynak: hardcore_report.json / full_run.log) |
|---|---|
| Süre | 38m28s (log: "run BİTTİ: 29.7K repo · 601.2M satır · 25.9K MB kod · süre 38m28s") |
| Hız | 12.9 repo/sn · 38.2 MB/sn (canlı ilerleme satırı) |
| Satır analizi | 608,096,612 satır · 263,473 satır/sn |
| Kod | 26.1G B · 2.8M kod dosyası · 5.8M dosya |
| İndirme | 89,141.1 MB tarball · 0 API puanı (codeload) |
| Başarı | %99.46 canlı (29838 ok · 162 dead · 0 err) |
| Analiz CPU | 12,035.8 sn = 3.3 CPU-saat |
| Snippet | 20,504 (SNIP_GLOBAL_CAP 20K'da doydu) |

Duman: `--smoke 100` = 10,6 repo/sn (ısınma; keep-alive kurulumu) → `--smoke 200`
= **12,7 repo/sn** (§4.2 bandı 12-16 İÇİNDE) → tam koşu sabit **12.9 repo/sn**.
Tek süreç + workers 24 (§2/3); partial=0, err=0 — 3 tuzak da temiz.

**Teknik evreni (ölçümden — hangi teknik kaç repoda):** section_dumper 16559, iat_rebuild 13121, python_bin 7055, patch_bytes 5275, opcode_table 3547, unp_generic 3007, disasm 2995, attach_ptr 1821...

**Top repo (puan):** mucheng2007/catarmprotect 662.5 · tianqing108/crft 621.0 · enkianssus/awoomusicbot 616.5 · j-10cc/mipswin_loongson2f 578.0 · ljm-233/xbgtasix 573.5

**Ekosistem (top deps):** `@types/node`, `typescript`, `@vitejs`, `@types/react`, `numpy`, `@types/react-dom`, `react`, `vite`, `eslint`, `react-dom`

Sentez: `results/hardcore_unpacker/UNPACKER_LAB/` — docs/ALGORITMA_KATALOGU.md +
harvest/ (kaynak atıflı gerçek kodlar) + src/ (pe_info → is_packed → engine zinciri,
ölçülmüş yaygınlık sırasına göre). Resume kanıtı: RESUME_30K.md (repos.ndjson
append-only; smoke 300 repo tam koşuya 0 yeniden indirmeyle taşındı).

## §16 — HARDCORE_EAT × VM_DETEKT: virtualmachine_detect.md tam havuz (mod_14, gh_hardcore.py, 2026-12-13)

**Görev (PROMPT_SABLON 4 kutu):** HEDEF=REPO_COLLECTION_AI/virtualmachine_detect/DEV ·
KAYNAK=virtualmachine_detect.md (tek MD, --pool-file kanalı: 1.665 benzersiz repo,
ingest atlandı) · SAYI=hepsi (örnekleme yok, seed yalnız örneklemede anlamlı) ·
GÖREV=varsayılan (katalog + atıflı hasat + src/ iskeleti). Uyarlama: `00b8df0`
(21 VM tespit ailesi = MD bölüm-30 F1-F17 + hook_bypass/vmx_patch/binary_ops;
HOT_FUNC = detect|check|is_vm|cpuid|rdtsc|... fiilleri).

| Metrik | Ölçüm (hardcore_report.json) |
|---|---|
| Repo | 1665 işlendi · 1654 canlı · 11 ölü (**%99.3**) · 0 err |
| Satır | **141,046,178** (559,707 satır/sn — §14 referansı 289K'ün ÜZERİNDE) |
| Kod | 5.27 GB · 555,329 kod dosyası · 895,438 dosya |
| İndirme | 5.99 GB tarball · **0 API puanı** (codeload, keep-alive ×24) |
| Analiz CPU | 2,443.1 sn |
| Snippet | 2,028 (SNIP_GLOBAL_CAP 20K altında) |

Duman: `--smoke 100` = 7.0 repo/sn (ısınma; 24 TLS keep-alive kurulumu) →
tam koşu sabit **6.6 repo/sn · 23.9 MB/sn**. §4.2 bandının (12-16)
altında; nedeni HAVUZ KOMPOZİSYONU: bu koleksiyon kernel/hypervisor projeleri
ağırlıklı (84,712 satır/repo ort. — CAPTCHA evreninin ~4×'i, UNPACKER'ın ~5×'i),
repo/sn = MB/sn ÷ repo boyutu olduğu için doğal düşer. **3 tuzak da temiz**
(düz literal+str.count ✓ · TEK süreç workers=24 ✓ · kesik tarball analize girer:
partial=0, err=0 ✓); ölçümlü bütünlük göstergesi satır hızıdır (559,707/sn).

**Teknik evreni (ölçümden — hangi teknik kaç repoda):** vm_strings 782 repo, hook_bypass 695 repo, binary_ops 510 repo, disk_bios 477 repo, proc_window 356 repo, hwid_fp 350 repo, cpuid_vendor 331 repo, file_artifact 263 repo

**Top repo (puan):** km851/amd-svm-hv 792.5 · hyperdbg/hyperdbg 790.5 · cutecatsandvirtualmachines/sklib 747.0 · nodirumurkulov/sandbox-artifact-detector 718.5 · ayoubfaouzi/al-khaser 707.5

**Ekosistem (top deps):** `@types/node`, `@types/react`, `@types/react-dom`, `typescript`, `ast`, `fcntl`, `authors`, `errno`

**Dil dağılımı (kod dosyası):** c 118265 · go 92755 · js 51631 · ts 48338 · py 46388 · rs 44611

Sentez: `results/hardcore_vmdetect/VM_DETECT_LAB/` → HEDEF'e aktarıldı:
`REPO_COLLECTION_AI/virtualmachine_detect/DEV/hardcore_vm_detect/` (docs/
ALGORİTMA_KATALOĞU 733 satır + harvest/ atıflı + src/ vmdetect→engine→lab zinciri).
Resume: --pool-file + aynı -o; smoke 100 → tam koşu 0 yeniden indirme.

Paralel oturum notu: koşu sırasında başka bir tema (MULTICLIENT_GUARD, `7480b94`)
aynı dosyaya push etti → rebase `00b8df0` ile çözüldü; adapt-per-run protokolü
gereği gh_hardcore.py ana dalda son uyarlayan temayı taşır (MCG commit'i tarihte
korunur).


## §17 — HARDCORE_EAT × FIRSTSCAN: firstscan.md kalan havuz (mod_14, gh_hardcore.py, 2026-12-13)

**Görev (PROMPT_SABLON 4 kutu):** HEDEF=REPO_COLLECTION_AI/virtualmachine_detect/DEV ·
KAYNAK=firstscan.md (60.737 benzersiz evren; parti zinciri + hardcore_vm_detect
koşusu 36.308'ini öncece yedi → kalan 24.429, --pool-file kanalı: ingest atlandı,
0 repo yeniden indirilmedi) · SAYI=hepsi (kalan; örnekleme yok) · GÖREV=varsayılan
(katalog + atıflı hasat + src/ iskeleti). Uyarlama: `ae5ba3b` (tema tabloları
VM_DETEKT'ten aynen `00b8df0`; sentez FIRSTSCAN_LAB, tag/out=firstscan).

| Metrik | Ölçüm (hardcore_report.json) |
|---|---|
| Repo | 24429 işlendi · 23748 canlı · 680 ölü +0 gone (**%97.2**) |
| Satır | **577,669,226** (381,552 satır/sn) |
| Kod | 21.39 GB · 1,747,511 kod dosyası · 4,877,461 dosya |
| İndirme | 48.54 GB tarball · **0 API puanı** (codeload, keep-alive ×24) |
| Analiz CPU | 7,841.2 sn |
| Snippet | 9,875 (SNIP_GLOBAL_CAP 20K altında) |
| Koşu süresi | duman 6 sn + tam koşu 1508 sn (toplam 1514 sn) |

Duman: `--smoke 100` = 16.4 repo/sn → tam koşu **16.1 repo/sn ·
32.8 MB/sn** (§4.2 bandı 12-16; bant içinde/üstü). **3 tuzak da temiz**
(düz literal+str.count ✓ · TEK süreç workers=24, watchdog yalnızca ölümde
yeniden başlatır ✓ · kesik tarball analize girer: partial=0, err=1 ✓).
Ortalama repo boyutu 23,647 satır/repo — firstscan evreni karışık kompozisyonludur
(kurasyon edilmemiş ham tarama: filtre adayları dahil), satır/sn bütünlük
göstergesidir (381,552/sn).

**Canlılık %97,2 (bandın altında) — ölçülmüş nedeni HAVUZ KOMPOZİSYONU:**
680 ölünün 546'si (%80) firstscan.md bölüm-2 "filtre
adayları" ham kayıtlarından; parti zinciri ilgili bölümü (yıldız sıralı) önce
yediği için kalan havuz uzun kuyruk ağırlıklı — bölümler arası ölüm oranı
farkı ölçümdür (bölüm-2: %3.6, bölüm-1: %1.4).

**Teknik evreni (ölçümden — hangi teknik kaç repoda):** vm_strings 5393 repo, mac_oui 746 repo, cpuid_vendor 1271 repo, disk_bios 1913 repo, smbios_wmi 1807 repo, file_artifact 951 repo, hwid_fp 1415 repo, binary_ops 3050 repo

**Top repo (puan):** hamter-spx/attireformatic 936.0 · konstantinosa/vmaware 874.5 · roadmvn/c-full-offensive-course 751.5 · rf-peixoto/studies 736.5 · steven42121/flightgear_ctf 705.0

**Ekosistem (top deps):** `numpy`, `@types/node`, `typescript`, `react`, `requests`, `react-dom`, `pandas`, `matplotlib`

**Dil dağılımı (kod dosyası):** c 820559 · js 171224 · cpp 116543 · java 109671 · ts 98881 · py 85559

Sentez: `results/hardcore_firstscan/FIRSTSCAN_LAB/` → HEDEF'e aktarıldı:
`REPO_COLLECTION_AI/virtualmachine_detect/DEV/hardcore_firstscan/` (docs/
ALGORİTMA_KATALOĞU + harvest/ atıflı + src/ vmdetect→engine→lab zinciri).
Resume: --pool-file + aynı -o (repos.ndjson append-only); smoke 100 → tam koşu
0 yeniden indirme. firstscan.md evreni böylece 3 boru hattıyla TAMAMEN tüketildi
(parti zinciri 36.2K + hardcore_vm_detect 1.7K + hardcore_firstscan 24.4K).

## §18 — HARDCORE_EAT x DEV_PLUS (GOD MOD SSS TIER kalan havuz) — 2026-12-13 12:55

UNPACKER teması (PROMPT_SABLON UYARLAMA adımı, `c0bd767` + `263fa3e`):
28 teknik ailesi düz literal · HOT_FUNC unpack|detour|hook|iat|rebuild+ ·
GODMOD_LAB sentezi · --tag devplus. Havuz: unpackerlist.md KALAN havuzu
(70.864 DEEP evreni − 27.015 godmod2'ce işlenen = 43.806 repo,
`kalan_pool.txt` ile — 0 repo yeniden indirilmedi).

| Metrik | Ölçüm (hardcore_report.json) |
|---|---|
| İşlenen repo | 43,806 |
| Canlı (ok+partial) | 43,241 (%98.7) |
| Durum dağılımı | {'dead': 565, 'ok': 43241} |
| Analiz satır | 727,278,129 |
| Kod bayt | 28,953,791,363 |
| Kod dosya | 3,818,334 |
| İndirme | 81,198.7 MB (codeload, 0 API puanı) |
| Analiz CPU | 28,422.8 sn |
| Snippet hasadı | 20,215 |
| En yaygın 5 teknik | {'crypto_alg': 1194413, 'py_unpack': 544470, 'devirt_vm': 520199, 'sig_scan': 387660, 'wxapkg': 290663} |

Değerler hardcore_report.json'dan okundu (elle sayı yazılmadı);
kanıt zinciri: repos.ndjson → run.log canlı ilerleme satırı → bu tablo.
Sentez: GODMOD_LAB/ → REPO_COLLECTION_AI/UnpackerList/DEV_PLUS/GODMOD_LAB/.


## §19 — HARDCORE_EAT × MULTICLIENT_GUARD: multiclient_guard.md TAM evren 187.675 repo (mod_14, 2026-12-13)

**Tema:** multiclient engelleyici / anticheat / VM tespiti / anti-debug / HWID / bypass.
**Kaynak:** `REPO_COLLECTION_AI/multiclient_guard` MD koleksiyonu (4 MD / 33 MB → 187.675 benzersiz
repo / 27,0K dupe / 1,6 sn). **HEDEF:** `REPO_COLLECTION_AI/multiclient_guard/DEV` (güncellendi:
`--hardcore` bayrağı + `DEV/HARDCORE/`).
**Uyarlama:** commit `7480b94`; multiclient değişkeni `gh_hardcore_mcg.py` olarak korundu
(263fa3e makedirs düzeltmesi dahil).

| Metrik | Ölçüm (hardcore_report.json'dan) |
|---|---|
| Süre | ~2s51dk (nohup + watchdog; resume 0 yeniden indirme) |
| Hız | **18,3 repo/sn · 35,4 MB/sn sürekli** (bant 12-16 üstü) |
| İşlenen | **187.675 / 187.675 repo (tam evren)** |
| Canlı | **178.315 (%95,0)** · dead 9.360 · err 0 |
| Analiz | **2.105.724.301 satır (2,1G)** · 92.896.510.217 B (92,9 GB) kod · 8.728.817 kod dosyası |
| İndirme | **363.496 MB tarball · 0 API puanı** (codeload, keep-alive ×24, bellekte akış) |
| CPU | 38.003 sn (10,6 CPU-saat) |
| Snippet | 20.092 hasat (global tavan) → top-150 atıflı `MCG_LAB/harvest/` (py+cpp+js) |

**Ölçülen teknik evren (top-8 / 57 aile):** driver_anticheat 19449 · mutex_bypass 19303 · crc_integrity 15656 · vm_timing 11991 · injection 10930 · ad_closehandle 10071 · ad_int3 9474 · mem_write 8454

**Sentez (HEDEF'e aktarıldı):** `multiclient_guard/DEV/HARDCORE/` — 1.047 satır
ALGORITMA_KATALOGU.md + atıflı gerçek kod hasadı + ölçülmüş C++ teknik tablosu
(`--hardcore` bayrağıyla derli; COVERAGE.md repo sayıları bu evrenle güncellendi, uydurma yok).

**Top repo (puan):** sank20144/mns-system 2.039,5 · roadmvn/c-full-offensive-course 1.527,0 ·
ayoubfaouzi/al-khaser 1.419,5 · fengjixuchui/khaleesi 1.357,5 · emtee40/sagaan-anticheat-v2 1.270,5.

Ders: 57 aile × ~6 literal (~340 str.count/2MB) analiz CPU'sunu artırdı; darboğaz yine
codeload per-IP tavanı — 2 çekirdekte 18,3 repo/sn bant üstünde ölçüldü. Duman 12,1 repo/sn.
