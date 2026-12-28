# FX-3 — Options özellik envanteri (bellekten)

**Yöntem:** `objects class=BoolProperty` ile tüm Boolean özellikler
bellekten listelenir; her birinin değer baytı `peek(+0x38, 1)` ile okunur.
Özellik adları, nesnenin alan dizisindeki string'lerden çözülür.

**Bulunan başlangıç durumu (bu koşu):**
| Özellik | peek (+0x38) |
|---|---|
| MemoryProtection | 1 (Yes) |
| ImportProtection | 1 (Yes) |
| ResourceProtection | 1 (Yes) |
| PackOutputFile | 1 (Yes) |
| VirtualizationTools | 0 (No) |
| StripDebugInfo | 1 (Yes) |

`kanit_fonksiyon/fxZINCIR.log` —
`ETAP3 degerler: {"MemoryProtection": 1, ..., "VirtualizationTools": 0, ...}`

Komut kaydı: `kanit_fonksiyon/fxZ_e2v_agent.jsonl` (objects + peek yanıtları).

Kanıt SS: `ss_fonksiyon/etap3_options_listesi.png` (yalnız insan kanıtı).
