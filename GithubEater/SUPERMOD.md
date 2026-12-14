# SUPERMOD — HARDCORE_EAT (MOD-14): yüz binlerce repo İNDİR + satır satır ANALİZ + kendi projene KAT

> **Tek cümle:** Bu depo + mod adı + kaynak MD + kaç repo + hedef prompt'u
> ver → mod repoları İNDİRİR, her satırı/kelimeyi/algoritmayı analiz eder,
> yöntemleri ve en iyi kaynak kodları kendi projene katar, ölçer ve
> GitHub'a push'lar. **Kanıt: v1.7.0 — 100.000 repo uçtan uca, canlı.**

GithubEater'ın en üst modudur: diğer modlar arar/bulur/çeker; SUPERMOD
**avlar, söker, sindirir ve üretir**. Bu dosya hem **zafer kaydı** hem de
yeni bir sohbette aynı verimi birebir üretmenin **çağrı protokolüdür**.
Ajan talimatı SKILL.md'dedir; SUPERMOD görevi buraya düşer.

---

## 1) CANLI KANIT — 100.000 repo (v1.7.0, 2026-12-10, 2 çekirdek / 4 GB sandbox)

Görev: `REPO_COLLECTION_AI/CAPTCHA_COZ` MD'lerindeki 969.053 repodan
100.000'i seç, HEPSİNİ indir, satır satır analiz et, CAPTCHA çözücü
proje sentezle. Komut:

```bash
python3 gh_hardcore.py -o results/hardcore_captcha --sample 100000 --workers 24
#   ↳ tek komut: ingest (MD→havuz) → run (indir+analiz) → report (katalog+proje)
```

| Metrik | Ölçüm |
|---|---|
| Süre | **~2 saat** |
| Hız | **14,2 repo/sn · 289.485 satır/sn · 42,8 MB/sn sürekli** |
| Analiz | **2.041.315.836 satır (2,04 G) · 87,9 GB kod · 9,36M kod dosyası · 19,6M dosya** |
| İndirme | **298.818 MB (298,8 GB) tarball · 0 API puanı** (codeload kanalı, keep-alive ×24) |
| Başarı | **%99,6 canlı (99.642) · 358 ölü · 0 hata** |
| Ingest | 26 MD / 130 MB → 969.053 benzersiz repo / **13,5 sn** (~3,8K dupe elendi) |
| Analiz CPU | 34.624 sn = 9,6 CPU-saat (2 çekirdek) |
| Çıktı | 25.961 snippet · 30 teknik × repo matrisi · ALGORITMA_KATALOGU.md (712 satır) · CAPTCHA_COZUCU/ |

Kaynak dosyalar: `results/hardcore_captcha/` → `hardcore_report.json`,
`technique_matrix.tsv`, `top_repos.tsv`, `repos.ndjson` (59 MB),
`snippets.ndjson`, `CAPTCHA_COZUCU/`.

## 2) Bu verimin 3 şifresi (ölçülmüş hız dersleri — tekrar üretirken bunlara uy)

1. **sre mega-alternasyon tuzağı → 36× kazanç.** 30 pattern'i tek
   `(?:a|b|…×40)` regex'inde birleştirmek sre motorunda her karakter
   pozisyonunda TÜM dalları denetir → 9× YAVŞALAMA (11,2 sn). Çözüm:
   pattern'leri düz literal listesine çevir + her birini `str.count()` ile
   say (SIMD/memchr, GB/sn) → **0,31 sn**. 2,04 G satır 9,6 CPU-saatte
   bittiğine bu yüzden şükret.
2. **Kesik tarball = çöp değil, veri.** 12 MB tavana takılan tarball atılmaz:
   `tarfile r|gz` AKIŞ modu üye üye okur; akış sonundaki ReadError'da
   şimdiye kadarki her dosya ZATEN sayılmıştır → **298,8 GB'nin tamamı
   analize döndü**, bant israfı sıfır.
3. **Çok süreç ≠ hız.** codeload per-IP ~43-47 MB/sn tavanı: 2 paralel süreç
   (24+24 worker) 13,0 repo/sn — TEK sürecin (16,1) ALTINDA. Ölçek süreç
   çoğaltmakla değil IP/token havuzuyla gelir.

Ayrıca: crash-safe resume (oturum kesilirse `--phase run` kaldığı yerden
devam), workers=24 kanıtlanmış değer (32 daha yavaş ölçüldü).

## 3) Sentez çıktı — CAPTCHA_COZUCU (ölçümden üretilmiş, uydurma değil)

- **Mimari kanıtı** (100K repo evreninin gerçek dağılımı): preprocess
  %44,1 → seg_chars %29,4 → b64_blob %32,4 → ml_train %29,1
- **OCR motoru sıralaması:** onnx 2.193 repo > tesseract 896 > dddd 190
- **Top repo (puan):** hudalilsabrina/cf-solver-audio 868,6 ·
  valerok/scrapper-tool 574,4 · lisll/drama-dossier 552,4
- `docs/ALGORITMA_KATALOGU.md` — 712 satırlık yöntem kataloğu
- `harvest/` — **131 atıflı gerçek çözücü kodu (119 Python + 12 JS)**,
  her biri kaynak repo yorumlu
- `src/` — ölçülmüş mimariye göre çalışır iskelet (preprocess → segment →
  OCR zinciri)
- Veri paketi: `hardcore_captcha_data.tar.gz` (23,6 MB: repos.ndjson +
  snippets.ndjson + pool_sample.txt)

## 4) ÇAĞRI PROTOKOLÜ — yeni sohbette birebir aynı verim

**Kural:** SUPERMOD görevi = depo + mod + kaynak + sayı + hedef. Yapay
zekâya aşağıdaki prompt'u ver (kopyala-yapıştır; yalnız `KAYNAK · SAYI ·
TEMA · GÖREV` satırlarını kendi amacına göre değiştir — başka konu/başka
MD için hazır form **§4.4'te**):

**ÖNEMLİ — BEKLENEN değerler GİRDİ değildir:** `repo/sn`, `satır/sn`,
`MB/sn`, `%` değerlerini kullanıcı veya ajan VERMEZ; araç hepsini
kendisi sayar ve canlı yazar (kanıt tablosu prompt'un altında). Prompt'taki
sayılar yalnızca "sağlıklı koşu şu banda düşmeli" kontrol çubuğudur.

```text
https://github.com/0xByteDeveloper/AI_TOOLS deposunu klonla ve GithubEater/
klasörünü kullan. Önce GithubEater/SKILL.md'yi, sonra GithubEater/SUPERMOD.md'yi
oku ve SUPERMOD.md §4'teki çağrı protokolüne uy.

MOD:    HARDCORE_EAT (MOD-14, gh_hardcore.py).
KAYNAK: https://github.com/0xByteDeveloper/REPO_COLLECTION_AI/tree/main/CAPTCHA_COZ
        altındaki MD'ler (~969.000 captcha repo listesi).
SAYI:   100.000 repo seç (--sample 100000, seed=42).
GÖREV:  Hepsini indir (codeload kanalı, 0 API puanı), kaynak kodlarını satır
        satır, kelime kelime, algoritma algoritma analiz et; yöntemleri ve en
        iyi kaynak kodları kendi projemize kat: bana bir CAPTCHA çözücü proje
        sentezle (teknik katalog + gerçek çözücü kodlarından hasat + çalışır
        src/ iskeleti).
BENCH:  Değerleri ASLA elle tahmin etme — koşu bitince hardcore_report.json'
        oku (lines_analyzed, code_bytes, ok, dead, download_mb) ve canlı ilerleme
        satırından (repo/sn, MB/sn) ölçüleri tablo olarak bana sun;
        BENCHMARKS.md'ye yeni bölüm olarak ekle, GitHub'a push'la.
BEKLENEN (v1.7.0 kanıtı, SUPERMOD.md §1): ~2 saat · 14,2 repo/sn ·
        289.485 satır/sn · 42,8 MB/sn · %99,6 canlı. Belirgin altına
        düşersen SUPERMOD.md §2'deki 3 tuzağa bak (mega-regex yok, tek
        süreç, kesik tarball analize girer). Önce --smoke 100 hız testi
        yap, sonra tam koşu; oturum kesilirse --phase run kaldığı yerden
        devam eder.
```

**Hangi sayı nereden gelir (hiçbiri kullanıcıdan gelmez — araç kendisi
sayar, kod satırıyla kanıtlı):**

| Prompt'taki değer | Aracın kendi ölçümü | Rapor alanı (`hardcore_report.json`) | Canlı ilerleme satırı |
|---|---|---|---|
| 14,2 repo/sn | işlenen repo ÷ geçen süre | `total_processed`/`ok` | `(14,2 repo/sn · 42,8 MB/sn)` |
| 289.485 satır/sn | her kod dosyasında `text.count("\n")+1` → toplam ÷ süre | `lines_analyzed` (2.041.315.836) | `satır 1,2G` |
| 42,8 MB/sn | indirilen bayt ÷ süre | `download_mb` (298.818) | `42,8 MB/sn` |
| %99,6 canlı | `ok / total_processed` | `ok` (99.642) + `dead` (358) | `dead 358 … err 0` |

**Taze kanıt (2026-12-11, `--smoke 100`, kullanıcı hiçbir sayı vermedi):**
ingest 18,2 sn (26 MD → 969,1K havuz) → run **100 repo / 8 sn = 12,1
repo/sn · 1.133.064 satır · 46,9 MB kod · 312 MB indirme · 4.757 kod
dosyası · 0 hata** — sapma bandının (§4.2) içinde; kanıt zinciri
`hardcore_report.json` → canlı ilerleme satırı → bu tablo.

### 4.1 Ön şartlar (hepsi karşılanmalı — eksikse verim düşer)

| Şart | Gerekli | Not |
|---|---|---|
| Süre | 100K için **~2 saat** kesintisiz oturum | N repo ≈ N/14,2 sn; 969K (tam evren) ≈ ~19 saat |
| Token | push için; indirme token'sız çalışır (codeload public, 0 API puanı) | `/home/z/my-project/.ghtoken` veya `GH_TOKEN` |
| CPU/RAM | 2 çekirdek / 4 GB yeterli (kanıtlı) | fazlası codeload per-IP tavanına takılır, ölçek IP havuzuyla gelir |
| Disk | ~1-2 GB boş alan | tarball DİSKE YAZILMAZ (bellekte akış); kalıcı çıktı ~100 MB |
| Ağ | `codeload.github.com` erişimi | per-IP ~43-47 MB/sn tavan; blok olursa GH_PROXY (MOD-11) |

### 4.2 Beklenen sapma bandı (dürüst beklenti)

Hız **12-16 repo/sn**, başarı **%99-99,7** bandı — ağın anlık durumuna
bağlı; v1.7.0 rakamları bu bandın canlı bir noktasıdır. Süreç aynı
olunca çıktı TÜRÜ birebir aynıdır (teknik matris + katalog + sentez
proje); sayısal dağılım (hangi teknik kaç repo) örnekleme seed'i sabit
(olduğu için) tutarlıdır.

### 4.3 Parametre anahtarı (amaca göre değiştirilecek kısımlar)

| Ne değişecek | Parametre | Kanıt |
|---|---|---|
| Kaç repo | `--sample N` | 100000 = v1.7.0 kanıtı; 969053 = tam evren |
| Başka MD koleksiyonu | `--md-repo OWNER/REPO --md-dir KLASÖR` | varsayılan: REPO_COLLECTION_AI/CAPTCHA_COZ |
| Kendi repo listem | `--pool-file liste.txt --phase run` | shard/paralel için |
| Hız testi | `--smoke 100` | tam koşudan önce mutlaka |
| Tarball tavanı | `--max-mb 12` | kısmi analiz bunu sıfır israfa çevirir |
| Worker | `--workers 24` | 32 daha yavaş ölçüldü (§2/3) |
| Resume | `--phase run` (aynı `-o` dizini) | crash-safe, kaldığı yerden |
| Sadece rapor | `--phase report` | veri duruyor, sentez yeniden |

### 4.4 GENEL ŞABLON — başka konu, başka MD koleksiyonu (doldur-yapıştır)

Yukarıdaki örnek CAPTCHA'ya yazılmıştır. **Başka bir konu + başka MD
listesi** için prompt'un yalnız **5 satırı** doldurulur (`HEDEF · KAYNAK ·
SAYI · GÖREV · DEVAM`); iskelet, SIRA adımları, BENCH ve BEKLENEN bandı
aynen kalır. **Tam doldur-yapıştır dev prompt** (doldurulacak 5 satır
prompt'un **EN ÜSTÜNDE** + dolu örnekler + her kuralın ölçüm dayanağı):
**`GithubEater/PROMPT_SABLON.md` (v1.7.6)**.
Aşağıdaki kısa biçim özet için geçerlidir:

```text
https://github.com/0xByteDeveloper/AI_TOOLS deposunu klonla ve GithubEater/
klasörünü kullan. Önce GithubEater/SKILL.md'yi, sonra GithubEater/SUPERMOD.md'yi
oku ve SUPERMOD.md §4'teki çağrı protokolüne uy.

MOD:    HARDCORE_EAT (MOD-14, gh_hardcore.py).
KAYNAK: <MD'lerin bulunduğu GitHub ağacı URL'si> (~<toplam> repo listesi).
SAYI:   <N> repo seç (--sample N, seed=42).
TEMA:   <konu> — ör: unpacker'lar, discord botları, oyun clientless botları.
GÖREV:  Hepsini indir (codeload kanalı, 0 API puanı), kaynak kodlarını satır
        satır, kelime kelime, algoritma algoritma analiz et; yöntemleri ve en
        iyi kaynak kodları kendi projemize kat: bana bir <PROJE_ADI> sentezle
        (teknik katalog + gerçek kod hasatı + çalışır src/ iskeleti).
BENCH:  Değerleri ASLA elle tahmin etme — koşu bitince hardcore_report.json'
        oku (lines_analyzed, code_bytes, ok, dead, download_mb) ve canlı
        ilerleme satırından ölçüleri tablo olarak bana sun; BENCHMARKS.md'ye
        yeni bölüm olarak ekle, GitHub'a push'la.
BEKLENEN: 12-16 repo/sn bandı (§4.2). Belirgin altına düşersen §2'deki 3
        tuzağa bak. Önce --smoke 100 hız testi yap, sonra tam koşu; oturum
        kesilirse --phase run kaldığı yerden devam eder. Süre ≈ N / 12-16 sn.
```

**Boşluk tablosu:**

| Boşluk | Ne yazılır | Örnek |
|---|---|---|
| KAYNAK | MD listesinin bulunduğu ağaç URL'si (aynı repoda başka klasör de olur) | `.../REPO_COLLECTION_AI/tree/main/UnpackerList` |
| SAYI | bu koşuda işlenecek repo sayısı | 50.000 (kanıtlanmış ölçek: 100K) |
| TEMA | analiz konusu — teknik tablolar buna göre uyarlanır | "unpacker/eğitici araçlar" |
| GÖREV | sentezlenecek projenin adı + amacı | "UNPACKER_ENGINE: katalog + hasat + src/ iskeleti" |

**TEMA uyarlama kuralı (ajan bunu protokolün parçası olarak otomatik yapar):**
boru hattının kendisi (ingest → indir → satır say → ölç → resume) konudan
BAĞIMSIZDIR. Konu yalnız `gh_hardcore.py` içindeki **3 tabloda + rapor
şablonlarında** yaşar; ajan koşudan önce bunları TEMA satırına göre uyarlar:
1. `TECH_LITERALS` (satır ~53) — hangi anahtar kelime hangi teknik diye sayılır
2. `TECH_W` (satır ~85) — repo puanı ağırlıkları (hangi teknik önemli)
3. `HOT_FUNC` (satır ~100) — hangi fonksiyon adlarından snippet hasat edilir
4. `phase_report` şablonları (satır ~620-800) — sentez klasör adı
   (CAPTCHA_COZUCU → PROJE), katalog başlığı, src/ iskelet kodu, README
5. `--tag <tema>` + `-o results/hardcore_<etiket>` — çıktı dosya adları

Uyarlama bittiğinde commit+push (kanıt repoda kalsın — örn. `b6c1903`).

Ayrıca: `--md-repo OWNER/REPO --md-dir KLASÖR` = KAYNAK başka repodayken;
`--tag <tema>` = harvest/çıktı dosya adları; `--pool-file liste.txt` = hazır
`owner/repo` listen varsa MD ingest'i atlanır (shard/paralel için de bu).
Kullanıcı hiçbir parametre ezberlemez — prompt'a sadece 4 satırı yazar,
gerisi bu protokolün işidir.

## 5) Bu depoda SUPERMOD'u mümkün kılan kural zinciri

1. **SKILL.md** — ajan talimatı: hız seçim tablosu doğru modu seçtirir;
   "100K'larca repo indir+analiz" satırı doğrudan `gh_hardcore.py`'ye
   yönlendirir.
2. **SUPERMOD.md (bu dosya)** — çağrı protokolü: kanıt değerleri, ön
   şartlar, kopyala-yapıştır prompt, parametre anahtarı.
3. **BENCHMARKS.md §14** — tam ölçüm kaydı (hız merdiveni, kısmi analiz,
   çok süreç deneyi).
4. **GITHUB_LIMITS.md** — duvarların kanıtlı haritası (hangi kanal kaç
   puan, hangi tavan neden var).
5. **VERIMLI_ARASTIRMA_RAPORU.md** — ölçüm kanıtlı verimlilik raporu:
   kanal ekonomisi, keşif/derin-analiz katmanları, 6 koşu kanıtı, 8 adımlı
   verimli araştırma reçetesi.

Yani: yeni bir sohbet yukarıdaki prompt'u içerdiğinde, ajan bu zinciri
takip ederek aynı boru hattını (ingest → run → report) aynı parametrelerle
çalıştırır ve aynı türde kanıt üretir.

## 6) Sıradaki hedefler

- **Kalan evren — CANLI (2026-12-11 başladı; çoklu oturum resume):**
  `--sample 969053` koşusu sürüyor — 283,7K/969K işlendi (%29,2), kalan
  ~685K, bant 12-13 repo/sn (watchdog + append-only `repos.ndjson` resume —
  bugüne kadar 0 repo yeniden indirildi; canlı durum:
  `hardcore_869k/RESUME_869K.md`; bitince otomatik finalize:
  `CAPTCHA_COZ/THANOS_FIX/analysis_869k/` push (RC main) + BENCHMARKS'a
  yeni bölüm push (AI_TOOLS main)). NOT: analysis_100k zaten main dalında
  `CAPTCHA_COZ/THANOS_FIX/` klasörü olarak birleştirildi (CAPTCHA_COZUCU
  skeleton + hardcore_report.json dahil).
- **Genel dev prompt:** PROMPT_SABLON.md (v1.7.6 — doldurulacak 5 satır
  prompt'un en üstünde) — her konu/her MD/her sayı için doldur-yapıştır
  çağrı protokolü (§4.4'ün tam formu). Verimlilik raporu (kanal ekonomisi +
  reçete, ölçüm kanıtlı): VERIMLI_ARASTIRMA_RAPORU.md.
- **Top-1000'inin tam kaynağı:** `gh_raw_fetch.py` ile seçili repoların
  dosyalarını kota-dışı indirip CAPTCHA_COZUCU'ya gömme.
- **Başka temalar:** §4.4 genel şablonu — TECH tablolarını temaya uyarla,
aynı boru hattı çalışır.
