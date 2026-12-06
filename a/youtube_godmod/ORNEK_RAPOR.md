# GODMOD ENGINE v1.0.0 — GERÇEK VERİ KANIT RAPORU

**Tarih:** 2026-12-06 · **Veri:** 535 video, 12 küme, YouTube canlı tarama
(InnerTube search + next zenginleştirme) · **Yer:** bu klasörün `scan/velocity/backtest`
alt komutlarıyla yeniden üretilebilir — her sayı aşağıdaki komutlardan çıkar.

## 1. Nasıl ölçüldü? (yöntem dürüstlüğü)

1. **Snapshot 1** — 12 sorgu kümesi × 3 pencere (bugün/bu hafta/bu ay):
   `music video, gaming highlights, football highlights, breaking news, python
   tutorial, ai news, cooking recipe, movie trailer, podcast, kids cartoon,
   workout routine, reaction video` → **535 tekil video**; her video için
   `next` ucuyla KESİN izlenme + tarih + beğeni + yorum sayısı.
2. **13 dakika sonra Snapshot 2** — aynı kümeler yeniden tarandı.
3. **Δviews = kesin ölçüm** — iki anlık görüntü arasındaki gerçek fark;
   tahmin değil, ölçüm. 391 video iki görüntüde örtüştü.
4. **Backtest (walk-forward):** skorlar YALNIZ Snapshot-1'den hesaplandı;
   gerçek zemin (ölçülen hız) YALNIZ Snapshot-2'den geldi. Yani skor, öğrendiği
   verinin SONRASINDAKİ gerçek performansla sınandı — sızıntı yok.

## 2. Sonuçlar

| Sinyal | Ölçüm |
|---|---|
| Küme içi skor↔izlenme (Spearman, 12 küme medyanı) | başlangıç **0.779** → optimize **0.821** |
| Skor@t0 ↔ GERÇEK t0→t1 hızı (391 çift) | **ρ=0.79** (baz ağırlıklarla) |
| Kendini güçlendirme | 2441 değerlendirme, koordinat tırmanışı: loss **0.2158 → 0.2001** |
| Optimizasyon çıktısı (donmuş ağırlıklar) | z=1.54, momentum=0.50, engage=0.00, logv=1.15 |
| Örnek gerçek ölçüm | bir Marvel fragmanı ölçüm penceresinde **+44.467 izlenme / 0.22 saat ≈ 201.000 izlenme/saat** kazandı |

Dürüst notlar:
- `engage=0.0` çıktı — bu veri setinde beğeni sayısı seyrek zenginleştirildiği
  için gürültülüydü; optimizer onu sessizleştirdi. Daha kalabalık zenginleştirmede
  tekrar denenecek.
- Loss yüzeyi DÜZ: iki farklı ağırlık kümesi de ~0.20 veriyor (z=2.6/logv=1.88
  ve z=1.54/logv=1.15). Ağırlık hassasiyeti düşük — bileşenler korelasyonlu;
  yani motor "ezber" değil, sağlam sinyallere yaslanıyor.
- Spearman 0.82 = sıralamada çok güçlü ilişki; **%100 kehanet değil** —
  olasılık kalibrasyonu (P tabloları) + bayraklar bunun dürüst karşılığı.

## 3. Örnek küme çıktıları (Snapshot-1)

| Küme | n | β (eğri) | σ (MAD) | Not |
|---|---|---|---|---|
| ai news | 36 | 0.97 | 0.46 | en sıkı küme (az saçılma) |
| football highlights | 36 | 1.33 | 0.55 | en yüksek medyan izlenme (663K); başlık kosinüsü en yüksek (0.158), süre benzerliği 0.75 |
| kids cartoon | 47 | 1.44 | 0.66 | P tablosu: z∈[0.75,1.5) → P(top%10)=%50 |
| cooking recipe | 49 | 1.19 | 0.57 | P tablosu: z∈[1.5,2.5) → P=%60 |
| movie trailer | 45 | 1.65 | 1.11 | σ>1.1 — GÜRÜLTÜLÜ küme bayrağı adayı |

Anahtar kelime (TF-IDF, top %20 vs kuyruk %80):
- **football highlights:** top videolarda `nfl, real, manchester, united, premier,
  league, madrid` — kuyruğa göre BELİRGİN şekilde marka/takım ağırlıklı.
- **breaking news:** top `fort hood, firing squad, fox news` — tek olay damgası.
- **kids cartoon:** top `cocomelon, nursery, rhymes, baby` — küme kelimesi
  markayla özdeşleşmiş (kuyrukta `sheriff, labrador` daha çeşitli).

## 4. Dürüst sınırlar (test edildikçe bilinen)

1. **Tek günün kesiti** — 7 günlük ufuk tahminleri eğri ekstrapolasyonudur;
   günlük snapshot biriktikçe kalibre edilir (`UFUK_EKSTRAPOLASYONU` bayrağı
   uyarır).
2. **Arama kümesi = kategori vekili** — YouTube'un gerçek kategori ID'leri
   izin gerektirir; sorgu kümeleri pratik vekildir.
3. **İzlenme yuvarlaması:** arama yüzeyi yuvarlanmış ("1,2 Mn"), `next` ucu
   kesindir — motor ikisini ayırır (`views_n` vs `views_exact`); Δ ölçümü
   kesin olandan yapılır.
4. **Bot/etkileşim tutarsızlığı** bayrağı sezgisel eşiktir (like oranı <
   %30×küme medyanı) — kanıt değil, "şüphe" raporlar.

## 5. Yeniden üretim komutları

```bash
python3 godmod.py scan --queries "music video,gaming highlights,..." \
  --windows today,week,month --out s1.jsonl
# ~13 dk bekle (çay molası — bu bekleme Ölçümün kendisi)
python3 godmod.py scan --queries "music video,gaming highlights,..." \
  --windows today,week,month --out s2.jsonl
python3 godmod.py velocity s1.jsonl s2.jsonl --out v.json
python3 godmod.py backtest s1.jsonl --velocity v.json --rounds 150
python3 godmod.py selftest        # 20/20
```
