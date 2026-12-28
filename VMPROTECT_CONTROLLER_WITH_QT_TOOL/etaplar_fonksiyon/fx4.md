# FX-4 — TÜM özellikleri kapatma (Virtualization Tools DAHİL — zincir 1'den FARK)

**Yöntem:** Gerçek UI çift-tık toggle (çekirdeğe yazan yol; `poke` YETMEZ —
Options zinciri etap 5'te kanıtlandı). Her Yes hücresi değer kolonunda
(x=715) iki kez `xclick` ile tıklanır (~1 sn ara); **tıklamalar kısa ajan
oturumunda gönderilir, sonra ajan kapatılır** ki combobox editörü serbest
işlesin; doğrulama yeni oturumla peek ile yapılır. Kapanmayan kalırsa tur
tekrarlanır (`fxZINCIR.py` — `toggle_all_off` + en fazla 4 tur).

**Satır y'leri (kalibrasyonlu):** MemoryProtection:243, ImportProtection:268,
ResourceProtection:293, PackOutputFile:318, VirtualizationTools:418,
StripDebugInfo:493 (`kanit_fonksiyon/fx2.log` — değişim bantlarından:
(240,247), (265,272), (290,297), (315,322), (415,422), (490,497)).

**Sonuç (bu koşu):**
```
ETAP4 tur 1:  {'MemoryProtection': 0, 'ImportProtection': 0,
               'ResourceProtection': 0, 'PackOutputFile': 0,
               'VirtualizationTools': 0, 'StripDebugInfo': 0}
```

**KRİTİK FARK (Options zincirine göre):** Bu zincirde **etap "yalnız
Virtualization açma" YAPILMAZ** — Virtualization Tools kapalı kalır. Hiçbir
genel koruma seçeneği açık olmayacak; tek koruma, eklenecek fonksiyonun
kendi Compilation Type/Complexity ayarı olacak.

**Kontrol:** 6/6 kritik özellik peek=0. `kanit_fonksiyon/fxZINCIR.log` —
`ETAP4 SONUC: {... hepsi 0}`.

Kanıt SS: `ss_fonksiyon/etap4_tum_ozellikler_kapali.png`.
