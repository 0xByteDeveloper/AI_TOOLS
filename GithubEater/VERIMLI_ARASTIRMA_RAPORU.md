# VERİMLİ GITHUB ARAŞTIRMASI RAPORU — hangi kapı, hangi hız, hangi maliyet

> **Soru:** GitHub'da sağlam, güçlü ve EN VERİMLİ araştırma nasıl yapılır?
> **Cevabın kaynağı:** Bu depoda CANLI ÖLÇÜLEN değerler — `BENCHMARKS.md` §0-§19,
> `GITHUB_LIMITS.md`, `hardcore_report.json` dosyaları. Bu raporda elle
> yazılmış/uydurma TEK sayı yoktur; her sayının §-etiketi ölçüm kaynağını gösterir.
> Sürüm: v1.7.6 · 2026-12-14

---

## 0) Yönetici özeti

1. **GitHub'da verimlilik = doğru kapıyı seçmek.** Aynı işi REST API ile
   yapmaya çalışmak haftalar sürer ve kota duvarına çarpar; kota-dışı kanallar
   (codeload + raw CDN) saatler içinde biter (§1).
2. **Keşif bedava olabilir:** insanların kürasyon ettiği MD listeleri bir
   taramayla 969.053 repo'ya 13,5 saniyede havuz olur (§14 ingest); ya da
   arama tavanı pencere bölmesiyle kırılır: 4.852 tekil repo / 49 istek (§3
   kanıt, GITHUB_LIMITS §2).
3. **Derin analiz ölçülebilir bir mühendislik problemi:** 6 canlı koşu
   (100K · 30K · 1,7K · 24,4K · 43,8K · 187,7K repo) aynı boru hattıyla
   koşturuldu — toplam 387.575 repo / ~6,2 milyar satır analiz edildi, hepsi 0 API puanı (§3).
4. **Hızın 3 şifresi ölçüldü:** mega-regex yasak (36× kazanç), tek süreç
   (paralel süreç daha yavaş), kesik tarball'ı çöpe atma (298,8 GB'nın
   tamamı analize döndü) (§5).
5. **Ölçek yolu belli:** darboğaz codeload per-IP ~43-47 MB/sn tavanı —
   çözüm IP/token havuzu, süreç çoğaltmak değil (§5.2).

## 1) KANAL EKONOMİSİ — GitHub'ın kapıları ve ölçülmüş duvarları

| Kapı | Kota / maliyet | Ölçülen hız-duvar | En iyi kullanım |
|---|---|---|---|
| REST `api.github.com` | 5.000 istek/sa (token'lı), 60/sa token'sız (GITHUB_LIMITS §1) | liste tavanı 30.000/repository (§3) | küçük çekimler, ETag izleme |
| Search API | 30 istek/dk (token'lı); **1.000 sonuç/sorgu duvarı** (GL §2) | tavan pencere bölmesiyle kırılır: 4.852 tekil / 49 istek (GL §2 kanıtı) | evren keşfi (gh_turbo) |
| GraphQL | ~5.000 puan/sa; iç içe sorgu ~1 puan (GL §6) | ikincil limit: 3+ paralel kanacıkta 403 (GL §7) | derin yorum çekimi (30K+ listede tek yol — GL §3) |
| `raw.githubusercontent.com` | **kota-dışı**, token gerekmez (GL §5) | yumuşak kısma: ~100K+ istekte 221→56 repo/sn, **SAHTE 404** (GL §5d) | README/dosya toplama (776 repo/sn sondaj, 18,8× — BENCHMARKS §13.2) |
| `codeload.github.com` (tar.gz/HEAD) | **kota-dışı**, disk yazmadan akış | **per-IP ~43-47 MB/sn tavan** (BENCHMARKS §14.4) | yüz binlerce reponun TAM kaynağı (HARDCORE_EAT) |
| `git clone --filter=blob:none` | kota-dışı (GL §5b) | tam tarih gereksizse en pahalı yol | "hepsini istiyorum ama şimdi değil" senaryosu |
| ETag 304 | **ücretsiz** — değişmeyen kaynak kotayı düşürmez (GL §4) | — | sürekli izleme (gh_watch) |
| Token havuzu (GH_TOKENS) | N token = N × kota, doğrusal (GL §5c) | keşifte N × 141,8 repo/sn (BENCHMARKS §13.5) | ölçek isteyen keşif |

**Tablonun dersi:** büyük korpus araştırmasında API asla ana kanal olamaz —
o, keşif ve zenginleştirme için; asıl indirme kota-dışı codeload/raw kanallarında.

## 2) KEŞİF KATMANI — evreni nasıl kurarım (ölçümle)

| Yöntem | Ölçüm | Ne zaman |
|---|---|---|
| **MD koleksiyonu havuzu** (insan kürasyonu) | 26 MD / 130 MB → **969.053 benzersiz repo / 13,5 sn** (~3,8K dupe elendi) — §14 | konuyla ilgili derlenmiş liste varsa (en ucuz, en kaliteli) |
| **gh_turbo keşif** (GraphQL, 1 puan/istek) | tek token **141,8 repo/sn sürekli**; kısa evren patlaması 266/sn; 8 worker > 12/16 (403 ikincil limit) — §13.1 | kendi sorgunla evren kurarken |
| **Pencere bölmesi** (1000 tavan kırıcı) | `stars:`+`pushed:` pencereleri: 4.852 tekil / 49 istek — GL §2 | arama sonucu 1000'i aşarken |
| **README yağmuru** (`--rain`) | sondaj 776 repo/sn (keep-alive; urllib 41/sn = 18,8×); uçtan uca 21.278 repo + 309 MB / 470 sn, TEK komut — §13.2/§13.4 | repoları + README'leriyle toplarken |
| **Derin kod arama** (fragmentasyon) | 1000 tavanı language×extension×size eksenleriyle kırılır; kanıt: 25.536 dosyadan 14.894 vuruş / 6.820 repo — §9 | kod İÇİNDE terim avlarken |

**Reçete:** önce MD koleksiyonu ara (bedava + kürasyon kalitesi) → yoksa
gh_turbo ile kendi evrenini kur → ham evreni --pool-file olarak HARDCORE_EAT'e ver.

## 3) DERİN ANALİZ KATMANI — HARDCORE_EAT boru hattı (6 canlı koşu)

Boru hattı: `ingest (MD→havuz) → run (codeload akış + satır satır sayım) →
report (matris + katalog + atıflı hasat + src/ iskeleti) → bench (push)`.

| Koşu | Repo | Süre | repo/sn | Satır | İndirme | Canlı | API |
|---|---|---|---|---|---|---|---|
| §14 CAPTCHA (v1.7.0) | 100.000 | ~2 sa | 14,2 · 289.485 satır/sn | 2,04 G | 298,8 GB | %99,6 | 0 |
| §15 UNPACKER_LAB | 30.000 | 38m28s | 12,9 · 263.473 satır/sn | 608,1 M | 89,1 GB | %99,46 | 0 |
| §16 VM_DETEKT | 1.665 | — | 6,6 · **559.707 satır/sn** | 141,0 M | 6,0 GB | %99,3 | 0 |
| §17 FIRSTSCAN | 24.429 | 25m | 16,1 · 381.552 satır/sn | 577,7 M | 48,5 GB | %97,2 | 0 |
| §18 DEV_PLUS | 43.806 | — | — | 727,3 M | 81,2 GB | %98,7 | 0 |
| §19 MULTICLINT (tam evren) | 187.675 | 2sa51dk | 18,3 · 35,4 MB/sn | **2,11 G** | 363,5 GB | %95,0 | 0 |
| **TOPLAM** | **387.575** | ~7 sa | — | **~6,2 G** | **~887 GB** | — | **0** |

Kaynak: her satır kendi `hardcore_report.json`'ından; kanıt zinciri
`repos.ndjson → run.log canlı ilerleme satırı → BENCHMARKS tablosu`.

Ayrıca süren canlı koşu: 969.053 repoluk TAM evren (869K) — bu raporun
yazıldığı anda **283.652/969.053 (%29,2)** işlenmiş durumda, append-only
devamla 0 repo yeniden indirilmeden ilerliyor (§8).

## 4) NEDEN API DEĞİL — kota aritmetiği (hesap, §1 değerleriyle)

100.000 reponun TAM kaynak kodunu REST contents API ile getirmeye kalksaydık:

- Dizin listesi: her repo için kök+alt klasör başına 1 istek ≈ repo başına
  10-30 istek → 100K repo ≈ **1-3 milyon istek**.
- Kota: 5.000 istek/sa → **8-25 GÜN** kesintisiz tam kota (dosya blob'ları
  hariç; onlar da ayrı istektir).
- Search API yolunda: sorgu başına 1.000 sonuç duvarı → 100K listelemek için
  100+ parçalı sorgu, 30 istek/dk tavanından yalnız listelemek **saatler**;
  kod içeriği zaten verilmez.
- codeload yolu: aynı iş **~2 saat / 0 puan / 298,8 GB** (§14).

**Sonuç:** tam-korpus analizde API yolu en az **iki mertebe (100×+)** yavaş ve
kotaca imkânsız; kota-dışı akış kanalı hem bedava hem hızlı. API'ın rolü:
keşif (GraphQL 1 puan/istek), zenginleştirme, izleme (ETag 304 bedava).

## 5) HIZIN ŞİFRELERİ — ölçülen 3 tuzak (SUPERMOD §2)

1. **Mega-regex yasak — 36×.** 30 pattern'i tek `(?:a|b|…×40)` regex'inde
   birleştirmek sre motorunu her karakterde tüm dalları denetmeye iter:
   11,2 sn. Düz literal + `str.count()` (SIMD/memchr, GB/sn): 0,31 sn.
   Aynı dosyada ayrı findall'lar bile 1,23 sn — mega-regex 9× yavaşlatıyor
   (BENCHMARKS §14.2 hız merdiveni).
2. **Çok süreç ≠ hız.** codeload per-IP ~43-47 MB/sn tavanı: 2 paralel süreç
   (24+24 worker) 13,0 repo/sn — TEK sürecin 16,1'inin altında. 32 worker da
   9,4-13: kanıtlanmış optimum **tek süreç × 24 worker** (§14.4). Sıralı taban
   1,1 repo/sn → paralellik 12,9× kazandırır; fazlası ceza (§14.1).
3. **Kesik tarball = çöp değil, veri.** 12 MB tavana takılan akış `tarfile r|gz`
   modunda üye üye okunur; akış sonundaki ReadError'da şimdiye kadarki her
   dosya ZATEN sayılmıştır → 298,8 GB'nin TAMAMI analize döndü, israf %0 (§14.3).

## 6) VERİMLİ ARAŞTIRMA REÇETESİ — 8 adım (ölçüm sırası)

1. **Konuyu MD koleksiyonundan başlat** (bedava keşif, insan kürasyonu):
   `--md-repo owner/repo --md-dir klasör` (kör kök: `--md-dir ""`).
2. **Havuzu ingest et**: 26 MD/130 MB → 969.053 repo = 13,5 sn; dupe'ler elenir.
3. **Deterministik örneklem**: `--sample N --seed 42` — aynı prompt tekrar
   çalışınca AYNI repo kümesi gelir (birebir tekrarlanabilirlik kanıtı).
4. **Duman at**: `--smoke 100` → 12-16 repo/sn bandına düşmeli (§4.2).
5. **TEK süreçte koş**: `--phase run --workers 24 --max-mb 12` — codeload
   akışında disk yazmadan satır satır sayım (3 tuzaktan kaçın, §5).
6. **Kesintiye karşı append-only**: `repos.ndjson` — oturum ölürse `--phase run`
   kaldığı yerden, 0 repo yeniden indirerek devam (869K koşusunda 5+ kez kanıtlı).
7. **Ölçümü araçtan oku**: `hardcore_report.json` alanları
   (lines_analyzed, code_bytes, ok, dead, download_mb) → BENCHMARKS.md'ye
   bölüm → push. **Elle sayı yazmak yasak** (SUPERMOD v1.7.2 kuralı).
8. **Uzun koşuyu otonomlaştır**: nohup + watchdog (60 sn kontrol, ölümde
   yeniden başlat) + finisher (bitince otomatik belge + 2 push) + cron bekçi.

## 7) DÜRÜST SINIRLAR — ölçümle gelen uyarılar

- **repo/sn havuz kompozisyonuna bağlı:** VM_DETEKT 6,6/sn (repo başına satır
  CAPTCHA'nın 4×'i), MCG 18,3/sn (bant üstü) — karşılaştırma ölçütü
  **satır/sn**'dir: 263K-559K bandı (§15-§17).
- **Canlılık %95-99,7 bandı:** FIRSTSCAN %97,2'nin ölümün %80'i MD'nin "filtre
  adayları" ham kayıtlarından — ölüm oranı havuzun kesiminden, araçtan gelmez (§17).
- **raw CDN yumuşak kısıması sahte 404 döner:** 429/403 YOK, hist yalnız
  {200,404}; ~100K+ sürekli istekte 221→56 repo/sn düşer — çare soğuma +
  ikinci geçiş (GL §5d).
- **403'ün iki yüzü:** primary (kota gerçekten bitti) vs secondary (kötüye
  kullanım; başlıklar YALAN söyler — `remaining: 0` derken havuz dolu olabilir;
  GL/SKILL md.6). IP bloğu sürerse tarayıcısız VPN kademesi (GH_PROXY, MOD-11).
- **Keşifte worker büyütmek hızlandırMAZ:** 12/16 worker, 8'den YAVAŞ
  (115/125 vs 141,8 repo/sn — §13.1); ölçek token havuzuyla (N×142/sn).
- **GraphQL trickle-hang:** dev iç içe sorgu sonsuz damlayabilir → istek
  başına hard-deadline + sayfa küçültme kodda çözülmüş (SKILL.md md.1).

## 8) CANLI KANIT — 969K tam evren koşusu (yazım anında)

- **İlerleme:** 283.652 / 969.053 repo (%29,2) · her repo birebir indirilip
  satır satır sayılıyor (bu raporun her iddiasının makro ölçeğe uygulanışı).
- **Öz-iyileşme:** sandbox geri dönüşümü süreçleri öldürüyor → watchdog 60 sn
  içinde yeniden başlatıyor; cron bekçi her 20 dk kontrol ediyor; `repos.ndjson`
  append-only olduğundan bugüne kadar **0 repo yeniden indirildi**.
- **Bitiş otomasyonu:** DONE_869K → finisher: ölçümlü belgeler +
  `CAPTCHA_COZ/THANOS_FIX/analysis_869k/` push (REPO_COLLECTION_AI main) +
  BENCHMARKS.md'ye yeni bölüm push (AI_TOOLS main) → FINALIZE_OK → cron kendi
  kendini siler.

## 9) ON KURAL — cepte taşınacak özet

1. Doğru kapı: keşif = arama/MD, indirme = codeload/raw, izleme = ETag. API'ı asla toplu indirmede kullanma.
2. İnsan kürasyonu (MD listeleri) bedavadır: 969K repo / 13,5 sn.
3. 1000 sonuç tavanı teorik değil, ölçülmüş bir duvar; pencere/fragmentasyonla kırılır.
4. seed=42: aynı prompt = aynı evren = karşılaştırılabilir sonuçlar.
5. Önce duman (--smoke 100), sonra koşu.
6. TEK süreç, 24 worker, mega-regex yok (36×), kesik tarball analize girer.
7. Append-only durum dosyası = kesinti sigortası (0 yeniden indirme kanıtlı).
8. Sayılar araçtan okunur (hardcore_report.json); elle yazılan sayı = hata.
9. Ölçek = IP/token havuzu; süreç çoğaltmak ölçülmüş şekilde GERİ tepiyor.
10. Uzun işi otonomleştir: watchdog + finisher + cron — insan uyur, koşu sürer.

---

*Bu rapor PROMPT_SABLON.md (v1.7.6) ile birlikte okunur: prompt "nasıl
koşturulur", bu rapor "neden bu şekilde koşturulur" sorusunun ölçüm
cevabıdır. Güncel kanıt bölümü BENCHMARKS.md'de her koşudan sonra büyür.*
