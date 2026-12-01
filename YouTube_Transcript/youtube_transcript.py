#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_transcript.py — YouTube transkript (altyazı) aracı. Tek dosya, sıfır bağımlılık.

Yalnızca Python 3.7+ standart kütüphanesi kullanır (socks proxy için curl'a düşer).

Yetenekler
----------
- Transkript çıkarma: düz metin / SRT / VTT / JSON, isteğe bağlı zaman damgaları
- Mevcut altyazıları listeleme (--list), dil seçimi (--lang)
- YouTube'nın kendi otomatik çevirisiyle tercüme (--translate xx)
- Video künyesi (başlık, kanal, süre)
- ÇOKLU BACKEND ZİNCİRİ (sırayla dener):
    1. web        — youtube.com/watch sayfasından ytInitialPlayerResponse
    2. innertube  — ANDROID -> IOS -> ANDROID_VR -> WEB -> MWEB istemcileri
    3. invidious  — açık YouTube proxy'leri (API)
    4. piped      — açık YouTube proxy'leri (API)
- --proxy http:// | https:// | socks5://  → bot engelinin ASIL çözümü
- Bot engeli (LOGIN_REQUIRED) net teşhisi + exit 6 + çözüm önerisi
- AI-dostu: --json ile yapılandırılmış çıktı, net exit kodları

Örnekler
--------
    python3 youtube_transcript.py https://youtu.be/UF8uR6Z6KLc
    python3 youtube_transcript.py UF8uR6Z6KLc --list
    python3 youtube_transcript.py UF8uR6Z6KLc --lang tr --format srt --out k.srt
    python3 youtube_transcript.py UF8uR6Z6KLc --proxy socks5://127.0.0.1:1080
    python3 youtube_transcript.py UF8uR6Z6KLc --translate en --lang tr

Çıkış kodları
-------------
    0  başarı
    1  kullanım / genel hata
    2  geçersiz argüman / video URL'si okunamadı
    3  video bulunamadı / özel
    4  altyazı yok (veya istenen dil yok)
    5  ağ hatası
    6  BOT ENGELİ (IP datacenter görünüyor) → --proxy ver veya Net_VPN'e bak
"""

import argparse
import html as html_mod
import http.client
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.1.0"
PROG = "youtube_transcript.py"

# Uç noktalar (test için YT_BASE_URL ile ezilebilir)
YT_BASE = os.environ.get("YT_BASE_URL", "https://www.youtube.com").rstrip("/")
INNERTUBE_URL = YT_BASE + "/youtubei/v1/player"

DESKTOP_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
              "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

# Varsayılan açık instance'lar (ortam değişkeniyle ezilebilir: YT_INVIDIOUS_BASE / YT_PIPED_BASE)
INVIDIOUS_DEFAULT = ["https://inv.nadeko.net", "https://invidious.nerdvpn.de",
                     "https://yewtu.be", "https://invidious.tiekoetter.com",
                     "https://yt.chocolatemoo53.com"]
PIPED_DEFAULT = ["https://pipedapi.kavin.rocks", "https://pipedapi.adminforge.de",
                 "https://api.piped.private.coffee", "https://pipedapi.leptons.xyz"]

# Innertube istemcileri (sırayla denenir; yt-dlp 2026.11.23 ile hizalı, 2026-12-01'de canlı)
# Sıra önemli: PoToken istemeyen istemciler (ANDROID_VR, TVHTML5) önce denenir.
INNERTUBE_CLIENTS = [
    {"name": "ANDROID_VR", "id": "28", "ver": "1.65.10",
     "extra": {"androidSdkVersion": 32, "osName": "Android", "osVersion": "12L"},
     "ua": "com.google.android.apps.youtube.vr.oculus/1.65.10 (Linux; U; Android 12L; "
           "eureka-user Build/SQ3A.220605.009.A1) gzip"},
    {"name": "TVHTML5", "id": "7", "ver": "7.20260707.07.00",
     "extra": {},
     "ua": "Mozilla/5.0 (ChromiumStylePlatform) Cobalt/25.lts.30.1034943-gold "
           "(unlike Gecko), Unknown_TV_Unknown_0/Unknown (Unknown, Unknown)"},
    {"name": "ANDROID", "id": "3", "ver": "21.26.364",
     "extra": {"androidSdkVersion": 30, "osName": "Android", "osVersion": "11"},
     "ua": "com.google.android.youtube/21.26.364 (Linux; U; Android 11) gzip"},
    {"name": "IOS", "id": "5", "ver": "21.26.4",
     "extra": {"deviceModel": "iPhone16,2", "osName": "iPhone", "osVersion": "18.3.2.22D82"},
     "ua": "com.google.ios.youtube/21.26.4 (iPhone16,2; U; CPU iOS 18_3_2 like Mac OS X;)"},
    {"name": "WEB", "id": "1", "ver": "2.20260708.00.00", "extra": {},
     "ua": DESKTOP_UA},
    {"name": "MWEB", "id": "2", "ver": "2.20260708.05.00", "extra": {},
     "ua": "Mozilla/5.0 (iPad; CPU OS 16_7_10 like Mac OS X) AppleWebKit/605.1.15 "
           "(KHTML, like Gecko) Version/16.6 Mobile/15E148 Safari/604.1,gzip(gfe)"},
]


class ToolError(Exception):
    """Kod + mesaj + çözüm önerisi ile hata. code aynı zamanda exit kodudur."""
    def __init__(self, code, msg, hint=None):
        super().__init__(msg)
        self.code = code
        self.msg = msg
        self.hint = hint


class BackendFail(Exception):
    """Zincirdeki bir backend'in başarısızlığı (sonraki denenir)."""
    def __init__(self, msg, blocked=False, not_found=False):
        super().__init__(msg)
        self.msg = msg
        self.blocked = blocked
        self.not_found = not_found


# --------------------------------------------------------------------------- #
# 1) HTTP katmanı                                                             #
# --------------------------------------------------------------------------- #

def http_fetch(url, headers=None, data=None, proxy=None, timeout=20, method=None):
    """GET/POST. (status_code, body) döner; ağ hatasında ToolError(5) fırlatır.
    socks4/socks5 proxy için curl alt süreç kullanılır (urllib socks bilmez)."""
    if proxy and proxy.startswith("socks"):
        cmd = ["curl", "-sS", "-m", str(int(timeout)), "--compressed",
               "-x", proxy, "-w", "\n__HTTP__%{http_code}"]
        for k, v in (headers or {}).items():
            cmd += ["-H", f"{k}: {v}"]
        if data is not None:
            cmd += ["-H", "Content-Type: application/json",
                    "--data-binary", data if isinstance(data, str) else data.decode("utf-8", "replace")]
        cmd.append(url)
        try:
            p = subprocess.run(cmd, capture_output=True, timeout=timeout + 5)
        except subprocess.TimeoutExpired:
            raise ToolError(5, f"Zaman aşımı (proxy {proxy})")
        except FileNotFoundError:
            raise ToolError(5, "socks proxy için curl gerekli ama bulunamadı")
        body = p.stdout.decode("utf-8", "replace")
        m = re.search(r"\n__HTTP__(\d{3})$", body)
        code = int(m.group(1)) if m else 0
        body = re.sub(r"\n__HTTP__\d{3}$", "", body)
        if p.returncode == 28:
            raise ToolError(5, f"Zaman aşımı (proxy {proxy})")
        if p.returncode not in (0, 22) and not body:
            raise ToolError(5, f"curl hata (rc={p.returncode}): {p.stderr.decode('utf-8','replace')[:200]}")
        return code, body

    handlers = []
    if proxy:
        handlers.append(urllib.request.ProxyHandler({"http": proxy, "https": proxy}))
    opener = urllib.request.build_opener(*handlers)
    body_bytes = data.encode("utf-8") if isinstance(data, str) else data
    req = urllib.request.Request(url, headers=headers or {}, data=body_bytes, method=method)
    try:
        with opener.open(req, timeout=timeout) as resp:
            return resp.status, resp.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as e:
        try:
            return e.code, e.read().decode("utf-8", "replace")
        except Exception:
            return e.code, ""
    except urllib.error.URLError as e:
        reason = getattr(e, "reason", e)
        if isinstance(reason, OSError) and "timed out" in str(reason):
            raise ToolError(5, f"Zaman aşımı: {url}")
        raise ToolError(5, f"Ağ hatası: {reason}")
    except (http.client.HTTPException, OSError, TimeoutError) as e:
        # urllib, getresponse() hatalarını (RemoteDisconnected vb.) sarlamaz -> ham fırlatır
        raise ToolError(5, f"Ağ hatası ({type(e).__name__}): {e}")


# --------------------------------------------------------------------------- #
# 2) Video kimliği                                                            #
# --------------------------------------------------------------------------- #

def resolve_video_id(s):
    """URL biçimlerini (watch, youtu.be, shorts, embed, live) 11 karakterli ID'ye çevirir."""
    s = (s or "").strip()
    if re.fullmatch(r"[A-Za-z0-9_\-]{11}", s):
        return s
    if not s:
        raise ToolError(2, "Video verilmedi")
    if "://" not in s:
        s = "https://" + s.lstrip("/")
    try:
        p = urllib.parse.urlparse(s)
    except ValueError:
        raise ToolError(2, f"Video URL'si okunamadı: {s!r}")
    host = p.netloc.lower()
    if host.startswith("www."):
        host = host[4:]
    q = urllib.parse.parse_qs(p.query)
    if host.endswith("youtube.com") or host == "youtube-nocookie.com" or host == "music.youtube.com":
        if p.path == "/watch" and q.get("v"):
            vid = q["v"][0]
            if re.fullmatch(r"[A-Za-z0-9_\-]{11}", vid):
                return vid
        m = re.match(r"^/(?:shorts|embed|live|v)/([A-Za-z0-9_\-]{11})", p.path)
        if m:
            return m.group(1)
    if host == "youtu.be":
        m = re.match(r"^/([A-Za-z0-9_\-]{11})", p.path)
        if m:
            return m.group(1)
    raise ToolError(2, f"Video URL'si okunamadı: {s!r}",
                   "Desteklenenler: watch?v=.., youtu.be/.., /shorts/.., /embed/.., /live/.. veya 11 karakterli ID")


# --------------------------------------------------------------------------- #
# 3) Backend'ler                                                              #
# --------------------------------------------------------------------------- #

def _brace_json(text, start):
    """text[start] '{' ile başlayan dengeli JSON nesnesini ayıklar."""
    if start < 0 or start >= len(text) or text[start] != "{":
        return None
    depth, in_str, esc = 0, False, False
    for j in range(start, len(text)):
        c = text[j]
        if in_str:
            if esc:
                esc = False
            elif c == "\\":
                esc = True
            elif c == '"':
                in_str = False
        else:
            if c == '"':
                in_str = True
            elif c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    try:
                        return json.loads(text[start:j + 1])
                    except Exception:
                        return None
    return None


def extract_player_response(page):
    i = page.find("ytInitialPlayerResponse")
    if i >= 0:
        obj = _brace_json(page, page.find("{", i))
        if isinstance(obj, dict) and ("playabilityStatus" in obj or "captions" in obj or "videoDetails" in obj):
            return obj
    return None


class VideoData(object):
    """Backend'lerden normalize edilen ortak yapı."""
    def __init__(self, source, tracks, title="", author="", length_seconds=None):
        self.source = source        # "web" / "innertube:ANDROID" / "invidious" / "piped"
        self.tracks = tracks        # [ {lang,label,kind,fetch_type,url} ]
        self.title = title
        self.author = author
        self.length_seconds = length_seconds


def _yt_tracks(player):
    """captionTracks -> normalize track listesi (fetch_type='youtube')."""
    out = []
    tr = (player.get("captions") or {}).get("playerCaptionsTracklistRenderer", {})
    for t in tr.get("captionTracks", []) or []:
        url = t.get("baseUrl", "")
        if url.startswith("//"):
            url = "https:" + url
        name = (t.get("name") or {}).get("simpleText") or \
               "".join(r.get("text", "") for r in (t.get("name") or {}).get("runs", []))
        out.append({"lang": t.get("languageCode", ""), "label": name,
                    "kind": "asr" if t.get("kind") == "asr" else "manual",
                    "fetch_type": "youtube", "url": url})
    return out


def _playability(player):
    ps = player.get("playabilityStatus") or {}
    return ps.get("status", ""), (ps.get("reason") or "") + " " + \
        str((ps.get("errorScreen") or {}).get("playerErrorMessageRenderer", {}).get("reason", ""))


def backend_web(vid, ctx):
    code, body = http_fetch(
        f"{YT_BASE}/watch?v={vid}&bpctr=9999999999&has_verified=1",
        headers={"User-Agent": DESKTOP_UA,
                 "Accept": "text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8",
                 "Accept-Language": "en-US,en;q=0.9",
                 "Cookie": "CONSENT=YES+cb.20210328-17-p0.en+FX+419; SOCS=CAI"},
        proxy=ctx.get("proxy"), timeout=ctx.get("timeout"))
    if code == 404:
        raise BackendFail("watch HTTP 404", not_found=True)
    if code != 200:
        raise BackendFail(f"watch sayfası HTTP {code}", blocked=(code == 403))
    player = extract_player_response(body)
    if not player:
        raise BackendFail("watch sayfasında player verisi yok (bot sayfası döndü)",
                          blocked=True)
    status, reason = _playability(player)
    if status in ("LOGIN_REQUIRED",):
        raise BackendFail(f"LOGIN_REQUIRED ({reason.strip()[:60]})", blocked=True)
    if status == "ERROR" and "unavailable" in reason.lower():
        raise BackendFail("video kullanılamaz", not_found=True)
    vd = player.get("videoDetails", {})
    return VideoData("web", _yt_tracks(player), vd.get("title", ""),
                     vd.get("author", ""), vd.get("lengthSeconds"))


def backend_innertube(vid, ctx):
    errors = []
    blocked = False
    for cli in INNERTUBE_CLIENTS:
        client = {"clientName": cli["name"], "clientVersion": cli["ver"],
                  "hl": "en", "gl": "US", "userAgent": cli["ua"]}
        client.update(cli["extra"] or {})
        payload = json.dumps({"context": {"client": client}, "videoId": vid,
                             "contentCheckOk": True, "racyCheckOk": True})
        try:
            code, body = http_fetch(
                INNERTUBE_URL,
                headers={"Content-Type": "application/json",
                         "User-Agent": cli["ua"],
                         "X-YouTube-Client-Name": cli["id"],
                         "X-YouTube-Client-Version": cli["ver"]},
                data=payload, proxy=ctx.get("proxy"), timeout=ctx.get("timeout"))
        except ToolError as e:
            errors.append(f"{cli['name']}: {e.msg}")
            continue
        if code != 200:
            errors.append(f"{cli['name']}: HTTP {code}")
            continue
        try:
            player = json.loads(body)
        except Exception:
            errors.append(f"{cli['name']}: bozuk JSON")
            continue
        status, reason = _playability(player)
        if status == "LOGIN_REQUIRED":
            blocked = True
            errors.append(f"{cli['name']}: LOGIN_REQUIRED ({reason.strip()[:50]})")
            continue
        if status == "ERROR" and ("unavailable" in reason.lower() or "not exist" in reason.lower()):
            raise BackendFail(f"video kullanılamaz ({reason.strip()[:60]})", not_found=True)
        tracks = _yt_tracks(player)
        if not tracks:
            errors.append(f"{cli['name']}: altyazı yok (playability={status or '?'})")
            continue
        vd = player.get("videoDetails", {})
        return VideoData(f"innertube:{cli['name']}", tracks, vd.get("title", ""),
                         vd.get("author", ""), vd.get("lengthSeconds"))
    raise BackendFail("; ".join(errors) or "tüm istemciler başarısız", blocked=blocked)


def _invidious_instances(ctx):
    env = os.environ.get("YT_INVIDIOUS_BASE")
    if env:
        return [u.strip().rstrip("/") for u in env.split(",") if u.strip()]
    return list(INVIDIOUS_DEFAULT)


def backend_invidious(vid, ctx):
    errors, blocked = [], False
    for base in _invidious_instances(ctx):
        try:
            code, body = http_fetch(f"{base}/api/v1/videos/{vid}?fields=title,author,lengthSeconds,captions",
                                    headers={"User-Agent": DESKTOP_UA},
                                    proxy=ctx.get("proxy"), timeout=ctx.get("timeout"))
        except ToolError as e:
            errors.append(f"{base}: {e.msg}")
            continue
        if code == 404:
            raise BackendFail(f"{base}: 404", not_found=True)
        if code in (401, 403, 429):
            blocked = True
            errors.append(f"{base}: HTTP {code}")
            continue
        if code != 200:
            errors.append(f"{base}: HTTP {code}")
            continue
        try:
            d = json.loads(body)
        except Exception:
            errors.append(f"{base}: bozuk JSON")
            continue
        tracks = []
        for c in d.get("captions", []):
            url = c.get("url", "")
            if not url:
                continue
            # Dil kodu instance'a göre 'languageCode' / 'language_code' olabilir;
            # ?fields= filtresiyle bazen tamamen düşer -> URL'den çöz
            lang = c.get("languageCode") or c.get("language_code") or ""
            if not lang:
                m = re.search(r"[?&]lang=([A-Za-z\-]{2,8})", url) or \
                    re.search(r"[?&]v=[^&]*[?&]lang=([A-Za-z\-]{2,8})", url)
                lang = m.group(1) if m else ""
            tracks.append({"lang": lang, "label": c.get("label", ""),
                          "kind": "asr" if "(auto" in c.get("label", "").lower() else "manual",
                          "fetch_type": "invidious", "url": base + url})
        if not tracks:
            errors.append(f"{base}: altyazı yok")
            continue
        return VideoData("invidious", tracks, d.get("title", ""),
                         d.get("author", ""), d.get("lengthSeconds"))
    raise BackendFail("; ".join(errors) or "invidious instance yok", blocked=blocked)


def _piped_instances(ctx):
    env = os.environ.get("YT_PIPED_BASE")
    if env:
        return [u.strip().rstrip("/") for u in env.split(",") if u.strip()]
    return list(PIPED_DEFAULT)


def backend_piped(vid, ctx):
    errors, blocked = [], False
    for base in _piped_instances(ctx):
        try:
            code, body = http_fetch(f"{base}/streams/{vid}",
                                    headers={"User-Agent": DESKTOP_UA},
                                    proxy=ctx.get("proxy"), timeout=ctx.get("timeout"))
        except ToolError as e:
            errors.append(f"{base}: {e.msg}")
            continue
        if code == 404:
            raise BackendFail(f"{base}: 404", not_found=True)
        if code in (401, 403, 429):
            blocked = True
            errors.append(f"{base}: HTTP {code}")
            continue
        if code != 200:
            errors.append(f"{base}: HTTP {code}")
            continue
        try:
            d = json.loads(body)
        except Exception:
            errors.append(f"{base}: bozuk JSON")
            continue
        tracks = [{"lang": s.get("code", ""), "label": s.get("name", s.get("code", "")),
                   "kind": "asr" if s.get("autoGenerated") else "manual",
                   "fetch_type": "piped", "url": s.get("url", "")}
                  for s in d.get("subtitles", []) if s.get("url")]
        if not tracks:
            errors.append(f"{base}: altyazı yok")
            continue
        return VideoData("piped", tracks, d.get("title", ""),
                         d.get("uploader", ""), d.get("duration"))
    raise BackendFail("; ".join(errors) or "piped instance yok", blocked=blocked)


BACKENDS = {"web": backend_web, "innertube": backend_innertube,
            "invidious": backend_invidious, "piped": backend_piped}


def fetch_video_candidates(vid, ctx, backend="auto", verbose=False):
    """Backend zincirini çalıştırır; (aday listesi, diag) döner.

    Bir backend parça listesi VERDİYSE aday olur ama zincirden ÇIKILMAZ —
    diğer adaylar da toplanır. Nedeni: parça listesi veren bir backend'in
    imzalı timedtext URL'si PoToken yüzünden BOŞ dönebilir; içerik aşamasında
    sıradaki aday (ör. innertube:WEB) kurtarır. 0 parça dönen backend yumuşak
    başarısızlıktır; zincir devam eder (web bazen bot şüphesiyle 0 parça verir)."""
    order = list(BACKENDS) if backend == "auto" else [backend]
    if backend not in BACKENDS and backend != "auto":
        raise ToolError(2, f"bilinmeyen backend: {backend}",
                       "Geçerli: auto, web, innertube, invidious, piped")
    candidates, diag = [], []
    blocked_seen = not_found_seen = no_tracks_seen = False
    for name in order:
        if verbose:
            print(f"[backend] {name} deneniyor...", file=sys.stderr)
        try:
            vd = BACKENDS[name](vid, ctx)
        except BackendFail as e:
            diag.append(f"[{name}] {e.msg}")
            blocked_seen = blocked_seen or e.blocked
            not_found_seen = not_found_seen or e.not_found
            if verbose:
                print(f"[backend] {name} başarısız: {e.msg}", file=sys.stderr)
            continue
        if not vd.tracks:
            no_tracks_seen = True
            diag.append(f"[{name}] 0 altyazı parçası")
            if verbose:
                print(f"[backend] {name} 0 parça döndürdü — zincir devam ediyor", file=sys.stderr)
            continue
        candidates.append(vd)
        if verbose:
            print(f"[backend] {name} başarılı ({len(vd.tracks)} parça) — aday olarak eklendi",
                  file=sys.stderr)
    if candidates:
        return candidates, diag
    if not_found_seen:
        raise ToolError(3, "Video bulunamadı veya özel (private).", "ID'yi kontrol edin")
    if no_tracks_seen and not blocked_seen:
        raise ToolError(4, "Bu videoda (denenen backend'lerde) altyazı bulunamadı.",
                       "--list ile kontrol edin; otomatik altyazısı olmayan videolar var")
    if blocked_seen:
        raise ToolError(
            6,
            "YouTube bu IP'yi bot olarak değerlendiriyor (LOGIN_REQUIRED / 403). "
            "Datacenter IP'ler (AWS/Azure/GCP/Alibaba vb.) YouTube tarafından engellenir.",
            "Çözümler: 1) --proxy http://kullanici:sifre@sunucu:port verin "
            "(residential/WARP en iyi) 2) AI_TOOLS/Net_VPN kılavuzuna bakın "
            "(Cloudflare WARP + wgcf) 3) kendi makinenizden çalıştırın. "
            "Denenenler: " + " | ".join(diag))
    raise ToolError(5, "Video bilgisi alınamadı.", "; ".join(diag))


def fetch_video_data(vid, ctx, backend="auto", verbose=False):
    """Geriye dönük uyumluluk sarmalayıcısı: ilk adayı döner."""
    cands, diag = fetch_video_candidates(vid, ctx, backend=backend, verbose=verbose)
    return cands[0], diag


# --------------------------------------------------------------------------- #
# 4) Altyazı içeriği                                                           #
# --------------------------------------------------------------------------- #

def pick_track(tracks, lang=None):
    """Dil seçimi: tam/başlangıç eşleşmesi; manuel parça otomatik olandan önce gelir."""
    if not tracks:
        raise ToolError(4, "Bu videoda altyazı yok.")
    if not lang:
        manual = [t for t in tracks if t["kind"] == "manual"]
        return (manual or tracks)[0]
    norm = lang.lower().replace("_", "-")
    same = [t for t in tracks if t["lang"].lower().replace("_", "-").startswith(norm)]
    if not same:
        avail = ", ".join(sorted({t["lang"] for t in tracks})) or "yok"
        raise ToolError(4, f"'{lang}' dili yok. Mevcut diller: {avail}",
                        "--list ile tüm parçaları görebilirsiniz")
    manual = [t for t in same if t["kind"] == "manual"]
    return (manual or same)[0]


def _norm_ms(v, is_ms=True):
    try:
        return int(float(v)) if is_ms else int(float(v) * 1000)
    except (TypeError, ValueError):
        return 0


def parse_json3(body):
    events = []
    for ev in json.loads(body).get("events", []):
        segs = ev.get("segs")
        if not segs:
            continue
        text = html_mod.unescape("".join(s.get("utf8", "") for s in segs)).strip()
        if text:
            events.append({"start_ms": _norm_ms(ev.get("tStartMs", 0)),
                           "dur_ms": _norm_ms(ev.get("dDurationMs", 0)), "text": text})
    return events


def parse_timedtext_xml(body):
    events = []
    # klasik format: <text start="12.34" dur="5.67">...</text> (saniye)
    for m in re.finditer(r'<text[^>]*start="([\d.]+)"[^>]*dur="([\d.]+)"[^>]*>(.*?)</text>', body, re.S):
        text = html_mod.unescape(re.sub(r"<[^>]+>", "", m.group(3))).strip()
        if text:
            events.append({"start_ms": _norm_ms(m.group(1), is_ms=False),
                           "dur_ms": _norm_ms(m.group(2), is_ms=False), "text": text})
    if events:
        return events
    # "format=3" (t/p tabanlı) — ANDROID/ANDROID_VR istemcileri bunu döner
    for m in re.finditer(r'<p[^>]*\bt="(\d+)"[^>]*\bd="(\d+)"[^>]*>(.*?)</p>', body, re.S):
        text = html_mod.unescape(re.sub(r"<[^>]+>", "", m.group(3))).strip()
        if text:
            events.append({"start_ms": int(m.group(1)), "dur_ms": int(m.group(2)), "text": text})
    return events


def parse_vtt(body):
    events, blocks = [], body.replace("\r\n", "\n").split("\n\n")
    ts_re = re.compile(r"(\d{2}):(\d{2}):(\d{2})[.,](\d{3})\s*-->\s*(\d{2}):(\d{2}):(\d{2})[.,](\d{3})")
    for block in blocks:
        m = ts_re.search(block)
        if not m:
            continue
        g = [int(x) for x in m.groups()]
        start = g[0] * 3600000 + g[1] * 60000 + g[2] * 1000 + g[3]
        end = g[4] * 3600000 + g[5] * 60000 + g[6] * 1000 + g[7]
        text_lines = block[m.end():].strip().splitlines()
        text = html_mod.unescape(re.sub(r"<[^>]+>", "", " ".join(text_lines))).strip()
        if text and text != "WEBVTT":
            events.append({"start_ms": start, "dur_ms": max(0, end - start), "text": text})
    return events


def fetch_events(track, ctx, translate=None):
    """Track içeriğini (zaman damgalı cümleler) indirir ve ayrıştırır."""
    url, headers = track["url"], {"User-Agent": DESKTOP_UA}
    if track["fetch_type"] == "youtube":
        url += "&fmt=json3"
        if translate:
            url += f"&tlang={urllib.parse.quote(translate)}"
        code, body = http_fetch(url, headers=headers, proxy=ctx.get("proxy"),
                                timeout=ctx.get("timeout"))
        if code == 200 and body.strip():
            try:
                return parse_json3(body)
            except Exception:
                pass
        # XML'e düş (json3 gelmedi/boş geldi)
        url2 = track["url"] + (f"&tlang={urllib.parse.quote(translate)}" if translate else "")
        code, body = http_fetch(url2, headers=headers, proxy=ctx.get("proxy"),
                                timeout=ctx.get("timeout"))
        if code == 200 and body.strip():
            events = parse_timedtext_xml(body)
            if events:
                return events
        raise ToolError(5, f"Altyazı içeriği alınamadı (HTTP {code}, {len(body)} bayt)",
                        "İmza süresi dolmuş olabilir; video ID'sini tekrar deneyin")
    # invidious / piped: VTT (veya json3)
    code, body = http_fetch(url, headers=headers, proxy=ctx.get("proxy"),
                            timeout=ctx.get("timeout"))
    if code != 200 or not body.strip():
        raise ToolError(5, f"Altyazı içeriği alınamadı (HTTP {code})")
    body_l = body.lstrip()
    if body_l.startswith("{"):
        try:
            return parse_json3(body)
        except Exception:
            pass
    return parse_vtt(body)


# --------------------------------------------------------------------------- #
# 5) Çıktı biçimleri                                                           #
# --------------------------------------------------------------------------- #

def ts_fmt(ms, sep=","):
    ms = max(0, int(ms))
    h, rem = divmod(ms, 3600000)
    m, rem = divmod(rem, 60000)
    s, milli = divmod(rem, 1000)
    return f"{h:02d}:{m:02d}:{s:02d}{sep}{milli:03d}"


def fmt_text(events):
    return " ".join(e["text"] for e in events)


def fmt_timestamped(events):
    return "\n".join(f"[{ts_fmt(e['start_ms'], '.')} {e['text']}" for e in events)


def fmt_srt(events):
    out = []
    for i, e in enumerate(events, 1):
        out.append(f"{i}\n{ts_fmt(e['start_ms'])} --> {ts_fmt(e['start_ms'] + e['dur_ms'])}\n{e['text']}\n")
    return "\n".join(out)


def fmt_vtt(events):
    out = ["WEBVTT", ""]
    for i, e in enumerate(events, 1):
        out.append(f"{i}\n{ts_fmt(e['start_ms'], '.')} --> {ts_fmt(e['start_ms'] + e['dur_ms'], '.')}\n{e['text']}\n")
    return "\n".join(out)


# --------------------------------------------------------------------------- #
# 6) CLI                                                                       #
# --------------------------------------------------------------------------- #

def out_json(ok, **kw):
    print(json.dumps({"ok": ok, "tool": PROG, "version": VERSION, **kw},
                     ensure_ascii=False, indent=2))


def list_tracks(vd):
    print(f"Video: {vd.title or '?'}  —  {len(vd.tracks)} altyazı parçası (kaynak: {vd.source})\n")
    print(f"{'DİL':8s} {'TÜR':7s} AD")
    print("-" * 50)
    for t in vd.tracks:
        kind = "otomatik" if t["kind"] == "asr" else "manuel"
        print(f"{t['lang'] or '?':8s} {kind:7s} {t['label'] or t['lang']}")


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog=PROG,
        description="YouTube transkript aracı (sıfır bağımlılık).",
        epilog="Örnek: python3 youtube_transcript.py https://youtu.be/UF8uR6Z6KLc --lang tr")
    ap.add_argument("video", help="video URL'si veya 11 karakterli ID")
    ap.add_argument("--list", action="store_true", help="mevcut altyazıları listele")
    ap.add_argument("--lang", help="altyazı dili (örn. tr, en-US); varsayılan: ilk manuel parça")
    ap.add_argument("--translate", help="YouTube otomatik çevirisiyle tercüme et (örn. en, tr)")
    ap.add_argument("--format", choices=["text", "srt", "vtt", "json"], default="text",
                    help="çıktı biçimi (varsayılan: text)")
    ap.add_argument("--timestamps", action="store_true",
                    help="metin biçiminde [SS:DD.SSS] zaman damgası ekle")
    ap.add_argument("--backend", choices=["auto", "web", "innertube", "invidious", "piped"],
                    default="auto", help="backend seçimi (varsayılan: auto = sırayla dene)")
    ap.add_argument("--proxy", help="proxy: http:// | https:// | socks5://kullanici:sifre@sunucu:port")
    ap.add_argument("--timeout", type=int, default=20, help="saniye (varsayılan: 20)")
    ap.add_argument("--json", action="store_true", help="yapılandırılmış JSON çıktısı")
    ap.add_argument("--out", help="dosyaya yaz (varsayılan: stdout)")
    ap.add_argument("--verbose", action="store_true", help="backend denemelerini stderr'e yaz")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    ctx = {"proxy": args.proxy or os.environ.get("YT_PROXY"), "timeout": args.timeout}
    try:
        vid = resolve_video_id(args.video)
        candidates, _ = fetch_video_candidates(vid, ctx, backend=args.backend,
                                               verbose=args.verbose)

        if args.list:
            vd = candidates[0]
            if args.json:
                out_json(True, video_id=vid, title=vd.title, source=vd.source,
                         tracks=[{k: t[k] for k in ("lang", "label", "kind")} for t in vd.tracks])
            else:
                list_tracks(vd)
            return 0

        # İçerik aşaması: adaylar sırayla denenir. Bir adayın parça listesi gelse
        # bile imzalı timedtext URL'si PoToken yüzünden BOŞ dönebilir; sonraki
        # aday (ör. innertube:WEB) kurtarır.
        events, track, vd, last_err = None, None, candidates[0], None
        for cand in candidates:
            try:
                cand_track = pick_track(cand.tracks, args.lang)
            except ToolError as e:
                last_err = e
                continue
            if args.translate and cand_track["fetch_type"] != "youtube":
                last_err = ToolError(2, "--translate yalnızca youtube backend'lerinde çalışır",
                                     "--backend web veya innertube ile deneyin")
                continue
            try:
                cand_events = fetch_events(cand_track, ctx, translate=args.translate)
            except ToolError as e:
                last_err = e
                if args.verbose:
                    print(f"[içerik] {cand.source} başarısız: {e.msg} — sonraki aday deneniyor",
                          file=sys.stderr)
                continue
            if cand_events:
                events, track, vd = cand_events, cand_track, cand
                break
        if not events:
            raise last_err or ToolError(4, "Altyazı içeriği boş geldi.")

        if args.format == "text":
            result = fmt_timestamped(events) if args.timestamps else fmt_text(events)
        elif args.format == "srt":
            result = fmt_srt(events)
        elif args.format == "vtt":
            result = fmt_vtt(events)
        else:
            result = json.dumps({"video_id": vid, "title": vd.title, "author": vd.author,
                                 "length_seconds": vd.length_seconds, "source": vd.source,
                                 "lang": track["lang"], "kind": track["kind"],
                                 "translated_to": args.translate, "event_count": len(events),
                                 "events": events, "text": fmt_text(events)},
                                ensure_ascii=False, indent=2)

        if args.out:
            with open(args.out, "w", encoding="utf-8") as f:
                f.write(result if result.endswith("\n") else result + "\n")
        else:
            print(result)
        if args.json:
            out_json(True, video_id=vid, title=vd.title, source=vd.source,
                     lang=track["lang"], event_count=len(events),
                     **({"out": args.out} if args.out else {}))
        return 0

    except ToolError as e:
        if args.json:
            out_json(False, error={"code": e.code, "message": e.msg, "hint": e.hint})
        else:
            print(f"HATA (exit {e.code}): {e.msg}", file=sys.stderr)
            if e.hint:
                print(f"Çözüm: {e.hint}", file=sys.stderr)
        return e.code
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    sys.exit(main())
