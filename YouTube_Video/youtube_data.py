#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_data.py — YouTube video künyesi: başlık, açıklama, kanal, tarih,
görüntülenme, beğeni, TOPLAM YORUM SAYISI ve kapak fotoğrafı. Tek dosya, sıfır bağımlılık.

Yetenekler
----------
- Video künyesi: başlık, açıklama, kanal adı/ID'si/abone sayısı, yayın tarihi,
  görüntülenme, beğeni (+dislike), TOPLAM yorum sayısı, süre
- Kapak fotoğrafı indirme (--save-thumb): maxres -> sd -> hq zinciriyle
- Kaynak zinciri (sırayla dener, ilk başarılı kullanılır):
    1. innertube WEB `next`  — youtube.com/youtubei/v1/next (bot engeline takılmaz:
       player/watch uçları bloklansa bile `next` uç noktası çoğu IP'de açıktır)
    2. piped /streams       — açık YouTube proxy'leri (KESİN sayılar: beğeni/görüntülenme)
    3. oembed              — resmî açık uç nokta (temel başlık/kanal yedeği)
- Beğeni/görüntülenme: piped kaynaklarında TAM SAYI; `next` kaynaklarında
  YouTube'un gösterdiği kısaltma ("20M") + yaklaşık sayı
- --proxy http://|https://|socks5://  (isteğe bağlı; genelde gerekmez)
- AI-dostu: --json ile yapılandırılmış çıktı, net exit kodları

Örnekler
--------
    python3 youtube_data.py https://youtu.be/jNQXAC9IVRw
    python3 youtube_data.py jNQXAC9IVRw --json
    python3 youtube_data.py jNQXAC9IVRw --save-thumb kapak.jpg
    python3 youtube_data.py jNQXAC9IVRw --proxy socks5://127.0.0.1:1080
    python3 youtube_data.py iG9CE55wbtY --lang tr

Çıkış kodları
-------------
    0  başarı
    1  genel hata
    2  geçersiz argüman / video URL'si okunamadı
    3  video bulunamadı / özel
    5  ağ hatası (tüm kaynaklar erişilemedi)
"""

import argparse
import json
import re
import subprocess
import sys

VERSION = "1.0.0"

WEB_CLIENT = {"clientName": "WEB", "clientVersion": "2.20260708.00.00"}
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

PIPED_INSTANCES = [
    "https://pipedapi.private.coffee",
    "https://pipedapi.reallyaweso.me",
    "https://pipedapi.kavin.rocks",
    "https://api.piped.private.coffee",
    "https://pipedapi.ducks.party",
    "https://pipedapi.adminforge.de",
]


# ---------------------------------------------------------------- yardımcılar

def curl(url, *, method="GET", body=None, headers=None, proxy=None,
         timeout=25, max_bytes=None, verbose=False):
    """curl alt süreci: (http kodu, gövde baytları) döndürür. socks5 dahil destekler."""
    cmd = ["curl", "-s", "-L", "--max-time", str(timeout),
           "-w", "\n%{http_code}", "--compressed"]
    if proxy:
        cmd += ["--proxy", proxy]
    if headers:
        for h in headers:
            cmd += ["-H", h]
    if method == "POST":
        cmd += ["-X", "POST", "-d", body if isinstance(body, str) else json.dumps(body)]
    cmd.append(url)
    if verbose:
        print(f"[curl] {method} {url[:110]}" + (f"  (proxy: {proxy})" if proxy else ""),
              file=sys.stderr)
    try:
        r = subprocess.run(cmd, capture_output=True, timeout=timeout + 15)
    except (subprocess.TimeoutExpired, OSError) as e:
        return 0, f"__CURL_HATA__: {e}".encode()
    raw = r.stdout
    if b"\n" in raw:
        raw, code = raw.rsplit(b"\n", 1)
        try:
            http_code = int(code.decode())
        except ValueError:
            http_code = 0
    else:
        http_code = 0
    if max_bytes and len(raw) > max_bytes:
        raw = raw[:max_bytes]
    return http_code, raw


def parse_video_id(s):
    m = re.search(r"(?:v=|/shorts/|youtu\.be/|/embed/|/live/)([A-Za-z0-9_-]{11})", s)
    if m:
        return m.group(1)
    if re.fullmatch(r"[A-Za-z0-9_-]{11}", s.strip()):
        return s.strip()
    return None


def num_from_text(t):
    """'449.898.068' -> 449898068; '2.4M' -> 2400000 (son ayraç ondalık)."""
    if t is None:
        return None
    m = re.search(r"([\d.,]+)\s*([KMB]|Mn|Bn|mn|bin)?", str(t))
    if not m:
        return None
    num, suf = m.group(1), (m.group(2) or "").lower()
    parts = re.split(r"[.,]", num)
    if suf in ("k", "m", "mn", "b", "bn", "bin") and len(parts) > 1 and len(parts[-1]) == 1:
        # "2.4M" tarzı: son ayraç ondalık
        val = float("".join(parts[:-1]) + "." + parts[-1])
    elif len(parts) == 2 and len(parts[-1]) != 3 and not suf:
        # "1.5" gibi düz ondalık
        val = float(num.replace(",", "."))
    else:
        val = int("".join(parts))
    if suf in ("k", "bin"):
        val *= 1_000
    elif suf in ("m", "mn"):
        val *= 1_000_000
    elif suf in ("b", "bn"):
        val *= 1_000_000_000
    return int(val)


def hms(sec):
    sec = int(sec or 0)
    h, rem = divmod(sec, 3600)
    m, s = divmod(rem, 60)
    return f"{h}:{m:02d}:{s:02d}" if h else f"{m}:{s:02d}"


# ---------------------------------------------------------------- kaynak 1: next

def fetch_next(video_id, proxy=None, lang=None, verbose=False):
    """innertube WEB `next`: künye + TOPLAM YORUM SAYISI + beğeni (kısaltmalı)."""
    ctx = dict(WEB_CLIENT)
    if lang:
        ctx.update({"hl": lang, "gl": "US"})
    code, raw = curl("https://www.youtube.com/youtubei/v1/next?prettyPrint=false",
                     method="POST", body={"context": {"client": ctx}, "videoId": video_id},
                     headers=["Content-Type: application/json", f"User-Agent: {UA}",
                              f"Accept-Language: {lang or 'en-US,en;q=0.9'}"],
                     proxy=proxy, verbose=verbose)
    if code != 200 or not raw:
        return None, code
    try:
        d = json.loads(raw)
    except json.JSONDecodeError:
        return None, code
    if "contents" not in d:
        return None, code

    out = {}
    try:
        contents = d["contents"]["twoColumnWatchNextResults"]["results"]["results"]["contents"]
        pri = next(c["videoPrimaryInfoRenderer"] for c in contents
                   if "videoPrimaryInfoRenderer" in c)
        sec = next(c["videoSecondaryInfoRenderer"] for c in contents
                   if "videoSecondaryInfoRenderer" in c)
        out["title"] = "".join(r.get("text", "") for r in
                               pri.get("title", {}).get("runs", []))
        views_txt = (pri.get("viewCount", {}).get("videoViewCountRenderer", {})
                     .get("viewCount", {}).get("simpleText", ""))
        out["views_text"] = views_txt
        m = re.search(r"[\d.,]+", views_txt or "")
        out["views"] = int(m.group(0).replace(",", "").replace(".", "")) if m else None
        out["date"] = pri.get("dateText", {}).get("simpleText")
        out["relative_date"] = pri.get("relativeDateText", {}).get("simpleText")
        # beğeni (segmentedLikeDislikeButtonViewModel -> buttonViewModel.title)
        # 2026-12 schema: toggleButtonViewModel artık İKİ seviye iç içe;
        # tek seviyeli eski yol da yedek olarak denenir
        likes_raw = None
        for btn in pri.get("videoActions", {}).get("menuRenderer", {}).get("topLevelButtons", []):
            seg = btn.get("segmentedLikeDislikeButtonViewModel", {})
            vm = None
            try:
                vm = seg["likeButtonViewModel"]["likeButtonViewModel"]["toggleButtonViewModel"] \
                        ["toggleButtonViewModel"]["defaultButtonViewModel"]["buttonViewModel"]
            except (KeyError, TypeError):
                try:  # eski schema (tek seviye)
                    vm = seg["likeButtonViewModel"]["likeButtonViewModel"]["toggleButtonViewModel"] \
                            ["defaultButtonViewModel"]["buttonViewModel"]
                except (KeyError, TypeError):
                    continue
            likes_raw = vm.get("title")
            # "Beğen"/"Like" (sayı yok) ise erişilebilirlik metninden çıkar:
            # "Diğer 156 kişiyle birlikte bu videoyu beğen"
            if not likes_raw or likes_raw in ("Beğen", "Like"):
                acc = vm.get("accessibilityText") or ""
                m2 = re.search(r"\d[\d.,]*", acc)
                if m2:
                    likes_raw = m2.group(0)
            break
        out["likes_text"] = likes_raw
        out["likes"] = num_from_text(likes_raw) if likes_raw else None
        own = sec.get("owner", {}).get("videoOwnerRenderer", {})
        cid = own.get("navigationEndpoint", {}).get("browseEndpoint", {}).get("browseId")
        out["channel"] = {
            "name": "".join(r.get("text", "") for r in own.get("title", {}).get("runs", [])),
            "id": cid,
            "url": f"https://www.youtube.com/channel/{cid}" if cid else None,
            "subscribers_text": own.get("subscriberCountText", {}).get("simpleText"),
        }
        out["description"] = sec.get("attributedDescription", {}).get("content")
    except (KeyError, TypeError, StopIteration):
        pass

    # TOPLAM YORUM SAYISI: yorum paneli başlığındaki contextualInfo ("10M")
    try:
        for panel in d.get("engagementPanels", []):
            r = panel.get("engagementPanelSectionListRenderer", {})
            hdr = r.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
            title = "".join(x.get("text", "") for x in hdr.get("title", {}).get("runs", []))
            if "comment" in title.lower() or "yorum" in title.lower():
                runs = hdr.get("contextualInfo", {}).get("runs", [])
                txt = runs[0].get("text") if runs else None
                out["comment_count_text"] = txt
                out["comment_count"] = num_from_text(txt) if txt else None
                break
    except (KeyError, TypeError, IndexError):
        pass

    out["_source"] = "innertube:next"
    return out, 200


# ---------------------------------------------------------------- kaynak 2: piped

def fetch_piped(video_id, proxy=None, verbose=False):
    """piped /streams: TAM SAYILI beğeni/görüntülenme/dislike + tarih + süre."""
    for base in PIPED_INSTANCES:
        code, raw = curl(f"{base}/streams/{video_id}", proxy=proxy, timeout=15,
                         verbose=verbose)
        if code != 200 or not raw:
            if verbose:
                print(f"[piped] {base} -> HTTP {code}", file=sys.stderr)
            continue
        try:
            d = json.loads(raw)
        except json.JSONDecodeError:
            continue
        if "title" not in d:
            continue
        if verbose:
            print(f"[piped] kaynak: {base}", file=sys.stderr)
        desc = re.sub(r"<br\s*/?>", "\n", d.get("description") or "")
        desc = re.sub(r"<[^>]+>", "", desc)
        return {
            "title": d.get("title"),
            "description": desc,
            "views": d.get("views"),
            "likes": d.get("likes"),
            "dislikes": d.get("dislikes"),
            "upload_date": d.get("uploadDate"),
            "duration_seconds": d.get("duration"),
            "uploader": d.get("uploader"),
            "uploader_url": ("https://www.youtube.com" + d["uploaderUrl"])
                            if d.get("uploaderUrl") else None,
            "_source": f"piped:{base.replace('https://', '')}",
        }, None
    return None, None


# ---------------------------------------------------------------- kaynak 3: oembed

def fetch_oembed(video_id, proxy=None, verbose=False):
    url = (f"https://www.youtube.com/oembed?"
           f"url=https://www.youtube.com/watch?v={video_id}&format=json")
    code, raw = curl(url, proxy=proxy, verbose=verbose)
    if code != 200:
        return None
    try:
        d = json.loads(raw)
        return {"title": d.get("title"),
                "channel": {"name": d.get("author_name"), "url": d.get("author_url")},
                "_source": "oembed"}
    except json.JSONDecodeError:
        return None


# ---------------------------------------------------------------- kapak

THUMB_SIZES = ["maxresdefault", "sddefault", "hqdefault", "mqdefault", "default"]


def save_thumbnail(video_id, path, proxy=None, verbose=False):
    """maxres -> hq zinciriyle kapak indir. < 2.5KB yanıt hata kapağıdır, sonrakine geç."""
    for q in THUMB_SIZES:
        url = f"https://i.ytimg.com/vi/{video_id}/{q}.jpg"
        code, raw = curl(url, proxy=proxy, verbose=verbose)
        if code == 200 and raw and len(raw) > 2500:
            with open(path, "wb") as f:
                f.write(raw)
            return url, q, len(raw)
    return None, None, 0


# ---------------------------------------------------------------- birleştir

def gather(video_id, proxy=None, lang=None, verbose=False):
    """Kaynak zinciri: next (ana) + piped (kesin sayılar) + oembed (yedek)."""
    meta = {"video_id": video_id,
            "url": f"https://www.youtube.com/watch?v={video_id}"}
    sources = []

    nxt, code = fetch_next(video_id, proxy, lang, verbose)
    if nxt:
        meta.update(nxt)
        sources.append(nxt["_source"])
    elif verbose:
        print(f"[next] başarısız (HTTP {code})", file=sys.stderr)

    pip, _ = fetch_piped(video_id, proxy, verbose)
    if pip:
        sources.append(pip["_source"])
        for k in ("views", "likes", "duration_seconds", "upload_date", "dislikes"):
            if pip.get(k) is not None:
                meta[k] = pip[k]
        if pip.get("views") is not None:
            meta["views_text"] = f"{pip['views']:,} views (piped, kesin)"
        if pip.get("likes") is not None:
            meta["likes_exact"] = True
            meta.setdefault("likes_text", None)
        meta.setdefault("title", pip["title"])
        meta.setdefault("description", pip.get("description"))
        if not meta.get("channel", {}).get("name") and pip.get("uploader"):
            meta["channel"] = {"name": pip["uploader"], "id": None,
                               "url": pip.get("uploader_url")}

    if not meta.get("title"):
        oe = fetch_oembed(video_id, proxy, verbose)
        if oe:
            sources.append(oe["_source"])
            meta.setdefault("title", oe["title"])
            meta.setdefault("channel", oe.get("channel", {}))

    meta["sources"] = sources
    return meta


# ---------------------------------------------------------------- çıktı

def human_text(m, thumb=None):
    lines = []
    add = lines.append
    add(f"Video künyesi — {m['video_id']}  ({', '.join(m.get('sources', []))})")
    add("=" * 62)
    add(f"Başlık       : {m.get('title', '?')}")
    ch = m.get("channel", {}) or {}
    add(f"Kanal        : {ch.get('name', '?')}"
        + (f"  ({ch.get('subscribers_text')})" if ch.get("subscribers_text") else ""))
    if ch.get("id"):
        add(f"Kanal ID     : {ch['id']}")
    if m.get("date"):
        add(f"Tarih        : {m['date']}"
            + (f"  ({m['relative_date']})" if m.get("relative_date") else ""))
    elif m.get("upload_date"):
        add(f"Tarih        : {m['upload_date']}")
    v = m.get("views")
    if isinstance(v, int):
        add(f"Görüntülenme : {v:,}".replace(",", "."))
    else:
        add(f"Görüntülenme : {m.get('views_text') or '?'}")
    likes = m.get("likes")
    if isinstance(likes, int):
        tag = "" if m.get("likes_exact") else " (yaklaşık)"
        add(f"Beğeni       : {likes:,}".replace(",", ".") + tag)
    else:
        add(f"Beğeni       : {m.get('likes_text') or '?'}")
    if isinstance(m.get("dislikes"), int):
        add(f"Dislike      : {m['dislikes']:,}".replace(",", ".") + "  (piped tahmini)")
    cc = m.get("comment_count_text")
    if cc:
        cci = m.get("comment_count")
        cc_s = (f"~{cci:,}".replace(",", ".") + f"  ({cc})") if isinstance(cci, int) else cc
        add(f"TOPLAM YORUM : {cc_s}")
    if m.get("duration_seconds"):
        add(f"Süre         : {hms(m['duration_seconds'])}")
    desc = (m.get("description") or "").strip()
    if desc:
        oneln = desc.replace("\n", " ⏎ ")
        add(f"Açıklama     : {oneln[:100]}{'…' if len(oneln) > 100 else ''}")
        add(f"               (tamamı --json çıktısında; {len(desc)} karakter)")
    add(f"Kapak        : https://i.ytimg.com/vi/{m['video_id']}/maxresdefault.jpg"
        "  (yedekler: sd/hq/mq)")
    if thumb:
        add(f"Kapak dosyası: {thumb[0]}  ({thumb[1]}, {thumb[2]:,} bayt)".replace(",", "."))
    return "\n".join(lines)


# ---------------------------------------------------------------- main

def main(argv=None):
    ap = argparse.ArgumentParser(
        description="YouTube video künyesi: başlık, açıklama, kanal, tarih, beğeni, "
                    "görüntülenme, TOPLAM YORUM SAYISI, kapak fotoğrafı.")
    ap.add_argument("video", help="video URL'si veya 11 karakterli ID")
    ap.add_argument("--json", action="store_true", help="yapılandırılmış JSON çıktısı")
    ap.add_argument("--save-thumb", metavar="DOSYA",
                    help="kapak fotoğrafını indir (örn. kapak.jpg)")
    ap.add_argument("--lang", help="arayüz dili (örn. tr, en) — tarih/sayı biçimini etkiler")
    ap.add_argument("--proxy", help="http:// | https:// | socks5://kullanici:sifre@sunucu:port")
    ap.add_argument("--timeout", type=int, default=25, help="saniye (varsayılan: 25)")
    ap.add_argument("--out", help="dosyaya yaz (varsayılan: stdout)")
    ap.add_argument("--verbose", action="store_true", help="kaynak denemelerini stderr'e yaz")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    vid = parse_video_id(args.video)
    if not vid:
        print("HATA: video URL'si veya 11 karakterli ID verin "
              "(örn. https://youtu.be/jNQXAC9IVRw)", file=sys.stderr)
        return 2

    meta = gather(vid, proxy=args.proxy, lang=args.lang, verbose=args.verbose)
    if not meta.get("title"):
        print("HATA: hiçbir kaynak veri vermedi (video özel/silinmiş ya da ağ hatası)",
              file=sys.stderr)
        return 5

    thumb = None
    if args.save_thumb:
        url, q, size = save_thumbnail(vid, args.save_thumb, proxy=args.proxy,
                                      verbose=args.verbose)
        if url:
            thumb = (args.save_thumb, q, size)
            meta["thumbnail_file"] = args.save_thumb
            meta["thumbnail_quality"] = q
        else:
            print("UYARI: kapak indirilemedi", file=sys.stderr)

    text = json.dumps(meta, ensure_ascii=False, indent=2) if args.json \
        else human_text(meta, thumb)

    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(text + "\n")
        print(f"yazıldı: {args.out}", file=sys.stderr)
    else:
        print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
