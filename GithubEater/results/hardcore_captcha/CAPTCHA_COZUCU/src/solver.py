# -*- coding: utf-8 -*-
"""CAPTCHA_COZUCU orkestratör — preprocess → segment → OCR → (yedek) çözücü-API.
Ölçüm: çözücü-API istemcileri 598 repoda görüldü (2captcha/capsolver/...).
Evren: 99.6K repo · Yaygın ekosistem: @types/node, typescript, @vitejs, numpy, @types/react, @types/react-dom, react, vite"""
from preprocessor import preprocess, char_boxes


def solve(img, ocr_fn):
    bw = preprocess(img)
    parts = [ocr_fn(bw[y:y + h, x:x + w]) for x, y, w, h in char_boxes(bw)]
    return "".join(str(p) for p in parts).strip()
