# SPEEDMOD Kataloğu — YouTube Yorum Çekim Hız Yöntemleri

**Sözleşme:** her yeni hız yöntemi bulununca `speedmod_N` numarasıyla buraya
eklenir (speedmod_1, speedmod_2, ...). Ölçüm kanıtı olmadan numara verilmez;
numaralanamayan (işe yaramayan) yöntemler "Kapalı Kapılar" bölümünde negatif
sonuç olarak kalır. Ayrıntılı ölçümler: `BENCHMARK_yorumlar.md`.

| ID | Yöntem | Kazanç (ölçülmüş) | Kanıt |
|---|---|---|---|
| speedmod_1 | delay=0.05 pacing (curl-tabanlı) | 87 → 114-139 yorum/sn | BENCHMARK §1 |
| speedmod_2 | keep-alive kalıcı bağlantı | 114 → **262/sn tek zincir** (gecikme 0,076 sn) | BENCHMARK §5 |
| speedmod_3 | çok zincir paralelliği | 8 thr 1.931/sn · 24 thr **5.434/sn** · 15 video sürekli ~1.100 benzersiz/sn | BENCHMARK §5-7 |
| speedmod_4 | replies zincirleri (tek videoda benzersiz derinlik) | [bu dosyanın altında] | BENCHMARK §8 |
| speedmod_5 | duvar-farkında zamanlama: --pace + --wall-sleep + checkpoint | duvarsız ~640/sn sürekli; 1M tek IP ≈ 26 dk | BENCHMARK §6, v1.1.0 |
| speedmod_6 | IP/proxy rotasyonu (WARP vb.) | bütçe sıfırlama (hız değil, KOTA kazancı) | Net_VPN/warp_vpn.py |

---

## speedmod_1 — delay=0.05 pacing (curl çağı)
`youtube_comments.py --delay 0.05`: delay=0'da YouTube ortalamayı bilinçli
0,23 sn'ye çekiyor (shaping); 0,05 sn arayla 0,12 sn'ye iniyor. Seri araçta
87 → 114-139 yorum/sn. Kural: `süre ≈ istek × (gecikme + delay)` — delay'i
0'a çekmek hız getirmez, gecikmeyi düşüren aralık getirir.

## speedmod_2 — keep-alive kalıcı bağlantı
Her istekte yeni curl süreci + TLS handshake ≈ 0,05-0,15 sn kayıp. Thread
başına TEK HTTPS bağlantısı açıp yeniden kullanınca gecikme 0,076 sn/istek:
tek zincir 262/sn (2,3 kat). `youtube_comments_fast.py` doğdu.

## speedmod_3 — çok zincir paralelliği
Zincirler bağımsız kökten akar, IP'de eşzamanlılık cezası yok:
(a) video başına 1-2 zincir (newest+top) → doğrusal ölçek
(b) 24 thread duplicate akış → 5.434/sn toplam (CPU/GIL sınıra dayanır)
(c) 15 video × 16 thread sürekli koşu → ~1.100 benzersiz/sn kanıtlı
Benzersiz hız video sayısıyla ölçeklenir; tek videonun üst-yorum zinciri
SERİDİR (sayfa N+1'in token'ı sayfa N'den çıkar — tek zincir ≈ 262/sn tavan).

## speedmod_4 — replies zincirleri
Her üst yorumun yanıtları AYRI bağımsız zincirdir (~10 yanıt/istek):
`--replies N`. ÖLÇÜM (2026-12-02, zoo videosu, newest+top + 8 yanıt işçisi,
275 sn, duvar yumuşamışken): **58.766 benzersiz / 214 benzersiz/sn** — üst
143/sn + yanıt 71/sn (%33 yanıt; 20 üstten 2,6'ı yanıt iş parçacığı doğurur,
ort. 3,8 yanıt/iş parçacığı).
Sağlıklı-duvar kuralımıza göre (262 üst + ~130 yanıt ≈ **~390-400/sn tek video**
tahmini; ölçüm duvar yumuşamasına takıldı).
ÖNEMLİ UYARI: yanıt sayfaları ~10 yorum/istek verir (üst sayfa 20) → istek
BÜTÇESİ kıtsa (duvar günlük ~73K istek) yanıt çekmek verimsizdir (ölçülen
15,0 yorum/istek vs 20,0): çok videolu paralel bant genişliği %33 daha
verimli. Yorum tamamlığı (depth) isteniyorsa replies; hız/bütçe isteniyorsa
daha fazla video. Ayrıca: yanıt ARZI üst zincirin hızıyla sınırlı (seri) —
sonsuza yanıt işçisi eklemek hız katmaz.

## speedmod_5 — duvar-farkında zamanlama (v1.1.0)
Duvar tetiği ölçüldü: sürdürülebilir ~54 istek/sn × ~10 dk veya kümülatif
günlük ~73K istek → `next` uç noktası **403**. Reçete `youtube_comments_fast.py`:
- `--pace 32` — küresel istek/sn tavanı (tetiğin altında, ~640 yorum/sn sürekli)
- `--wall-sleep 1200` — 403 gelirse uyu ve AYNI token'la devam (token idempotent)
- `--checkpoint` + `--resume` — hiçbir yorum kaybolmaz
Matematik: 1M yorum ≈ 50K istek (20/istek) < 73K günlük bütçe → tek IP tek
günde 1M çekilebilir: `--pace 32` ile ~26 dk, duvara hiç çarpmadan.

## speedmod_6 — IP/proxy rotasyonu
Hız değil, KOTA kazancı: her IP kendi ~73K günlük bütçesiyle açılır.
`youtube_comments.py --proxy` (curl çağı) hazır; Cloudflare WARP ücretsiz
sınırsız tünelle IP havuzu: `Net_VPN/warp_vpn.py`. 1M/10 dk HEDEFİ için:
2 IP × --pace 42 ≈ 1.700/sn → ~10 dk. (Proxy'li fast aracı henüz yok.)

---

## Kapalı Kapılar — negatif sonuçlar (ölçüldü, işe yaramadı)

1. **Parmak izi rotasyonu ile 403 duvarını atlatmak — İŞE YARAMIYOR**
   (2026-12-02, BENCHMARK §8). 6 UA varyantı (Chrome/Firefox×2/Edge/Opera/
   Safari/Android), curl TLS'i, Accept-Language/X-YouTube-* başlıkları, 6
   API client'ı (WEB_REMIX/embedded/TV/creator/android/ios): blok sırasında
   geçiş oranı hepsinde aynı (~%30-50, rastgele; sürdürülebilir yükte %0'a
   sertleşir). Duvar IP-durumu bazlı + histerezisli: bir kez takılan IP,
   saatlerce hafif temposuz bile tetikleniyor. UA rotasyonu zarar da vermez,
   yarar da getirmez.
2. **ANDROID/IOS client ile "büyük sayfa"** — `next` çağrısı bu client'larla
   yorum continuation döndürmez (mobil mimari farklı).
3. **WEB dışı client'ta yorum paneli** — WEB_REMIX, WEB_EMBEDDED_PLAYER,
   TVHTML5: panel yok; WEB_CREATOR: 403. Sayfa boyutu 20 sabit (WEB).
4. **delay=0" (boşlama)** — gecikme shaping'e takılır, 0.05'ten yavaş (bkz. speedmod_1).
5. **HTTP/2** — duvar yüzünden ölçülemedi (403'lü 5,2 sn yanıt); stdlib zaten
   desteklemez. Teorik kazanç düşük (gecikme değil sadece başlık tasarrufu).
