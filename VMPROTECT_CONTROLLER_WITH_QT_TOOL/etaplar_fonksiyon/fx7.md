# FX-7 — Listeden fonksiyon seçme: "deneme" (ilk satır)

**Yöntem:** Dialog listesinin **ilk satırı** bu exe'de `deneme` fonksiyonudur.
Satır seçimi XTEST tıklamasıyla: `xclick(530, 464)` → ajan kapatılır → 3 sn →
yeni kısa oturumla doğrulama.

**Doğrulama (bellek):** seçim, dialogun **Address QLineEdit** alanına
yazılan adresten okunur (SS/OCR'siz):
```python
r = s.cmd({"cmd":"find","class":"QLineEdit"})     # rect ile Address alanı seçilir
r = s.cmd({"cmd":"propget","addr":"<AddressQLineEdit>","prop":"text"})
# → "0000000140001000"    ← deneme'nin adresi (0x140001000)
```
```
ETAP7 Address metni: '0000000140001000' (0000000140001000 = deneme adresi)
                               ← kanit_fonksiyon/fxZINCIR.log
```

**Adres neden "deneme"? (çapraz kontrol, PE):** hedef exe'nin .rdata
isim tablosunda **[fonksiyon RVA 0x1000 ↔ isim RVA 0x3A17 = "deneme"]**
eşleşmesi var — 0x140001000 = görüntü tabanı + .text'in ilk fonksiyonu.
Yani listedeki ilk satırın adresi, PE isim tablosundan bağımsız olarak
doğrulanabilir. Qt belleğinde UTF-16 "deneme" listesi girdisi de bulunur.

**Kontrol:** Address propget text = "0000000140001000".

Kanıt SS: `ss_fonksiyon/etap7_deneme_secili.png` (yalnız insan kanıtı).
Deney notu: `settext` (Qt çağrısıyla arama kutusuna yazma) Search alanında
işlemedi (`settext 'deneme': False` — fx4.log); **XTEST satır tıklaması**
güvenilir yoldur.
