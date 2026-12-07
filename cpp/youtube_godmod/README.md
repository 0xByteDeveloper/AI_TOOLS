# youtube_godmod (C++) — GODMOD ENGINE v1.0.0

**YouTube trend + tahmin motoru. SIFIR AI / SIFIR ML.**
Python kardeşi `a/youtube_godmod/` ile **aynı matematik, aynı CLI** — matematik
tek başlıkta paylaşılır: [`engine.hpp`](../youtube_godmod/engine.hpp).
userpanel v1.6.0 aynı başlığı kullanır (`userpanel/src/yt_godmod.cpp`) →
panelde ne varsa CLI'da da o.

## Derleme

```bash
# cpp/ kökünden
make godmod
./bin/youtube_godmod selftest        # 17/17 çevrimdışı matematik testi
```

Gereksinim: g++ ≥ 11, libcurl-dev, libssl-dev, zlib1g-dev (diğer araçlarla aynı).

## Kullanım

```bash
./bin/youtube_godmod scan --queries "music video,gaming highlights" \
    --windows today,week,month --out s1.jsonl      # küme × pencere (+next zenginleştirme)
./bin/youtube_godmod scan --queries "music video,gaming highlights" \
    --windows today,week,month --out s2.jsonl      # ~13 dk sonra ikinci ölçüm
./bin/youtube_godmod velocity s1.jsonl s2.jsonl    # GERÇEK Δviews (ölçüm — kesin)
./bin/youtube_godmod analyze s1.jsonl --out rapor.md
./bin/youtube_godmod predict s1.jsonl --video VIDEO_ID
./bin/youtube_godmod recommend s1.jsonl --cluster "music video"
./bin/youtube_godmod backtest s1.jsonl --rounds 60 --out agirliklar.json
./bin/youtube_godmod selftest
```

## Mimari

```
engine.hpp        ← matematik çekirdeği (PAYLAŞILIR)
  · Theil-Sen eğri, MAD z-skor, PAVA izotonik, Spearman, TF-IDF'siz analiz temeli
  · P(top %10) tablosu: Laplace + yaş bantları
  · skor + bayraklar (işe yaramaz öneri dedektörü)
  · ItClient (InnerTube search+next) + enrichKunye (kesin izlenme/tarih/begeni)
  · satır modeli + JSONL girdi/çıktı
youtube_godmod.cpp ← CLI (alt komutlar + backtest + selftest)
```

## Ölçülmüş doğruluk (kanıt: TEST kanıt dosyaları)

| Sinyal | Ölçüm (535 video, 12 küme, 2026-12-06) |
|---|---|
| skor↔izlenme (küme içi) | Spearman **ρ=0.83** (ağırlık optimizasyonu sonrası) |
| skor@t0 ↔ GERÇEK t0→t1 hızı | Spearman **ρ=0.79** (391 Δviews çifti, 0.22 saat aralık) |
| Motorun kendini test etmesi | selftest 17/17 (Python 20/20) |

Dürüst not: bunlar TEK günün kesitinden; günler boyu snapshot biriktikçe
`backtest --velocity` kalibrasyonu güncellenir (ağırlıklar `godmod_weights.json`
formatında hem Python hem C++ okur — `--weights-file`).
