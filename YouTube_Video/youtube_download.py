#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_download.py — YouTube video/ses indirici. Tek dosya; varsa yt-dlp/ffmpeg'ü kullanır.

2026 GERÇEĞİ (canlı testlerle kanıtlandı — bkz. TEST_RESULTS.md bölüm 9):
Google 2026'da googlevideo akışları için iki koruma birden uyguluyor:
  1. "n challenge" (URL imzası)  -> yt-dlp 2026.11 + node + EJS çözücü ile çözülür
  2. GVS PO Token               -> bgutil sunucusundan üretilir (visitor data'ya bağlı)
  3. player API'si bot engeli   -> temiz IP (ev/mobil) ya da proxy (Opera VPN, WARP...) gerekir

ÇALIŞAN REÇETELER (hepsi canlı doğrulandı):
  A) 240p/360p TEK DOSYA (format 18, token GEREKMEZ):
     yt-dlp --proxy P --js-runtimes node --remote-components ejs:github
            --extractor-args "youtube:player_client=mweb,android_vr" -f "best"
  B) HD (720p/1080p+, video+ses birleştirme) ve SES-ONLY (GVS token GEREKLİ):
     1. bgutil sunucusu: git clone bgutil-ytdlp-pot-provider + npm ci + npx tsc
        + node build/main.js  (localhost:4416)
     2. innertube player'dan visitorData al (aynı proxy üzerinden!)
     3. POST /get_pot {"content_binding": visitorData, "proxy": P} -> poToken
     4. yt-dlp ... --extractor-args
        "youtube:player_client=android_vr;po_token=android_vr.gvs+TOKEN;visitor_data=VISITOR"
        -f "bestvideo[height<=1080]+bestaudio/best"
  Bu araç tüm bu dansı otomatik yapar (--pot-server varsayılan: localhost:4416).

Kaynak zinciri:
  1. innertube player (temiz IP'lerde: doğrudan googlevideo URL'leri, sıfır araç)
  2. yt-dlp (kuruluysa; yukarıdaki reçeteyle çağrılır)
  3. piped /streams (instance'ların çoğunda video proxy'si 403 — yedek)

Örnekler
--------
    python3 youtube_download.py https://youtu.be/jNQXAC9IVRw
    python3 youtube_download.py jNQXAC9IVRw --list-formats
    python3 youtube_download.py iG9CE55wbtY --quality 720 --proxy socks5://127.0.0.1:1080
    python3 youtube_download.py dQw4w9WgXcQ --audio-only --proxy http://127.0.0.1:18080
    python3 youtube_download.py dQw4w9WgXcQ --mp3   # ses-only + MP3 dönüşümü

Çıkış kodları
-------------
    0  başarı
    1  genel hata
    2  geçersiz argüman
    3  video bulunamadı / özel
    4  istenen kalite yok
    5  ağ hatası / indirme başarısız
    6  BOT ENGELİ (innertube + yt-dlp yolları ikisi de engellendi)
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import urllib.request

VERSION = "1.1.0"

UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

INNERTUBE_CLIENTS = [
    {"clientName": "ANDROID_VR", "clientVersion": "1.65.10",
     "osName": "Android", "osVersion": "16"},
    {"clientName": "TVHTML5", "clientVersion": "7.20260707.07.00"},
    {"clientName": "IOS", "clientVersion": "21.26.4"},
    {"clientName": "ANDROID", "clientVersion": "21.26.364"},
    {"clientName": "WEB", "clientVersion": "2.20260708.00.00"},
    {"clientName": "MWEB", "clientVersion": "2.20260708.00.00"},
]

PIPED_INSTANCES = [
    "https://pipedapi.private.coffee",
    "https://api.piped.private.coffee",
    "https://pipedapi.reallyaweso.me",
]


# ---------------------------------------------------------------- http

def curl(url, *, proxy=None, headers=None, timeout=30, extra=None, verbose=False):
    cmd = ["curl", "-s", "-L", "--max-time", str(timeout), "-w", "\n%{http_code}"]
    if proxy:
        cmd += ["--proxy", proxy]
    for h in headers or []:
        cmd += ["-H", h]
    cmd += (extra or []) + [url]
    if verbose:
        print(f"[curl] {url[:100]}" + (f"  (proxy {proxy})" if proxy else ""),
              file=sys.stderr)
    try:
        r = subprocess.run(cmd, capture_output=True, timeout=timeout + 15)
    except (subprocess.TimeoutExpired, OSError) as e:
        return 0, f"__HATA__{e}".encode()
    raw = r.stdout
    if b"\n" not in raw:
        return 0, b""
    raw, code = raw.rsplit(b"\n", 1)
    try:
        return int(code.decode()), raw
    except ValueError:
        return 0, b""


def curl_post_json(url, body, proxy=None, timeout=30, verbose=False):
    code, raw = curl(url, proxy=proxy, headers=["Content-Type: application/json",
                                                f"User-Agent: {UA}"],
                     extra=["-X", "POST", "-d", json.dumps(body)],
                     timeout=timeout, verbose=verbose)
    if code != 200:
        return None, code
    try:
        return json.loads(raw), code
    except json.JSONDecodeError:
        return None, code


def parse_video_id(s):
    m = re.search(r"(?:v=|/shorts/|youtu\.be/|/embed/|/live/)([A-Za-z0-9_-]{11})", s)
    if m:
        return m.group(1)
    return s.strip() if re.fullmatch(r"[A-Za-z0-9_-]{11}", s.strip()) else None


def fmt_mb(n):
    try:
        return f"{int(n) / 1_000_000:.1f} MB"
    except (TypeError, ValueError):
        return "?"


# ---------------------------------------------------------------- kaynak 1: innertube

def innertube_formats(video_id, proxy=None, verbose=False):
    for cl in INNERTUBE_CLIENTS:
        d, code = curl_post_json(
            "https://www.youtube.com/youtubei/v1/player?prettyPrint=false",
            {"context": {"client": cl}, "videoId": video_id,
             "contentCheckOk": True, "racyCheckOk": True},
            proxy=proxy, verbose=verbose)
        if not d:
            if verbose:
                print(f"[innertube] {cl['clientName']}: HTTP {code}", file=sys.stderr)
            continue
        status = d.get("playabilityStatus", {}).get("status")
        sd = d.get("streamingData", {})
        fmts = []
        for f in sd.get("formats", []) + sd.get("adaptiveFormats", []):
            url = f.get("url")
            if not url or "signatureCipher" in f:
                continue
            mime = f.get("mimeType", "")
            m = re.match(r"(\d{2,4})p", f.get("qualityLabel", ""))
            fmts.append({
                "kaynak": f"innertube:{cl['clientName']}",
                "tip": "ses" if mime.startswith("audio/") else
                       ("video_sesli" if "audio" in mime else "video"),
                "kalite": f.get("qualityLabel") or f.get("quality") or "",
                "yukseklik": int(m.group(1)) if m else 0,
                "mime": mime.split(";")[0],
                "boyut": int(f.get("contentLength") or 0),
                "url": url,
                "sesli": "audio" in mime,
            })
        if fmts:
            return fmts, None, d.get("responseContext", {}).get("visitorData")
        if verbose:
            print(f"[innertube] {cl['clientName']}: {status}", file=sys.stderr)
        if status == "ERROR":
            return None, (d.get("playabilityStatus", {}).get("reason") or "video hatası"), None
    return None, "LOGIN_REQUIRED", None


# ---------------------------------------------------------------- PO token

def pot_alive(server):
    try:
        with urllib.request.urlopen(f"{server.rstrip('/')}/ping", timeout=3) as r:
            return r.status == 200
    except Exception:
        return False


def get_pot_token(server, content_binding, proxy=None, verbose=False):
    """bgutil sunucusundan GVS PO token'ı üret (aynı proxy üzerinden)."""
    try:
        req = urllib.request.Request(
            f"{server.rstrip('/')}/get_pot",
            data=json.dumps({"content_binding": content_binding,
                             **({"proxy": proxy} if proxy else {})}).encode(),
            headers={"Content-Type": "application/json"})
        with urllib.request.urlopen(req, timeout=180) as r:
            d = json.loads(r.read())
        if d.get("poToken"):
            if verbose:
                print(f"[pot] token alındı ({d['poToken'][:16]}...)", file=sys.stderr)
            return d["poToken"]
    except Exception as e:
        if verbose:
            print(f"[pot] hata: {e}", file=sys.stderr)
    return None


# ---------------------------------------------------------------- kaynak 2: yt-dlp

def ytdlp_formats_and_download(video_id, *, proxy=None, quality="best",
                               audio_only=False, out=None, pot_server=None,
                               visitor=None, verbose=False):
    """yt-dlp kazanan reçetesi. (dosya yolu, mesaj) döndürür; None = başarısız."""
    ytdlp = shutil.which("yt-dlp")
    if not ytdlp:
        return None, "yt-dlp kurulu değil (pip install yt-dlp)"
    node = shutil.which("node")

    hd_needed = audio_only or (quality not in ("best", "360", "240") and quality.isdigit())
    pot = pot_alive(pot_server) if pot_server else False

    args = [ytdlp, "--no-playlist", "--newline", "--no-warnings"]
    if proxy:
        args += ["--proxy", proxy]
    if node:
        args += ["--js-runtimes", "node", "--remote-components", "ejs:github"]

    token = None
    if pot and not visitor:
        # visitor data: kendi innertube çağrımızdan (aynı proxy)
        _, _, visitor = innertube_formats(video_id, proxy=proxy, verbose=verbose)
    if pot and visitor:
        token = get_pot_token(pot_server, visitor, proxy=proxy, verbose=verbose)

    if token:
        args += ["--extractor-args",
                 f"youtube:player_client=android_vr;po_token=android_vr.gvs+{token}"]
        if audio_only:
            fmt = "bestaudio/best"
        elif quality.isdigit():
            fmt = f"bestvideo[height<={quality}]+bestaudio/best[height<={quality}]/best"
        else:
            fmt = "bestvideo+bestaudio/best"
    else:
        if hd_needed and verbose:
            print("[uyarı] GVS token yok (bgutil sunucusu kapalı?) — yalnızca "
                  "240p/360p tek dosya mümkün", file=sys.stderr)
        args += ["--extractor-args", "youtube:player_client=mweb,android_vr"]
        if audio_only:
            fmt = "bestaudio/best"
        elif quality.isdigit():
            fmt = f"best[height<={quality}]/best"
        else:
            fmt = "best"

    args += ["-f", fmt, "-o", out or f"{video_id}.%(ext)s",
             f"https://www.youtube.com/watch?v={video_id}"]
    if verbose:
        print("[yt-dlp] " + " ".join(args[:12]) + " ...", file=sys.stderr)
    try:
        r = subprocess.run(args, capture_output=True, text=True, timeout=3400)
    except subprocess.TimeoutExpired:
        return None, "yt-dlp zaman aşımı"
    err = r.stderr.strip().splitlines()
    blockers = [l for l in err if "Sign in to confirm" in l or "403" in l]
    got = [l for l in r.stdout.splitlines() if "100%" in l]
    if blockers and not got:
        return None, "; ".join(blockers[:1])
    if r.returncode != 0 and not got:
        return None, "; ".join(err[-2:])[:300] or "yt-dlp başarısız"
    # çıktı dosyasını bul
    dest = [l for l in r.stdout.splitlines() if l.startswith("[Merger]") or "Destination" in l]
    if got:
        return True, (dest[-1] if dest else "indirildi")
    return None, "dosya görünmedi"


# ---------------------------------------------------------------- kaynak 3: piped

def piped_formats(video_id, proxy=None, verbose=False):
    for base in PIPED_INSTANCES:
        code, raw = curl(f"{base}/streams/{video_id}", proxy=proxy, timeout=20,
                         verbose=verbose)
        if code != 200 or not raw:
            continue
        try:
            d = json.loads(raw)
        except json.JSONDecodeError:
            continue
        if "title" not in d:
            continue
        fmts = []
        for s in d.get("videoStreams", []):
            if not s.get("url"):
                continue
            m = re.match(r"(\d{2,4})p", s.get("quality", ""))
            fmts.append({
                "kaynak": f"piped:{base.replace('https://', '')}",
                "tip": "video_sesli" if not s.get("videoOnly") else "video",
                "kalite": s.get("quality", ""),
                "yukseklik": int(m.group(1)) if m else 0,
                "mime": s.get("mimeType", "").split(";")[0],
                "boyut": 0, "url": s["url"], "sesli": not s.get("videoOnly"),
            })
        for s in d.get("audioStreams", []):
            if not s.get("url"):
                continue
            fmts.append({
                "kaynak": f"piped:{base.replace('https://', '')}", "tip": "ses",
                "kalite": s.get("quality", ""), "yukseklik": 0,
                "mime": s.get("mimeType", "").split(";")[0], "boyut": 0,
                "url": s["url"], "sesli": True,
            })
        return fmts, d.get("title")
    return None, None


# ---------------------------------------------------------------- seçim + indirme (innertube/piped yolu)

def pick_video(fmts, quality):
    # '240p' gibi girisleri de kabul et (C++ portu aynisini yapar) —
    # ValueError ile cokmek yerine temiz hata
    try:
        want = 10_000 if quality == "best" else int(str(quality).rstrip("pP"))
    except ValueError:
        raise SystemExit(f"HATA: --quality 240 / 360 / 720 / 1080 / best bekliyordu: {quality!r}")
    combined = [f for f in fmts if f["tip"] == "video_sesli"]
    video_only = [f for f in fmts if f["tip"] == "video"]
    audio = [f for f in fmts if f["tip"] == "ses"]
    best_c = min(combined, key=lambda f: abs(f["yukseklik"] - want)) if combined else None
    if best_c and (want == 10_000 or best_c["yukseklik"] >= want or not video_only):
        return best_c, None
    cand = [f for f in video_only if f["yukseklik"] <= want] or video_only
    if not cand:
        return best_c, None
    best_v = max(cand, key=lambda f: f["yukseklik"])
    best_a = None
    for f in audio:
        m = re.match(r"(\d+)", f["kalite"])
        if m and (best_a is None or int(m.group(1)) > int(re.match(r"(\d+)", best_a["kalite"]).group(1))):
            best_a = f
    if best_a is None and audio:
        best_a = audio[0]
    return best_v, best_a


def pick_audio(fmts):
    ses = [f for f in fmts if f["tip"] == "ses"]
    if not ses:
        return None

    def abr(f):
        m = re.match(r"(\d+)", f["kalite"])
        return int(m.group(1)) if m else 0
    m4a = [f for f in ses if "mp4" in f["mime"]]
    if m4a:
        return max(m4a, key=abr)
    return max(ses, key=abr)


def download(url, out_path, proxy=None, verbose=False):
    cmd = ["curl", "-s", "-L", "-C", "-", "--max-time", "3600",
           "--retry", "3", "--retry-delay", "2", "-o", out_path,
           "-w", "%{http_code} %{size_download} %{speed_download}"]
    if proxy:
        cmd += ["--proxy", proxy]
    cmd += ["-H", f"User-Agent: {UA}", url]
    try:
        r = subprocess.run(cmd, capture_output=True, timeout=3700)
    except (subprocess.TimeoutExpired, OSError) as e:
        return False, f"indirme hatası: {e}"
    parts = r.stdout.decode(errors="ignore").strip().split()
    if len(parts) >= 2 and parts[0] in ("200", "206", "416", "226"):
        try:
            return True, (float(parts[1]), float(parts[2]) if len(parts) > 2 else 0)
        except ValueError:
            return True, (0, 0)
    return False, f"HTTP {parts[0] if parts else '?'}"


def ffmpeg_merge(v, a, out):
    ff = shutil.which("ffmpeg")
    if not ff:
        return False, "ffmpeg yok"
    r = subprocess.run([ff, "-y", "-loglevel", "error", "-i", v, "-i", a,
                        "-c", "copy", out], capture_output=True, timeout=3600)
    return r.returncode == 0, r.stderr.decode(errors="ignore")[:200]


def ffmpeg_to_mp3(src, out):
    ff = shutil.which("ffmpeg")
    if not ff:
        return False, "ffmpeg yok"
    r = subprocess.run([ff, "-y", "-loglevel", "error", "-i", src, "-vn",
                        "-acodec", "libmp3lame", "-ab", "192k", out],
                       capture_output=True, timeout=3600)
    return r.returncode == 0, r.stderr.decode(errors="ignore")[:200]


# ---------------------------------------------------------------- main

def main(argv=None):
    ap = argparse.ArgumentParser(
        description="YouTube video/ses indirici (2026 korumaları aşılmış reçeteyle).")
    ap.add_argument("video", help="video URL'si veya 11 karakterli ID")
    ap.add_argument("--list-formats", action="store_true", help="biçimleri listele")
    ap.add_argument("--quality", default="best",
                    help="hedef kalite: 240, 360, 720, 1080 ya da best (varsayılan)")
    ap.add_argument("--audio-only", action="store_true", help="yalnızca sesi indir")
    ap.add_argument("--mp3", action="store_true", help="sesi MP3'e çevir (ffmpeg)")
    ap.add_argument("--out", help="çıktı dosyası (varsayılan: <videoID>.<ext>)")
    ap.add_argument("--proxy", help="http:// | https:// | socks5://sunucu:port "
                    "(innertube/yt-dlp/piped yollarının hepsinden geçer)")
    ap.add_argument("--pot-server", default="http://127.0.0.1:4416",
                    help="bgutil PO token sunucusu (varsayılan: http://127.0.0.1:4416; "
                    "kapalıysa yalnızca 240p/360p tek dosya mümkün)")
    ap.add_argument("--backend", default="auto",
                    choices=["auto", "innertube", "yt-dlp", "piped"],
                    help="kaynak seçimi (varsayılan: auto = innertube -> yt-dlp -> piped)")
    ap.add_argument("--verbose", action="store_true", help="denemeleri stderr'e yaz")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    vid = parse_video_id(args.video)
    if not vid:
        print("HATA: video URL'si veya 11 karakterli ID verin", file=sys.stderr)
        return 2

    out_base = args.out or vid

    # ---- kaynak 1: innertube (temiz IP'lerde doğrudan kazanır)
    cached_visitor = None
    if args.backend in ("auto", "innertube"):
        fmts, err, cached_visitor = innertube_formats(vid, proxy=args.proxy, verbose=args.verbose)
        if fmts:
            if args.list_formats:
                print(f"{'TİP':<12} {'KALİTE':<10} {'MİME':<16} {'BOYUT':<9} KAYNAK")
                for f in sorted(fmts, key=lambda x: (x["tip"], -x["yukseklik"])):
                    print(f"{f['tip']:<12} {f['kalite']:<10} {f['mime']:<16} "
                          f"{fmt_mb(f['boyut']):<9} {f['kaynak']}")
                return 0
            if args.audio_only:
                a = pick_audio(fmts)
                ext = "m4a" if "mp4" in a["mime"] else "webm"
                out = re.sub(r"\.\w+$", "", out_base) + f"_ses.{ext}"
                ok, info = download(a["url"], out, proxy=args.proxy, verbose=args.verbose)
                if not ok:
                    print(f"HATA: {info}", file=sys.stderr)
                    return 5
                if args.mp3:
                    mp3 = re.sub(r"\.\w+$", ".mp3", out)
                    ok, msg = ffmpeg_to_mp3(out, mp3)
                    if ok:
                        os.remove(out)
                        print(f"yazıldı: {mp3} (MP3)", file=sys.stderr)
                        return 0
                print(f"yazıldı: {out}", file=sys.stderr)
                return 0
            v, a = pick_video(fmts, args.quality)
            if v["sesli"] or not a:
                out = re.sub(r"\.\w+$", "", out_base) + \
                      ("." + v["mime"].split("/")[1] if "/" in v["mime"] else ".mp4")
                ok, info = download(v["url"], out, proxy=args.proxy, verbose=args.verbose)
                if ok:
                    print(f"yazıldı: {out} ({fmt_mb(os.path.getsize(out))})", file=sys.stderr)
                    return 0
                print(f"[uyarı] innertube indirme başarısız: {info} — yt-dlp yoluna geçiliyor",
                      file=sys.stderr)
            else:
                tv, ta = f".dl_{vid}_v", f".dl_{vid}_a"
                ok1, i1 = download(v["url"], tv, proxy=args.proxy, verbose=args.verbose)
                ok2, i2 = download(a["url"], ta, proxy=args.proxy, verbose=args.verbose)
                if ok1 and ok2:
                    out = re.sub(r"\.\w+$", ".mkv" if "webm" in (a["mime"], v["mime"]) else ".mp4",
                                 out_base)
                    ok, msg = ffmpeg_merge(tv, ta, out)
                    for t in (tv, ta):
                        try:
                            os.remove(t)
                        except OSError:
                            pass
                    if ok:
                        print(f"yazıldı: {out} (birleştirildi)", file=sys.stderr)
                        return 0
                    print(f"[uyarı] birleştirme hatası: {msg} — yt-dlp yoluna geçiliyor",
                          file=sys.stderr)
                else:
                    print("[uyarı] innertube parça indirme 403 — yt-dlp yoluna geçiliyor "
                          "(n-challenge/PO token gerekli)", file=sys.stderr)
        else:
            if err and "LOGIN_REQUIRED" in err:
                print("[uyarı] innertube player bot engeli — yt-dlp yoluna geçiliyor",
                      file=sys.stderr)
            elif err:
                print(f"HATA: {err}", file=sys.stderr)
                return 3

    # ---- kaynak 2: yt-dlp (kazanan reçete)
    if args.backend in ("auto", "yt-dlp"):
        if args.list_formats:
            # yt-dlp -F çıktısını geç
            if shutil.which("yt-dlp"):
                os.system(f"yt-dlp --no-playlist -F "
                          f"{'--proxy ' + args.proxy if args.proxy else ''} "
                          f"https://www.youtube.com/watch?v={vid}")
            else:
                print("yt-dlp kurulu değil", file=sys.stderr)
            return 0
        if args.audio_only:
            out = args.out or f"{vid}_ses.%(ext)s"
        else:
            out = args.out or f"{vid}.%(ext)s"
        res, msg = ytdlp_formats_and_download(
            vid, proxy=args.proxy, quality=args.quality, audio_only=args.audio_only,
            out=out, pot_server=args.pot_server, visitor=cached_visitor,
            verbose=args.verbose)
        if res:
            print(f"yt-dlp: {msg}", file=sys.stderr)
            # --mp3 istendiyse dönüştür
            if args.mp3 and args.audio_only:
                src = msg.split("Merging formats into")[-1].strip().strip('"') \
                    if "Merging" in msg else None
                for cand in (f"{vid}.webm", f"{vid}.m4a", f"{vid}.opus"):
                    if os.path.exists(cand):
                        mp3 = re.sub(r"\.\w+$", ".mp3", cand)
                        ok, m2 = ffmpeg_to_mp3(cand, mp3)
                        if ok:
                            os.remove(cand)
                            print(f"yazıldı: {mp3} (MP3)", file=sys.stderr)
                            return 0
            return 0
        print(f"[uyarı] yt-dlp yolu başarısız: {msg}", file=sys.stderr)
        if args.backend == "yt-dlp":
            return 6 if "Sign in" in msg else 5

    # ---- kaynak 3: piped (video proxy'si sağlıklı olan instance'larda)
    if args.backend in ("auto", "piped"):
        fmts, title = piped_formats(vid, proxy=args.proxy, verbose=args.verbose)
        if not fmts:
            print("HATA: hiçbir kaynak biçim vermedi", file=sys.stderr)
            return 5
        print(f"video: {title}", file=sys.stderr)
        if args.list_formats:
            for f in fmts:
                print(f"{f['tip']:<12} {f['kalite']:<10} {f['mime']:<16} {f['kaynak']}")
            return 0
        if args.audio_only:
            a = pick_audio(fmts)
            v = None
        else:
            v, a = pick_video(fmts, args.quality)
        if not v and not a:
            print("HATA: uygun biçim yok", file=sys.stderr)
            return 4
        tgt = a if args.audio_only else v
        ext = tgt["mime"].split("/")[-1]
        out = re.sub(r"\.\w+$", "", out_base) + f".{ext}"
        ok, info = download(tgt["url"], out, proxy=args.proxy, verbose=args.verbose)
        if not ok:
            print(f"HATA: piped indirme başarısız: {info} "
                  "(instance'ların çoğunda video proxy'si 403 — bkz. README)",
                  file=sys.stderr)
            return 5
        print(f"yazıldı: {out} ({fmt_mb(os.path.getsize(out))})", file=sys.stderr)
        return 0

    return 5


if __name__ == "__main__":
    sys.exit(main())
