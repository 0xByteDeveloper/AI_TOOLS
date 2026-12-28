# FX-8 — Fonksiyonu EKLE (diyalogdaki AddFunction düğmesi)

**Yöntem:** Dialogun kendi **AddFunction** QPushButton'ı (rect gx=888 gy=667
w=114 h=32 → ekran merkez **(945, 683)**) XTEST ile tıklanır → ajan kapatılır.

**Doğrulama (X11 pencere envanteri — SS'siz kanıt):** her 1 sn'de `xwinlist`
sorgulanır; **"AddFunction" penceresinin KAYBOLMASI = eylemin alındığının
kanıtı** (düğme tıklaması dialogu kapatır):
```
dialog KAPANDI (~1 sn)                  ← kanit_fonksiyon/fxZINCIR.log
ETAP8 dialog kapandi mi: True
```

**Doğrulama 2 (ana form başlığı):** fonksiyon projeye eklenince proje
"değişmiş" olur — başlıkta yıldız belirir:
```
ana form basligi: 'KonsolHelloworld_x64.exe.vmp* — VMProtect Ultimate [registered]'
                                        ← fxZINCIR.log (yildiz = proje degisikligi)
```

**Doğrulama 3 (liste içeriği):** Functions for Protection sayfasında 1
girdi (deneme) + sağ panelde property grid (Protection kategorisi:
Compilation Type / Complexity) — FX-9'da kullanılır.

**Kontrol:** dialog X11'de kapandı + başlıkta `*` + listede 1 fonksiyon.

Kanıt SS: `ss_fonksiyon/etap8_fonksiyon_eklendi.png` (liste + sağ panel).

Teknik not: tıklama ajan oturumundayken gecikebilir (ptrace); ilk tıkta
kapanmazsa 1 sn arayla tekrar gönderilir (`fxZINCIR.py` ETAP 8 bloğu —
en fazla 2. deneme gerekli oldu).
