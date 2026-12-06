# youtube_godmod — GODMOD ENGINE v1.0.0

**YouTube trend + tahmin motoru. SIFIR AI. SIFIR ML. Sıfır siyah kutu.**

Python: `a/youtube_godmod/godmod.py` (tek dosya, stdlib) ·
C++: `cpp/youtube_godmod/` (tek ikili) — **aynı matematik, aynı CLI**.

## Ne yapar?

| Yetenek | Yöntem (hepsi tek satırda yazılabilir matematik) |
|---|---|
| Küme eğrisi | **Theil–Sen** medyan eğri: V(t) = C·t^β (log-uzay, ikili eğim medyanı, dx≥0.15 filtre) |
| Trend skoru | **MAD z-skoru**: videonun izlenmesi aynı yaşlı baz çizgisinin kaç σ üstünde |
| P(top %10) | **deneysel Bayes tablo** (yaş bantlı, Laplace + **PAVA izotonik**) |
| GERÇEK hız | **iki-snapshot Δviews** — tahmin değil ÖLÇÜM (yuvarlama yok → kesin) |
| Kelime analizi | **TF-IDF** (1–2 gram, gerçek IDF) + top%20 vs kuyruk kesişimi |
| Benzerlik | başlık/aciklama kosinüs + süre benzerliği (top videolar vs kuyruk) |
| Tahmin | eğri büyümesi × z-sürekliliği + 10^σ güven aralığı |
| Kendini güçlendirme | `backtest`: ağırlık koordinat tırmanışı, skor↔izlenme + skor↔Δhız Spearman |
| İşe yaramaz öneri dedektörü | 6 bayrak: `COK_ERKEN<2h` `AZ_KANIT_<8_olgun` `GURULTULU_KUME_sigma>1.2` `UFUK_EKSTRAPOLASYONU` `DAGILIM_DISI_z>5` `ETKILESIM_TUTARSIZ(bot_suphesi)` |

## Hızlı başlangıç

```bash
# Python
python3 godmod.py selftest                                   # 20/20 çevrimdışı matematik testi
python3 godmod.py scan --queries "music video,gaming highlights" \
    --windows today,week,month --out s1.jsonl                 # küme × pencene tara (+next zenginleştirme)
python3 godmod.py scan --queries "music video,gaming highlights" \
    --windows today,week,month --out s2.jsonl                 # ikinci snapshot (Δ için)
python3 godmod.py velocity s1.jsonl s2.jsonl                 # GERÇEK Δviews hız tablosu
python3 godmod.py analyze s1.jsonl --out rapor.md            # eğri+P tablo+kelime+benzerlik
python3 godmod.py predict s1.jsonl --video VIDEO_ID          # P(top%10)+aralık+bayraklar
python3 godmod.py recommend s1.jsonl --cluster "music video" # sıralı öneriler (bayraklı)
python3 godmod.py backtest s1.jsonl --velocity godmod_velocity.json --rounds 200
```

```bash
# C++ (cpp/ kökünden)
make godmod && ./bin/youtube_godmod selftest
./bin/youtube_godmod scan --queries "music video" --out s1.jsonl
./bin/youtube_godmod velocity s1.jsonl s2.jsonl
```

## "Yüzde 100 tutacak" konusunda dürüst çerçeve

| İddia | Durum |
|---|---|
| "X video son 2 saatte tam N izlenme kazandı" (iki snapshot farkı) | **%100 doğru — ölçüm** |
| "X, kümesinin yaş-çizgisinin 2.1σ üstünde" | %100 doğru (hesap) |
| "X 7 günde top %10'a girer" | **kalibre olasılık** (ör. %62) — garanti DEĞİL |
| "YouTube algoritmasını %100 çöz" | imkânsız — izlenme süresi/oturum/kişiselleştirme verileri dışarıda; %100 diyen yalan söyler |

Motor üç ayrı dille konuşur: **ölçüm** (kesin) + **olasılık** (kalibre + aralık) +
**bayrak** (kanıt yetersizse susmaz, söyler).

## Veri biçimi

Snapshot = JSONL, her satır: `{cluster, window, id, title, views_exact, rel_date,
published, likes, comment_count, length_s, snippet, ts, ts_first_seen,
age_h_first_seen, ...}`. Aynı `--out` dosyası append edilir; iki farklı zaman
dosyası = Δ ölçümü. Yapı SIRADIR: `ts` (çekim anı) + `age_h_first_seen`
(ilk görülüş yaşı) → her satır kendi zaman çapasını taşır.

## Dosyalar

- `godmod.py` — tek dosya motor (stdlib: math/json/re/subprocess/time)
- `DURUST_DENETIM.md` — panelin eski algoritmasının dış göz denetimi (kanıtlı karne)
- `SKILL.md` — AI ajan talimatı
- `ORNEK_RAPOR.md` — 535 videoluk gerçek taramadan küme raporu örneği
