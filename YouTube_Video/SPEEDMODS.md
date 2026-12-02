# SPEEDMOD Kataloğu — YouTube Yorum Çekim Hız Yöntemleri

İki katman:
- **MOD evrimi** (`mod_1`...`mod_N`): aracın sürüm evreleri, keşif sırasıyla —
  "ilk hal → hızlı → mega hızlı → +parmak izi → ...". Git geçmişiyle birebir
  eşleşir (aşağıdaki çizelge).
- **SPEEDMOD teknikleri** (`speedmod_1`...`speedmod_N`): modların içindeki
  ölçülmüş hız teknikleri.

**Sözleşme:** aracın kodunu değiştiren her yeni hız evresi `mod_N` alır (evre =
bir git commit'i); evrenin içindeki ölçülmüş teknik `speedmod_N` alır. Ölçüm
kanıtı olmadan numara verilmez; numaralanamayan (işe yaramayan) yöntemler
"Kapalı Kapılar" bölümünde negatif sonuç olarak kalır. Ayrıntılı ölçümler:
`BENCHMARK_yorumlar.md`.

---

## MOD EVRİM ÇİZELGESİ (ilk halden bugüne — commit geçmişinden)

| MOD | Evre | Kod | Ne değişti | Hız (ölçülmüş) | Kanıt |
|---|---|---|---|---|---|
| `mod_1` | **İlk hal** | `youtube_comments.py` (curl çağı, commit `1349f36`) | curl/istek + TLS handshake, SERİ tek zincir, `--delay 0` varsayılan | **87,3 yorum/sn** | BENCH §1 |
| `mod_2` | **Hızlı** | aynı araç, `--delay 0.05` (`1652f61` ölçüm turu) | delay=0.05 pacing (speedmod_1): delay=0'da YouTube ortalamayı 0,23 sn'ye çekiyor; 0,05 aralıkta 0,12 sn'ye iniyor | 87 → **114-139/sn**; 300.013 yorum 0 hata | BENCH §1, §2 |
| `mod_3` | **MEGA hızlı** | `youtube_comments_fast.py v1.0.0` (commit `224e2c4`) | keep-alive kalıcı bağlantı (speedmod_2) + çok thread/çok video (speedmod_3) | tek zincir **262/sn**; 24 thread **5.434/sn**; 48 thr 6.055/sn; 654.372 yorum/17 dk | BENCH §5-7 |
| `mod_4` | **mod_3 + parmak izi rotasyonu** | deney (kod değişmedi, commit `12de72e`) | 403 duvarını UA/TLS/client değiştirerek atlatma DENEMESİ — 6 UA + curl TLS + 6 API client | **GEÇEMEDİ** — duvar (IP × uç nokta) durum bazlı, parmak izine kör | BENCH §8, Kapalı Kapılar 1 |
| `mod_5` | **Duvar-farkında zamanlama** | `youtube_comments_fast.py v1.1.0` (commit `12de72e`) | `--pace 32` (duvar tetiğinin altında) + `--wall-sleep` (403'te uyu, aynı token'la devam) + checkpoint (speedmod_5) | sürekli **~640/sn DUVARSIZ**; 1M tek IP ≈ **26 dk** | BENCH §6 |
| `mod_6` | **Derinlik (replies)** | `youtube_comments_fast.py --replies` (commit `12de72e`) | yanıt zincirleri = tek videoda bağımsız paralel zincirler (speedmod_4) | **214 benzersiz/sn tek video** (58.766/275 sn) | BENCH §10 |
| `mod_7` | **Kota çoğaltma (IP rotasyonu)** | `youtube_comments.py --proxy` + `Net_VPN/warp_vpn.py` | hız değil KOTA kazancı: her IP kendi ~73K günlük bütçesiyle açılır (speedmod_6) | 2 IP × `--pace 42` ≈ **1.700/sn → 1M ≈ 10 dk** | BENCH §11, Net_VPN |
| `mod_8` | **Arama hız modu** | `youtube_search_fast.py v1.0.0` → **v1.1.0** | keep-alive taşıma + ÇOK ZİNCİR = PENCERE GENİŞLETME (speedmod_7: sorgu × filtre kombinasyonu = bağımsız zincir) + --pace/--wall-sleep (speedmod_5 analog) + **v1.1.0: `--expand triples` (311 pencere) + `--procs` çok süreç** | **210-247 tekil/sn** sürekli; tek sorgu 613 → 10.072 → **13.055 tekil** (311 pencere); 5 sorgu = **40.462 / 3,3 dk**; duvar yok | TEST_RESULTS §15-16 |
| `mod_9` | **Kanal videosu hız modu** | `youtube_channel_videos_fast.py v1.0.0` + `youtube_search.py v3 filter set` + `youtube_comments_fast.py v1.2.0 --author` | **speedmod_8 offset zanaati** (VL playlist params'ine PT offset göm → rastgele erişim → tek playlist N zincire bölünür) + pencere∪sekme iki katman (UU/UULF/UUSH/UULV ~20K pencere, 100/istek ∪ sınırsız sekme imleci) + iki uçlu Videos yürüyüşü (Oldest çipi) | TED **5.915 video/13 sn (%100)**; pencere katmanı 19.775/27 sn (~740/sn); 60K/367 sn; Aaj Tak 787K: shorts imleci 142/sn; 1M+ ≈ ~2 saat | TEST_RESULTS §18 |

Her mod git geçmişinde yaşar — evrenin kodunu görmek için:

```bash
git show 1349f36 --stat   # mod_1: curl çağı aracı repo'ya girdi
git show 1652f61 -s        # mod_2: delay=0.05 optimum ölçüm turu (300.013 yorum)
git show 224e2c4 --stat   # mod_3: fast.py v1.0.0 doğdu (keep-alive + thread)
git show 12de72e --stat   # mod_4/5/6: parmak izi ret + v1.1.0 --pace/--wall-sleep + replies
```

**Evrim özeti:** mod_1→mod_3 hızı 62 kat artırdı (87 → 5.434/sn tepe); mod_4
kapandı (duvar parmak izine kör); mod_5 hızın SÜRDÜRÜLEBİLİR halini verdi
(~640/sn, duvara hiç çarpmadan); mod_6 tek videoda benzersiz derinlik tavanını
yükseltti; mod_7 kalan tek gerçek hız yolu (çok IP); **mod_8 aynı teknik
ailesini aramaya taşıdı** (pencere paralelliği — tek sorguda 16 kat derinlik,
40K sonuç/3,3 dk); **mod_9 kanal videolarına taşıdı** (offset zanaati —
tek kanalın tamamı: 5,9K kanal 13 sn'de %100, dev kanallar pencere+imleç).

---

## YENİ (v1.2.0) — arama filter seti + post-filter + --author

- **youtube_search.py filter seti (v3):** TYPES +shorts(5) · DURATIONS
  +under3(4)/'3-20'(5) · SORTS +popularity(3 alias) — hepsi sunucuda ölçüldü;
  playlist+views kombinasyonu SUNUCUDA BOŞ (Kapalı Kapılar 9)
- **youtube_search_fast.py v1.2.0 POST-FILTER:** --min-len/--max-len SN ·
  --min-views/--max-views · --shorts-only/--no-shorts --shorts-max SN
  (2. yol: istediğimiz ARALIK — sonuçta length_s/views_n zaten var)
- **youtube_comments_fast.py v1.2.0 --author:** kullanıcının kanaldaki tüm
  yorumları sorgusu (mobil 'son 3 yorum' ucunun kapalı kapısının pratik yolu)

---

## SPEEDMOD TEKNİK KATALOĞU

| ID | Yöntem | Kazanç (ölçülmüş) | Kanıt |
|---|---|---|---|
| speedmod_1 | delay=0.05 pacing (curl-tabanlı) | 87 → 114-139 yorum/sn | BENCHMARK §1 |
| speedmod_2 | keep-alive kalıcı bağlantı | 114 → **262/sn tek zincir** (gecikme 0,076 sn) | BENCHMARK §5 |
| speedmod_3 | çok zincir paralelliği | 8 thr 1.931/sn · 24 thr **5.434/sn** · 15 video sürekli ~1.100 benzersiz/sn | BENCHMARK §5-7 |
| speedmod_4 | replies zincirleri (tek videoda benzersiz derinlik) | [bu dosyanın altında] | BENCHMARK §10 |
| speedmod_5 | duvar-farkında zamanlama: --pace + --wall-sleep + checkpoint | duvarsız ~640/sn sürekli; 1M tek IP ≈ 26 dk | BENCHMARK §6, v1.1.0 |
| speedmod_6 | IP/proxy rotasyonu (WARP vb.) | bütçe sıfırlama (hız değil, KOTA kazancı) | Net_VPN/warp_vpn.py |
| speedmod_7 | arama pencere genişletme (sorgu × filtre = bağımsız zincir) | tek sorgu 613 → 10.072 tekil (110 pencere); 5 sorgu 40.462/3,3 dk | TEST_RESULTS §15 |
| speedmod_8 | kanal playlist OFFSET ZANAATI (params'e PT offset göm) + pencere∪sekme katmanları | TED 5.915/13 sn; pencere 19.775/27 sn; tek playlist N paralel zincir | TEST_RESULTS §18 |

---

### speedmod_1 — delay=0.05 pacing (curl çağı) [`mod_2`]
`youtube_comments.py --delay 0.05`: delay=0'da YouTube ortalamayı bilinçli
0,23 sn'ye çekiyor (shaping); 0,05 sn arayla 0,12 sn'ye iniyor. Seri araçta
87 → 114-139 yorum/sn. Kural: `süre ≈ istek × (gecikme + delay)` — delay'i
0'a çekmek hız getirmez, gecikmeyi düşüren aralık getirir.

### speedmod_2 — keep-alive kalıcı bağlantı [`mod_3`]
Her istekte yeni curl süreci + TLS handshake ≈ 0,05-0,15 sn kayıp. Thread
başına TEK HTTPS bağlantısı açıp yeniden kullanınca gecikme 0,076 sn/istek:
tek zincir 262/sn (2,3 kat). `youtube_comments_fast.py` doğdu.

### speedmod_3 — çok zincir paralelliği [`mod_3`]
Zincirler bağımsız kökten akar, IP'de eşzamanlılık cezası yok:
(a) video başına 1-2 zincir (newest+top) → doğrusal ölçek
(b) 24 thread duplicate akış → 5.434/sn toplam (CPU/GIL sınıra dayanır)
(c) 15 video × 16 thread sürekli koşu → ~1.100 benzersiz/sn kanıtlı
Benzersiz hız video sayısıyla ölçeklenir; tek videonun üst-yorum zinciri
SERİDİR (sayfa N+1'in token'ı sayfa N'den çıkar — tek zincir ≈ 262/sn tavan).

### speedmod_4 — replies zincirleri [`mod_6`]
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

### speedmod_5 — duvar-farkında zamanlama (v1.1.0) [`mod_5`]
Duvar tetiği ölçüldü: sürdürülebilir ~54 istek/sn × ~10 dk veya kümülatif
günlük ~73K istek → `next` uç noktası **403**. Reçete `youtube_comments_fast.py`:
- `--pace 32` — küresel istek/sn tavanı (tetiğin altında, ~640 yorum/sn sürekli)
- `--wall-sleep 1200` — 403 gelirse uyu ve AYNI token'la devam (token idempotent)
- `--checkpoint` + `--resume` — hiçbir yorum kaybolmaz
Matematik: 1M yorum ≈ 50K istek (20/istek) < 73K günlük bütçe → tek IP tek
günde 1M çekilebilir: `--pace 32` ile ~26 dk, duvara hiç çarpmadan.

### speedmod_6 — IP/proxy rotasyonu [`mod_7`]
Hız değil, KOTA kazancı: her IP kendi ~73K günlük bütçesiyle açılır.
`youtube_comments.py --proxy` (curl çağı) hazır; Cloudflare WARP ücretsiz
sınırsız tünelle IP havuzu: `Net_VPN/warp_vpn.py`. 1M/10 dk HEDEFİ için:
2 IP × --pace 42 ≈ 1.700/sn → ~10 dk. (Proxy'li fast aracı henüz yok.)

### speedmod_7 — arama pencere genişletme [`mod_8`]
Aramada her (sorgu × filtre kombinasyonu) BAĞIMSIZ zincirdir; her biri kendi
~610-650 tekil penceresini açar: `youtube_search_fast.py --expand single`
(27 pencere/sorgu) · `--expand pairs` (110 pencere) · `--windows` elle
(3'lü+ çaprazlar dahil: type=video,date=year,duration=long).
ÖLÇÜM (2026-12-02, "python tutorial", tek IP, 2 çekirdek):
- 1 pencere 613 tekil → 27 pencere 4.522 → 110 pencere **10.072** (~16×)
- 3'lü çapraz pencere: ~307 YENİ tekil/pencere (pairs'te olmayan derinlik)
- 5 sorgu × 110 pencere: **40.462 tekil / 3,3 dk** (206,8 tekil/sn sürekli)
- eşzamanlılık cezası yok: gecikme 1→64 thread'de 0,47-0,66 sn sabit
- aramada DUVAR YOK: ~25K istek/gün, 50,8 istek/sn sürekli → 0×403 0×429
KURAL: YouTube "10,9M sonuç" der ama WEB penceresi ~600-650 tekille sınırlı:
derinlik = pencere sayısı (filtre çaprazları), hız = thread (kutu ~50
istek/sn tavanına kadar). Not: keep-alive tek zinciri hızlandırmaz (Kapalı
Kapılar 6) — hız ve derinlik pencere paralelliğinden gelir.

### speedmod_8 — kanal playlist OFFSET ZANAATI [`mod_9`]
`browse(VL<playlistId>)` params protobuf'una PT offset GÖMÜLEBİLİR:
`params = b64({1:1, 15:"PT:"+b64({1: offset})})` — continuation token'a ve
session'a gerek yok; sayfalama offset ARİTMETİĞİ olur (100 video/istek).
KANIT (2026-12-02, TED): elle offset=400 == gerçek zincirin 400. konumu
(birebir); 50/100/150/10000/19900 hepsi tuttu; tüm client'lar (WEB/ANDROID/
IOS/TVHTML5) aynı davranıyor.
Sonuç: yorum aracının "çok video = çok zincir" tekniğinin playlist uyarlaması
— **TEK playlist N paralel zincire bölünür** (worker i offset i*bölge'den).
SINIRLAR: pencere ~20.000 item/playlist (UUSH bazı dev kanallarda boş);
nadir delikler (~200-400 item, araç atlar+raporlar); ötesi SEKME imleci
(sınırsız, seri ~30-48 item/istek, 3,1-4,6 sayfa/sn/zincir).
ÖLÇÜM: TED 5.915 video/13 sn (%100) · pencere 19.775/27 sn (~740/sn) ·
TEDx pencere 19.648/41 sn + iki uçlu Videos (Latest 243 + Oldest 332 sayfa
buluşmalı) → 30.022/129 sn · Aaj Tak 787K: shorts imleci 142/sn sürekli →
1M+ kanal ≈ ~2 saat (pencere ~1 dk + imleç kuyruğu).

---

## Kapalı Kapılar — negatif sonuçlar (ölçüldü, işe yaramadı)

1. **Parmak izi rotasyonu ile 403 duvarını atlatmak — İŞE YARAMIYOR**
   (2026-12-02, BENCHMARK §8, [`mod_4`]). 6 UA varyantı (Chrome/Firefox×2/Edge/
   Opera/Safari/Android), curl TLS'i, Accept-Language/X-YouTube-* başlıkları,
   6 API client'ı (WEB_REMIX/embedded/TV/creator/android/ios): blok sırasında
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
6. **Keep-alive arama gecikmesini düşürmüyor** (2026-12-02, TEST_RESULTS §15,
   [`mod_8`]) — yorumlardaki 0,12→0,076 sn/istek düşüşü aramada YOK: tek
   zincirde curl 0,52 sn vs keep-alive 0,65 sn; arama darboğazı SUNUCU
   taraflı işleme (~0,5-0,66 sn/istek). Keep-alive yalnız eşzamanlı 64
   bağlantıyı verimli taşır; hız pencere paralelliğinden gelir (speedmod_7).
7. **Beğenenler (liker) listesi** (2026-12-02, TEST_RESULTS §17,
   `youtube_likes_probe.py`) — videoyu beğenenlerin KİMLİKLERİ hiçbir uçtan
   alınamıyor: `next` yanıtı 36-37 like düğümü taşır ama hiçbirinde
   author/channelId yok (yalnız SAYI: "19.527.218 other people"); `player`'da
   like alanı yok; `like/like` YAZMA ucu oturum ister (401); `browse` LL
   oturum sahibinin KENDİ beğendikleridir. Kamuya açık tek izdüşüm
   YORUMCULAR (youtube_comments*.py).
8. **Çok süreç bu kutuda hız vermiyor** (2026-12-02, TEST_RESULTS §16,
   [`mod_8` v1.1.0]) — 2 süreç × 16 zincir = 45,1 istek/sn vs 1 süreç ×
   32 = 45,6: kazanç YOK. Elenen adaylar: GIL/JSON (2 GIL aynı hız;
   json 10-24 ms + parse ≤1 ms), Python CPU (utime+stime 8,4 ms/istek,
   ~%21 çekirdek), bant genişliği (84 MB/sn Cloudflare ölçümü), cgroup
   (limitsiz). Tavan ~45-50 istek/sn platformun sanal ağ yolunda (veth
   overlay) — gerçek çok çekirdekli kutuda test edilmeli; mekanizma hazır.
9. **Arama: playlist + popularity sıralaması** (2026-12-02, TEST_RESULTS
   §19) — type=playlist + sort=views SUNUCUDA BOŞ döner (web UI de bu
   kombinasyonu sunmaz). Diğer tüm kombinasyonlar (video+views, 3'lü
   short+video+views) çalışıyor.
10. **Kanal takipçilerinin LİSTESİ** (2026-12-02, TEST_RESULTS §19) —
   yalnız SAYI var (header); liste yalnız kanal sahibinin oturumunda.
   Tam abonelik listesi de yok; KAMUYA AÇIK tek izdüşüm: featured channels
   (`browse(channelId, params=b64({2:"channels"}))` — küratörlü liste,
   ölçüldü: Lofi Girl 5, MrSuicideSheep 2).
11. **Kullanıcının kanaldaki yorumları ucu** (2026-12-02, TEST_RESULTS §19)
   — mobil uygulamanın 'bu kişinin bu kanaldaki son ~3 yorumu' sheet'inin
   InnerTube ucu bulunamadı (browse user + params=comments → profil sheet,
   token About paneline çıkıyor). PRATİK YOL: youtube_comments_fast.py
   v1.2.0 --author (kanalın tüm yorumlarını hızla çek + yazarda süz).
12. **Dev kanallarda Oldest çipi** (2026-12-02, TEST_RESULTS §18) — CNN
   (170K uzun video) Oldest çip continuation'ı BOŞ dönüyor (reload zinciri
   boş); küçük/orta kanallarda (TEDx) ÇALIŞIYOR. Dev kanal Videos yürüyüşü
   tek uçlu (Latest) kalır.
