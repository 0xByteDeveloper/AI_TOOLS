# DURUST DENETIM — YouTube Panel Algoritma Yetenegi (Dis Goz Raporu)

**Denetim tarihi:** 2026-12-06 · **Denetlenen:** userpanel v1.5.2 (`godmod.js`
"Ilginç Analiz" + "Yorum Zekasi") · **Denetleyen:** dis goz olarak AI (Z.ai)

> Kullanici sorusu: *"algoritma yetenegi basit ve temel mi, durust ol"*
>
> **Kisa cevap: EVET — basit ve temel.** Iyi bir *yazi ozetleyici*; ama
> "YouTube algoritmasini cozup tahmin eden motor" degil. Asagisi kanit.

---

## 1. MEVCUT DURUM — panelde bugun ne var?

### 1.1 "Ilginç Analiz" (`gAnalyze`, godmod.js:2459)

| Ozellik | Yontem | Not |
|---|---|---|
| Anahtar kelime | ham frekans sayimi (`gWordFreq`) | TF var, **IDF yok** — "video", "official" gibi klişe kelimeler birikir |
| En ilginç anlar | `frekans toplami / sqrt(cumle uzunlugu)` | 3 sabit sayi; **hicbir gercekle dogrulanmadi** |
| Ozet | ayni skorun top-5 cumlesi | ozetleme olarak ise yarar |
| SEO paketi | top anahtar kelimeler + hashtag | doldurma isine yarar, yaratici degil |
| Istatislikler | WPM, benzersiz kelime, 10sn yogunluk | dogru ama tanimlayici |

### 1.2 "Yorum Zekasi" (`gSentiment`, godmod.js:2569)

- Pozitif/negatif: **elle yazilmis kelime listeleri** (8 dil + emoji).
  Toplam ~500 kelime. Kural: metinde 1 pozitif kelime varsa +1 (ilk bulus, `break`).
- **Olumcul hatalar:**
  - Olumsuzluk yok: "harika DEGIL" → pozitif sayilir. Yanlis.
  - Siddet yok: "iyiydi" = "muthisti" = "hayati degistirdi".
  - Sarkasm yok: "evet kesin efsaneydi bu ya" → pozitif.
  - Ilk kelime bulusunda durur — "kotu degil, harika" negatif cikiyor.

### 1.3 OLMAYAN SEYLER (asil sorun)

Alintiyla: panelde **tek bir videodan baska videoyla karsilastiran hicbir kod yok**.

1. Izlenme hizi (views/saat) yok — trend olcemez
2. Zaman serisi yok — dun/bu hafta/bu ay karsilastirmasi yok
3. Kategori baz cizgisi yok — "bu kategoride normal kac izlenme?" bilinmiyor
4.olasilik yok — ciktilar skor ama guven yok (%? aralik yok)
5. Dogrulama yok — hicbir skor geriye donuk test edilmemis
6. Ogrenme yok — ayni girdi hep ayni cikti; sistem kendini iyilestirmiyor
7. Tahmin yok — "hangi video tutar?" sorusuna yaklasan bile yok

### Karne (dis goz notlandirmasi)

| Alan | Not | Gerekce |
|---|---|---|
| Yazi ozetleme | **B** | ise yarar, temiz, cevrimdisi |
| Duygu analizi | **C-** | olumsuzluk/siddet/sarkasm yok |
| Trend analizi | **F** | yok |
| Tahmin/olasilik | **F** | yok |
| Kendini test etme | **F** | yok |
| Seffaflik | **A** | siyah kutu yok, her sey okunabilir (bunun degeri buyuk) |

---

## 2. NE YAPILDI — GODMOD ENGINE v1.0.0 (bu klasor)

Sifir AI, sifir ML, sifir siyah kutu. **Her formul tek satirda yazilabilir:**

1. **Theil–Sen medyan egri uydurma** — kumede (arama kumesi = kategori
   vekili) V(t) = C·t^β yas-izlenme egrisi. Aykiriliga dayanikli, parametresi 2.
2. **MAD z-skoru** — videonun izlenmesi, kumesinin *aynis yasli* baz
   cizgisine gore kac sigma ustte? Yas karistirmasi bitiyor.
3. **Deneysel Bayes olasilik tablosu** — z kovasindaki videolarin
   gercekten top-%10'a girme orani; Laplace duzeltmesi + **PAVA izotonik
   regresyonu** ile monotonluk garanti. "P(top %10) = %62" gibi cikti.
4. **Iki-snapshot Δviews** — ayni video iki kez olculur, farki = **kesin
   hiz** (yuvarlama yok, tahmin yok — olcum). Bu yuzden %100 gercek.
5. **TF-IDF anahtar kelime matrisi** — tum kume uzerinden gercek IDF;
   top %20 vs kuyruk kelime kesisimi (sicak video kelimeleri ayni mi?).
6. **Kosinus/Jaccard benzerligi** — baslik/aciklama kelime + sure benzerligi.
7. **Kendini guclendirme dongusu** (`backtest`) — ağırlık koordinat tirmanisi
   + skor↔izlenme Spearman + skor↔Δhiz Spearman (gercek zemin) ile ağırlık
   ogrenimi. Her tur kayitli (`godmod_weights.json`).
8. **Ise yaramaz oneri dedektoru** — 5 red bayragi: `COK_ERKEN<2h`,
   `AZ_KANIT`, `GURULTULU_KUME`, `DAGILIM_DISI`, `ETKILESIM_TUTARSIZ`.
   Zayif kanitli oneri verilmez, bayrakla verilir.

## 3. DURUST SINIRLAR — %100 ne demek?

Kullanicinin istedigi "%100 tutacak oneri" konusunda **durust olunmali**:

| Iddia | Durum |
|---|---|
| "Video X son 2 saatte tam N izlenme kazandi" | **%100 dogru** — iki-snapshot olcumu, tahmin degil |
| "Video X kumesinin yas baz cizgisinin 2.1 sigma ustunde" | **%100 dogru** (hesap, olcum verisiyle) |
| "Video X 7 gunde top %10'a girer" | **OLASILIK** — kalibre edilmis P (orn. %62); garanti DEGIL |
| "YouTube'un onerilerini %100 kestir" | **Imkansiz** — izlenme suresi/oturum/kisiye-ozel veriler
  disarida; hicbir matematiksel model bunu %100 bilemez. %100 diyen yalan soyler. |

Motor bu yuzden ayri ayri konusur: **olcum** (kesin) + **olasilik** (kalibre,
guven aralikli) + **bayrak** (kanit yetersizse susmak yerine uyari).

## 4. SORU X — "ML kodlanmali mi, LLM'siz ML ise yaramaz mi?"

**Durust cevap: ikisi de kismen yanlis; durum bazli:**

1. **Sayisal ozelliklerle izlenme tahmini** (yas, hiz, begeni orani, sure,
   kume): klasik ML (lojistik regresyon, gradient boosting) **LLM'siz de
   ise yarar** — cunku problem tablo ogrenme. Bizim motorun "kendini
   guclendirme" dongusu bunun seffaf/sabit-ogrenmeli ozeti; veri binlerce
   videoya ciktiginda lojistik regresyon **dogal bir v2 asamasidir** ve
   mevcut skorun yerine gecer (katsayilari yine okunabilir kalir).
2. **Icerik anlama** ("bu video ne hakkinda, tutar mi"): saf ML bu isi
   *kotu* yapar; burada dil modeli (embedding) gerekiyor. "LLM'siz ML
   ise yaramaz" bu anlamda **dogru** — sayilar metnin yerine gecmez.
3. **Simdilik sifir ML dogru karar**: elimizdeki veri (tek-gun kesiti) ile
   ML ezberler (overfit). Motor matematik + kalibrasyonla basliyor;
   `backtest` gunler boyu snapshot biriktikce ML ekleme **siralama**
   asamasinda mantikli hale gelir — o gunku rapor bunu soyleyecek.

**Oneri (sira): (1) matematik motoru [bugun] → (2) 1-2 hafta snapshot
birikimi → (3) lojistik kalibrasyon → (4) kelime embedding'i (kendi
transformer'imize giden yol). Ziplama yapma: veri once.**
