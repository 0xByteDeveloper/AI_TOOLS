# UNPACKER_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **29.8K repo / 608.1M satır
kaynak kodun canlı analizinden** sentezlenen unpacker laboratuvar iskeleti.
Tema: UPX, mprotect/VirtualProtect hook, opcode tabloları, IAT rebuild.

- Analiz kapsamı: 89.1K MB tarball indirildi, 2.8M kod dosyası satır satır tarandı.
- Ölçülen en yaygın motor: `iat_rebuild`
- `harvest/`: analiz sırasında hasat edilen 143 gerçek unpacker kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre pe_info → is_packed → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
