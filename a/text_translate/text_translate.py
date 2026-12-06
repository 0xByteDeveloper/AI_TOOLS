#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
TEXT_TRANSLATE v1.0.0 — ücretsiz çeviri motorları TEK araçta (AI/Python sürümü)

İnternetteki ücretsiz çeviri (translate) API'leri tek Python dosyasında,
S-tier kalite sıralamalı. Kullanıcının isteği: "Google Chrome'daki çeviri
olayını browsersiz çevirme olarak ekle" — `google` motoru tam olarak bu:
Chrome'un kullandığı çeviri motoru (translate.googleapis.com translate_a,
client=gtx) tarayıcısız, anahtarsız.

Motorlar:
  google          S   Chrome'un çeviri motoru (gtx uç noktası) — anahtarsız,
                      249 dil, otomatik dil algılama + alternatif çeviriler +
                      sözlük + transliterasyon. Verimerkezi IP'lerde captcha
                      atarsa WARP/ev IP'si veya --proxy önerilir.
  deepl           S   DeepL API Free (api-free.deepl.com) — ANAHTARLI ücretsiz
                      kota: 500.000 karakter/ay (deepl.com/pro#api ücretsiz
                      kayıt). En doğal çeviri; ~30 dil.
  mymemory        A-  MyMemory (api.mymemory.translated.net) — anahtarsız,
                      günlük 5.000 kelime; --email ile 50.000/kişisel.
  libretranslate  B   LibreTranslate — self-host (Docker: libretranslate/
                      libretranslate) SINIRSIZ ücretsiz; --url ile kendi
                      sunucun. 2026'da genel örnekler çoğunlukla kapalı.
  apertium        C   Apertium APy (www.apertium.org/apy) — anahtarsız,
                      kural tabanlı (çeviri bilim), sınırlı dil çiftleri.

Öntanımlı `auto` motoru zincirlenir: google → mymemory → deepl →
libretranslate → apertium (biri düşerse sıradaki devralır).

Kullanım:
  python3 text_translate.py "Merhaba dünya" -t en          # auto → google
  python3 text_translate.py "Hello" -t tr                  # İngilizce→Türkçe
  python3 text_translate.py "Guten Tag" -f de -t es
  python3 text_translate.py "..." -e mymemory               # MyMemory
  python3 text_translate.py "..." -e deepl --api-key ...   # DeepL free key
  python3 text_translate.py "..." -e libretranslate --url http://127.0.0.1:5000
  python3 text_translate.py --detect "これはペンです"        # dil tespiti
  python3 text_translate.py "star" -t tr --dict --alternates  # sözlük+alternatif
  python3 text_translate.py --file makale.txt -t en -o makale_en.txt
  python3 text_translate.py "..." -t ru --translit          # rusça harf okunuşu
  python3 text_translate.py "..." --proxy socks5h://127.0.0.1:1080
  python3 text_translate.py --list-engines
  python3 text_translate.py --list-langs google
  python3 text_translate.py "..." --json                    # makine çıktısı
  python3 text_translate.py "..." -t en --speak edge        # çevir + SESLENDİR

Kütüphane olarak:
  from text_translate import translate
  r = translate("Merhaba", target="en")   # r["text"], r["detected"] ...
"""
from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import socket
import ssl
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

__version__ = "1.0.0"

_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
       "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

# ======================================================================
# Ortak: yeniden denemeli HTTP + stealth (Chrome TLS taklidi) + proxy
# ======================================================================


def _retry_urlopen(req, timeout=30, tries=3, backoff=(0.5, 1.5, 4.0)):
    """urlopen + 429/5xx için üstel geri çekilme (v1.5.1 dersleri)."""
    last = None
    for i in range(tries):
        try:
            return urllib.request.urlopen(req, timeout=timeout)
        except urllib.error.HTTPError as e:
            if e.code == 429 or e.code >= 500:
                last = e
                if i + 1 < tries:
                    time.sleep(backoff[min(i, len(backoff) - 1)])
                    continue
            raise
        except (urllib.error.URLError, socket.timeout, ConnectionError,
                ssl.SSLError) as e:
            last = e
            if i + 1 < tries:
                time.sleep(backoff[min(i, len(backoff) - 1)])
                continue
            raise
    raise last


class EngineError(Exception):
    """Motor içinde anlamlı hata (kota, dil çifti yok, ...)."""


def _looks_captcha(body: str) -> bool:
    return ("Sorry..." in body or "unusual traffic" in body.lower()
            or "/sorry/" in body or "g-recaptcha" in body)


def _stealth_fetch(url, params=None, post=None, timeout=45, proxy=None,
                   referer="https://translate.google.com/"):
    """curl_cffi varsa Chrome TLS parmak iziyle iste; yoksa None döndür.

    Google, saf Python TLS parmak izini verimerkezi IP'lerde captcha'ya
    sokar; Chrome parmak izi + tüketici IP (ev / WARP) geçer. Bu, tool'un
    'stealth' modu — Net_Stealth/stealth_get.py ile aynı yaklaşım.
    """
    try:
        from curl_cffi import requests as cr
    except ImportError:
        return None
    proxies = None
    if proxy:
        proxies = {"http": proxy, "https": proxy}
    for _ in range(2):
        try:
            if post is not None:
                r = cr.post(url, params=params, data=post,
                            impersonate="chrome", timeout=timeout,
                            proxies=proxies, headers={"Referer": referer})
            else:
                r = cr.get(url, params=params, impersonate="chrome",
                           timeout=timeout, proxies=proxies,
                           headers={"Referer": referer})
            return getattr(r, "status_code", None) or r.status, r.text
        except Exception as e:
            if "timed out" in str(e) or "Timeout" in str(e):
                continue
            raise
    return None


# ======================================================================
# Motor 1: GOOGLE — Chrome'un çeviri motoru (client=gtx), anahtarsız
# ======================================================================

_GT_HOSTS = [
    "https://translate.googleapis.com/translate_a/single",
    "https://translate.google.com/translate_a/single",
]
_GT_MAXLEN = 1400  # GET güvenli uzunluk (URL tavanı ~2000 → pay bırak)


def _gt_split(text, mx=_GT_MAXLEN):
    """Uzun metni cümle sınırlarından parçala (TTS dersleri)."""
    parts, cur = [], ""
    for s in re.split(r"(?<=[.!?\n…])\s+", text):
        s = s.strip()
        if not s:
            continue
        if len(cur) + len(s) + 1 <= mx:
            cur = (cur + " " + s).strip()
        else:
            if cur:
                parts.append(cur)
            while len(s) > mx:  # noktasız dev paragraf → sert kes
                parts.append(s[:mx])
                s = s[mx:]
            cur = s
    if cur:
        parts.append(cur)
    return parts or [text[:mx]]


def google_translate(text, source="auto", target="en", timeout=45,
                     proxy=None, stealth="auto", want=("t",)):
    """Chrome motoru (gtx). → dict(text, detected, alternates, translit,
    dictionary, raw). want: 't','at' (alternatif), 'rm' (okunuş), 'bd' (sözlük)."""
    if not text.strip():
        raise EngineError("boş metin")
    chunks = _gt_split(text)
    out_texts, detected, translit = [], None, None
    raw_first = None
    for ci, chunk in enumerate(chunks):
        params = {"client": "gtx", "sl": source or "auto", "tl": target,
                  "dj": "1", "q": chunk}
        dt = ["t"] + [w for w in ("at", "rm", "bd") if w in want]
        qs = urllib.parse.urlencode(params)
        dtq = "&".join("dt=" + d for d in dt)
        url = "%s?%s&%s" % (_GT_HOSTS[0], qs, dtq)

        body, status = None, None
        # 1) saf istek (ev IP'lerinde çalışır; proxy verildiyse urllib socks
        #    bilmediğinden atla — stealth adımı proxy'yi kullanır)
        if stealth != "force" and not proxy:
            try:
                req = urllib.request.Request(url, headers={"User-Agent": _UA})
                r = _retry_urlopen(req, timeout=timeout, tries=2)
                body = r.read().decode("utf-8", "replace")
                status = r.status
            except urllib.error.HTTPError as e:
                body, status = e.read().decode("utf-8", "replace"), e.code
            except Exception:
                body, status = None, None
        # 2) stealth (Chrome TLS) — captcha/403/429'da; --proxy ile birleşir
        if (status != 200 or body is None or _looks_captcha(body)) and stealth != "off":
            try:
                res = _stealth_fetch(_GT_HOSTS[0], proxy=proxy,
                                     params={"client": "gtx",
                                             "sl": source or "auto",
                                             "tl": target, "dj": "1",
                                             "q": chunk, "dt": dt},
                                     timeout=timeout)
                if res:
                    status2, body2 = res
                    if status2 == 200 and body2 and not _looks_captcha(body2):
                        status, body = status2, body2
            except Exception:
                pass
        if status != 200 or body is None or _looks_captcha(body):
            hint = ("Google bu IP'ye captcha bastı. Çözüm: --proxy "
                    "socks5h://127.0.0.1:1080 (WARP: Net_VPN/warp_vpn.py "
                    "serve) veya ev IP'si, veya -e mymemory ile devam.")
            raise EngineError(hint)
        try:
            data = json.loads(body)
        except Exception:
            raise EngineError("google: JSON çözülemedi (HTTP %s): %s"
                              % (status, body[:120]))
        if isinstance(data, dict) and data.get("sentences"):
            segs = data["sentences"]
            out_texts.append("".join(s.get("trans", "") for s in segs))
            if ci == 0:
                detected = data.get("src") or detected
                tl = [s["translit"] for s in segs if s.get("translit")]
                sl = [s["src_translit"] for s in segs if s.get("src_translit")]
                translit = " | ".join(filter(None, [" ".join(sl), " ".join(tl)])) or None
            if ci == 0:
                raw_first = data
        elif isinstance(data, list) and data and isinstance(data[0], list):
            # klasik dizi yanıtı (dj=1 yoksa)
            out_texts.append("".join(x[0] for x in data[0] if x and x[0]))
            if ci == 0:
                detected = data[2] if len(data) > 2 else detected
        else:
            raise EngineError("google: beklenmedik yanıt: %s" % str(data)[:120])

    out = dict(text="\n".join(out_texts), detected=detected,
               translit=translit or None, alternates=None, dictionary=None,
               engine="google", raw=None)

    # alternatif çeviriler (dt=at) + sözlük (dt=bd) — tek kelimelik/ilk parça
    if raw_first:
        alts = raw_first.get("alternative_translations")
        if alts:
            merged = []
            for a in alts:
                merged += [w.get("word_postproc") for w in a.get("alternative", [])
                           if w.get("word_postproc")]
            out["alternates"] = merged[:12] or None
        d = raw_first.get("dict")
        if d:
            entries = []
            for pos in d[:6]:
                terms = pos.get("terms", [])[:8]
                entry = [{"word": e.get("word"), "score": e.get("score"),
                          "reverse": e.get("reverse_translation", [])[:4]}
                         for e in pos.get("entry", [])[:4] if e.get("word")]
                entries.append({"pos": pos.get("pos"), "terms": terms,
                                "entries": entry})
            out["dictionary"] = entries or None
    return out


def google_detect(text, timeout=45, proxy=None):
    """Dil tespiti: gtx sl=auto → algılanan kod + güven skoru."""
    r = google_translate(text[:400], source="auto", target="en",
                         timeout=timeout, proxy=proxy, want=("t",))
    return r.get("detected") or "?"


# Chrome motorunun desteklediği diller (translate.google.com motoru = aynı;
# 2026: 249 dil; sık kullanılanlar burada — liste canlı olarak
# doğrulanamaz, gtx'in dil listesi uç noktası yoktur).
GOOGLE_LANGS = {
    "tr": "Türkçe", "en": "İngilizce", "de": "Almanca", "fr": "Fransızca",
    "es": "İspanyolca", "it": "İtalyanca", "pt": "Portekizce",
    "ru": "Rusça", "ar": "Arapça", "fa": "Farsça", "zh-CN": "Çince (Basit)",
    "zh-TW": "Çince (Geleneksel)", "ja": "Japonca", "ko": "Korece",
    "hi": "Hintçe", "ur": "Urduca", "id": "Endonezce", "ms": "Malayca",
    "th": "Tayca", "vi": "Vietnamca", "nl": "Felemenkçe", "pl": "Lehçe",
    "uk": "Ukraynaca", "el": "Yunanca", "he": "İbranice", "hu": "Macarca",
    "cs": "Çekçe", "sk": "Slovakça", "ro": "Rumence", "bg": "Bulgarca",
    "sr": "Sırpça", "hr": "Hırvatça", "sl": "Slovence", "sq": "Arnavutça",
    "mk": "Makedonca", "bs": "Boşnakça", "az": "Azerbaycan Türkçesi",
    "kk": "Kazakça", "uz": "Özbekçe", "ky": "Kırgızca", "tg": "Tacikçe",
    "tk": "Türkmence", "mn": "Moğolca", "hy": "Ermenice", "ka": "Gürcüce",
    "am": "Amharca", "sw": "Svahili", "zu": "Zuluca", "af": "Afrikanca",
    "sv": "İsveççe", "no": "Norveççe", "da": "Danca", "fi": "Fince",
    "is": "İzlandaca", "et": "Estonca", "lv": "Latvian", "lt": "Litvanca",
    "be": "Belarusça", "ca": "Katalanca", "gl": "Galicia dili",
    "eu": "Baskça", "cy": "Galce", "ga": "İrlandaca", "mt": "Maltaca",
    "lb": "Lüksemburgca", "la": "Latince", "eo": "Esperanto",
    "bn": "Bengalce", "ta": "Tamilce", "te": "Telugu dili", "ml": "Malayalam",
    "kn": "Kannada", "mr": "Marathi", "gu": "Guceratça", "pa": "Pencapça",
    "si": "Sinhala", "ne": "Nepalce", "my": "Birmanca", "km": "Kmerce",
    "lo": "Laoca", "tl": "Filipince", "ceb": "Cebuano", "jv": "Cava dili",
    "su": "Sunda dili", "hmn": "Hmong", "ha": "Hausa", "yo": "Yorubaca",
    "ig": "Igbo", "st": "Sesotho", "xh": "Xhosa", "so": "Somalice",
    "ps": "Peştuca", "ku": "Kürtçe (Kurmançi)", "sd": "Sindhi",
    "ug": "Uygurca", "yue": "Kantonca (Yue)",
}


# ======================================================================
# Motor 2: MYMEMORY — anahtarsız, günlük kotalı (çeviri bellekli)
# ======================================================================


def _mm_split(text, mx=450):
    parts, cur = [], ""
    for w in text.split():
        if len(cur) + 1 + len(w) > mx:
            if cur:
                parts.append(cur)
            cur = w[:mx]
        else:
            cur = (cur + " " + w).strip()
    if cur:
        parts.append(cur)
    return parts


def mymemory_translate(text, source="auto", target="en", email=None,
                       timeout=30, proxy=None):
    """MyMemory. Kaynak 'auto' MyMemory'de YOK → google_detect ile çözülür."""
    if source in ("auto", "", None):
        try:
            source = google_detect(text, timeout=timeout, proxy=proxy)
        except Exception:
            source = None
        if source in ("?", None):
            raise EngineError("kaynak dil algılanamadı (google motoru bu IP'de "
                              "captcha'da) — -f ile kaynak dili belirt (örn. -f tr)")
    url = "https://api.mymemory.translated.net/get?"
    outs = []
    for chunk in _mm_split(text):
        params = {"q": chunk, "langpair": "%s|%s" % (source, target)}
        if email:
            params["de"] = email
        qs = urllib.parse.urlencode(params)
        data = None
        if proxy:  # socks proxy → curl_cffi (urllib socks bilmez)
            res = _stealth_fetch("https://api.mymemory.translated.net/get",
                                 proxy=proxy, params=params, timeout=timeout,
                                 referer="https://mymemory.translated.net/")
            if res:
                code, body = res
                if code != 200:
                    raise EngineError("mymemory: HTTP %s" % code)
                data = json.loads(body)
        if data is None:
            try:
                req = urllib.request.Request(url + qs,
                                             headers={"User-Agent": _UA})
                r = _retry_urlopen(req, timeout=timeout)
                data = json.loads(r.read().decode("utf-8", "replace"))
            except urllib.error.HTTPError as e:
                if e.code == 429:
                    raise EngineError(
                        "MyMemory bu IP için günlük kotayı doldurdu (429; "
                        "paylaşımlı IP'lerde çabuk dolar). Yarın sıfırlanır, "
                        "--email ile 50.000'e yükselir, veya -e google.")
                raise EngineError("mymemory: HTTP %s" % e.code)
        rt = (data.get("responseData") or {}).get("translatedText") or ""
        warn = (data.get("responseDetails") or "")
        if ("MYMEMORY WARNING" in rt or "MYMEMORY WARNING" in warn
                or "QUERY LENGTH LIMIT" in warn):
            raise EngineError(
                "MyMemory günlük ücretsiz kotası bitti (IP başına ~5.000 "
                "kelime/gün; paylaşımlı IP'lerde çabuk dolar). Yarın sıfırlanır "
                "veya --email sen@x.com ile kota 50.000'e çıkar, ya da "
                "-e google kullan.")
        if data.get("responseStatus") not in (200, "200") and not rt:
            raise EngineError("mymemory: %s" % warn[:160])
        outs.append(rt)
    return dict(text="\n".join(outs), detected=source, engine="mymemory")


# ======================================================================
# Motor 3: DEEPL — API Free (anahtar: 500.000 karakter/ay ücretsiz)
# ======================================================================

DEEPL_LANGS = {
    "tr": "Türkçe", "en": "İngilizce (genel; EN-US/EN-GB varyantları var)",
    "de": "Almanca", "fr": "Fransızca", "es": "İspanyolca", "it": "İtalyanca",
    "pt": "Portekizce (PT-BR/PT-PT)", "nl": "Felemenkçe", "pl": "Lehçe",
    "ru": "Rusça", "uk": "Ukraynaca", "bg": "Bulgarca", "el": "Yunanca",
    "hu": "Macarca", "cs": "Çekçe", "sk": "Slovakça", "da": "Danca",
    "sv": "İsveççe", "fi": "Fince", "et": "Estonca", "lv": "Letonca",
    "lt": "Litvanca", "sl": "Slovence", "ro": "Rumence", "id": "Endonezce",
    "ja": "Japonca", "ko": "Korece", "zh": "Çince (basit)", "ar": "Arapça",
    "he": "İbranice", "nb": "Norveççe (Bokmål)",
}


def deepl_translate(text, target="en", source=None, api_key=None, timeout=45):
    """DeepL API Free (:fx anahtarı → api-free.deepl.com)."""
    key = api_key or os.environ.get("DEEPL_API_KEY") or os.environ.get("DEEPL_AUTH_KEY")
    if not key:
        raise EngineError("DeepL anahtarı yok. Ücretsiz: deepl.com/pro#api → "
                          "'DeepL API Free' (500k karakter/ay) → --api-key veya "
                          "DEEPL_API_KEY ortam değişkeni.")
    host = "api-free.deepl.com" if key.rstrip().endswith(":fx") else "api.deepl.com"
    url = "https://%s/v2/translate" % host
    body = {"text": _mm_split(text, 2000), "target_lang": target.upper()}
    if source and source not in ("auto", ""):
        body["source_lang"] = source.upper().replace("-", "")
    req = urllib.request.Request(
        url, json.dumps(body).encode(),
        headers={"Authorization": "DeepL-Auth-Key %s" % key,
                 "Content-Type": "application/json", "User-Agent": _UA})
    try:
        r = _retry_urlopen(req, timeout=timeout)
    except urllib.error.HTTPError as e:
        detail = e.read().decode("utf-8", "replace")[:200]
        if e.code == 403:
            raise EngineError("DeepL anahtar geçersiz: %s" % detail)
        if e.code == 456:
            raise EngineError("DeepL karakter kotası bitti: %s" % detail)
        raise EngineError("DeepL HTTP %s: %s" % (e.code, detail))
    data = json.loads(r.read().decode("utf-8", "replace"))
    ts = data.get("translations") or []
    if not ts:
        raise EngineError("DeepL boş yanıt")
    return dict(text="\n".join(t.get("text", "") for t in ts),
                detected=ts[0].get("detected_source_language", "").lower() or None,
                engine="deepl")


# ======================================================================
# Motor 4: LIBRETRANSLATE — self-host (Docker) SINIRSIZ ücretsiz
# ======================================================================


def libretranslate_translate(text, target="en", source="auto", url=None,
                             api_key=None, timeout=60, proxy=None):
    """LibreTranslate. --url (veya LIBRETRANSLATE_URL) gerekir — ör. Docker:
    docker run -ti --rm -p 5000:5000 libretranslate/libretranslate
    Kendi sunucun = sınırsız + ücretsiz + metin dışarı çıkmaz."""
    url = url or os.environ.get("LIBRETRANSLATE_URL")
    key = api_key or os.environ.get("LIBRETRANSLATE_KEY")
    if not url:
        raise EngineError("LibreTranslate adresi yok. Kendi örneğini başlat "
                          "(ücretsiz): docker run -ti --rm -p 5000:5000 "
                          "libretranslate/libretranslate → --url "
                          "http://127.0.0.1:5000  (2026'da genel örnekler "
                          "çoğunlukla kapalı/kilitli)")
    if not url.startswith("http"):
        url = "http://" + url
    url = url.rstrip("/")
    outs = []
    for chunk in _mm_split(text, 1800):
        body = {"q": chunk, "source": source or "auto", "target": target,
                "format": "text"}
        if key:
            body["api_key"] = key
        req = urllib.request.Request(url + "/translate",
                                     json.dumps(body).encode(),
                                     headers={"Content-Type": "application/json",
                                              "User-Agent": _UA})
        try:
            r = _retry_urlopen(req, timeout=timeout, tries=2)
        except urllib.error.HTTPError as e:
            raise EngineError("LibreTranslate HTTP %s: %s"
                              % (e.code, e.read().decode("utf-8", "replace")[:160]))
        data = json.loads(r.read().decode("utf-8", "replace"))
        t = data.get("translatedText")
        if not t and data.get("error"):
            raise EngineError("LibreTranslate: %s" % data["error"])
        outs.append(t or "")
    return dict(text="\n".join(outs),
                detected=None if source not in ("auto", "", None) else None,
                engine="libretranslate")


def libretranslate_langs(url, timeout=30):
    url = (url or os.environ.get("LIBRETRANSLATE_URL") or "").rstrip("/")
    if not url.startswith("http"):
        url = "http://" + url
    req = urllib.request.Request(url + "/languages", headers={"User-Agent": _UA})
    r = _retry_urlopen(req, timeout=timeout)
    return [(d.get("code"), d.get("name", "")) for d in json.loads(r.read())]


# ======================================================================
# Motor 5: APERTIUM — anahtarsız, kural tabanlı (çeviri bilimi)
# ======================================================================

_APY = "https://www.apertium.org/apy"


def apertium_translate(text, source, target, timeout=30):
    """Apertium APy. Sınırlı dil çifti (ağırlıkla akraba diller)."""
    if source in ("auto", "", None):
        raise EngineError("Apertium 'auto' kaynak desteklemez — -f ile belirt")
    outs = []
    for chunk in _mm_split(text, 1800):
        url = ("%s/translate?%s" % (_APY, urllib.parse.urlencode(
            {"langpair": "%s|%s" % (source, target), "q": chunk})))
        req = urllib.request.Request(url, headers={"User-Agent": _UA})
        try:
            r = _retry_urlopen(req, timeout=timeout, tries=2)
        except urllib.error.HTTPError as e:
            raise EngineError("Apertium HTTP %s: %s"
                              % (e.code, e.read().decode("utf-8", "replace")[:160]))
        data = json.loads(r.read().decode("utf-8", "replace"))
        if data.get("responseStatus") == 400:
            raise EngineError("Apertium %s→%s çifti kurulu değil (sınırlı "
                              "dil çiftleri). --list-langs apertium ile "
                              "canlı listeye bak."
                              % (source, target))
        outs.append((data.get("responseData") or {}).get("translatedText") or "")
    return dict(text="\n".join(outs), detected=source, engine="apertium")


def apertium_pairs(timeout=30):
    """Canlı kurulu dil çiftleri."""
    req = urllib.request.Request(_APY + "/listPairs",
                                 headers={"User-Agent": _UA})
    r = _retry_urlopen(req, timeout=timeout)
    data = json.loads(r.read().decode("utf-8", "replace"))
    pairs = data.get("responseData") if isinstance(data, dict) else data
    return [(p.get("sourceLanguage"), p.get("targetLanguage"))
            for p in (pairs or []) if p.get("sourceLanguage")]


# ======================================================================
# Motor kaydı + otomatik seçim (auto: google → mymemory → deepl →
# libretranslate → apertium)
# ======================================================================

ENGINES = {
    "google":         dict(tier="S",  key=False, tr=True,
                           desc="Chrome'un çeviri motoru (gtx) — anahtarsız, 249 dil, "
                                "dil algılama + alternatif + sözlük + okunuş"),
    "deepl":          dict(tier="S",  key=True,  tr=True,
                           desc="DeepL API Free — 500.000 karakter/ay ücretsiz anahtar "
                                "(deepl.com/pro#api), en doğal çeviri"),
    "mymemory":       dict(tier="A-", key=False, tr=True,
                           desc="MyMemory — anahtarsız, ~5.000 kelime/gün/IP "
                                "(--email ile 50.000)"),
    "libretranslate": dict(tier="B",  key=False, tr=True,
                           desc="LibreTranslate — self-host Docker SINIRSIZ "
                                "(--url http://127.0.0.1:5000)"),
    "apertium":       dict(tier="C",  key=False, tr=True,
                           desc="Apertium APy — anahtarsız, kural tabanlı, sınırlı "
                                "dil çifti"),
}

AUTO_CHAIN = ["google", "mymemory", "deepl", "libretranslate", "apertium"]


def translate(text, engine="auto", source="auto", target="en",
              api_key=None, email=None, url=None, proxy=None,
              stealth="auto", want=("t",), timeout=60, fallback=True):
    """Ana giriş noktası → dict(ok, engine, text, detected, alternates,
    translit, dictionary, ms, tried)."""
    t0 = time.time()
    chain = AUTO_CHAIN if engine in ("auto", None, "") else [engine]
    tried = []
    for eng in chain:
        try:
            if eng == "google":
                r = google_translate(text, source=source, target=target,
                                     proxy=proxy, stealth=stealth,
                                     want=want, timeout=timeout)
            elif eng == "mymemory":
                r = mymemory_translate(text, source=source, target=target,
                                       email=email, timeout=timeout, proxy=proxy)
            elif eng == "deepl":
                r = deepl_translate(text, target=target, source=source,
                                    api_key=api_key, timeout=timeout)
            elif eng == "libretranslate":
                r = libretranslate_translate(text, target=target, source=source,
                                             url=url, api_key=api_key,
                                             timeout=timeout, proxy=proxy)
            elif eng == "apertium":
                r = apertium_translate(text, source=source, target=target,
                                       timeout=timeout)
            else:
                raise EngineError("bilinmeyen motor: %s" % eng)
            r["ok"] = True
            r["target"] = target
            r["ms"] = int((time.time() - t0) * 1000)
            r["tried"] = tried
            return r
        except Exception as e:
            tried.append({"engine": eng, "error": str(e)})
            if not fallback:
                break
    return dict(ok=False, engine=None, text=None, detected=None, target=target,
                alternates=None, translit=None, dictionary=None,
                ms=int((time.time() - t0) * 1000), tried=tried)


# ======================================================================
# CLI
# ======================================================================


def _read_text_arg(argv_ns):
    if argv_ns.file:
        with open(argv_ns.file, "r", encoding="utf-8") as f:
            return f.read()
    return argv_ns.text


def _speak(text, lang, voice, engine, speed):
    """Sonucu kardeş araçla seslendir: a/text_to_voice/text_to_voice.py"""
    import subprocess
    here = os.path.dirname(os.path.abspath(__file__))
    tts = os.path.join(here, "text_to_voice.py")
    if not os.path.exists(tts):
        print("[!] seslendirme atlandı: %s yok" % tts, file=sys.stderr)
        return
    cmd = [sys.executable, tts, text, "-e", engine or "edge", "-l", lang]
    if voice:
        cmd += ["-v", voice]
    if speed and speed != 1.0:
        cmd += ["--speed", str(speed)]
    print("[i] seslendiriliyor: %s" % " ".join(cmd[:6]), file=sys.stderr)
    subprocess.run(cmd)


def main():
    ap = argparse.ArgumentParser(
        prog="text_translate.py",
        description="TEXT_TRANSLATE v%s — ücretsiz çeviri motorları tek araçta "
                    "(auto: %s)" % (__version__, " → ".join(AUTO_CHAIN)),
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("text", nargs="?", help="çevrilecek metin (veya --file)")
    ap.add_argument("-f", "--from", dest="source", default="auto",
                    help="kaynak dil (örn. tr; öntanımlı auto = algıla)")
    ap.add_argument("-t", "--to", dest="target", default="en",
                    help="hedef dil (öntanımlı en)")
    ap.add_argument("-e", "--engine", default="auto",
                    help="motor: %s (öntanımlı auto zinciri)"
                         % ",".join(ENGINES))
    ap.add_argument("--api-key", help="DeepL anahtarı (veya DEEPL_API_KEY)")
    ap.add_argument("--email", help="MyMemory kota yükseltme e-postası (50k/gün)")
    ap.add_argument("--url", help="LibreTranslate adresi (örn. "
                                  "http://127.0.0.1:5000; kendi Docker'ın)")
    ap.add_argument("--proxy", help="proxy: socks5h://127.0.0.1:1080 (WARP) veya "
                                    "http://... — google motorunda captcha'yı aşar")
    ap.add_argument("--no-stealth", action="store_true",
                    help="Chrome TLS taklidini kapat (saf istek)")
    ap.add_argument("--no-fallback", action="store_true",
                    help="auto zincirinde diğer motora düşme")
    ap.add_argument("--alternates", action="store_true",
                    help="alternatif çevirileri de göster (google)")
    ap.add_argument("--dict", action="store_true", dest="dictionary",
                    help="sözlük modu: kelime → eş anlamlılar/ters çeviri (google)")
    ap.add_argument("--translit", action="store_true",
                    help="okunuş (transliterasyon) göster (google)")
    ap.add_argument("--detect", metavar="TEXT",
                    help="yalnızca dili tespit et")
    ap.add_argument("--file", help="uzun metin dosyası → parça parça çevir")
    ap.add_argument("-o", "--out", help="çeviriyi dosyaya yaz (--file ile)")
    ap.add_argument("--speak", metavar="TTS_ENGINE",
                    help="sonucu seslendir (örn. edge) — text_to_voice.py")
    ap.add_argument("--speak-voice", help="seslendirme sesi (örn. tr-TR-EmelNeural)")
    ap.add_argument("--speak-speed", type=float, default=1.0)
    ap.add_argument("--json", action="store_true", help="makine çıktısı")
    ap.add_argument("--list-engines", action="store_true", help="motor tablosu")
    ap.add_argument("--list-langs", metavar="ENGINE",
                    help="motorun desteklediği diller (google/deepl/libretranslate/apertium)")
    args = ap.parse_args()

    if args.list_engines:
        print("%-15s %-4s %-9s %s" % ("MOTOR", "TIER", "ANAHTAR", "AÇIKLAMA"))
        for name, info in ENGINES.items():
            print("%-15s %-4s %-9s %s" % (name, info["tier"],
                                          "gerekli" if info["key"] else "hayır",
                                          info["desc"]))
        return 0

    if args.list_langs:
        eng = args.list_langs
        if eng == "google":
            print("google (Chrome motoru) — %d dil (en sık kullanılanlar; " \
                  "translate.google.com'daki tüm diller):" % len(GOOGLE_LANGS))
            for c, n in sorted(GOOGLE_LANGS.items(), key=lambda x: x[1]):
                print("  %-7s %s" % (c, n))
        elif eng == "deepl":
            print("deepl — %d dil:" % len(DEEPL_LANGS))
            for c, n in sorted(DEEPL_LANGS.items(), key=lambda x: x[1]):
                print("  %-7s %s" % (c, n))
        elif eng == "libretranslate":
            try:
                langs = libretranslate_langs(args.url)
                for c, n in langs:
                    print("  %-7s %s" % (c, n))
            except Exception as e:
                print("[!] liste alınamadı: %s\n    --url verirsen kendi "
                      "sunucundan canlı çeker" % e, file=sys.stderr)
        elif eng == "apertium":
            try:
                for s, t in apertium_pairs():
                    print("  %s → %s" % (s, t))
            except Exception as e:
                print("[!] Apertium listesi alınamadı: %s" % e, file=sys.stderr)
        elif eng == "mymemory":
            print("mymemory: RFC-3066 kodları (tr-TR, en-GB, de-DE ... ~200 dil "
                  "çeşidi); https://mymemory.translated.net/doc/spec.php")
        else:
            print("[!] --list-langs şunlardan biri olsun: google deepl "
                  "libretranslate apertium mymemory", file=sys.stderr)
            return 1
        return 0

    if args.detect:
        src = google_detect(args.detect, proxy=args.proxy)
        name = GOOGLE_LANGS.get(src, "")
        print("%s (%s)" % (src, name) if name else src)
        return 0

    if not args.text and not args.file:
        ap.print_usage()
        print("\nÖrnekler:\n"
              "  python3 text_translate.py \"Merhaba dünya\" -t en\n"
              "  python3 text_translate.py --file makale.txt -t de -o makale_de.txt\n"
              "  python3 text_translate.py \"star\" -t tr --dict --alternates",
              file=sys.stderr)
        return 1

    text = _read_text_arg(args)
    want = ["t"]
    if args.alternates:
        want.append("at")
    if args.translit:
        want.append("rm")
    if args.dictionary:
        want.append("bd")

    r = translate(text, engine=args.engine, source=args.source,
                  target=args.target, api_key=args.api_key, email=args.email,
                  url=args.url, proxy=args.proxy,
                  stealth="off" if args.no_stealth else "auto", want=want,
                  fallback=not args.no_fallback)

    if not r["ok"]:
        if args.json:
            print(json.dumps(r, ensure_ascii=False, indent=2))
        for t in r["tried"]:
            print("  -> %s: %s" % (t["engine"], t["error"]), file=sys.stderr)
        print("[TÜM MOTORLAR BAŞARISIZ] en son hata yukarıda", file=sys.stderr)
        return 2

    if args.out:  # önce dosyayı yaz (--json'dan önce)
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(r["text"])
        print("[→] %s (%d karakter)" % (args.out, len(r["text"])), file=sys.stderr)

    if args.json:
        print(json.dumps(r, ensure_ascii=False, indent=2))
        return 0

    print(r["text"])
    if r.get("detected") and args.source == "auto":
        nm = GOOGLE_LANGS.get(r["detected"], "")
        print("\n[algılanan dil: %s%s %.0f ms — motor: %s]"
              % (r["detected"], " %s]" % nm if nm else "]",
                 r["ms"], r["engine"]), file=sys.stderr)
    if r.get("translit") and args.translit:
        print("\n[okunuş] %s" % r["translit"], file=sys.stderr)
    if r.get("alternates") and args.alternates:
        print("[alternatifler] %s" % ", ".join(r["alternates"][:8]), file=sys.stderr)
    if r.get("dictionary") and args.dictionary:
        print("\n[sözlük]", file=sys.stderr)
        for d in r["dictionary"]:
            print("  %-6s %s" % (d["pos"] or "?", ", ".join(d["terms"][:6])),
                  file=sys.stderr)
            for e in d["entries"][:3]:
                print("     ↳ %s (skor %s) ← %s" % (e["word"], e["score"],
                      ", ".join(e["reverse"])), file=sys.stderr)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(r["text"])
        print("[→] %s (%d karakter)" % (args.out, len(r["text"])), file=sys.stderr)
    if args.speak:
        out_lang = args.target
        _speak(r["text"], out_lang, args.speak_voice, args.speak,
               args.speak_speed)
    return 0


if __name__ == "__main__":
    sys.exit(main())
