# GODMOD_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **43.2K repo / 727.3M satır
kaynak kodun canlı analizinden** sentezlenen packer-tespit laboratuvarı.
Kaynak: unpackerlist.md KALAN havuzu (70.864 benzersiz DEEP evreninin öncece
işlenmemiş kısmı; godmod2 pipeline koşusu 27.015'ini yedi).
Tema: unpacker/packer tespiti — VMProtect/Themida, OEP/IAT, PE meta, entropy,
.NET obfuscator, dex dump, PyInstaller/pyc, asar/bytenode, JS deobfuscator,
wxapkg, kurulum çıkarıcı, firmware, oyun motoru, kripto.

- Analiz kapsamı: 81.2K MB tarball indirildi, 3.8M kod dosyası satır satır tarandı.
- Ölçülen en yaygın kanal: `sig_scan`
- `harvest/`: analiz sırasında hasat edilen 125 gerçek unpacker/tespit kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre entropy → sections → detect → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
