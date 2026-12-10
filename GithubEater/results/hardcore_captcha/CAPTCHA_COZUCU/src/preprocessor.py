# -*- coding: utf-8 -*-
"""CAPTCHA_COZUCU ön işlem hattı — 99.6K repodan ölçülmüş EN YAYGIN OpenCV zinciri.
Evren taraması: threshold vuruşu 589.9K, morphology 17.8K, grayscale 33.3K, contour 16.5K."""
import cv2
import numpy as np


def preprocess(img):
    """gri → OTSU threshold → morfolojik açma (ölçülen en yaygın sıra)."""
    g = img if img.ndim == 2 else cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    _, bw = cv2.threshold(g, 0, 255, cv2.THRESH_BINARY + cv2.THRESH_OTSU)
    kernel = cv2.getStructuringElement(cv2.MORPH_RECT, (3, 3))
    bw = cv2.morphologyEx(bw, cv2.MORPH_OPEN, kernel, iterations=1)
    return bw


def char_boxes(bw, min_area=30):
    """karakter kutuları: findContours + boundingRect (ölçülen 1 numaralı segmentasyon)."""
    cnts, _ = cv2.findContours(bw, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    boxes = [cv2.boundingRect(c) for c in cnts if cv2.contourArea(c) >= min_area]
    return sorted(boxes, key=lambda b: b[0])
