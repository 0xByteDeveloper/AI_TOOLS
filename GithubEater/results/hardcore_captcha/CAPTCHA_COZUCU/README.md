# CAPTCHA_COZUCU
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **99.6K repo / 2.0G satır
kaynak kodun canlı analizinden** sentezlenen captcha çözücü proje iskeleti.

- Analiz kapsamı: 298.8K MB tarball indirildi, 9.4M kod dosyası satır satır tarandı.
- Ölçülen en yaygın OCR motoru: `ocr_onnx`
- `harvest/`: analiz sırasında hasat edilen 131 gerçek çözücü kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre ön işlem → segment → OCR zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.solver`.
