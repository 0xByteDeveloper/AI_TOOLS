# FX-9 — Compilation Type = ULTRA (Mutation + Virtualization)

**Yöntem:** Fonksiyon eklendikten sonra sağ panel = **property grid**
(Protection kategorisi). Önce `deneme` düğümü listeden seçilir:
`xclick(225, 154)`. Sonra değer hücresi (x=715) **çift tıklanır** —
Compilation Type satırı **y≈145**; çift tık döngüsel ilerletir:
**Virtualization → Mutation → Ultra (Mutation + Virtualization)** (2 çift-tık).

```python
s.cmd({"cmd":"xclick","x":715,"y":145}); time.sleep(0.3)
s.cmd({"cmd":"xclick","x":715,"y":145})
stopsess(s); time.sleep(3)      # editör ajansız işlesin
```

**Doğrulama 1 (bellek — enum):** sağ panelde `CompilationTypeProperty`
vardır; alanları bellekten okunur:
```
0x7ffffe8763d0 fields=[{'off':24,'value':'CompilationType'},
  {'off':48,'value':'CompilationTypeHelp'}, {'off':96,'value':'None'},
  {'off':104,'value':'Virtualization'}, {'off':112,'value':'Mutation'},
  {'off':120,'value':'Ultra (Mutation + Virtualization)'}]
                                        ← kanit_fonksiyon/fx4.log
```
Değer `peek(CompilationTypeProperty + 0x50, 4)` ile okunur:
None=0, Virtualization=1, Mutation=2, **Ultra=3** (fx6c.log: CT(+0x50) izleme).

**Doğrulama 2 (VLM görsel teyit — insan kanıtı sınıfında):**
```
grid kontrol:  "Yes. CompilationType = **Virtualization**, Complexity = **Default**."
cift-tik #1: CT = "Mutation"
cift-tik #2: CT = "Ultra (Mutation + Virtualization)"    ← kanit_fonksiyon/fx6d.log
```

**Kontrol:** değer **"Ultra (Mutation + Virtualization)"** (Virtualization
değil — 2 çift-tık gerekir).

Kanıt SS: `ss_fonksiyon/etap9_compilation_type_ultra.png`.
Sürücü: `scripts/fx6d_ayar.py` (CT bölümü — en fazla 5 çift-tık turu).
