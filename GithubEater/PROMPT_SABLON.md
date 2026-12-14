# PROMPT_SABLON — HARDCORE_EAT Genel Dev Prompt (v1.7.6)

> **Ne işe yarar:** Aşağıdaki şablonu YENİ bir sohbete yapıştır → ajan 100.000-repo
> CAPTCHA koşusunun (v1.7.0) **birebir aynısını** SENİN konunda, SENİN MD
> koleksiyonunla, SENİN sayında koşturur: indir (0 API puanı) → satır satır
> analiz → teknik katalog → gerçek kod hasadı → çalışır src/ iskeleti →
> BENCHMARKS.md → GitHub'a push.
>
> **v1.7.6 değişikliği:** Doldurulacak satırlar prompt'un **EN ÜSTÜNE** taşındı
> (BÖLÜM 1). Gövde (BÖLÜM 2) hiç değiştirilmez. Kullanıcı yalnız 3 şey söyleyen
> olur — proje linki, MD linki, repo sayısı (+isteğe bağlı görev cümlesi);
> gerisini bu şablon taşır.
>
> **Genellik 6 kez kanıtlandı:** ① CAPTCHA 100K (BENCHMARKS §14 — 14,2 repo/sn,
> 2,04G satır, %99,6 canlı) ② UNPACKER_LAB 30K (§15) ③ VM_DETEKT 1,7K (§16)
> ④ FIRSTSCAN 24,4K (§17) ⑤ DEV_PLUS 43,8K (§18) ⑥ MULTICLINT_GUARD 187,7K
> tam evren (§19 — 2,1G satır, 363,5 GB indirme, 0 API puanı). UYARLAMA adımı
> her koşuda birebir izlendi: `855af5d`, `00b8df0`, `ae5ba3b`, `c0bd767`, `7480b94`.
>
> **Tek kural:** Sadece **5 satır** değişir (en üstte). Gövde değiştirilmez —
> gövde, ölçülmüş hız derslerinin (SUPERMOD §2) kendisidir.

## 1) DEV PROMPT — BÖLÜM 1'i doldur, TAMAMINI yeni sohbete yapıştır

```text
════════════════════════════════════════════════════════════════════
 BÖLÜM 1 — DOLDUR: sadece bu 5 satırı değiştir, gerisi sabit
════════════════════════════════════════════════════════════════════
HEDEF:  <sentez projenin yazılacağı yer — repo/klasör; yoksa oluştur,
        varsa güncelle>.
KAYNAK: <repo listelerinin (MD) linki>; parametre: --md-repo <owner/repo>
        --md-dir <klasör> (hazır owner/repo listen varsa: --pool-file liste.txt).
SAYI:   <N> repo seç (--sample <N>; seed=42 SABİT — deterministik örnekleme).
GÖREV:  <isteğe bağlı kendi cümlen; boşsa varsayılan: teknik katalog +
        gerçek kod hasadı (atıflı) + çalışır src/ iskeleti sentezle>.
DEVAM:  <önceki koşu varsa: "X repo yapıldı, kalanları indir" — aynı -o dizini;
        ilk koşuysa boş bırak>.

════════════════════════════════════════════════════════════════════
 BÖLÜM 2 — SABİT GÖVDE: buradan aşağıyı hiç değiştirme
 (yukarıdaki 5 değer bu gövde içinde otomatik kullanılır)
════════════════════════════════════════════════════════════════════
https://github.com/0xByteDeveloper/AI_TOOLS deposunu klonla ve GithubEater/
klasörünü kullan. Önce GithubEater/SKILL.md'yi, sonra GithubEater/SUPERMOD.md'yi
oku; SUPERMOD §4 (çağrı protokolü), §4.4 + GithubEater/PROMPT_SABLON.md (bu
şablonun kayıtlı hali) ve §2 (ölçülmüş hız tuzakları) kurallarına uy.

MOD:     HARDCORE_EAT (MOD-14, gh_hardcore.py).

GÖVDE: Hepsini indir (codeload kanalı, 0 API puanı, disk yazmadan akışta
analiz), kaynak kodlarını satır satır, kelime kelime, algoritma algoritma
analiz et; yöntemleri ve en iyi kaynak kodları kendi projeme kat: bana
HEDEF'te bir proje sentezle. Mimari ve sıralamalar ÖLÇÜMDEN gelsin (hangi
teknik kaç repo'da geçiyor), elle/uydurma sayı yazma.

SIRA (birebir bu adımlarla çalış):
 1) UYARLAMA — TEMA'yı GÖREV cümlenden + KAYNAK'taki MD içeriğinden türet;
    koşudan önce gh_hardcore.py'yi temaya uyarla:
    • TECH_LITERALS (~satır 53): temanın teknikleri → DÜZ literal kelime
      listeleri; MEGA-REGEX YASAK (ölçüm: 11,2 sn → 0,31 sn = 36×, §2/1).
    • TECH_W (~satır 85): teknik ağırlıkları temaya göre ayarla.
    • HOT_FUNC (~satır 100): snippet hasat regex'ini temanın fiillerine yaz
      (ör: unpack|detour|hook|iat|rebuild — UNPACKER_LAB kanıtı, 855af5d).
    • phase_report şablonları (~satır 620-800): sentez klasör adı, katalog
      başlığı, src/ iskelet kodu, README → tema/HEDEF ile üret.
    • --tag <tema-etiketi> ve -o results/hardcore_<etiket>.
    Uyarlamayı commit'le ve push'la — kanıt repoda kalsın.
 2) DUMAN — önce --smoke 100 hız testi: 12-16 repo/sn bandına düşmeli (§4.2).
    TEK süreç, --workers 24 (32 daha yavaş ölçüldü); 2+ paralel süreç YASAK
    (codeload per-IP tavanı ~43-47 MB/sn, §2/3).
 3) KOŞU — --phase run: N repoyu TEK TEK indir ve her satırı say (teknik
    sayıları, satır sayıları, en iyi atıflı kod parçaları). AYNI -o dizini:
    kesilirse kaldığı yerden devam (repos.ndjson append-only; 0 repo yeniden
    indirilir); DEVAM doluysa önceki koşunun -o dizininden sürdür, boşsa
    BÖLÜM 1'deki değerlerle taze -o diziniyle başla. Süre ≈ N/12-16 sn;
    oturum ömrünü aşarsa nohup + watchdog kalıbı (scripts/watchdog_*.sh) +
    RESUME_*.MD durum dosyası.
 4) RAPOR — --phase report: technique_matrix.tsv · top_repos.tsv ·
    hardcore_report.json · sentez projesi → HEDEF'e yaz/aktar.
 5) BENCH — sayıları ASLA elle yazma; hardcore_report.json'dan oku
    (lines_analyzed, code_bytes, ok, dead, download_mb) → BENCHMARKS.md'ye
    YENİ bölüm → GitHub'a push'la.

BEKLENEN (kontrol şeridi — GİRDİ DEĞİL): 12-16 repo/sn · %99+ canlı ·
0 API puanı · 0 hata. Bandın belirgin altına düşersen SUPERMOD §2'deki
3 tuzağa bak (mega-regex, süreç çoğaltma, tarball israfı). Prompt'a hız
sayısı EKLEME — aracın kendi ölçümü canlı ilerleme satırında yazılır.
```

## 2) KUTU ANAHTARI (BÖLÜM 1'in 5 satırı)

| # | Kutu | Ne yazılır | Örnek |
|---|---|---|---|
| 1 | HEDEF | sentez projenin yazılacağı yer (repo/klasör; yoksa oluşturulur, varsa güncellenir) | `github.com/kullanici/RAT_LAB` |
| 2 | KAYNAK | repo listelerinin (MD) linki — `owner/repo` + klasör ya da ağaç URL'si | `0xByteDeveloper/REPO_COLLECTION_AI` + `CAPTCHA_COZ` |
| 3 | SAYI | taranacak repo sayısı | `100000` |
| 4 | GÖREV | **isteğe bağlı** kendi cümlen — ne sentezlensin (boşsa varsayılan: katalog + hasat + src/ iskeleti) | `bana anti-detect istemci sentezle` |
| 5 | DEVAM | yalnız önceki koşu varsa: "X repo yapıldı, kalanları indir" (aynı `-o`) | `27.000 repo yapıldı, kalanları indir` |

Kutu notları:

- TEMA'yı (pattern tablolarını) ajan GÖREV cümlenden + MD içeriğinden kendisi
  türetir — ayrıca yazmana gerek yok; istersen HEDEF/KAYNAK satırlarında ima et.
- MD'ler **repo-link listesi** formatında olmalı (`github.com/owner/repo`
  bağlantıları; ingest çıkarıp dedupe eder). Kök dizindeki README de olur:
  `--md-dir ""` (test edildi: 13 MD listelendi).
- Hazır `owner/repo` listen varsa KAYNAK yerine `--pool-file liste.txt`
  (ingest atlanır; shard/paralel koşunun kapısı da budur).
- DEVAM doluysa ajan aynı `-o` dizininden resume eder — `repos.ndjson`
  append-only olduğundan 0 repo yeniden indirilir (869K koşusunda çok kez
  kanıtlandı).

## 3) DOLU ÖRNEK A — UNPACKER_LAB (CANLI KANIT: BENCHMARKS §15)

BÖLÜM 1:

```text
HEDEF:  UNPACKER_LAB (AI_TOOLS içinde GithubEater/results/hardcore_unpacker/)
KAYNAK: --md-repo 0xByteDeveloper/REPO_COLLECTION_AI --md-dir CAPTCHA_COZ
        (969,1K havuz; unpacker teması bu evren içinden sayılır)
SAYI:   30000 (--sample 30000; seed=42 SABİT)
GÖREV:  (varsayılan — katalog + atıflı hasat + src/ iskeleti)
DEVAM:  (boş — ilk koşu)
```

Sonuç (§15): 30.000 repo · 12,9 repo/sn · 608,1M satır · %99,46 canlı ·
0 err · uyarlama `855af5d` (24 unpacker tekniği düz literal; HOT_FUNC
`unpack|detour|hook|iat|rebuild`). BÖLÜM 2 aynen yapıştırıldı.

## 4) DOLU ÖRNEK B — CAPTCHA 100K (v1.7.0 birebir eşdeğerlik kanıtı)

BÖLÜM 1:

```text
HEDEF:  CAPTCHA_COZUCU
KAYNAK: --md-repo 0xByteDeveloper/REPO_COLLECTION_AI --md-dir CAPTCHA_COZ
SAYI:   100000 (--sample 100000; seed=42 SABİT)
GÖREV:  (varsayılan)
DEVAM:  (boş — ilk koşu)
```

Sonuç (§14): 100.000 repo · 14,2 repo/sn · 2,04G satır · 87,9 GB kod ·
298,8 GB indirme · %99,6 canlı · 0 API puanı. Bu kutular v1.7.0 prompt'unu
birebir üretir.

## 5) DOLU ÖRNEK C — DIŞ DÜNYA MD'si + özel GÖREV (tam prompt: HARDCORE_EAT_PROMPT_ORNEK.md)

Konu: web scraping. KAYNAK depo dışından (awesome listesi, 13 MD, canlı
doğrulandı), GÖREV dolu (varsayılan değil) — şablonun iki serbest kutusunu
birden gösterir. Tam doldurulmuş prompt: `HARDCORE_EAT_PROMPT_ORNEK.md`
(aynı zamanda `download/` klasöründe).

BÖLÜM 1:

```text
HEDEF:  0xByteDeveloper/SCRAPER_FORGE — yeni repo oluştur, sentez projesini
        buraya yaz.
KAYNAK: https://github.com/lorien/awesome-web-scraping (README + 12 dil/araç
        MD listesi) → --md-repo lorien/awesome-web-scraping --md-dir ""
SAYI:   50000 (--sample 50000; seed=42 SABİT)
GÖREV:  Web scraping evrenini haritala: asenkron HTTP istemcileri, HTML/XML
        ayrıştırıcılar, headless tarayıcı (JS-render), proxy/user-agent
        rotasyonu, hız sınırlama/anti-ban desenleri. En yaygın 15 tekniği
        atıflı gerçek kod parçalarıyla katalogla; SCRAPER_FORGE'a çalışan
        bir asenkron scraping çekirdeği sentezle.
DEVAM:  (boş — ilk koşu)
```

## 6) GÖVDEDEKİ HER KURALIN ÖLÇÜM DAYANAĞI

| Gövde kuralı | Kanıt (nereden geliyor) |
|---|---|
| DÜZ literal listeler, mega-regex yasak | 40 dallı tek regex: 11,2 sn → literal+`str.count`: 0,31 sn = **36×** (SUPERMOD §2/1, BENCHMARKS §14.2) |
| TEK süreç, `--workers 24` | 24 worker: 16,1 repo/sn; 32 daha yavaş (9,4-13); 2 paralel süreç: 13,0 — per-IP tavan (§2/3, BENCHMARKS §14.4) |
| `--max-mb 12` + kısmi analiz | tavana takılan tarball atılmaz: 298,8 GB'nin TAMAMI analize döndü (§2/2, BENCHMARKS §14.3) |
| `--phase run` resume, aynı `-o` | 869K koşusu: sandbox dönüşümleri sonrası **0 repo** yeniden indirildi (repos.ndjson append-only) |
| Önce `--smoke 100` | v1.7.0 akışı: duman → tam koşu; taze kanıt 12,1 repo/sn (SUPERMOD §4); UNPACKER: smoke 200 → 12,7/sn, tam koşu 12,9/sn (§15) |
| 12-16 repo/sn bandı, %99+ | §4.2 sapma bandı; canlı noktalar: CAPTCHA 14,2/%99,6 · UNPACKER 12,9/%99,46 · FIRSTSCAN 16,1/%97,2 · MCG 18,3 (bant üstü, kompozisyon etkisi §16) |
| BEKLENEN = GİRDİ DEĞİL | SUPERMOD v1.7.2 kanıt zinciri: kod sayacı → `hardcore_report.json` alanı → canlı ilerleme satırı |
| Uyarlamayı commit+push | `855af5d` (UNPACKER) · `00b8df0` (VM_DETEKT) · `ae5ba3b` (FIRSTSCAN) · `c0bd767` (DEV_PLUS) · `7480b94` (MCG) — 5 bağımsız uyarlama kanıtı |
| Watchdog + RESUME kalıbı | 869K koşusu: watchdog resume + finisher otonom push (hardcore_869k/); MCG 187,7K koşusu nohup+watchdog ile uçtan uca (§19) |

## 7) SINIRLAR VE GERÇEKÇİ BEKLENTİLER

- 100K ≈ **~2 saat**, 969K (tam evren) ≈ **~19 saat** (2 çekirdek/4 GB
  sandbox'ta; MCG 187,7K tam evren gerçekte 2sa51dk sürdü — §19). N repo ≈
  N / 12-16 saniye.
- **repo/sn havuz kompozisyonuna bağlıdır:** VM_DETEKT 6,6/sn ölçüldü çünkü
  repo başına ortalama satır CAPTCHA evreninin 4 katıydı; bütünlük
  göstergesi **satır/sn**'dir (559.707/sn — §16). Bandın altına düşen
  koşuda önce kompozisyona bak, sonra tuzaklara.
- Uzun koşularda oturum kesilir: sorun değil — resume 0 kayıpla devam eder;
  betik kalıbı `scripts/watchdog_869k.sh` + `finisher_869k.sh`'te durur.
- Ölçek darboğazı CPU değil codeload per-IP (~43-47 MB/sn) tavanıdır:
  büyütmek için IP/token havuzu, süreç çoğaltmak değil.
- Bu şablon SUPERMOD §4.4'ün tam (doldur-yapıştır) halidir; kısa biçim ve
  parametre anahtarı SUPERMOD §4-§4.4'te kalır.
