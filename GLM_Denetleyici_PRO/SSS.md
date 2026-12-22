# SSS — GLM_Denetleyici_PRO v2.0

## Genel

**S: Bu GLM_Manager'ın yerine mi geçiyor?**
Hayır — kardeş araçlar. GLM_Manager hesap YÖNETİMİ (sandbox kurtarma, kota,
arşiv) yapar; GLM_Denetleyici_PRO DENETİM yapar: döngü-dedektörü, teslimat
bütünlüğü, dev-repo guard, MOD-A/B/C/D hattı ve denetçi beyne girdi paketi.
Auth keşfi (X-WebUI-CSRF) ikisinde ortaktır.

**S: Tek dosya mı paket mi indireyim?**
AI ajanıysan sparse klasör (paket + docs + skill birlikte) en iyisi; hızlı
elle kullanımda tek dosya yeter. CLI'ları birebir aynı (her derlemede parite
testi: `tools/build_single.py --check`).

**S: Neden `--last 50` varsayılanı?**
50+ mesajlı sohbetlerde analiz derinliğini pencereye sıkıştırır (beynin
bağlam bütçesi); TAM döküm yine yazılır — kanıt kaybı yok. Kullanıcı isterse
`--last 200`/`--last 0` (hepsi) ile açılır.

## Kimlik

**S: Token nereden?** chat.z.ai açıkken DevTools → Network → herhangi bir
`/api/v1/` isteğinin `Authorization: Bearer eyJ...` başlığı; ayrıca
Application → Cookies → `__Secure-owui_refresh`. Ömür ~60 dk; refresh ~30 gün.

**S: `--account "Hesap 9"` nasıl çalışıyor?** accounts.json (glm-model-switcher
v2: `accounts[]` içinde `name/email/token/owui`) okunur, eşleşen hesabın
token+owui'si kullanılır. Seçici: `"Hesap 9"`, `"9"` (sıra), e-posta
alt-dizesi. Tokenler log'a ASLA tam basılmaz.

**S: 401 + refresh de 401 ne demek?** owui bayatladı (30 gün doldu / oturum
kapandı) → tarayıcıdan taze değer al. Araç uydurma token üretmez, DURUR.

## Çekim

**S: TIP 1 ile TIP 2 ne fark?** TIP 1: kullanıcı+AI mesajları, planlar, görev
listeleri (temiz okuma). TIP 2: + düşünce süreci (reasoning), çalıştırılan
komutlar (tool_calls, tam argümanlar), dosya blokları — iddia "şunu koştum"
dediğinde kanıt TIP 2'dedir.

**S: Alternatif dallar ne?** z.ai sohbeti ağaçtır (yeniden üretimler dal
açar). Aktif yol analiz edilir; tam döküm dalları da yazar (yanlışlıkla
kayıp kalmaz).

**S: `--find-title` nasıl?** Linke/ide erişilemiyorsa başlık kelimeleriyle
sohbet listesini sayfa sayfa tarar. `list-chats` alt komutu tüm listeyi basar.

## Teslimat

**S: "TEMİZ (testzip)" ne demek?** İndirilen ZIP'in her üyesi CRC doğrulandı
(v1.0'da elle `unzip -t` yapılan işlem artık otomatik). `BOZUK` görürsen
teslimat bozuk — bulgu.

**S: Dosya sayısı binlerce çıkıyor?** Storage API her assistant turunun
üretim sürümünü tutar (H9: 1119). `--filter` ile yalnız gerekenleri indir;
liste her koşumda tamdır.

**S: rar dosyaları?** Liste + indirme yapılır; bütünlük için sandbox'ta
`unrar`/`7z` gerekir (yoksa dürüstçe "KONTROL YOK (aracı yok)" yazar).

## GitHub

**S: "BELİRSİZ (kota?)" nedir?** Bu IP anonim GitHub kotasını tüketmiş (60/sa)
— araç kota 403'ünü "repo yok" sanMAZ, durumu BELİRSİZ işaretler.
`GITHUB_TOKEN=...` ile koşarsan gerçek yanıtı alır.

**S: Dev-repo guard neden var?** `--clone` açıkken 541MB'lik AI_TOOLS veya
1,4GB'lik repoları klonlamaya kalkmak saatleri yer. Guard (>512MB default)
dürüstçe atlar + sparse reçetesi yazar. Yükselt: `--max-repo-mb 2000`.

**S: sparse mod ne getiriyor?** `--clone-mode sparse --sparse-dirs src,docs`:
blob-filtreli klon, yalnız istenen klasörler iner (kullanıcı reçetesi: clone
--filter=blob:none + sparse-checkout cone). Git engelliyse zip-carve yedeği.

## Döngü-dedektörü

**S: Ne ölçer?** Altı sinyal ailesi: (1) kullanıcının aynı isteği yinelemesi,
(2) farklı turlarda tekrarlanan "yaptım/çalışıyor" iddiaları, (3) "sıradaki
tur/sonraki adımda" erteleme dili, (4) son görev listesinde AÇIK kalan
maddeler, (5) özür yoğunluğu, (6) 429/timeout darbeleri. Hüküm vermez —
beynin F3/F4 girdisidir.

**S: Yanlış pozitif olabilir mi?** Evet (ör. "çalışıyor" kelimesi normal
cümlede) — bu yüzden rapor HER satırı mesaj numarasıyla işaretler; denetçi
dökümde o mesaja bakarak hükmeder. Mekanik katman = aday listesi, jüri değil.

## Sorunlar

**S: Ağ yavaş / koptu?** `doctor` → chat.z.ai ve GitHub kota durumu. Derken
araç 1.2/2.4/3.6 sn geri çekilir; sürüyorsa IP değişimi (Net_VPN araçları).

**S: Disk şişti?** `--files`'sız liste modu kullan; indirme gerekiyorsa
`--filter`. H9 tarzı sohbetler GB'larca dosya barındırabilir.

**S: Aracı kendim yamalayabilir miyim?** Tek-dosyayı değil —
`glm_denetci_pro/*.py`'yi yamala, `python3 tools/build_single.py` ile tek
dosyayı YENİDEN ÜRET (parite testi zaten zorunlu).
