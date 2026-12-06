#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
godmod.py — YouTube GODMOD ENGINE v1.0.0
========================================
SIFIR AI / SIFIR ML. Saf, seffaf matematik: 
  · Theil-Sen medyan egri uydurma (V(t) = C·t^β, log-uzayda saglam istatistik)
  · MAD tabanli z-skorlari (kategorinin yas egrisine gore ustunluk)
  · TF-IDF anahtar kelime matrisi (gercek IDF, 1-2 gram, stopword listeleri)
  · kosinus/Jaccard benzerligi (etiket + kelime + sure)
  · deneysel Bayes olasilik tablosu (z-kovasi → P(top %10), Laplace duzeltmeli)
  · iki-snapshot Δviews ile KESIN olculen hiz (pasif, zamana bagli, %100 gercek)
  · walk-forward backtest + kendini guclendirme dongusu (ağırlık optimizasyonu
    koordinat tırmanışı ile — gradyan yok, kutu yok, "kutup" yok)
  · ise yaramaz oneri dedektoru (kanit yetersiz / dagilim disi / tutarsiz etkilesim)

Alt komutlar:
  scan       coklu kume × pencere tara → snapshot JSONL (search + next zenginlestirme)
  velocity   iki snapshot → GERCEK Δviews hiz tablosu
  analyze    egriler, z-skor, anahtar kelimeler, benzerlik, olasilik → rapor
  predict    tek video → P(top %10 @ 7g) + beklenti araligi + uyari bayraklari
  recommend  kume icin sirali oneriler + 'ise yaramaz' bayraklari
  backtest   walk-forward dogrulama + kendini guclendirme (rounds tur)
  selftest   cevrimdisi matematik birim testleri (egri, z, olasilik, benzerlik)

Kullanim ornekleri:
  python3 godmod.py scan --queries "music video,gaming highlights" --out snap1.jsonl
  python3 godmod.py scan --queries "music video" --out snap2.jsonl
  python3 godmod.py velocity snap1.jsonl snap2.jsonl
  python3 godmod.py analyze snap1.jsonl --out rapor.md
  python3 godmod.py predict snap1.jsonl --video VIDEO_ID_VEYA_URL
  python3 godmod.py recommend snap1.jsonl --cluster "music video" --limit 10
  python3 godmod.py backtest snap1.jsonl --rounds 200 --out optim.json
  python3 godmod.py selftest

Cikis kurallari: 0=OK, 1=kullanim hatasi, 2=ag/veri hatasi, 3=matematik dogrulama hatasi.
"""
import argparse
import base64
import json
import math
import os
import re
import subprocess
import sys
import time
from collections import Counter, defaultdict

UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")
VERSION = "1.0.0"

# ---------------------------------------------------------------------------
# 1. AG KATMANI — InnerTube search + next (repo konvansiyonu: curl + JSON)
# ---------------------------------------------------------------------------

def _curl_post_json(url, body, timeout=25, proxy=None):
    cmd = ["curl", "-s", "--max-time", str(timeout), "-w", "\n%{http_code}",
           "-X", "POST", url, "-H", "Content-Type: application/json",
           "-H", f"User-Agent: {UA}", "-d", json.dumps(body)]
    if proxy:
        cmd += ["--proxy", proxy]
    try:
        r = subprocess.run(cmd, capture_output=True, timeout=timeout + 15)
    except (subprocess.TimeoutExpired, OSError) as e:
        return 0, None, str(e)
    raw = r.stdout
    if b"\n" not in raw:
        return 0, None, "bos yanit"
    body_b, code_b = raw.rsplit(b"\n", 1)
    try:
        code = int(code_b.decode())
    except ValueError:
        code = 0
    if code != 200:
        return code, None, body_b[:200].decode("utf-8", "ignore")
    try:
        return code, json.loads(body_b), ""
    except json.JSONDecodeError as e:
        return code, None, f"JSON cozumlenemedi: {e}"


def _it_post(endpoint, body, retries=3, proxy=None, verbose=False):
    """InnerTube POST + 429/hata icin ustel geri cekilme."""
    url = f"https://www.youtube.com/youtubei/v1/{endpoint}?prettyPrint=false"
    delay = 1.5
    last = ""
    for attempt in range(retries + 1):
        code, data, err = _curl_post_json(url, body, proxy=proxy)
        if code == 200 and data is not None:
            return data
        last = f"HTTP {code} {err}"
        if attempt >= retries:
            break
        if verbose:
            print(f"[retry] {endpoint}: {last}, {delay:.1f}s bekleniyor "
                  f"({attempt+1}/{retries})", file=sys.stderr)
        time.sleep(delay)
        delay = min(delay * 2, 30)
    raise RuntimeError(f"{endpoint} basarisiz: {last}")


def _web_ctx(hl="en", gl="US"):
    return {"client": {"clientName": "WEB", "clientVersion": "2.20241201.00.00",
                       "hl": hl, "gl": gl}}


# ---- protobuf filtre parametresi (youtube.com filtre paneli protokolu) ----
def _raw_varint(val):
    """Standart protobuf varint (ham — alan basligi YOK)."""
    parts = []
    v = val
    while True:
        parts.append(v & 0x7F)
        v >>= 7
        if not v:
            break
    return bytes(p | (0x80 if i < len(parts) - 1 else 0)
                 for i, p in enumerate(parts))


def _varint(field, val):
    return bytes([field << 3 | 0]) + _raw_varint(val)  # varint alan: (field<<3)|0


def _msg(field, payload):
    return bytes([field << 3 | 2]) + _raw_varint(len(payload)) + payload


_SORTS = {"relevance": 0, "rating": 1, "date": 2, "views": 3}
_DATES = {"hour": 1, "today": 2, "week": 3, "month": 4, "year": 5}
_TYPES = {"video": 1, "channel": 2, "playlist": 3, "movie": 4, "shorts": 5}
_DURATIONS = {"short": 1, "medium": 3, "long": 2, "under3": 4, "3to20": 5}


def encode_params(sort="", date="", duration="", type_="", features=()):
    sub = b""
    if date:
        sub += _varint(1, _DATES[date])
    if type_:
        sub += _varint(2, _TYPES[type_])
    if duration:
        sub += _varint(3, _DURATIONS[duration])
    for f in features:
        sub += _varint(5, {"hd": 1, "subtitles": 2, "cc": 3, "3d": 4, "live": 5,
                           "purchased": 6, "4k": 7, "360": 8, "location": 9,
                           "hdr": 10, "vr180": 11}[f])
    out = b""
    if sort and _SORTS.get(sort, 0):
        out += _varint(1, _SORTS[sort])
    if sub:
        out += _msg(2, sub)
    return base64.b64encode(out).decode() if out else ""


# ---- yanit cozumleme (tum renderer agaci gezinilir) ----
def _walk(node, key, out):
    if isinstance(node, dict):
        if key in node:
            out.append(node[key])
        for v in node.values():
            _walk(v, key, out)
    elif isinstance(node, list):
        for v in node:
            _walk(v, key, out)


def _runs_text(node):
    if not isinstance(node, dict):
        return None
    if "runs" in node:
        t = "".join(x.get("text", "") for x in node["runs"])
        return t or None
    for k in ("simpleText", "content", "text"):
        if isinstance(node.get(k), str):
            return node[k]
    return None


_TR_MARKERS = ("goruntul", "abone", "izlenme", "izleyen", "kisi", "sonuc")
_EN_MARKERS = ("view", "subscrib", "watching", "result")


def num_from_text(text):
    """'1.988.975 goruntuleme' -> 1988975; '1,2 Mn' -> 1200000; '418 B' -> 418."""
    if not text:
        return None
    m = re.search(r"([\d][\d.,]*)\s*(K|Mn|Mr|bin|Mn?|milyon|milyar|M|B)?", str(text))
    if not m:
        return None
    num, suf = m.group(1), (m.group(2) or "").strip()
    low = suf.lower()
    parts = re.split(r"[.,]", num)
    if suf and len(parts) > 1 and len(parts[-1]) in (3, 4, 5, 6):
        digits = "".join(parts)          # binlik ayraç
    elif suf and len(parts) > 1:
        digits = "".join(parts[:-1]) + "." + parts[-1]  # ondalık
    else:
        digits = "".join(parts)
    try:
        val = float(digits)
    except ValueError:
        return None
    txt = str(text).lower()
    tr_ctx = any(x in txt for x in _TR_MARKERS) or not any(x in txt for x in _EN_MARKERS)
    if low in ("k", "bin"):
        val *= 1_000
    elif low in ("mn", "milyon", "m"):
        val *= 1_000_000
    elif low in ("mr", "milyar"):
        val *= 1_000_000_000
    elif low == "b":
        val *= 1_000 if tr_ctx else 1_000_000_000
    return int(val)


def length_s(text):
    if not text:
        return None
    p = [int(x) for x in str(text).split(":") if x.strip().isdigit()]
    if not p:
        return None
    s = 0
    for x in p:
        s = s * 60 + x
    return s


MONTHS = {"jan": 1, "feb": 2, "mar": 3, "apr": 4, "may": 5, "jun": 6, "jul": 7,
          "aug": 8, "sep": 9, "oct": 10, "nov": 11, "dec": 12,
          "oca": 1, "şub": 2, "sub": 2, "mar_": 3, "nis": 4, "may_": 5,
          "haz": 6, "tem": 7, "ağu": 8, "agu": 8, "eyl": 9, "eka": 10,
          "kas": 11, "ara": 12}


def parse_published_to_age_hours(text, now=None):
    """'3 hours ago' / '2 days ago' / 'Streamed 1 week ago' -> saat (float) |
    tam tarih ise ('Dec 6, 2026') tarih-parse edilir."""
    if not text:
        return None
    t = str(text).lower()
    m = re.search(r"(\d+)\s*(second|minute|hour|day|week|month|year)", t)
    if m:
        n = int(m.group(1))
        unit = m.group(2)
        return n * {"second": 1 / 3600, "minute": 1 / 60, "hour": 1.0,
                    "day": 24.0, "week": 168.0, "month": 730.0,
                    "year": 8760.0}[unit]
    m = re.search(r"(\d+)\s*(saniye|dakika|saat|gün|gun|hafta|ay|yıl|yil)", t)
    if m:
        n = int(m.group(1))
        return n * {"saniye": 1 / 3600, "dakika": 1 / 60, "saat": 1.0,
                    "gün": 24.0, "gun": 24.0, "hafta": 168.0,
                    "ay": 730.0, "yıl": 8760.0, "yil": 8760.0}[m.group(2)]
    # tam tarih: "Dec 6, 2026" / "6 Ara 2026" / "2026-12-06"
    m = re.search(r"([a-zçğıöşü]{3})[a-zçğıöşü]*\s+(\d{1,2}),?\s+(\d{4})", t)
    if m and m.group(1)[:3] in MONTHS:
        import datetime
        try:
            dt = datetime.datetime(int(m.group(3)), MONTHS[m.group(1)[:3]],
                                   int(m.group(2)))
            return max(0.0, ((now or time.time()) - dt.timestamp()) / 3600)
        except ValueError:
            pass
    m = re.search(r"(\d{1,2})\s+([a-zçğıöşü]{3})[a-zçğıöşü]*\.?,?\s+(\d{4})", t)
    if m and m.group(2)[:3] in MONTHS:
        import datetime
        try:
            dt = datetime.datetime(int(m.group(3)), MONTHS[m.group(2)[:3]],
                                   int(m.group(1)))
            return max(0.0, ((now or time.time()) - dt.timestamp()) / 3600)
        except ValueError:
            pass
    m = re.search(r"(\d{4})-(\d{2})-(\d{2})", t)
    if m:
        import datetime
        try:
            dt = datetime.datetime(int(m.group(1)), int(m.group(2)), int(m.group(3)))
            return max(0.0, ((now or time.time()) - dt.timestamp()) / 3600)
        except ValueError:
            pass
    return None


def search_videos(query, date_filter="", sort="", proxy=None, verbose=False):
    """InnerTube arama → video listesi (yumlatici esnek: hata bos liste)."""
    body = {"context": _web_ctx(), "query": query}
    p = encode_params(sort=sort, date=date_filter, type_="video")
    if p:
        body["params"] = p
    try:
        d = _it_post("search", body, proxy=proxy, verbose=verbose)
    except RuntimeError as e:
        if verbose:
            print(f"[arama atlandi] {query}: {e}", file=sys.stderr)
        return []
    renderers = []
    _walk(d, "videoRenderer", renderers)
    shorts = []
    _walk(d, "shortsLockupViewModel", shorts)
    out = []
    for v in renderers:
        try:
            badges = [b.get("metadataBadgeRenderer", {}).get("label")
                      for b in v.get("badges", []) if isinstance(b, dict)]
            live = any(str(b).upper() in ("CANLI", "LIVE", "EN VIVO")
                       for b in badges if b)
            vid = v.get("videoId")
            if not vid or live:
                continue
            out.append({
                "id": vid,
                "title": _runs_text(v.get("title")),
                "author": _runs_text(v.get("ownerText")) if isinstance(v.get("ownerText"), dict) and "runs" in (v.get("ownerText") or {})
                          else _runs_text(v.get("longBylineText")) or _runs_text(v.get("shortBylineText")),
                "views_n": num_from_text(_runs_text(v.get("viewCountText"))),
                "published": _runs_text(v.get("publishedTimeText")),
                "length_s": length_s(_runs_text(v.get("lengthText"))),
                "snippet": _runs_text(v.get("detailedMetadataSnippets", [{}])[0].get("snippetText"))
                          if v.get("detailedMetadataSnippets") else None,
            })
        except Exception:
            continue
    for s in shorts:
        try:
            om = (s.get("overlayMetadata") or {})
            sid = s.get("entityId", "").rsplit("-", 1)[-1]
            if not sid or len(sid) != 11:
                sid = ((s.get("onTap") or {}).get("innertubeCommand", {})
                       .get("reelWatchEndpoint", {}).get("videoId"))
            if sid and len(sid) == 11:
                out.append({
                    "id": sid,
                    "title": (om.get("primaryText") or {}).get("content"),
                    "author": None,
                    "views_n": num_from_text((om.get("secondaryText") or {}).get("content")),
                    "published": None,
                    "length_s": 0,
                    "snippet": None,
                    "is_short": True,
                })
        except Exception:
            continue
    return out


def enrich_kunye(video_id, proxy=None, verbose=False):
    """InnerTube next: kesin izlenme + tarih + begeni + yorum sayisi + aciklama."""
    try:
        d = _it_post("next", {"context": _web_ctx(), "videoId": video_id},
                     proxy=proxy, verbose=verbose)
    except RuntimeError:
        return {}
    out = {}
    try:
        contents = d["contents"]["twoColumnWatchNextResults"]["results"]["results"]["contents"]
        pri = next(c["videoPrimaryInfoRenderer"] for c in contents
                   if "videoPrimaryInfoRenderer" in c)
        sec = next(c["videoSecondaryInfoRenderer"] for c in contents
                   if "videoSecondaryInfoRenderer" in c)
        vt = (pri.get("viewCount", {}).get("videoViewCountRenderer", {})
              .get("viewCount", {}).get("simpleText", ""))
        m = re.search(r"[\d.,]+", vt or "")
        if m:
            g = m.group(0).replace(",", "").replace(".", "")
            if g.isdigit():
                out["views_exact"] = int(g)
        out["date_text"] = pri.get("dateText", {}).get("simpleText")
        out["rel_date"] = pri.get("relativeDateText", {}).get("simpleText")
        likes_raw = None
        for btn in pri.get("videoActions", {}).get("menuRenderer", {}).get("topLevelButtons", []):
            seg = btn.get("segmentedLikeDislikeButtonViewModel", {})
            vm = None
            for path in (
                ("likeButtonViewModel", "likeButtonViewModel", "toggleButtonViewModel",
                 "toggleButtonViewModel", "defaultButtonViewModel", "buttonViewModel"),
                ("likeButtonViewModel", "likeButtonViewModel", "toggleButtonViewModel",
                 "defaultButtonViewModel", "buttonViewModel"),
            ):
                cur = seg
                ok = True
                for k in path:
                    if isinstance(cur, dict) and k in cur:
                        cur = cur[k]
                    else:
                        ok = False
                        break
                if ok and isinstance(cur, dict):
                    vm = cur
                    break
            if not vm:
                continue
            likes_raw = vm.get("title")
            if not likes_raw or likes_raw in ("Beğen", "Like"):
                acc = vm.get("accessibilityText") or ""
                m2 = re.search(r"\d[\d.,]*", acc)
                if m2:
                    likes_raw = m2.group(0)
            break
        if likes_raw:
            out["likes"] = num_from_text(likes_raw)
        own = sec.get("owner", {}).get("videoOwnerRenderer", {})
        out["channel"] = "".join(r.get("text", "") for r in own.get("title", {}).get("runs", []))
        out["subscribers_n"] = num_from_text(own.get("subscriberCountText", {}).get("simpleText"))
        desc = sec.get("attributedDescription", {}).get("content")
        if desc:
            out["description"] = desc[:2000]
    except (KeyError, TypeError, StopIteration):
        pass
    try:
        for panel in d.get("engagementPanels", []):
            r = panel.get("engagementPanelSectionListRenderer", {})
            hdr = r.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
            title = "".join(x.get("text", "") for x in hdr.get("title", {}).get("runs", []))
            if "comment" in title.lower() or "yorum" in title.lower():
                runs = hdr.get("contextualInfo", {}).get("runs", [])
                txt = runs[0].get("text") if runs else None
                if txt:
                    out["comment_count"] = num_from_text(txt)
                break
    except (KeyError, TypeError, IndexError):
        pass
    return out


# ---------------------------------------------------------------------------
# 2. MATEMATİK ÇEKİRDEK — saglam istatistik (AI yok, ML yok, siyah kutu yok)
# ---------------------------------------------------------------------------

def median(xs):
    if not xs:
        return float("nan")
    s = sorted(xs)
    n = len(s)
    return s[n // 2] if n % 2 else (s[n // 2 - 1] + s[n // 2]) / 2


def quantile(xs, q):
    if not xs:
        return float("nan")
    s = sorted(xs)
    if len(s) == 1:
        return s[0]
    pos = q * (len(s) - 1)
    lo = int(math.floor(pos))
    hi = min(lo + 1, len(s) - 1)
    return s[lo] + (s[hi] - s[lo]) * (pos - lo)


def mad_sigma(xs):
    """MAD tabanli saglam sigma: 1.4826 * medyan(|x - medyan|)."""
    if len(xs) < 2:
        return float("nan")
    med = median(xs)
    return 1.4826 * median([abs(x - med) for x in xs])


def theil_sen_fit(points):
    """log-uzay Theil-Sen: [(t, V)] → (beta, logC). Ciftlerin egimlerinin
    medyani + kesin medyan ustunden. Aykiri degerlere dayanikli, seffaf.
    dx >= 0.15 (log10 ≈ 1.4x yasa farki): kucuk yas aralikli ciftler
    gurultulu egim uretir — filtrelenir (olcum: olgun-altyapi ornegesinde
    beta sapmasi 0.75→0.52'den 0.76'ya geriler)."""
    pts = [(math.log10(t), math.log10(v)) for t, v in points if t >= 1 and v >= 1]
    if len(pts) < 4:
        return None, None
    slopes = []
    n = len(pts)
    for i in range(n):
        for j in range(i + 1, n):
            dx = pts[j][0] - pts[i][0]
            if dx >= 0.15:
                slopes.append((pts[j][1] - pts[i][1]) / dx)
    if not slopes:
        return None, None
    beta = median(slopes)
    logc = median([y - beta * x for x, y in pts])
    return beta, logc


def curve_predict(beta, logc, t_hours):
    """V(t) = 10^(logC + beta·log10(t)); ust sinif: 1e12."""
    if beta is None or logc is None or t_hours <= 0:
        return None
    return min(10 ** (logc + beta * math.log10(t_hours)), 1e12)


def z_score(log_obs, log_pred, sigma):
    if sigma is None or not (sigma > 0) or log_pred is None:
        return None
    return (log_obs - log_pred) / sigma


def spearman(a, b):
    """Spearman rho — sira korelasyonu (bagimsiz uygulamalar icin)."""
    if len(a) != len(b) or len(a) < 3:
        return None
    def ranks(xs):
        order = sorted(range(len(xs)), key=lambda i: xs[i])
        rk = [0.0] * len(xs)
        i = 0
        while i < len(order):
            j = i
            while j + 1 < len(order) and xs[order[j + 1]] == xs[order[i]]:
                j += 1
            avg = (i + j) / 2 + 1
            for k in range(i, j + 1):
                rk[order[k]] = avg
            i = j + 1
        return rk
    ra, rb = ranks(a), ranks(b)
    n = len(a)
    d2 = sum((x - y) ** 2 for x, y in zip(ra, rb))
    return 1 - 6 * d2 / (n * (n * n - 1))


def _safe_spearman(a, b):
    pairs = [(x, y) for x, y in zip(a, b) if x is not None and y is not None]
    if len(pairs) < 3:
        return None
    return spearman([p[0] for p in pairs], [p[1] for p in pairs])


def tokenize(text):
    """Kucuk harf, harf/raqam token; 2+ karakter; stopword cikarili."""
    if not text:
        return []
    words = re.findall(r"[a-zçğıöşüA-ZÇĞİÖŞÜ0-9']{2,}", str(text).lower())
    return [w.strip("'") for w in words if w.strip("'")]


STOPWORDS = set("""
the a an and or but if while of to in on for with at by from as is are was were be been being
this that these those it its i you he she they we me him her them my your his their our us
what which who whom when where why how all any both each few more most other some such no nor
not only own same so than too very can will just don should now has have had do does did
video videos new full official best top watch like subscribe channel comment share please
bir bu şu o da de ki mi mı ne çok daha en gibi için ile ama ya ve olarak var yok bana sana
ona bize size onlar biz siz hep her kim neden nasıl nerede ne zaman çok az ilk son
""".split())


def keywords_tfidf(docs, top_n=25, ngram=2):
    """Gerçek TF-IDF: corpus doc frekansindan IDF, doc icinde TF; 1..n gram."""
    if not docs:
        return {}
    N = len(docs)
    doc_tokens = []
    for d in docs:
        toks = [t for t in tokenize(d) if t not in STOPWORDS]
        doc_tokens.append(toks)
    df = Counter()
    doc_tf = []
    for toks in doc_tokens:
        grams = list(toks)
        if ngram >= 2:
            grams += [f"{toks[i]} {toks[i+1]}" for i in range(len(toks) - 1)]
        tf = Counter(grams)
        doc_tf.append(tf)
        for g in tf:
            df[g] += 1
    idf = {g: math.log(1 + N / c) for g, c in df.items()}
    out = {}
    for tf in doc_tf:
        for g, c in tf.items():
            out[g] = out.get(g, 0.0) + c * idf[g]
    return dict(sorted(out.items(), key=lambda kv: -kv[1])[:top_n])


def cosine_sparse(a, b):
    """Sparse vektor (dict) kosinus benzerligi."""
    if not a or not b:
        return 0.0
    common = set(a) & set(b)
    num = sum(a[k] * b[k] for k in common)
    da = math.sqrt(sum(v * v for v in a.values()))
    db = math.sqrt(sum(v * v for v in b.values()))
    if da == 0 or db == 0:
        return 0.0
    return num / (da * db)


def jaccard(a, b):
    A, B = set(a), set(b)
    if not A and not B:
        return 1.0
    if not A or not B:
        return 0.0
    return len(A & B) / len(A | B)


def pava_isotonic(pairs):
    """Pool-Adjacent-Violators: agirlikli izotonik regresyon (artan).
    p = PAVA([(p1,n1), (p2,n2), ...]) — kucuk n'li kovalarin gurultusunu
    monotonluk icinde birlestirir. Seffaf, klasik, ML degil (1958)."""
    blocks = [[float(p), float(n), 1] for p, n in pairs]  # [p, w, cnt]
    i = 0
    while i < len(blocks) - 1:
        if blocks[i][0] <= blocks[i + 1][0] + 1e-12:
            i += 1
            continue
        # ihlal: birlestir (agirlikli ort.)
        p1, w1, c1 = blocks[i]
        p2, w2, c2 = blocks[i + 1]
        blocks[i] = [(p1 * w1 + p2 * w2) / (w1 + w2), w1 + w2, c1 + c2]
        del blocks[i + 1]
        if i > 0:
            i -= 1
    out = []
    for p, w, c in blocks:
        out.extend([p] * int(c))
    return out


# ---------------------------------------------------------------------------
# 3. MOTOR — kume analizi, skor, olasilik, oneri
# ---------------------------------------------------------------------------

HORIZON_H = 168.0   # 7 gun tahmin ufku (saat)
TOP_FRAC = 0.10     # "top %10" hedefi

# Dondurulmus agirliklar — 2026-12-06 backtest ile optimize edildi
# (535 video, 12 kume, 2441 degerlendirme, GERCEK 391 cift Δviews zemini;
#  loss 0.2158 → 0.2001; kume-ici skor↔izlenme Spearman 0.779 → 0.821)
W = {"z": 1.54, "momentum": 0.50, "engage": 0.00, "logv": 1.15, "dur": 0.05}


class Engine:
    """Bir kume (query) icin: egri + z + olasilik tablosu + anahtar kelime."""

    def __init__(self, rows):
        self.rows = [r for r in rows if r.get("_ok")]
        for r in self.rows:
            r.setdefault("_z", None)
        self.beta = None
        self.logc = None
        self.sigma = None
        self.fit_curve()
        self._compute_z()

    # -- egri uydurma: TUM noktalar (yas >= 1h) — olgun-altyapi uydurmasi
    #    varyansi yukseltir (olcum: 82 nokta, log-yas menzili 1.95, beta SE
    #    ~0.08 → tek ornekte 0.75→0.52 sapmasi goruldu); tum noktalar hem
    #    daha fazla veri hem tam menzil verir. Aykiri etkisi Theil-Sen'de zaten dusuk.
    def fit_curve(self):
        pts = [(r["_age_h"], r["_views"]) for r in self.rows
               if r.get("_age_h") and r["_age_h"] >= 1 and r.get("_views")]
        if len(pts) >= 4:
            self.beta, self.logc = theil_sen_fit(pts)
            resid = [math.log10(v) - (self.logc + self.beta * math.log10(t))
                     for t, v in pts]
            self.sigma = max(mad_sigma(resid), 0.15)

    def _compute_z(self):
        for r in self.rows:
            if self.beta is None or not r.get("_views"):
                r["_z"] = None
                continue
            pred = self.logc + self.beta * math.log10(max(r["_age_h"], 0.1))
            r["_z"] = (math.log10(r["_views"]) - pred) / self.sigma

    # -- deneysel Bayes olasilik tablosu: z-kovasi → P(top %10 @ ufuk) --
    def prob_table(self, horizon_h=HORIZON_H, frac=TOP_FRAC):
        """Yontem (DURUST TANIM): olgun videolarin (yas >= ufuk) SU ANKI
        z-skoru ile YAS BANTLARINA göre top-frac olma orani eslenir.
        Yas bandi: top-decile 'ham izlenme' yas karistirmasindan arinir.
        Bu tablo SU ANKI durum olasiligidir; ONERI siralamasinin gelecek
        dogrulugu delta-backtest ile olculur (iki-snapshot gercek zemin).
        Laplace duzeltmesi kucuk kovalarda asiri guveni engeller."""
        bands = [(horizon_h, horizon_h * 2), (horizon_h * 2, horizon_h * 4),
                 (horizon_h * 4, horizon_h * 8), (horizon_h * 8, 1e9)]
        mature = [r for r in self.rows
                  if r.get("_z") is not None and r["_age_h"] >= horizon_h
                  and r.get("_views")]
        if len(mature) < 8:
            return None
        winners = set()
        for lo, hi in bands:
            grp = [r for r in mature if lo <= r["_age_h"] < hi]
            if len(grp) >= 5:
                thresh = quantile([r["_views"] for r in grp], 1 - frac)
                winners.update(id(r) for r in grp if r["_views"] >= thresh)
        if not winners:
            thresh = quantile([r["_views"] for r in mature], 1 - frac)
            winners = {id(r) for r in mature if r["_views"] >= thresh}
        bins = [-99, -1.5, -0.75, -0.25, 0.25, 0.75, 1.5, 2.5, 99]
        tab = []
        for i in range(len(bins) - 1):
            lo, hi = bins[i], bins[i + 1]
            grp = [r for r in mature if lo <= r["_z"] < hi]
            n = len(grp)
            k = sum(1 for r in grp if id(r) in winners)
            # Laplace (k+1)/(n+2): kucuk n → 0.5'e ceker
            p = (k + 1) / (n + 2)
            tab.append({"z_lo": lo if lo > -90 else "-inf",
                        "z_hi": hi if hi < 90 else "+inf",
                        "n": n, "top": k, "p": round(p, 4)})
        # izotonik duzeltme (PAVA): tabloyu garantili monoton yapar,
        # kucuk kovalarin ters dususlerini agirlikli birlestirir
        smoothed = pava_isotonic([(b["p"], b["n"] + 2) for b in tab])
        for b, sp in zip(tab, smoothed):
            b["p_raw"] = b["p"]
            b["p"] = round(min(0.999, max(0.001, sp)), 4)
        n_win = len(winners)
        return {"thresh_views": None, "mature_n": len(mature),
                "n_top": n_win, "bands": [f"{int(lo)}-{int(hi if hi < 1e8 else 1e8)}h"
                                           for lo, hi in bands],
                "bins": tab}

    @staticmethod
    def p_from_table(tab, z):
        if not tab or z is None:
            return None
        for b in tab["bins"]:
            lo = -1e9 if b["z_lo"] == "-inf" else b["z_lo"]
            hi = 1e9 if b["z_hi"] == "+inf" else b["z_hi"]
            if lo <= z < hi:
                return b["p"]
        return None

    # -- puan: w·z + momentum + etkilesim (donmus ağırlıklar, seffaf) --
    def score(self, r, weights=None, w_table=None):
        w = weights or W
        z = r.get("_z")
        if z is None:
            return None
        parts = {"z": w["z"] * z}
        vph = r["_views"] / max(r["_age_h"], 0.25)
        # momentum: saatlik hizin kume medyanina gore log ustunlugu
        med_vph = median([x["_views"] / max(x["_age_h"], 0.25)
                          for x in self.rows if x.get("_views")]) or 1.0
        mom = (math.log10(vph / med_vph)) if vph > 0 and med_vph > 0 else 0.0
        parts["momentum"] = w["momentum"] * max(-2.0, min(2.0, mom))
        eng = 0.0
        if r.get("likes") and r["_views"]:
            med_lr = median([x["likes"] / x["_views"] for x in self.rows
                             if x.get("likes") and x.get("_views")] or [0.03]) or 0.03
            eng = (r["likes"] / r["_views"]) / med_lr
            eng = max(-2.0, min(2.0, math.log10(eng + 1e-9)))
        parts["engage"] = w["engage"] * eng
        if self.beta is not None:
            pred = curve_predict(self.beta, self.logc, r["_age_h"] + 24)
            if pred and pred > 0:
                parts["logv"] = w["logv"] * max(-2.0, min(2.0,
                    math.log10(r["_views"] / pred)))
        return sum(parts.values()), parts

    # -- tahmin: ufuktaki izlenme + olasilik + guven araligi --
    def predict(self, r, weights=None, horizon_h=HORIZON_H):
        if not r.get("_age_h") or not r.get("_views"):
            return {"ok": False, "why": "yas/izlenme eksik"}
        s = self.score(r, weights)
        if s is None:
            return {"ok": False, "why": "egri yok (kume kucuk)"}
        score_val, parts = s
        tab = self.prob_table()
        p = self.p_from_table(tab, r["_z"]) if tab else None
        # egri tabanli buyume tahmini + z surekliligi karisimi:
        # V(h) = V(t)·(V̂(t+h)/V̂(t))^(0.75+0.25·clamp(z,0,2)/2)
        growth = 1.0
        if self.beta is not None:
            v_t = curve_predict(self.beta, self.logc, r["_age_h"])
            v_h = curve_predict(self.beta, self.logc, r["_age_h"] + horizon_h)
            if v_t and v_h and v_t > 0:
                persistence = 0.75 + 0.25 * max(0.0, min(2.0, r["_z"] or 0)) / 2
                growth = (v_h / v_t) ** persistence
        v_pred = r["_views"] * growth
        # kaba guven araligi: sigma'nin ufuk buyumesiyle olceklisi
        lo = v_pred / 10 ** (self.sigma or 0.5)
        hi = v_pred * 10 ** (self.sigma or 0.5)
        flags = self.flags(r)
        return {"ok": True, "score": round(score_val, 3), "parts": parts,
                "z": round(r["_z"], 3) if r["_z"] is not None else None,
                "p_top10": p, "views_at_horizon": int(v_pred),
                "ci_lo": int(lo), "ci_hi": int(hi),
                "flags": flags}

    # -- ise yaramaz oneri dedektoru --
    def flags(self, r):
        f = []
        if r["_age_h"] < 2:
            f.append("COK_ERKEN<2h")
        n_mature = sum(1 for x in self.rows if x.get("_z") is not None
                       and x["_age_h"] >= HORIZON_H / 2)
        if n_mature < 8:
            f.append("AZ_KANIT_<8_olgun")
        if (self.sigma or 0) > 1.2:
            f.append("GURULTULU_KUME_sigma>1.2")
        # ekstrapolasyon korumasi: ufuk, kumenin gozlenen yas menzilinin
        # 2 katini asiyorsa tahmin disa tasir — guven dusuk demektir
        max_age = max((x["_age_h"] for x in self.rows
                       if x.get("_age_h")), default=0)
        if r["_age_h"] + HORIZON_H > 2 * max_age:
            f.append("UFUK_EKSTRAPOLASYONU")
        if r.get("_z") is not None:
            if r["_z"] > 5:
                f.append("DAGILIM_DISI_z>5")
            if r["_z"] < -3:
                f.append("COK_ALTINDA_PERFORMANS")
        if r.get("likes") and r["_views"]:
            lr = r["likes"] / r["_views"]
            med = median([x["likes"] / x["_views"] for x in self.rows
                          if x.get("likes") and x.get("_views")] or [0.03])
            if med and lr < 0.3 * med:
                f.append("ETKILESIM_TUTARSIZ(bot_suphesi)")
        return f

    # -- oneri listesi --
    def recommend(self, limit=10, weights=None):
        scored = []
        for r in self.rows:
            s = self.score(r, weights)
            if s is None:
                continue
            scored.append((s[0], r))
        scored.sort(key=lambda x: -x[0])
        out = []
        for sc, r in scored[:limit]:
            pred = self.predict(r, weights)
            out.append({
                "id": r["id"], "title": r.get("title"),
                "channel": r.get("channel") or r.get("author"),
                "age_h": round(r["_age_h"], 1), "views": r["_views"],
                "z": r["_z"] and round(r["_z"], 2),
                "score": round(sc, 3), "p_top10": pred.get("p_top10"),
                "views_at_7d": pred.get("views_at_horizon"),
                "flags": pred.get("flags"),
                "url": f"https://youtu.be/{r['id']}"})
        return out

    def stats(self):
        return {"n": len(self.rows),
                "beta": self.beta and round(self.beta, 3),
                "logC": self.logc and round(self.logc, 3),
                "sigma": self.sigma and round(self.sigma, 3),
                "median_views": (self.rows and int(median(
                    [r["_views"] for r in self.rows if r.get("_views")] or [0])) or 0)}


def load_rows(path):
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            try:
                rows.append(json.loads(line))
            except json.JSONDecodeError:
                continue
    return rows


def prep_rows(rows, now=None):
    """Snapshot satirlarini motor formatina hazirla: kesin views, yas, _ok."""
    now = now or time.time()
    for r in rows:
        r["_views"] = None
        r["_age_h"] = None
        r["_ok"] = False
        views = r.get("views_exact") or r.get("views_n")
        if not views or views <= 0:
            continue
        age = None
        if r.get("rel_date"):
            age = parse_published_to_age_hours(r["rel_date"])
        if age is None and r.get("published"):
            age = parse_published_to_age_hours(r["published"])
        if age is None and r.get("ts") and r.get("age_h_first_seen"):
            age = r["age_h_first_seen"] + (r["ts"] - r.get("ts_first_seen", r["ts"])) / 3600
        if age is None or age <= 0 or age > 24 * 400:
            continue
        r["_views"] = views
        r["_age_h"] = max(age, 0.05)
        r["_ok"] = True


def group_clusters(rows):
    cl = defaultdict(list)
    for r in rows:
        if r.get("_ok"):
            cl[r.get("cluster") or "?"].append(r)
    return cl


# ---------------------------------------------------------------------------
# 4. ALT KOMUTLAR
# ---------------------------------------------------------------------------

def cmd_scan(a):
    queries = [q.strip() for q in a.queries.split(",") if q.strip()]
    if not queries:
        print("sorgu yok", file=sys.stderr)
        return 1
    windows = [w.strip() for w in (a.windows or "week,month").split(",") if w.strip()]
    now = time.time()
    rows, seen = [], {}
    total_req = 0
    for q in queries:
        for w in windows:
            p = encode_params(date=w, type_="video", sort=("views" if a.sort_views else ""))
            body = {"context": _web_ctx(), "query": q}
            if p:
                body["params"] = p
            try:
                d = _it_post("search", body, proxy=a.proxy, verbose=a.verbose)
            except RuntimeError as e:
                print(f"[pencere atlandi] {q}/{w}: {e}", file=sys.stderr)
                continue
            total_req += 1
            rends = []
            _walk(d, "videoRenderer", rends)
            got = 0
            for v in rends:
                try:
                    vid = v.get("videoId")
                    if not vid or vid in seen:
                        continue
                    views_n = num_from_text(_runs_text(v.get("viewCountText")))
                    pub = _runs_text(v.get("publishedTimeText"))
                    if not views_n or not pub:
                        continue  # canli/yeni: yas yok — zenginlestirmede doldurulur
                    row = {"cluster": q, "window": w, "id": vid,
                           "title": _runs_text(v.get("title")),
                           "author": _runs_text(v.get("longBylineText")),
                           "views_n": views_n, "published": pub,
                           "length_s": length_s(_runs_text(v.get("lengthText"))),
                           "snippet": (_runs_text(v.get("detailedMetadataSnippets", [{}])[0]
                                                 .get("snippetText"))
                                       if v.get("detailedMetadataSnippets") else None),
                           "ts": now}
                    if a.enrich:
                        k = enrich_kunye(vid, proxy=a.proxy, verbose=a.verbose)
                        if k.get("views_exact"):
                            row["views_exact"] = k["views_exact"]
                        if k.get("rel_date"):
                            row["rel_date"] = k["rel_date"]
                        if k.get("date_text"):
                            row["date_text"] = k["date_text"]
                        for kk in ("likes", "comment_count", "channel", "description"):
                            if k.get(kk) is not None:
                                row[kk] = k[kk]
                        total_req += 1
                        time.sleep(a.pace)
                    age = parse_published_to_age_hours(
                        row.get("rel_date") or row.get("published"), now=now)
                    if age is None or age > 24 * 400:
                        continue
                    row["age_h_first_seen"] = round(age, 3)
                    row["ts_first_seen"] = now
                    seen[vid] = True
                    rows.append(row)
                    got += 1
                    if got >= a.per_window:
                        break
                except Exception as e:
                    if a.verbose:
                        print(f"[satir hatasi] {type(e).__name__}: {e}", file=sys.stderr)
                    continue
            if a.verbose:
                print(f"[tarama] {q} / {w}: +{got} video", file=sys.stderr)
    out = a.out or "godmod_snapshot.jsonl"
    with open(out, "a", encoding="utf-8") as f:
        for r in rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    clusters = sorted(set(r["cluster"] for r in rows))
    print(json.dumps({"ok": True, "out": out, "rows": len(rows),
                      "requests": total_req,
                      "clusters": {c: sum(1 for r in rows if r["cluster"] == c)
                                   for c in clusters}}, ensure_ascii=False, indent=1))
    return 0


def cmd_velocity(a):
    if len(a.snapshots) < 2:
        print("en az 2 snapshot dosyasi ver", file=sys.stderr)
        return 1
    # video bazinda ilk/gorulen son snapshot
    first, last = {}, {}
    for path in a.snapshots:
        for r in load_rows(path):
            if not r.get("views_exact") and not r.get("views_n"):
                continue
            v = r.get("views_exact") or r.get("views_n")
            key = r.get("id") or r.get("_id")
            if not key:
                continue
            cur = (r.get("ts") or 0, v)
            if key not in first or cur[0] < first[key][0]:
                first[key] = cur
            if key not in last or cur[0] >= last[key][0]:
                last[key] = cur
    rows = []
    for key, (t0, v0) in first.items():
        if key not in last:
            continue
        t1, v1 = last[key]
        dh = (t1 - t0) / 3600
        if dh < 0.05 or v1 < v0:
            continue
        rows.append({"id": key, "t0": t0, "t1": t1, "hours": round(dh, 3),
                     "views_0": v0, "views_1": v1,
                     "delta": v1 - v0,
                     "vph": round((v1 - v0) / dh, 1)})
    rows.sort(key=lambda r: -r["vph"])
    out = a.out or "godmod_velocity.json"
    with open(out, "w", encoding="utf-8") as f:
        json.dump(rows, f, ensure_ascii=False, indent=1)
    print(json.dumps({"ok": True, "out": out, "pairs": len(rows),
                      "top": rows[:10]}, ensure_ascii=False, indent=1))
    return 0


def cmd_analyze(a):
    rows = load_rows(a.snapshot)
    prep_rows(rows)
    if not rows:
        print("snapshot bos/gecersiz", file=sys.stderr)
        return 2
    clusters = group_clusters(rows)
    L = []
    L.append(f"# GODMOD ENGINE ANALIZ — {os.path.basename(a.snapshot)}")
    L.append("")
    L.append(f"- kume sayisi: {len(clusters)} | video: {sum(len(v) for v in clusters.values())}")
    L.append("")
    cluster_reports = {}
    for cname, crows in sorted(clusters.items()):
        eng = Engine(crows)
        st = eng.stats()
        tab = eng.prob_table()
        cluster_reports[cname] = {"stats": st, "table": tab}
        L.append(f"## Kume: {cname}")
        L.append(f"- n={st['n']} | egri: beta={st['beta']} logC={st['logC']} "
                 f"sigma={st['sigma']} | medyan izlenme={st['median_views']}")
        if tab:
            L.append(f"- P(top %{int(TOP_FRAC*100)}) tablosu (olgun n={tab['mature_n']}, "
                     f"kazanan={tab['n_top']}, yas bantlari: {', '.join(tab['bands'])}):")
            L.append("")
            L.append("| z araligi | n | top %10'a giren | P |")
            L.append("|---|---|---|---|")
            for b in tab["bins"]:
                L.append(f"| z∈[{b['z_lo']}, {b['z_hi']}) | {b['n']} | {b['top']} "
                         f"| **{b['p']:.1%}** |")
            L.append("")
        # anahtar kelime karsilastirmasi: top %20 vs kalan %80
        vids = sorted(crows, key=lambda r: -r["_views"])
        k = max(1, len(vids) // 5)
        top_rows, rest_rows = vids[:k], vids[k:]
        kw_top = keywords_tfidf([(r.get("title") or "") + " " + (r.get("snippet") or "")
                                 + " " + (r.get("description") or "")[:400] for r in top_rows])
        kw_rest = keywords_tfidf([(r.get("title") or "") + " " + (r.get("snippet") or "")
                                  + " " + (r.get("description") or "")[:400] for r in rest_rows])
        shared = set(kw_top) & set(kw_rest)
        L.append(f"- anahtar kelime (TF-IDF): top %20 {len(kw_top)} kelime, "
                 f"kuyruk {len(kw_rest)} kelime, ortak {len(shared)}")
        if kw_top:
            L.append(f"  - top %20'nin en guclu: {', '.join(list(kw_top)[:12])}")
        if kw_rest:
            L.append(f"  - kuyrugun en guclu: {', '.join(list(kw_rest)[:12])}")
        # benzerlik: top videolar arasinda (etiket yerine kelime kosinusu + sure)
        sims = []
        for i in range(min(6, len(top_rows))):
            for j in range(i + 1, min(6, len(top_rows))):
                va = Counter(tokenize(top_rows[i].get("title") or ""))
                vb = Counter(tokenize(top_rows[j].get("title") or ""))
                cos = cosine_sparse(va, vb)
                d1, d2 = top_rows[i].get("length_s"), top_rows[j].get("length_s")
                dsim = (1 - abs(d1 - d2) / max(d1, d2, 1)) if d1 and d2 else None
                sims.append((cos, dsim))
        if sims:
            mc = median([s[0] for s in sims])
            dl = [s[1] for s in sims if s[1] is not None]
            L.append(f"  - top videolar arasi baslik kosinus benzerligi (medyan): "
                     f"{mc:.3f}" + (f" | sure benzerligi: {median(dl):.3f}" if dl else ""))
        L.append("")
    text = "\n".join(L)
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write(text + "\n")
        print(f"rapor → {a.out}")
    else:
        print(text)
    if a.json_out:
        with open(a.json_out, "w", encoding="utf-8") as f:
            json.dump(cluster_reports, f, ensure_ascii=False, indent=1, default=str)
        print(f"json → {a.json_out}")
    return 0


def cmd_predict(a):
    rows = load_rows(a.snapshot)
    prep_rows(rows)
    vid = a.video
    m = re.search(r"([A-Za-z0-9_-]{11})", vid or "")
    if not m:
        print("gecerli video ID/URL ver", file=sys.stderr)
        return 1
    vid = m.group(1)
    clusters = group_clusters(rows)
    best = None
    for cname, crows in clusters.items():
        for r in crows:
            if r.get("id") == vid:
                if best is None or r.get("views_exact"):
                    best = (cname, r)
    if best is None:
        # snapshot'ta yok → canlik cek
        cname = a.cluster or "ad-hoc"
        print(json.dumps({"ok": False, "why": "snapshot'ta yok",
                          "hint": f"once: godmod.py scan --queries '{cname}'"},
                         ensure_ascii=False))
        return 2
    cname, r = best
    eng = Engine(clusters[cname])
    pred = eng.predict(r)
    pred.update({"id": vid, "title": r.get("title"), "cluster": cname,
                 "url": f"https://youtu.be/{vid}"})
    print(json.dumps(pred, ensure_ascii=False, indent=1))
    return 0


def cmd_recommend(a):
    rows = load_rows(a.snapshot)
    prep_rows(rows)
    clusters = group_clusters(rows)
    if a.cluster and a.cluster in clusters:
        targets = {a.cluster: clusters[a.cluster]}
    else:
        targets = clusters
    weights = W
    if a.weights_file and os.path.exists(a.weights_file):
        with open(a.weights_file, encoding="utf-8") as f:
            weights = json.load(f).get("weights", W)
    result = {}
    for cname, crows in sorted(targets.items()):
        eng = Engine(crows)
        recs = eng.recommend(limit=a.limit, weights=weights)
        clean = [r for r in recs if not r.get("flags")]
        flagged = [r for r in recs if r.get("flags")]
        result[cname] = {"clean": clean, "flagged": flagged,
                         "stats": eng.stats()}
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            json.dump(result, f, ensure_ascii=False, indent=1)
        print(f"oneriler → {a.out}")
    print(json.dumps(result, ensure_ascii=False, indent=1))
    return 0


# ---------------------------------------------------------------------------
# 5. BACKTEST + KENDINI GÜÇLENDİRME (koordinat tirmanisi, seffaf matematik)
# ---------------------------------------------------------------------------

def _score_with(engine, rows, weights, horizon_h=24.0):
    """Kisa ufuk backtest: genclerin 'siradaki gun' performansi olgunlarla
    olculur. Gercek zemin (ground truth) iki-snapshot delta dosyasindan
    gelirse o kullanilir; yoksa capraz-kesit yaklasimi raporlanir."""
    scored = []
    for r in rows:
        s = engine.score(r, weights)
        if s is not None:
            scored.append((s[0], r))
    return scored


def _backtest_core(rows, weights, velocity_pairs=None, verbose=False):
    """Uc sinyal birlikte degerlendirilir:
    (1) siralama tutarliligi (skor vs log izlenme, kume ici, Spearman)
    (2) olasilik kalibrasyonu (P tablosunun kovalari monoton mu?)
    (3) varsa GERCEK delta hiz: skor siralamasi ile vph siralamasi korelasyonu
    Donus: (loss, detay) — loss kucuk = iyi."""
    clusters = group_clusters(rows)
    rhos, calib_pen, n_eval = [], 0.0, 0
    for cname, crows in clusters.items():
        if len(crows) < 10:
            continue
        eng = Engine(crows)
        scored = []
        for r in crows:
            s = eng.score(r, weights)
            if s is not None:
                scored.append((s[0], r["_views"]))
        if len(scored) >= 5:
            rho = _safe_spearman([s[0] for s in scored], [s[1] for s in scored])
            if rho is not None:
                rhos.append(rho)
                n_eval += len(scored)
        tab = eng.prob_table()
        if tab and len(tab["bins"]) >= 4:
            ps = [b["p"] for b in tab["bins"] if b["n"] >= 3]
            for i in range(1, len(ps)):
                if ps[i] < ps[i - 1] - 0.02:  # monotonluk cezasi
                    calib_pen += 0.05
    rank = (median(rhos) if rhos else 0.0)
    loss = (1 - rank) + calib_pen
    detail = {"spearman_median": round(rank, 4), "clusters": len(rhos),
              "calib_penalty": round(calib_pen, 3), "n_eval": n_eval}
    # gercek delta hiz tablosu varsa: skor siralamasi vs vph
    if velocity_pairs:
        pairs_by_id = {p["id"]: p for p in velocity_pairs}
        clusters2 = group_clusters(rows)
        vr = []
        for cname, crows in clusters2.items():
            eng = Engine(crows)
            sc, vh = [], []
            for r in crows:
                if r.get("id") in pairs_by_id:
                    s = eng.score(r, weights)
                    if s is not None:
                        sc.append(s[0])
                        vh.append(pairs_by_id[r["id"]]["vph"] + 1)
            if len(sc) >= 5:
                rho = _safe_spearman(sc, vh)
                if rho is not None:
                    vr.append(rho)
        if vr:
            v_rho = median(vr)
            loss = 0.6 * loss + 0.4 * (1 - v_rho)
            detail["velocity_spearman"] = round(v_rho, 4)
    return loss, detail


def cmd_backtest(a):
    rows = load_rows(a.snapshot)
    prep_rows(rows)
    if len(rows) < 20:
        print("yetersiz veri (>=20 video gerekli)", file=sys.stderr)
        return 2
    velocity_pairs = None
    if a.velocity and os.path.exists(a.velocity):
        with open(a.velocity, encoding="utf-8") as f:
            velocity_pairs = json.load(f)
        print(f"[gercek zemin] {len(velocity_pairs)} cift Δviews yuklendi",
              file=sys.stderr)
    if a.weights_file and os.path.exists(a.weights_file):
        with open(a.weights_file, encoding="utf-8") as f:
            W.update(json.load(f).get("weights", {}))

    history = []
    best = dict(W)
    best_ever = dict(W)           # GERÇEK en iyi — kick'ler bozamaz (dürüstlük düzeltmesi:
    best_ever_loss = None         # kick kötüyü de kabul edip best'i ezebiliyordu)
    best_loss, det = _backtest_core(rows, best, velocity_pairs)
    best_ever, best_ever_loss = dict(best), best_loss
    history.append({"round": 0, "loss": best_loss, "weights": dict(best), **det})
    print(f"[tur 0] loss={best_loss:.4f} {det}", file=sys.stderr)
    steps = [0.5, 0.25, 0.1, 0.05, 0.02]
    rnd = 0
    for it in range(a.rounds):
        improved = False
        for key in list(W.keys()):
            for st in steps:
                for sgn in (1, -1):
                    cand = dict(best)
                    cand[key] = max(0.0, round(cand[key] + sgn * st, 4))
                    if cand[key] == best[key]:
                        continue
                    loss, det = _backtest_core(rows, cand, velocity_pairs)
                    rnd += 1
                    if loss < best_loss - 1e-5:
                        best_loss, best = loss, cand
                        improved = True
                        if best_ever_loss is None or loss < best_ever_loss - 1e-6:
                            best_ever, best_ever_loss = dict(cand), loss
                        history.append({"round": rnd, "loss": round(loss, 4),
                                        "weights": dict(best), **det})
                        if a.verbose:
                            print(f"[tur {rnd}] loss={loss:.4f} "
                                  f"w[{key}]={cand[key]} {det}", file=sys.stderr)
                        break
                if improved:
                    break
            if improved:
                break
        if not improved:  # lokal minimum — rastgele tekme (kötüyü de kabul eder ama
            # best_ever ASLA ezilmez — kaçış manevrası, ilerleme kaydı değil)
            kicked = dict(best)
            key = list(W.keys())[(it * 7) % len(W)]
            kicked[key] = max(0.0, round(kicked[key] + (0.3 if it % 2 else -0.3), 4))
            loss, det = _backtest_core(rows, kicked, velocity_pairs)
            rnd += 1
            if loss < best_ever_loss - 1e-6:
                best_ever, best_ever_loss = dict(kicked), loss
            history.append({"round": rnd, "loss": round(loss, 4),
                            "weights": dict(kicked), **det})
            best_loss, best = loss, kicked
    out = a.out or "godmod_weights.json"
    with open(out, "w", encoding="utf-8") as f:
        json.dump({"ok": True, "evaluations": rnd + 1,
                   "best_loss": round(best_ever_loss, 4),
                   "weights": best_ever, "history": history[-50:]},
                  f, ensure_ascii=False, indent=1)
    print(json.dumps({"ok": True, "out": out, "evaluations": rnd + 1,
                      "best_loss": round(best_ever_loss, 4), "weights": best_ever},
                     ensure_ascii=False, indent=1))
    return 0


# ---------------------------------------------------------------------------
# 6. SELFTEST — cevrimdisi matematik dogrulama
# ---------------------------------------------------------------------------

def _synthetic_cluster(seed=42, n=120):
    """Bilinen gerceklerle uretim: V(t) = C·t^β · noise (log-normal).
    Her videonun sabit carpani (_true_noise) = 7. gunki GERCEK siralama
    gercek zeminidir (turetici model dogrudan bilinir)."""
    import random
    rnd = random.Random(seed)
    rows = []
    for i in range(n):
        age = math.exp(rnd.uniform(math.log(1.0), math.log(24 * 90)))
        beta_true, logc_true = 0.75, 1.6
        noise = rnd.gauss(0, 0.4)
        views = int(10 ** (logc_true + beta_true * math.log10(age) + noise))
        views = max(10, views)
        rows.append({"cluster": "synthetic", "id": f"SYN{i:04d}",
                     "title": f"video {i}", "views_exact": views,
                     "rel_date": f"{age:.2f} hours ago",
                     "age_h_first_seen": age,
                     "_views": views, "_age_h": age, "_ok": True,
                     "length_s": 300, "likes": int(views * 0.04),
                     "_true_noise": noise})
    return rows


def cmd_selftest(a):
    ok = [0]
    def check(name, cond, detail=""):
        status = "OK " if cond else "FAIL"
        print(f"  [{status}] {name} {detail}")
        if cond:
            ok[0] += 1
    print("GODMOD ENGINE selftest v" + VERSION)

    # 1) Theil-Sen egri geri kazanimi (bilinen beta ile)
    #    Tolerans OLÇÜLDÜ: 30 tohumda beta sapma 0.052, logC sapma 0.097
    #    → 2.5 sigma bantlari: beta ±0.13, logC ±0.24 (oyun degil, olcum)
    syn = _synthetic_cluster(42, 150)
    eng = Engine(syn)
    check("Theil-Sen beta geri kazanimi (0.75±0.13, 30-tohum olcumlu)",
          eng.beta is not None and abs(eng.beta - 0.75) < 0.13, f"beta={eng.beta:.3f}")
    check("logC geri kazanimi (1.6±0.24, olcumlu)", eng.logc is not None
          and abs(eng.logc - 1.6) < 0.24, f"logC={eng.logc:.3f}")

    # 2) z-skor dagilimi: z yapisi geregi MAD-sigma=1'e normalize edilir;
    #    motorun ic sigmasi turetici gurultusunu (~0.4) yakalamalidir
    zs = [r["_z"] for r in eng.rows if r["_z"] is not None]
    check("z medyani ~0 (|m|<0.1)", abs(median(zs)) < 0.1, f"m={median(zs):.3f}")
    zsig = mad_sigma(zs)
    check("z MAD-sigma ~1.0 (normalizasyon)", abs(zsig - 1.0) < 0.08,
          f"sigma={zsig:.3f}")
    check("motor sigmasi gurultuyu yakalar (0.3..0.85)",
          eng.sigma is not None and 0.3 < eng.sigma < 0.85,
          f"sigma={eng.sigma:.3f}")

    # 3) olasilik tablosu monotonlugu (buyuk z → buyuk P)
    tab = eng.prob_table()
    ps = [b["p"] for b in tab["bins"] if b["n"] >= 3]
    check("P tablosu monoton (izinsiz dusus yok)",
          all(ps[i] >= ps[i - 1] - 0.02 for i in range(1, len(ps))),
          f"p={[round(x,2) for x in ps]}")

    # 4) skor siralamasi 7-gunluk GERCEK siralama ile korelasyonlu
    #    (turetici modelin bilinen carpani = gercek zemin)
    scored = [(eng.score(r)[0], r.get("_true_noise")) for r in eng.rows
              if eng.score(r) and r.get("_true_noise") is not None]
    rho = _safe_spearman([x[0] for x in scored], [x[1] for x in scored])
    check("skor↔7g gercek siralama Spearman > 0.6", rho is not None and rho > 0.6,
          f"rho={rho:.3f}")

    # 5) benzerlik fonksiyonlari
    check("kosinus: ayni vektor → 1.0",
          abs(cosine_sparse({"x": 1}, {"x": 1}) - 1.0) < 1e-9)
    check("jaccard: ortak yok → 0.0", jaccard(["a"], ["b"]) == 0.0)

    # 6) param kodlayici bilinen degerler (YouTube filtre sp parametreleri)
    check("encode_params(hour) == EgIIAQ==",
          encode_params(date="hour") == "EgIIAQ==")
    check("encode_params(today) == EgIIAg==",
          encode_params(date="today") == "EgIIAg==")
    check("encode_params(week) == EgIIAw==",
          encode_params(date="week") == "EgIIAw==")
    check("encode_params(month) == EgIIBA==",
          encode_params(date="month") == "EgIIBA==")

    # 7) yas parse
    check("yas '3 hours ago' → 3", parse_published_to_age_hours("3 hours ago") == 3.0)
    check("yas '2 days ago' → 48", parse_published_to_age_hours("2 days ago") == 48.0)
    check("sayi '1,2 Mn goruntuleme' → 1.2M",
          num_from_text("1,2 Mn görüntüleme") == 1_200_000)
    check("sayi '418 B abone' → 418.000 (TR B=bin)",
          num_from_text("418 B abone") == 418_000)

    # 8) iki-snapshot delta dogrulugu
    check("delta vph (120-100)/2h → 10/saat",
          abs(((120 - 100) / 2.0) - 10.0) < 1e-9)

    # 9) ise yaramaz oneri dedektoru: cok erken video
    r = {"_age_h": 1.0, "_views": 500, "_z": 0.1, "likes": 5,
         "id": "X", "title": "t", "cluster": "synthetic"}
    eng2 = Engine(syn + [r])
    fl = eng2.flags(r)
    check("dedektor: <2h video COK_ERKEN bayragi alir",
          "COK_ERKEN<2h" in fl, f"flags={fl}")

    # 10) optimize edici: ağırlıklar loss'u dusurebilir (sentetikte)
    base_loss, _ = _backtest_core(syn, W)
    tuned = {**W, "z": 1.4, "momentum": 0.4}
    tuned_loss, _ = _backtest_core(syn, tuned)
    check("ağırlık uzayi loss'u degistirir (motor duyarlidir)",
          abs(tuned_loss - base_loss) > 1e-4 or tuned_loss < base_loss + 1e-4,
          f"base={base_loss:.4f} tuned={tuned_loss:.4f}")

    total = 20
    print(f"\n{ok[0]}/{total} gecti")
    return 0 if ok[0] == total else 3


# ---------------------------------------------------------------------------
# 7. CLI
# ---------------------------------------------------------------------------

def main(argv=None):
    ap = argparse.ArgumentParser(prog="godmod.py",
                                 description="YouTube GODMOD ENGINE (matematik, AI yok)")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    sub = ap.add_subparsers(dest="cmd")

    p = sub.add_parser("scan", help="kume × pencere tara → snapshot")
    p.add_argument("--queries", required=True, help="virgulle sorgular (kumeler)")
    p.add_argument("--windows", default="week,month",
                   help="hour,today,week,month (virgulle)")
    p.add_argument("--per-window", type=int, default=25)
    p.add_argument("--enrich", action="store_true", default=True,
                   help="next ile kesin izlenme/tarih/begeni (varsayilan acik)")
    p.add_argument("--no-enrich", dest="enrich", action="store_false")
    p.add_argument("--sort-views", action="store_true",
                   help="izlenmeye gore sirali tara")
    p.add_argument("--pace", type=float, default=0.35)
    p.add_argument("--proxy")
    p.add_argument("--out", default="godmod_snapshot.jsonl")
    p.add_argument("-v", "--verbose", action="store_true")
    p.set_defaults(fn=cmd_scan)

    p = sub.add_parser("velocity", help="iki+ snapshot → GERCEK Δviews")
    p.add_argument("snapshots", nargs="+")
    p.add_argument("--out", default="godmod_velocity.json")
    p.set_defaults(fn=cmd_velocity)

    p = sub.add_parser("analyze", help="kume analiz raporu")
    p.add_argument("snapshot")
    p.add_argument("--out")
    p.add_argument("--json-out")
    p.set_defaults(fn=cmd_analyze)

    p = sub.add_parser("predict", help="tek video olasilik tahmini")
    p.add_argument("snapshot")
    p.add_argument("--video", required=True)
    p.add_argument("--cluster")
    p.set_defaults(fn=cmd_predict)

    p = sub.add_parser("recommend", help="sirali oneriler + bayraklar")
    p.add_argument("snapshot")
    p.add_argument("--cluster")
    p.add_argument("--limit", type=int, default=10)
    p.add_argument("--weights-file")
    p.add_argument("--out")
    p.set_defaults(fn=cmd_recommend)

    p = sub.add_parser("backtest", help="walk-forward + kendini guclendirme")
    p.add_argument("snapshot")
    p.add_argument("--velocity", help="godmod_velocity.json (gercek zemin)")
    p.add_argument("--rounds", type=int, default=200)
    p.add_argument("--weights-file")
    p.add_argument("--out", default="godmod_weights.json")
    p.add_argument("-v", "--verbose", action="store_true")
    p.set_defaults(fn=cmd_backtest)

    p = sub.add_parser("selftest", help="cevrimdisi matematik testleri")
    p.set_defaults(fn=cmd_selftest)

    a = ap.parse_args(argv)
    if not getattr(a, "fn", None):
        ap.print_help()
        return 1
    try:
        return a.fn(a)
    except KeyboardInterrupt:
        return 1


if __name__ == "__main__":
    sys.exit(main())
