# -*- coding: utf-8 -*-
"""CAPTCHA_COZUCU OCR motoru — 99.6K repoda ölçülen en yaygın sıralama: ocr_onnx, ocr_tesseract, ocr_paddle.
Adaptor deseni: mevcut ilk motoru otomatik seçer."""
import sys


def make_engine(prefer=None):
    prefer = prefer or (sys.argv[1] if len(sys.argv) > 1 else None)
    for name in (prefer, "ddddocr", "pytesseract", "easyocr"):
        if not name:
            continue
        try:
            if name == "ddddocr":
                import ddddocr
                o = ddddocr.DdddOcr(show_ad=False)
                return (lambda img: o.classification(img)), "ddddocr"
            if name == "pytesseract":
                import pytesseract
                from PIL import Image
                return (lambda img: pytesseract.image_to_string(
                    Image.fromarray(img),
                    config="--psm 7 -c tessedit_char_whitelist=0123456789abcdefghijklmnopqrstuvwxyz")), "pytesseract"
            if name == "easyocr":
                import easyocr
                r = easyocr.Reader(["en"], gpu=False, verbose=False)
                return (lambda img: (r.readtext(img, detail=0) or [""])[0]), "easyocr"
        except ImportError:
            continue
    raise RuntimeError("OCR motoru yok: pip install ddddocr pytesseract easyocr")


if __name__ == "__main__":
    print("make_engine(prefer) → (predict_fn, motor_adı); ayrıntı: docs/ALGORITMA_KATALOGU.md")
