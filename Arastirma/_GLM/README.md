# Arastirma/_GLM — GLM (chat.z.ai) Sohbet Arşivi & Proje Panosu

Bu klasör, **13 GLM hesabının tamamından çekilen 898 sohbetin** proje haritasını ve
şifrelenmiş tam metin arşivini içerir. Çekim, kendi hesap token'larınla
(`__Secure-owui_refresh` + `/api/v1/auths/refresh` → `/api/v1/chats` +
`/api/v1/chats/{id}/messages/batch` uçlarıyla) yapıldı — aracın kendisi
repo kökündeki [`GLM_Manager/`](../../GLM_Manager/) klasöründe.

## İçindekiler

| Dosya | Ne |
|---|---|
| `index.html` | **Proje panosu** — 13 hesap, 898 sohbet, 27 proje ailesi, 10.664 mesaj. Sekmeler: Genel Bakış / Projeler / Hesaplar + canlı arama. Her sohbet satırı tıklanabilir: doğrudan `https://chat.z.ai/chat/<id>` sohbetine gider. |
| `glm_sohbet_arsivi.part1.rar` | Tam sohbet dökümleri — şifreli RAR hacim 1 (90 MB) |
| `glm_sohbet_arsivi.part2.rar` | Tam sohbet dökümleri — şifreli RAR hacim 2 |
| `Packer_Finder/` | **Packer finder projelerinin birleşik kaynak kodu** (7 parça: vmpdet C++ dedektör v4–v8, TEK_PROJE vmp394 Python çözücü, QT sürücü, yamalı motor, i4MConsoleLoader, kumbara betikleri) — envanter ve chat linkleri için `Packer_Finder/README.md` |
| `README.md` | Bu dosya |

## Pano nasıl görüntülenir?

`index.html` tek dosyadır, ek bağımlılık istemez:

- En kolayı: dosyayı indirip tarayıcıda aç (çift tık).
- GitHub içinde: `index.html` → sağ üst **Download raw file**, sonra yerelde aç.
- Panoda sohbet linkleri tıklanabilir; linkler senin chat.z.ai hesabınla açıkken o sohbeti açar.

## Şifreli arşiv nasıl açılır?

1. İki `.rar` hacmini **aynı klasöre** indir.
2. WinRAR / 7-Zip / unrar ile `part1`'i aç (hacimler otomatik birleşir).
3. Parola: **repoda tutulmaz** (repo herkese açık) — panoyu hazırlayan oturumda
   ayrıca iletildi.
4. Arşiv biçimi: RAR5, `-m5` + solid, başlık + veri AES şifrelemesi (`-hp`).
   Yanlış parolayla açılırsa dosya listesi bile görünmez.

### Arşiv içeriği

- `glm_sohbetleri/<Hesap>/chats/<başlık>__<sohbetID-ilk-8>.txt` —
  her sohbetin **tam dökümü**: kullanıcı + AI mesajları kronolojik,
  **Thought Process ve Ran commands dahil**.
- `glm_sohbetleri/<Hesap>/_account_index.json` — hesap başına sohbet indeksi.
- `glm_sohbetleri/proje_haritasi.json` — panoyla aynı hesap/proje/sohbet eşleşmesi (makine okunur).
- `BENIOKU.txt` — arşiv içi açıklama.

## Kapsam istatistikleri

- **13 hesap** tarandı (12'sinde sohbet var, 1'i boş; `Hesap 13` hiç kullanılmamış).
- **898 sohbet**, toplam **10.664 mesaj**; tarih aralığı **05.08.2025 – 17.12.2026**.
- Sohbetler 27 **proje ailesine** gruplandı (MVPimguiForm, Metin2 C++ araçları,
  FuncFinder/RTTI/PDB, DLL enjeksiyon kiti, UniversalObfuscator, koruma/lisans
  sistemleri, pipe/heartbeat mimarisi, Metin2 Web 3D MMORPG, z.ai orkestratör,
  AI_TOOLS repo araştırmaları, Arena.ai otomasyonu ve daha fazlası).
- Bazı projeler **çok hesaplıdır** — panoda "çok hesaplı" etiketiyle ve katkı veren
  hesap çipleriyle gösterilir (ör. MVPimguiForm: Hesap 1, 2, 3, 4, 11).

## Nasıl üretildi? (tekrarlanabilirlik)

1. `GLM_Manager` (`python3 glm_manager.py login --accounts accounts.json --refresh`)
   ile 13 hesap `__Secure-owui_refresh` üzerinden yenilendi.
2. Sayfa sayfa `/api/v1/chats/` listesi (toplam 898) + her sohbet için
   `/api/v1/chats/{id}` ağacı + `messages/batch` (30'luk paket) ile tam içerik çekildi.
3. Sohbetler başlık + ilk mesaj sinyallerine göre proje ailelerine gruplandı;
   her sohbet panoda listelenir (grubu "Çeşitli" olanlar dahil).
4. Tam dökümler şifreli RAR'a kondu; pano `index.html` üretildi.
