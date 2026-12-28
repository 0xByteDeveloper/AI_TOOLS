# FX-1 — exe yükleme (argv) + içerik sayfası yığını

**Yöntem:** VMProtect `wine64 VMProtect.exe C:\work\KonsolHelloworld_x64.exe`
argv'siyle başlatıldı (karşılama ekranındaki "Open..." + modal QFileDialog
yolu Wine 10 altında hedefi ÇÖKERTTİĞİ için kullanılmaz). Ajan
(UniversalMVPUIAlgorithm_QT V3.5) `attach` + `analyze` + `forms` ile bellek
düzeyinde bağlandı. Ekran görüntüsü analizi **kullanılmadı**.

**Bulunanlar (bellek düzeyinde):**
- Ana form: `MainWindow`, başlık **"KonsolHelloworld_x64.exe.vmp — VMProtect
  Ultimate [registered]"** — exe'nin yüklendiği başlıktan kanıtlanır.
- Merkez içerik yığını: `QStackedWidget` (**rect gx=386**) — ilerleyen etaplarda
  sayfa değişimi bu yığının `currentIndex` özelliğiyle doğrulanacak; adresi
  zincir boyunca taşınır (`fxZINCIR_state.json`).
- Widget sayısı ≈117 (boş GUI'ye göre artış — proje varsayılanlarla oluşturuldu,
  elle yazılmış .vmp DEĞİL).

**Kanıt (SS'siz):** `kanit_fonksiyon/fxZINCIR.log` —
`ETAP1 baslik: 'KonsolHelloworld_x64.exe.vmp — VMProtect Ultimate [registered]'`.

Kanıt SS (yalnız insan kanıtı): `ss_fonksiyon/etap1_exe_yuklu.png`.
Detay sürücü: `scripts/fxZINCIR.py` ("ETAP 1" bloğu).
