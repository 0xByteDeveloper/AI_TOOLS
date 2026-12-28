# FX-5 — FUNCTIONS FOR PROTECTION sekmesi

**Yöntem:** 2. TAB ağacında (QTreeView `project`) **ilk düğüm** = Functions
for Protection satırı → `xclick(225, 117)` (kısa-oturum deseni: gönder →
ajan kapat → 3 sn → doğrula).

**Doğrulama 1 (sayfa):** merkez QStackedWidget `currentIndex` = **1**
(Functions for Protection = 1. içerik sayfası; Options = 4 idi).
```
ETAP5 Functions idx=1          ← kanit_fonksiyon/fxZINCIR.log
```

**Doğrulama 2 (araç çubuğu düğmesi görünür oldu):**
```python
r = s.cmd({"cmd":"find","text":"AddFunction"})
# → QToolButton "AddFunction" rect gx=389 gy=47 w=117 h=27, visible=True
r = s.cmd({"cmd":"geo","addr":"<AddFunction>"})
# → ekran koordinatı (araç çubuğu = geo + 26 başlık ofseti): merkez (447, 60)
```
Options sayfasındayken aynı düğme `visible=False` idi (fx3b.log) — düğmenin
görünürlüğü sayfa değişiminin bellek-düzeyi kanıtıdır.
```
AddFunction dugmesi vis=True    ← kanit_fonksiyon/fxZINCIR.log
AddFunction geo: (447,60)
```

**Kontrol:** currentIndex=1 + AddButton visible=True + geo merkez (447,60).

Kanıt SS: `ss_fonksiyon/etap5_functions_for_protection.png`.
