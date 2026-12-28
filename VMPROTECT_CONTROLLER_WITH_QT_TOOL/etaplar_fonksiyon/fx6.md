# FX-6 — AddFunction düğmesi → FONKSİYON DİYALOGU (modal)

**Yöntem:** AddFunction QToolButton'ı XTEST ile tıklanır:
`xclick(447, 60)` → ajan kapatılır → 5 sn beklenir (dialog açılırken ptrace
olmamalı).

**Doğrulama 1 (X11 pencere envanteri):** `xwinlist` çıktısında yeni satır:
**"AddFunction"** adlı **640×400** modal pencere (örnek koşuda win id
`0x2800007`).
```
dialog pencere: 0x2800007    ← kanit_fonksiyon/fxZINCIR.log
```

**Doğrulama 2 (bellek yapısı):** dialog açıkken ajanla çözülen yapı —
`FunctionDialog` (QDialog) + içinde:
- **Address:** QLabel + QLineEdit (sağ üst; rect gx≈530, gy≈310-325)
- **tabcontrol:** `functions` ve `options` sekmeleri
- **functions sekmesi:** Search QLineEdit + fonksiyon listesi
  (QTreeView, rect gx=490 gy=431 w=620 h=226) + **AddFunction/Cancel**
  QPushButton'ları (AddFunction rect gx=888 gy=667 w=114 h=32)

Dialog açıkken toplam **155 widget'ın tam bellek envanteri**:
`kanit_fonksiyon/fx3b_dialog.json` (sınıf + rect + adres + metin alanları).
Keşif koşusu ayrıntıları: `kanit_fonksiyon/fx4.log` —
`FunctionDialog: 1 -> {'x': 480, 'y': 309, 'w': 640, 'h': 400}`,
`SearchLineEdit: 0x7fffff23ac60`, `dialog QTreeView: 0x7fffff22d410`,
`Address QLineEdit: 0x7fffff21bd70`.

**Kontrol:** xwinlist'te AddFunction penceresi VAR + ajanla FunctionDialog=1.

Kanıt SS: `ss_fonksiyon/etap6_add_function_dialog.png`.
