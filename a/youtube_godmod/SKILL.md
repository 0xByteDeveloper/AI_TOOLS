# SKILL — youtube_godmod (GODMOD ENGINE)

## Ne zaman kullan
Kullanıcı "YouTube trend", "popüler video", "hangi video tutar", "izlenme
tahmini", "trend analizi", "video öner" gibi bir şey istediğinde VEYA
"godmod engine" / "algoritma motoru" dediğinde. AI/ML istenmişse KULLANMA —
bu araç bilinçli olarak saf matematik (Theil-Sen, MAD, TF-IDF, Bayes tablo).

## Cümle → komut sözlüğü
- "X kategorisinde ne trend?" → `scan` + `recommend --cluster X`
- "Bu video tutar mı?" → `predict --video ID` (snapshot gerekli)
- "gerçek izlenme hızı" → iki `scan` + `velocity`
- "hangi kelimeler popüler videolarda?" → `analyze` (TF-IDF bölümü)
- "test et / doğrula" → `selftest` (çevrimdışı) + `backtest` (canlı veriyle)
- "durust ol, ne kadar iyi" → `analyze` çıktısındaki Spearman + P tablo + bayraklar

## Komutlar (Python: `python3 a/youtube_godmod/godmod.py`, C++: `cpp/youtube_godmod`)
| Komut | Ne yapar | Zorunlu argümanlar |
|---|---|---|
| `scan` | küme×pencere tara, `next` ile kesin izlenme/tarih/begeni | `--queries "a,b"` |
| `velocity` | iki+ snapshot → gerçek Δviews | ≥2 dosya |
| `analyze` | eğri, P(top%10) tablosu, TF-IDF, benzerlik → md rapor | 1 snapshot |
| `predict` | skor + P + 7g aralık + bayraklar | snapshot + `--video` |
| `recommend` | sıralı öneriler, bayraklılar ayrı listede | snapshot |
| `backtest` | ağırlık kendini güçlendirme + Spearman raporu | snapshot |
| `selftest` | 20 kontrol, çevrimdışı | — |

## Çıkış kuralları
`0` OK · `1` kullanım · `2` ağ/veri · `3` matematik doğrulama başarısız.
`--json` yok: her komut zaten JSON çıktılar (analyze: markdown).

## Davranış kuralları
1. **Önce `selftest`** — matematik çekirdeği bozuksa diğer hiçbir sonuç anlamlı değil.
2. Snapshot'ı yeniden kullan: aynı `--out` dosyası append edilir; Δ ölçümü için
   FARKLI dosya adı + FARKLI zamanda ikinci tarama kullan.
3. **P(top%10) = null + AZ_KANIT bayrağı** varsa "olasılık verilemez" de —
   uydurma. Bayraklı öneriyi "kesin öneri" gibi sunma.
4. `views_at_7d` her zaman güven aralığıyla (`ci_lo..ci_hi`) raporla.
5. YouTube 429 verirse araç kendisi geri çekilir; yine de `--pace 0.5` üstü öner.
6. Dürüstlük: hiçbir çıktıda "%100 tutacak" deme — ölçümler kesin,
   TAHMİNLER olasılıktır (README'deki çerçeve).
7. Bot şüphesi (`ETKILESIM_TUTARSIZ`) tespit edilirse kullanıcıya söyle —
   izlenme/begeni oranı küme medyanının %30'unun altında demektir.
