#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_search.py — YouTube arama çekici v1.0.0
Innertube `/youtubei/v1/search` (tarayıcının kullandığı iç API), tek dosya,
sıfır bağımlılık (yalnız curl), anahtar/giriş GEREKMEZ.

Yetenekler
----------
- Her sorgu: video, Shorts, kanal, oynatma listesi, kurs, miks — hepsi tek geçişte
- FİLTRELER (tarayıcıdaki "Filtreler" menüsünün aynısı, protobuf params):
    --type video|channel|playlist|movie|all      sonuç türü
    --date hour|today|week|month|year            yükleme tarihi
    --duration short|medium|long                 süre (<4dk, 4-20dk, >20dk)
    --sort relevance|date|views|rating           sıralama
    --features hd,subtitles,live,4k,3d,cc,360,location,hdr,purchased,vr180
- --max N: hedef sonuç sayısı (100, 1000, 10000... sayfalama otomatik)
- --pages N: en fazla sayfa (1 sayfa ≈ 20 sonuç, 1 istek)
- ID bazlı dedup: aynı sonuç iki kez yazılmaz
- Sonuç başına: başlık, tür (video/short/kanal/playlist/kurs/miks), videoId/ID,
  kanal, izlenme (metin + sayı), süre (metin + saniye), tarih, canlı/HD/4K
  etiketleri, açıklama kırıntısı, URL
- --stats: istek/sayfa/tekil sonuç sayısı, hız, throttle (429) durumu
- --delay SN, --retries N (429'da üstel geri çekilme), --proxy
- --lang tr --gl TR (arayüz dili + ülke kodu; sonuçları ETKİLER)
- Çıktı: json | jsonl | csv | txt

Bilinen sınırlar (canlı ölçüldü — bkz. TEST_RESULTS.md §10)
-----------------------------------------------------------
- Sayfa başına ~20 sonuç (11-20 arasında değişir; bazı slotlar shorts rafıdır)
- Sayfalama YouTube tarafında sonlanır: token tükenince doğal biter
  (--max ulaşılmadan token bitebilir; bu YouTube'un arama penceresidir)
- Sıralama "relevance"ta her sorgu hafif değişebilir (A/B), dedup ID'yi korur

Örnekler
--------
    # ilk 100 video sonucu (varsayılan tür=video değil: TÜM türler gelir)
    python3 youtube_search.py "python dersleri" --max 100

    # sadece video, izlenme sıralı, bu yıl, 4K
    python3 youtube_search.py "doğa belgeseli" --type video --sort views \\
        --date year --features 4k --max 200 --stats

    # canlı yayınlar (şu an)
    python3 youtube_search.py "müzik" --type video --date hour --max 50

    # kanalları bul, CSV'ye dök
    python3 youtube_search.py "python eğitim" --type channel --max 50 \\
        --format csv --out kanallar.csv

Çıkış kodları
-------------
    0  başarı
    1  genel hata
    2  geçersiz argüman
    3  sonuç yok
    4  güvenli arama engeli / sorgu reddedildi
    5  ağ hatası (limit: --retries doldu)
"""

import argparse
import base64
import csv
import io
import json
import subprocess
import sys
import time

VERSION = "1.0.0"

UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

# ------------------------------------------------------------------ protobuf

SORTS = {"relevance": None, "rating": 1, "date": 2, "views": 3,
         "popularity": 3}
DATES = {"hour": 1, "today": 2, "week": 3, "month": 4, "year": 5}
TYPES = {"video": 1, "channel": 2, "playlist": 3, "movie": 4,
         "shorts": 5}  # 5 = 2024+ UI 'Shorts' çipi (EgIQCQ==)
DURATIONS = {"short": 1, "medium": 3, "long": 2,
             "under3": 4, "3to20": 5}  # 4/5 = 2025 UI ('3 dkdan az', '3-20 dk')
FEATURES = {"hd": 1, "subtitles": 2, "cc": 3, "3d": 4, "live": 5, "purchased": 6,
            "4k": 7, "360": 8, "location": 9, "hdr": 10, "vr180": 11}


def _varint(n):
    out = b""
    while True:
        b7 = n & 0x7F
        n >>= 7
        out += bytes([b7 | (0x80 if n else 0)])
        if not n:
            return out


def _fvarint(field, val):
    return bytes([(field << 3) | 0]) + _varint(val)


def _fmsg(field, payload):
    return bytes([(field << 3) | 2]) + _varint(len(payload)) + payload


def encode_params(sort=None, date=None, duration=None, type_=None, features=()):
    """Tarayıcının 'Filtreler' params'unu saf Python'da üretir (b64).
    Bilinen birebir eşleşmelerle doğrulandı:
      type=video -> EgIQAQ== | date=today -> EgIIAg== | duration=long -> EgIYAg==
      sort=views+type=video -> CAMSAhAB | features=hd -> EgIoAQ=="""
    sub = b""
    if date:
        sub += _fvarint(1, DATES[date])
    if type_:
        sub += _fvarint(2, TYPES[type_])
    if duration:
        sub += _fvarint(3, DURATIONS[duration])
    for f in features or ():
        sub += _fvarint(5, FEATURES[f])
    out = b""
    if sort and SORTS[sort] is not None:
        out += _fvarint(1, SORTS[sort])
    if sub:
        out += _fmsg(2, sub)
    if not out:
        return None
    return base64.b64encode(out).decode()


# ------------------------------------------------------------------ http

class HttpError(Exception):
    def __init__(self, code, detail=""):
        self.code = code
        super().__init__(f"HTTP {code} {detail}")


def curl_post(url, body, proxy=None, timeout=30):
    cmd = ["curl", "-s", "--max-time", str(timeout), "-w", "\n%{http_code}"]
    if proxy:
        cmd += ["--proxy", proxy]
    cmd += ["-X", "POST", url,
            "-H", "Content-Type: application/json",
            "-H", f"User-Agent: {UA}",
            "-d", json.dumps(body)]
    try:
        r = subprocess.run(cmd, capture_output=True, timeout=timeout + 15)
    except (subprocess.TimeoutExpired, OSError) as e:
        raise HttpError(0, str(e))
    raw = r.stdout
    if b"\n" not in raw:
        raise HttpError(0, "boş yanıt")
    body_b, code_b = raw.rsplit(b"\n", 1)
    try:
        code = int(code_b.decode())
    except ValueError:
        code = 0
    if code != 200:
        raise HttpError(code, body_b[:200].decode("utf-8", "ignore"))
    try:
        return json.loads(body_b)
    except json.JSONDecodeError as e:
        raise HttpError(0, f"JSON çözümlenemedi: {e}")


def search_api(ctx, query=None, params=None, continuation=None,
               proxy=None, retries=3, verbose=False, stats=None):
    """`search` çağrısı + 429/hata için üstel geri çekilme."""
    url = "https://www.youtube.com/youtubei/v1/search?prettyPrint=false"
    body = {"context": ctx}
    if query is not None:
        body["query"] = query
    if params:
        body["params"] = params
    if continuation:
        body["continuation"] = continuation
    delay = 1.5
    for attempt in range(retries + 1):
        t0 = time.time()
        try:
            d = curl_post(url, body, proxy=proxy)
            if stats is not None:
                stats["requests"] += 1
                stats["latencies"].append(time.time() - t0)
            return d
        except HttpError as e:
            if stats is not None:
                stats["errors"] += 1
            if attempt >= retries:
                raise
            if e.code == 429 and stats is not None:
                stats["throttled"] += 1
            if verbose:
                print(f"[retry] HTTP {e.code}, {delay:.1f}s bekleniyor "
                      f"(deneme {attempt + 1}/{retries})", file=sys.stderr)
            time.sleep(delay)
            delay = min(delay * 2, 30)


# ------------------------------------------------------------------ çözümleme

def _runs_text(node):
    """{'runs': [...]} veya {'simpleText'/'content': ...} -> düz metin."""
    if not isinstance(node, dict):
        return None
    if "runs" in node:
        return "".join(x.get("text", "") for x in node["runs"]) or None
    for k in ("simpleText", "content", "text"):
        if isinstance(node.get(k), str):
            return node[k]
    return None


TR_MARKERS = ("görüntül", "göruntul", "abone", "izlenme", "izliyor",
              "izleyen", "kişi", "kisi", "video", "sonuç", "sonuc")
EN_MARKERS = ("view", "subscrib", "watching", "watch", "result", "video")


def _views_num(text):
    """'1.988.975 görüntüleme' -> 1988975; '1,2 Mn görüntüleme' -> 1200000.
    'B' TR'de 'bin' (1.000), EN'de 'billion'; metin diline göre ayırt edilir."""
    if not text:
        return None
    import re
    m = re.search(r"([\d][\d.,]*)\s*(K|Mn|Mr|bin|Mn?|milyon|milyar|K|M|B)?", str(text))
    if not m:
        return None
    num, suf = m.group(1), (m.group(2) or "").strip()
    low = suf.lower()
    parts = re.split(r"[.,]", num)
    if suf and len(parts) > 1 and len(parts[-1]) in (3, 4, 5, 6):  # binlik ayrac
        digits = "".join(parts)
    elif suf and len(parts) > 1:
        digits = "".join(parts[:-1]) + "." + parts[-1]  # ondalık (1,2 Mn)
    else:
        digits = "".join(parts)
    try:
        val = float(digits)
    except ValueError:
        return None
    txt = str(text).lower()
    tr_context = any(x in txt for x in TR_MARKERS)
    if low in ("k", "bin"):
        val *= 1_000
    elif low in ("mn", "milyon"):
        val *= 1_000_000
    elif low in ("mr", "milyar"):
        val *= 1_000_000_000
    elif low == "m":
        val *= 1_000_000
    elif low == "b":
        # TR 'B' = bin (418 B abone); EN 'B' = billion (1.2B views)
        val *= 1_000 if tr_context else 1_000_000_000
    return int(val)


def _length_s(text):
    """'10:30' -> 630; '1:02:03' -> 3723."""
    if not text:
        return None
    p = [int(x) for x in str(text).split(":") if x.strip().isdigit()]
    if not p:
        return None
    s = 0
    for x in p:
        s = s * 60 + x
    return s


def _is_live(labels, v):
    for lab in labels or ():
        if str(lab).upper() in ("CANLI", "LIVE", "EN VIVO", "EN DIRECTO"):
            return True
    for o in (v or {}).get("thumbnailOverlays", []):
        st = (o.get("thumbnailOverlayTimeStatusRenderer", {}).get("style") or "").upper()
        if st == "LIVE":
            return True
    return False


def _video_item(v):
    badges = [(b.get("metadataBadgeRenderer", {}).get("label"))
              for b in v.get("badges", [])
              if isinstance(b, dict) and "metadataBadgeRenderer" in b]
    badges = [b for b in badges if b]
    author = (v.get("ownerText", {}).get("runs", [{}])[0].get("text")
              if v.get("ownerText", {}).get("runs") else None) \
        or _runs_text(v.get("longBylineText")) or _runs_text(v.get("shortBylineText"))
    ch_id = None
    ep = (v.get("ownerText", {}).get("runs", [{}])[0].get("navigationEndpoint", {})
          if v.get("ownerText", {}).get("runs") else None) \
        or (v.get("longBylineText", {}).get("runs", [{}])[0].get("navigationEndpoint", {})
            if v.get("longBylineText", {}).get("runs") else None)
    if ep:
        ch_id = (ep.get("browseEndpoint", {}) or {}).get("browseId")
    snip = None
    for s in v.get("detailedMetadataSnippets", [])[:1]:
        snip = _runs_text(s.get("snippetText"))
    vid = v.get("videoId")
    return {
        "kind": "video",
        "id": vid,
        "title": _runs_text(v.get("title")),
        "author": author,
        "channel_id": ch_id,
        "views": _runs_text(v.get("viewCountText")),
        "views_n": _views_num(_runs_text(v.get("viewCountText"))),
        "published": _runs_text(v.get("publishedTimeText")),
        "length": _runs_text(v.get("lengthText")),
        "length_s": _length_s(_runs_text(v.get("lengthText"))),
        "live": _is_live(badges, v),
        "badges": badges,
        "snippet": snip,
        "url": f"https://youtu.be/{vid}" if vid else None,
    }


def _short_item(s):
    title = (s.get("overlayMetadata", {}).get("primaryText", {}) or {}).get("content")
    views = (s.get("overlayMetadata", {}).get("secondaryText", {}) or {}).get("content")
    sid = (s.get("entityId") or "").rsplit("-", 1)[-1]
    if not sid or len(sid) != 11:
        tap = s.get("onTap", {}).get("innertubeCommand", {})
        sid = tap.get("reelWatchEndpoint", {}).get("videoId")
    return {
        "kind": "short",
        "id": sid,
        "title": title,
        "author": None,
        "channel_id": None,
        "views": views,
        "views_n": _views_num(views),
        "published": None,
        "length": None,
        "length_s": None,
        "live": False,
        "badges": [],
        "snippet": None,
        "url": f"https://www.youtube.com/shorts/{sid}" if sid else None,
    }


def _channel_item(c):
    cid = c.get("channelId")
    # DIKKAT: YouTube'un alan adlari ters ada -- kanalda:
    #   videoCountText.simpleText     = '418 B abone'  (ABONE SAYISI)
    #   subscriberCountText.simpleText = '@GitarDersiOG' (KULLANICI ADI)
    subs = (c.get("videoCountText", {}) or {}).get("simpleText")
    handle = (c.get("subscriberCountText", {}) or {}).get("simpleText")
    return {
        "kind": "channel",
        "id": cid,
        "title": _runs_text(c.get("title")),
        "author": _runs_text(c.get("title")),
        "channel_id": cid,
        "views": None,
        "views_n": None,
        "published": None,
        "length": None,
        "length_s": None,
        "live": False,
        "badges": [],
        "snippet": _runs_text(c.get("descriptionSnippet")),
        "url": f"https://www.youtube.com/channel/{cid}" if cid else None,
        "subscribers": subs,
        "subscribers_n": _views_num(subs),
        "handle": handle,
    }


def _playlist_item(p, kind="playlist"):
    pid = p.get("playlistId")
    author = _runs_text(p.get("longBylineText")) or _runs_text(p.get("shortBylineText"))
    ch_id = None
    runs = p.get("longBylineText", {}).get("runs") or p.get("shortBylineText", {}).get("runs")
    if runs:
        ch_id = (runs[0].get("navigationEndpoint", {}).get("browseEndpoint", {}) or {}).get("browseId")
    # playlist'te videoCountText bazen sayi ('54 video'), bazen ilk videolarin
    # baslik listesi olur (runs) -- yalniz simpleText'e guvenilir
    vcount = (p.get("videoCountText", {}) or {}).get("simpleText")
    import re as _re
    m = _re.search(r"(\d+)", vcount or "")
    return {
        "kind": kind,
        "id": pid,
        "title": _runs_text(p.get("title")),
        "author": author,
        "channel_id": ch_id,
        "views": None,
        "views_n": None,
        "published": _runs_text(p.get("publishedTimeText")),
        "length": None,
        "length_s": None,
        "live": False,
        "badges": [],
        "snippet": _runs_text(p.get("descriptionSnippet")),
        "video_count": int(m.group(1)) if m else None,
        "video_count_text": vcount,
        "url": f"https://www.youtube.com/playlist?list={pid}" if pid else None,
    }


def _lockup_item(l):
    ct = (l.get("contentType") or "")
    kind = ("course" if "COURSE" in ct else
            "playlist" if "PLAYLIST" in ct else
            "short" if "SHORT" in ct else "video")
    md = (l.get("metadata", {}) or {}).get("lockupMetadataViewModel", {}) or {}
    title = (md.get("title", {}) or {}).get("content")
    rows = ((md.get("metadata", {}) or {}).get("contentMetadataViewModel", {})
            .get("metadataRows", []))
    meta = []
    for r in rows:
        for part in r.get("metadataParts", []):
            t = ((part.get("text", {}) or {}).get("content"))
            if t:
                meta.append(t)
    author = meta[0] if meta else None
    views = next((m for m in meta if _views_num(m) is not None), None)
    pub = next((m for m in meta if _views_num(m) is None and m is not author), None)
    lid = l.get("contentId")
    # thumbnail rozetinden video sayisi ('54 video')
    vcount = None
    if kind in ("playlist", "course"):
        import re as _re
        badges_txt = json.dumps(l.get("contentImage", {}), ensure_ascii=False)
        m2 = _re.search(r'"text":\s*"(\d+) video"', badges_txt)
        if m2:
            vcount = int(m2.group(1))
    url = (f"https://youtu.be/{lid}" if kind == "video" else
           f"https://www.youtube.com/playlist?list={lid}"
           if kind in ("playlist", "course") else None)
    return {
        "kind": kind, "id": lid, "title": title,
        "author": author, "channel_id": None,
        "views": views, "views_n": _views_num(views),
        "published": pub, "length": None, "length_s": None,
        "live": False, "badges": [],
        "snippet": None, "meta": meta, "url": url,
        "video_count": vcount,
    }


def parse_response(d, counters):
    """Bir arama yanıtından (sonuç listesi, sonraki-continuation) çıkarır.
    Hem ilk yanıtı hem continuation yanıtı çözümler."""
    items, token = [], None

    def feed(section_items):
        nonlocal token
        for it in section_items:
            if not isinstance(it, dict):
                continue
            if "videoRenderer" in it:
                items.append(_video_item(it["videoRenderer"]))
            elif "channelRenderer" in it:
                items.append(_channel_item(it["channelRenderer"]))
            elif "playlistRenderer" in it:
                items.append(_playlist_item(it["playlistRenderer"]))
            elif "radioRenderer" in it:
                items.append(_playlist_item(it["radioRenderer"], kind="mix"))
            elif "lockupViewModel" in it:
                items.append(_lockup_item(it["lockupViewModel"]))
            elif "shortsLockupViewModel" in it:
                items.append(_short_item(it["shortsLockupViewModel"]))
            elif "gridShelfViewModel" in it:
                # Shorts rafı: içindeki her short'u tek sonuç say
                for sub in (it["gridShelfViewModel"].get("contents", [])):
                    if "shortsLockupViewModel" in sub:
                        items.append(_short_item(sub["shortsLockupViewModel"]))
            elif "continuationItemRenderer" in it:
                cir = it["continuationItemRenderer"]
                tok = (cir.get("continuationEndpoint", {})
                       .get("continuationCommand", {}) or {}).get("token")
                if not tok:
                    tok = (cir.get("button", {}).get("buttonRenderer", {})
                           .get("command", {}).get("continuationCommand", {})
                           .get("token"))
                if tok:
                    token = tok
            elif any(k in it for k in ("promotedVideoRenderer", "adSlotRenderer",
                                       "promotedSparklesWebRenderer")):
                counters["ads"] += 1
            elif any(k in it for k in ("horizontalCardListRenderer", "shelfRenderer",
                                       "secondarySearchContainerRenderer",
                                       "chipCloudRenderer", "peopleAlsoWatched")):
                counters["shelves"] += 1  # 'benzer aramalar' rafları: atlanır
            else:
                counters["other"] += 1

    # 1) ilk yanıt: contents.twoColumnSearchResultsRenderer...
    try:
        secs = (d["contents"]["twoColumnSearchResultsRenderer"]["primaryContents"]
                ["sectionListRenderer"]["contents"])
        for s in secs:
            if "itemSectionRenderer" in s:
                feed(s["itemSectionRenderer"].get("contents", []))
            elif "continuationItemRenderer" in s:
                feed([s])
    except (KeyError, TypeError):
        pass

    # 2) continuation yanıtları: onResponseReceivedCommands/Endpoints
    for key in ("onResponseReceivedCommands", "onResponseReceivedEndpoints"):
        for ep in d.get(key, []) or []:
            if not isinstance(ep, dict):
                continue
            for cn in ("appendContinuationItemsAction", "appendContinuationItemsCommand",
                       "reloadContinuationItemsCommand"):
                cmd = ep.get(cn)
                if isinstance(cmd, dict) and "continuationItems" in cmd:
                    for it in cmd["continuationItems"]:
                        if "itemSectionRenderer" in it:
                            feed(it["itemSectionRenderer"].get("contents", []))
                        else:
                            feed([it])
    return items, token


# ------------------------------------------------------------------ akış

def run_search(args):
    ctx = {"client": {"clientName": "WEB", "clientVersion": "2.20260708.00.00",
                       "hl": args.lang, "gl": args.gl},
           "request": {"useSsl": True}}
    params = encode_params(sort=args.sort, date=args.date, duration=args.duration,
                           type_=None if args.type == "all" else args.type,
                           features=tuple(args.features or ()))
    stats = {"requests": 0, "latencies": [], "errors": 0, "throttled": 0,
             "pages": 0, "ads": 0, "shelves": 0, "other": 0, "empty": 0}
    counters = stats  # parse_response sayaçları

    seen, results = set(), []
    query, continuation, estimated = args.query, None, None
    t_start = time.time()

    while True:
        d = search_api(ctx, query=query if continuation is None else None,
                      params=params if continuation is None else None,
                      continuation=continuation,
                      proxy=args.proxy, retries=args.retries,
                      verbose=args.verbose, stats=stats)
        stats["pages"] += 1
        if estimated is None:
            try:
                estimated = int(d.get("estimatedResults") or 0)
            except (TypeError, ValueError):
                estimated = 0
        items, token = parse_response(d, counters)
        if not items:
            stats["empty"] += 1
            if stats["empty"] >= 2:
                break  # yumuşak kısıt / doğal son
            time.sleep(args.delay or 3)
            if continuation is None:
                break
            continue
        new = 0
        for it in items:
            key = it.get("id") or it.get("title") or ""
            if not key or key in seen:
                continue
            seen.add(key)
            results.append(it)
            new += 1
        if args.verbose:
            print(f"[sayfa {stats['pages']}] {new} yeni (toplam {len(results)})",
                  file=sys.stderr)
        if args.max and len(results) >= args.max:
            results = results[:args.max]
            break
        if args.pages and stats["pages"] >= args.pages:
            break
        if token:
            continuation, query, params = token, None, None
        else:
            break  # token yok: YouTube arama penceresinin doğal sonu
        if args.delay:
            time.sleep(args.delay)

    stats["duration"] = time.time() - t_start
    stats["unique"] = len(results)
    return results, estimated, stats


# ------------------------------------------------------------------ çıktı

FIELDS = ["kind", "id", "title", "author", "channel_id", "views", "views_n",
          "published", "length", "length_s", "live", "badges", "snippet", "url",
          "subscribers", "subscribers_n", "handle", "video_count"]


def write_output(results, fmt, out):
    def emit(s):
        if out:
            with open(out, "w", encoding="utf-8") as f:
                f.write(s)
        else:
            sys.stdout.write(s)

    if fmt == "json":
        emit(json.dumps(results, ensure_ascii=False, indent=1))
    elif fmt == "jsonl":
        emit("".join(json.dumps(r, ensure_ascii=False) + "\n" for r in results))
    elif fmt == "csv":
        buf = io.StringIO()
        w = csv.writer(buf, lineterminator="\n")
        w.writerow(FIELDS)
        for r in results:
            row = dict(r)
            if "meta" in row:
                row["snippet"] = " | ".join(row.pop("meta"))
            if isinstance(row.get("badges"), list):
                row["badges"] = ",".join(str(b) for b in row["badges"] if b)
            w.writerow([row.get(f) for f in FIELDS])
        emit(buf.getvalue())
    else:  # txt
        lines = []
        for i, r in enumerate(results, 1):
            bits = [f"{i:5d}. [{r.get('kind')}] {r.get('title') or ''}"]
            extra = []
            if r.get("author"):
                extra.append(str(r["author"]))
            if r.get("subscribers"):
                extra.append(str(r["subscribers"]))
            if r.get("handle"):
                extra.append(str(r["handle"]))
            if r.get("views"):
                extra.append(str(r["views"]))
            if r.get("published"):
                extra.append(str(r["published"]))
            if r.get("video_count"):
                extra.append(str(r["video_count"]) + " video")
            if r.get("length"):
                extra.append(str(r["length"]))
            if extra:
                bits.append("        " + " | ".join(extra))
            if r.get("url"):
                bits.append("        " + r["url"])
            lines.append("\n".join(bits))
        emit("\n".join(lines) + "\n")


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="YouTube arama sonuçları çekici (innertube, anahtarsız) v" + VERSION,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("query", help="arama sorgusu (tırnak içinde)")
    ap.add_argument("--max", type=int, default=30,
                    help="hedef sonuç sayısı (varsayılan 30)")
    ap.add_argument("--pages", type=int, default=0,
                    help="en fazla sayfa sayısı (0 = sınırsız, --max belirler)")
    ap.add_argument("--type", default="all",
                    choices=["all", "video", "channel", "playlist", "movie"],
                    help="sonuç türü filtresi (varsayılan all)")
    ap.add_argument("--date", choices=list(DATES), help="yükleme tarihi filtresi")
    ap.add_argument("--duration", choices=list(DURATIONS), help="süre filtresi")
    ap.add_argument("--sort", default="relevance", choices=list(SORTS),
                    help="sıralama (varsayılan relevance)")
    ap.add_argument("--features", default="",
                    help="virgülle özellikler: hd,subtitles,live,4k,3d,cc,360,location,hdr,vr180,purchased")
    ap.add_argument("--lang", default="tr", help="arayüz dili (varsayılan tr)")
    ap.add_argument("--gl", default="TR", help="ülke kodu (varsayılan TR)")
    ap.add_argument("--format", choices=["json", "jsonl", "csv", "txt"],
                    default="txt", help="çıktı biçimi (varsayılan txt)")
    ap.add_argument("--out", help="dosyaya yaz (varsayılan: stdout)")
    ap.add_argument("--delay", type=float, default=0.0,
                    help="istekler arası bekleme saniyesi (örn. 0.25)")
    ap.add_argument("--retries", type=int, default=3,
                    help="429/hata başına yeniden deneme (varsayılan 3)")
    ap.add_argument("--proxy",
                    help="http:// | https:// | socks5://kullanici:sifre@sunucu:port")
    ap.add_argument("--stats", action="store_true",
                    help="istek/sayfa/hız istatistiklerini stderr'e yaz")
    ap.add_argument("--verbose", action="store_true", help="istek detayları")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    feats = [f.strip().lower() for f in args.features.split(",") if f.strip()]
    for f in feats:
        if f not in FEATURES:
            print(f"HATA: bilinmeyen özellik: {f} "
                  f"(geçerli: {', '.join(FEATURES)})", file=sys.stderr)
            return 2

    try:
        results, estimated, st = run_search(args)
    except HttpError as e:
        print(f"AĞ HATASI: {e}", file=sys.stderr)
        return 5

    if not results:
        print("Sonuç yok (sorgu çok dar, filtre çok katı ya da güvenli arama).",
              file=sys.stderr)
        return 3

    write_output(results, args.format, args.out)

    if args.stats:
        lat = st["latencies"]
        avg = sum(lat) / len(lat) if lat else 0
        print(f"[istatistik] istek={st['requests']} sayfa={st['pages']} "
              f"tekil={st['unique']} süre={st['duration']:.1f}sn "
              f"hız={st['unique'] / st['duration']:.1f} sonuç/sn "
              f"ort_gecikme={avg:.2f}sn 429={st['throttled']} "
              f"hata={st['errors']} reklam={st['ads']} raf={st['shelves']}",
              file=sys.stderr)
        if estimated:
            print(f"[istatistik] YouTube tahmini toplam sonuç: {estimated:,}",
                  file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
