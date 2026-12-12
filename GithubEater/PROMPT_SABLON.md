# PROMPT_SABLON — HARDCORE_EAT Genel Dev Prompt (v1.7.4)

> **Ne işe yarar:** Aşağıdaki şablonu doldurup YENİ bir sohbeye yapıştır →
> ajan, 100.000-repo CAPTCHA koşusunun (v1.7.0, SUPERMOD §1) **birebir
> aynısını** SENİN konunda, SENIN MD koleksiyonunla, SENIN sayında koşturur:
> indir (0 API puanı) → satır satır analiz → teknik katalog → gerçek kod
> hasadı → çalışır src/ iskeleti → BENCHMARKS.md → GitHub'a push.
>
> **Tek kural:** Yalnız **5 kutu** doldurulur. DEV PROMPT gövdesi
> değiştirilmez — gövde, ölçülmüş hız derslerinin (SUPERMOD §2) kendisidir;
> "geliştirmek için satır eklemek" gerekmez, oradaki satırların her biri
> canlı koşuyla kanıtlanmıştır (dayanak tablosu §5'te).

## 1) DOLDURULACAK 5 KUTU

| # | Kutu | Ne yazılır | Örnek |
|---|---|---|---|
| 1 | KAYNAK | MD repo listelerinin bulunduğu GitHub yeri: `owner/repo` + klasör | `kullanici/repo_listeleri` + `unpacker_md/` |
| 2 | TEMA | Konu + anahtar teknolojiler (pattern tabloları buradan türetilir) | `unpacker'lar — UPX, mprotect hook, opcode tabloları` |
| 3 | PROJE | Sentezlenecek çıktı projesinin adı | `UNPACKER_LAB` |
| 4 | SAYI | Taranacak repo sayısı | `100000` |
| 5 | DURUM | Sıfırdan mı; önceki koşu var mı (resume) | `sıfırdan` / `100K'sı yapıldı, kalanları indir` |

Kutu notları:

- MD'ler **repo-link listesi** formatında olmalı (`github.com/owner/repo`
  bağlantıları; ingest çıkarır, dedupe eder — CAPTCHA örneğinde ~3,8K dupe elendi).
- Hazır `owner/repo` listen varsa KAYNAK yerine `--pool-file liste.txt`
  (ingest atlanır; shard/paralel koşuların da kapısı budur).
- BENCH çıktısı varsayılan `AI_TOOLS/BENCHMARKS.md`'dir; farklı bir depoya
  istiyorsan 5) adımındaki hedefi yaz.

## 2) DEV PROMPT (kutuları yerleştir → yeni sohbeye olduğu gibi yapıştır)

```text
https://github.com/0xByteDeveloper/AI_TOOLS deposunu klonla ve GithubEater/
klasörünü kullan. Önce GithubEater/SKILL.md'yi, sonra GithubEater/SUPERMOD.md'yi
oku; SUPERMOD §4 (çağrı protokolü), §4.4 + GithubEater/PROMPT_SABLON.md (bu
şablonun kayıtlı hali) ve §2 (ölçülmüş hız tuzakları) kurallarına uy.

MOD:     HARDCORE_EAT (MOD-14, gh_hardcore.py).
KAYNAK:  <owner/repo>/<klasör> altındaki MD'ler (~<tahmin> repo listesi);
         parametre: --md-repo <owner/repo> --md-dir <klasör>.
         (Hazır owner/repo listen varsa: --pool-file liste.txt — ingest atlanır.)
TEMA:    <konu + anahtar teknolojiler>.
PROJE:   <PROJE_ADI>.
SAYI:    <N> repo seç (--sample <N>; seed=42 SABİT — örnekleme deterministik).
DURUM:   <sıfırdan / "X repo yapıldı, kalanları indir" — aynı -o dizini>.

GÖREV:   Hepsini indir (codeload kanalı, 0 API puanı, disk yazmadan akışta
         analiz), kaynak kodlarını satır satır, kelime kelime, algoritma
         algoritma analiz et; yöntemleri ve en iyi kaynak kodları kendi
         projeme kat: bana <PROJE_ADI> sentezle — teknik katalog + gerçek
         kod hasadı (her parça kaynak repo atıflı) + çalışır src/ iskeleti.
         Mimari ve sıralamalar ÖLÇÜMDEN gelsin (hangi teknik kaç repo'da
         geçiyor), elle/uydurma sayı yazma.

SIRA (birebir bu adımlarla çalış):
 1) UYARLAMA — koşudan önce gh_hardcore.py'yi TEMA'ya uyarla:
    • TECH_LITERALS (~satır 53): temanın teknikleri → DÜZ literal kelime
      listeleri; MEGA-REGEX YASAK (ölçüm: 11,2 sn → 0,31 sn = 36×, §2/1).
    • TECH_W (~satır 85): teknik ağırlıkları temaya göre ayarla.
    • HOT_FUNC (~satır 100): snippet hasat regex'ini temanın fiillerine yaz
      (captcha|solve|ocr|… kalıbı yerine unpack|detour|hook|… gibi).
    • phase_report şablonları (~satır 620-800): proje klasör adı, katalog
      başlığı, src/ iskelet kodu, README → TEMA/PROJE ile üret.
    • --tag <tema-etiketi> ve -o results/hardcore_<etiket>.
    Uyarlamayı commit'le ve push'la — kanıt repoda kalsın.
 2) DUMAN — önce --smoke 100 hız testi: 12-16 repo/sn bandına düşmeli (§4.2).
    TEK süreç, --workers 24 (32 daha yavaş ölçüldü); 2+ paralel süreç YASAK
    (codeload per-IP tavanı, §2/3).
 3) KOŞU — --phase run, AYNI -o dizini: kesilirse kaldığı yerden devam eder
    (repos.ndjson append-only; 0 repo yeniden indirilir). Süre ≈ N/12-16 sn;
    oturum ömrünü aşarsa nohup + watchdog kalıbı (scripts/watchdog_*.sh) ve
    RESUME_*.MD durum dosyası yaz (869K koşusunun kanıtlı kalıbı).
 4) RAPOR — --phase report: technique_matrix.tsv · top_repos.tsv ·
    hardcore_report.json · <PROJE_ADI>/ sentez klasörü.
 5) BENCH — sayıları ASLA elle yazma; hardcore_report.json'dan oku
    (lines_analyzed, code_bytes, ok, dead, download_mb) → BENCHMARKS.md'ye
    YENİ bölüm → GitHub'a push'la.

BEKLENEN (kontrol şeridi — GİRDİ DEĞİL): 12-16 repo/sn · %99+ canlı ·
0 API puanı · 0 hata. Bandın belirgin altına düşersen SUPERMOD §2'deki
3 tuzağa bak (mega-regex, süreç çoğaltma, tarball israfı). Prompt'a hız
sayısı EKLEME — aracın kendi ölçümü canlı ilerleme satırında yazılır.
```

## 3) DOLU ÖRNEK A — başka konu (genellik kanıtı)

5 kutu şöyle doldurulur; gövde aynen kalır:

```text
KAYNAK:  kendi MD koleksiyonun — örn. UnpackerList MD'leri (~70,9K repo):
         --md-repo 0xByteDeveloper/REPO_COLLECTION_AI --md-dir <klasörün>
TEMA:    unpacker'lar — UPX, mprotect/VirtualProtect hook, opcode tabloları,
         IAT rebuild.
PROJE:   UNPACKER_LAB
SAYI:    70000
DURUM:   sıfırdan
```

Ajana yansıyan değişiklik yalnız bunlardır: TECH tabloları unpacker
literallerine uyarlanır (upx / mprotect / virtualprotect / detour / iat /
opcode …), snippet regex'i `unpack|detour|hook|iat|rebuild` gibi fiillerle
yazılır, sentez klasörü `UNPACKER_LAB/` olur, `--tag unpacker` verilir.
Boru hattının kendisi (ingest → indir → satır say → ölç → resume) aynıdır.

## 4) DOLU ÖRNEK B — CAPTCHA 100K (birebir eşdeğerlik kanıtı)

Kutuları CAPTCHA değerleriyle doldur:

```text
KAYNAK:  --md-repo 0xByteDeveloper/REPO_COLLECTION_AI --md-dir CAPTCHA_COZ
         (~969.000 captcha repo listesi).
TEMA:    captcha çözücüler — preprocess, segmentasyon, OCR, stealth.
PROJE:   CAPTCHA_COZUCU
SAYI:    100000
DURUM:   sıfırdan
```

Sonuç, SUPERMOD §4'teki orijinal v1.7.0 prompt'unun ta kendisidir — aynı
boru hattı, aynı BENCH ve BEKLENEN kuralları. Yani bu şablon CAPTCHA
koşusunu da geri üretir; genelliği kanıtlıdır.

## 5) GÖVDEDEKİ HER KURALIN ÖLÇÜM DAYANAĞI

| Gövde kuralı | Kanıt (nereden geliyor) |
|---|---|
| DÜZ literal listeler, mega-regex yasak | 40 dallı tek regex: 11,2 sn → literal+`str.count`: 0,31 sn = **36×** (SUPERMOD §2/1) |
| TEK süreç, `--workers 24` | 24 worker: 16,1 repo/sn; 32 daha yavaş; 2 paralel süreç: 13,0 — per-IP tavan (§2/3) |
| `--max-mb 12` + kısmi analiz | tavana takılan tarball'lar atılmaz: 298,8 GB'nin TAMAMI analize döndü (§2/2) |
| `--phase run` resume, aynı `-o` | 869K koşusu: sandbox dönüşümleri sonrası **0 repo** yeniden indirildi (repos.ndjson append-only) |
| Önce `--smoke 100` | v1.7.0 akışı: duman → tam koşu; taze kanıt 12,1 repo/sn (SUPERMOD §4) |
| 12-16 repo/sn bandı, %99+ | SUPERMOD §4.2 sapma bandı + 100K canlı noktası: 14,2 / %99,6 |
| BEKLENEN = GİRDİ DEĞİL | SUPERMOD v1.7.2 kanıt zinciri: kod sayacı → `hardcore_report.json` alanı → canlı ilerleme satırı |
| Uyarlamayı commit+push | 869K koşusunda canlı yakalanan package.json hatası `b6c1903` olarak repoya girdi — koşu kaynaklı düzeltme disiplini |
| Watchdog + RESUME kalıbı | 869K koşusunun ölçekli kanıtı: watchdog resume + finisher otonom push (hardcore_869k/) |

## 6) SINIRLAR VE GERÇEKÇİ BEKLENTİLER

- 100K ≈ **~2 saat**, 969K (tam evren) ≈ **~19 saat** (2 çekirdek/4 GB
  sandbox'ta). N repo ≈ N / 12-16 saniye.
- Uzun koşularda oturum kesilir: sorun değil — resume 0 kayıpla devam eder;
  betik kalıbı `scripts/watchdog_869k.sh` + `finisher_869k.sh`'te durur.
- Ölçek darboğazı CPU değil codeload per-IP (~43-47 MB/sn) tavanıdır:
  büyütmek için IP/token havuzu, süreç çoğaltmak değil.
- Bu şablon SUPERMOD §4.4'ün tam (doldur-yapıştır) halidir; kısa biçim ve
  parametre anahtarı SUPERMOD §4-§4.4'te kalır.
