# FX-2 — Options sekmesi seçimi (aynı koordinat, farklı doğrulama)

**Yöntem:** 2. TAB ağacı (`QTreeView objectName=project`, rect 65,87,320×893)
üzerinde **Options** satırı: `xclick(225, 229)`. Kısa-oturum deseni: tıklama
kısa ajan oturumunda gönderilir → ajan kapatılır (ptrace UI olayını
geciktirir) → 3 sn bekle → yeni kısa oturumla doğrulanır.

**Doğrulama (bellek):**
```python
r = s.cmd({"cmd":"propget","addr":"<QStackedWidget>","prop":"currentIndex"})
# → 4   (Options sayfası = 4. içerik sayfası)
```
`kanit_fonksiyon/fxZINCIR.log` — `ETAP2 Options idx=4`.

**Not:** Options zincirindeki etap 3 ile birebir aynı yöntem (bkz.
`etaplar/etap3.md`); fonksiyon zinciri için tekrarlanır çünkü taze süreçte
her zincir kendi başına koşar.

Kanıt SS: `ss_fonksiyon/etap2_options_secili.png`.
Kanıt SS: `ss_fonksiyon/etap3_options_listesi.png` (sonraki etapla birlikte).
Ajan oturumu kaydı: `kanit_fonksiyon/fxZ_e2v_agent.jsonl`.
