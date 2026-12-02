#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_channel_videos_fast.py — YouTube KANALIN TÜM VİDEOLARI çekici v1.0.0
Bir kanala ait (bazıları 10 bin, bazıları 1 milyon+) TÜM videoları çekmek için.
Tek dosya, sıfır bağımlılık (stdlib). youtube_comments_fast / youtube_search_fast
kardeşleridir; aynı hız ailesi (keep-alive + çok zincir + duvar-farkında pacing).

NEDEN HIZLI / NASIL ÇALIŞIR? (SPEEDMODS.md mod_9)
----------------------------------------------------------------------------
İki yüzey, iki teknik:

A) PLAYLIST PENCERESİ (hızlı katman — 100 video/istek, RASTGELE ERİŞİM):
   Kanal yüklemeleri "UU<id>" playlist'idir (UULF=uzun video, UUSH=shorts,
   UULV=canlı ayrı playlist'ler). VL playlist browse uç noktası:
     - 100 video/SAYFA verir (sekmelerin 30-48'ine karşılık)
     - params protobuf'una PT offset gömülebilir → HERHANGİ BİR KONUMA ZIPLA:
         params = b64({1:1, 15:"PT:"+b64({1: offset})})
       Devam token'ına gerek yok — offset ARİTMETİĞİYLE sayfalama (doğrulandı:
       elle üretilmiş offset=400 == gerçek zincirin 400. konumu).
     - → TEK playlist N paralel zincire bölünür: worker i offset i*bölge'den
       yürür (yorum aracının "çok video = çok zincir" tekniğinin playlist
       uyarlaması: burada "bölge = video grubu").
   SINIR: pencere ~20.000 item (tüm client'larda aynı: WEB/ANDROID/IOS/TVHTML5)
   ve nadir "delikler" olur (örn. [8000,8300) boş döner; araç deliği atlar,
   kalanı çeker, delikleri raporlar).

B) SEKME YÜRÜYÜŞÜ (derin katman — sınırsız derinlik):
   Videolar/Shorts/Canlı sekmeleri continuation imleciyle SONSUZA dek gider
   (CNN videos: 45K+ doğrulandı, hâlâ gidiyordu; CNN shorts: 17K; TEDx videos:
   4.740 doğal son). Tek zincir 3,1 sayfa/sn (~30-48 item) — sekmeler paralel
   akar (3 sekme = 3 bağımsız zincir + her sekme kendi keep-alive bağlantısı).

BİRLEŞTİRME (auto): playlist penceresi (yeni ~20K, süper hızlı) ∪ sekme
yürüyüşleri (tüm derinlik). Sekme zinciri, çektikleri zaten-bilinen olmaya
başlarsa (üst üste 4 tam sayfa bilinen) erken durur — pencereyle buluştu.

ÖLÇÜM (2026-12-02, tek IP, 2 vCPU) — TEST_RESULTS.md §18
- Playlist modu: 16 zincir × 100/sayfa → ~2.000-4.500 video/sn tavan
  (kutu ~45-50 istek/sn'ine bağlı; 20K'lık pencere saniyeler)
- Sekme modu: ~3,1 sayfa/sn × (30|48) ≈ 90-150 item/sn/zincir, zincirler paralel
- Delikler: tespit + atlama + rapor (delikteki itemler sekme katmanından gelir)

KULLANIM
--------
    # kanalın tüm videoları (pencere+sekmeler otomatik):
    python3 youtube_channel_videos_fast.py @TED --out ted.jsonl --stats

    # sadece hızlı pencere (yeni ~20K, saniyeler sürer):
    python3 youtube_channel_videos_fast.py https://youtube.com/@CNN --no-tabs

    # sadece sekmeler (derin geçmiş):
    python3 youtube_channel_videos_fast.py @CNN --tabs videos,shorts --threads 8

    # hız tavanı + 403 soğuma uykusu:
    python3 youtube_channel_videos_fast.py @huge_channel --pace 30 --wall-sleep 1200

ÇIKTI ALANLARI: video_id, title, length_s, length, source (uu|uulf|uush|uulv|
tab_videos|tab_shorts|tab_live), channel, channel_id.
(Playlist/sekme item'leri görüntülenme/tarih TAŞIMAZ — erişim ister; bunlar
youtube_search_fast.py sonuçlarından veya ileride bir --hydrate katmanından
birleştirilebilir.)

ÇIKIŞ KODLARI: 0 başarı · 2 kötü argüman · 3 kanal/video bulunamadı · 5 ağ hatası
"""

import argparse
import base64
import csv
import http.client
import io
import json
import os
import queue
import re
import ssl
import sys
import threading
import time
import urllib.parse

VERSION = "1.0.0"
DEFAULT_TABS = "videos,shorts,live"
HOST = "www.youtube.com"
PATH_BROWSE = "/youtubei/v1/browse?prettyPrint=false"
PATH_RESOLVE = "/youtubei/v1/navigation/resolve_url?prettyPrint=false"
PATH_SEARCH = "/youtubei/v1/search?prettyPrint=false"
SSL_CTX = ssl.create_default_context()
CLIENT = {"clientName": "WEB", "clientVersion": "2.20260708.00.00",
          "hl": "en", "gl": "US"}
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

TAB_PARAMS = {
    "videos": "EgZ2aWRlb3PyBgQKAjoA",
    "shorts": "EgZzaG9ydHPyBgUKA5oBAA%3D%3D",
    "live": "EgdzdHJlYW1z8gYECgJ6AA%3D%3D",
}
PLAYLIST_PREFIXES = (("uu", "UU"), ("uulf", "UULF"), ("uush", "UUSH"),
                     ("uulv", "UULV"))

FIELDS = ["video_id", "title", "length_s", "length", "source",
          "channel", "channel_id"]


# ------------------------------------------------------------------ http

class _Http403(Exception):
    pass


class KeepAlive:
    """Thread başına tek HTTPS bağlantısı (speedmod_2)."""

    def __init__(self, stats=None, pace=None):
        self.conn = None
        self.stats = stats
        self.pace = pace

    def _connect(self):
        self.conn = http.client.HTTPSConnection(HOST, context=SSL_CTX,
                                                timeout=30)

    def close(self):
        try:
            if self.conn:
                self.conn.close()
        except Exception:
            pass

    def post(self, path, body, retries=3):
        payload = {"context": {"client": dict(CLIENT)}}
        payload.update(body)
        data = json.dumps(payload)
        for i in range(retries):
            try:
                if self.pace:
                    self.pace.acquire()
                if not self.conn:
                    self._connect()
                self.conn.request("POST", path, data,
                                  {"Content-Type": "application/json",
                                   "User-Agent": UA})
                r = self.conn.getresponse()
                raw = r.read()
                if r.status == 403:
                    raise _Http403()
                if r.status != 200:
                    raise OSError(f"HTTP {r.status}")
                if self.stats:
                    self.stats.req_done += 1
                return json.loads(raw)
            except _Http403:
                raise
            except Exception:
                self.close()
                if i == retries - 1:
                    raise
                time.sleep(0.5 * (i + 1))


class Pace:
    """Küresel istek/sn tavanı (speedmod_5)."""

    __slots__ = ("rate", "lock", "next_t")

    def __init__(self, rate):
        self.rate = float(rate)
        self.lock = threading.Lock()
        self.next_t = time.time()

    def acquire(self):
        while True:
            with self.lock:
                now = time.time()
                w = self.next_t - now
                if w <= 0:
                    self.next_t = max(now, self.next_t) + 1.0 / self.rate
                    return
            time.sleep(min(w, 0.25))


def _num_from_text(t):
    """'190K videos' → 190000; '5.9K' → 5900; yoksa 0."""
    m = re.search(r"([\d.,]+)\s*([KMB]?)[^\d]*", t or "")
    if not m:
        return 0
    n = float(m.group(1).replace(",", ""))
    mult = {"": 1, "K": 1_000, "M": 1_000_000, "B": 1_000_000_000}.get(
        m.group(2).upper(), 1)
    return int(n * mult)


class Stats:
    def __init__(self):
        self.lock = threading.Lock()
        self.req_done = 0
        self.t0 = time.time()
        self.errors = 0
        self.wall_hits = 0
        self.holes = []          # (playlist, start, end)
        self.pages = {"uu": 0, "uulf": 0, "uush": 0, "uulv": 0,
                      "tab_videos": 0, "tab_shorts": 0, "tab_live": 0}

    def page(self, key):
        with self.lock:
            self.pages[key] = self.pages.get(key, 0) + 1

    def err(self):
        with self.lock:
            self.errors += 1

    def snapshot(self):
        with self.lock:
            return dict(req_done=self.req_done, errors=self.errors,
                        wall_hits=self.wall_hits, pages=dict(self.pages),
                        holes=list(self.holes),
                        wall=time.time() - self.t0)


def log(msg):
    print(msg, file=sys.stderr, flush=True)


# ------------------------------------------------------------------ protobuf zanaati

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


def _fbytes(field, payload):
    if isinstance(payload, str):
        payload = payload.encode()
    return bytes([(field << 3) | 2]) + _varint(len(payload)) + payload


def offset_params(offset):
    """VL playlist browse'a PT offset gömülü params (doğrulanmış zanaat)."""
    pt = "PT:" + base64.b64encode(_fvarint(1, offset)).decode()
    return base64.b64encode(_fvarint(1, 1) + _fbytes(15, pt)).decode()


# ------------------------------------------------------------------ yanıt ayrıştırma

def _walk(d, key):
    out = []
    if isinstance(d, dict):
        if key in d:
            out.append(d[key])
        for v in d.values():
            out.extend(_walk(v, key))
    elif isinstance(d, list):
        for v in d:
            out.extend(_walk(v, key))
    return out


_DUR_RE = re.compile(r"^(\d+):(\d{1,2})(?::(\d{1,2}))?$")


def _parse_len_badge(txt):
    """'0:58' / '1:02:03' → saniye."""
    if not txt:
        return None
    m = _DUR_RE.match(txt.strip())
    if not m:
        return None
    parts = [int(g) for g in m.groups() if g is not None]
    if len(parts) == 3:
        return parts[0] * 3600 + parts[1] * 60 + parts[2]
    if len(parts) == 2:
        return parts[0] * 60 + parts[1]
    return None


def parse_items(d):
    """Tüm video render tipleri → (video_id, title, length_s) listesi."""
    items = []
    # 1) lockupViewModel (playlist + video sekmesi, 2024+ render)
    for x in _walk(d, "lockupViewModel"):
        vid = x.get("contentId")
        if not vid:
            continue
        md = (x.get("metadata") or {}).get("lockupMetadataViewModel") or {}
        title = ((md.get("title") or {}).get("content") or "").strip()
        length = None
        for b in _walk(x, "thumbnailBadgeViewModel"):
            t = (b.get("text") or "").strip()
            if re.match(r"^\d+:", t):
                length = _parse_len_badge(t)
                break
        items.append((vid, title, length))
    # 2) playlistVideoRenderer (eski playlist render, geleceğe dönük)
    for x in _walk(d, "playlistVideoRenderer"):
        vid = x.get("videoId")
        if not vid:
            continue
        title = " ".join(t.get("text", "") for t in
                         ((x.get("title") or {}).get("runs") or []))
        length = _parse_len_badge((x.get("lengthText") or {}).get("simpleText"))
        items.append((vid, title, length))
    # 3) shortsLockupViewModel (shorts sekmesi)
    for x in _walk(d, "shortsLockupViewModel"):
        eid = x.get("entityId") or ""
        if not eid.startswith("shorts-shelf-item-"):
            continue
        vid = eid[len("shorts-shelf-item-"):]
        acc = x.get("accessibilityText") or ""
        title = acc.split(",")[0].strip()
        items.append((vid, title, None))
    # 4) reelItemRenderer (eski shorts)
    for x in _walk(d, "reelItemRenderer"):
        vid = x.get("videoId")
        if vid:
            items.append((vid, (x.get("headline") or {}).get("simpleText")
                         or "", None))
    return items


def cont_tokens(d):
    """Devam token'ları (url-decode edilmiş)."""
    out = []
    for n in _walk(d, "continuationCommand"):
        t = n.get("token")
        if not t:
            ic = (n.get("innertubeCommand") or {}).get(
                "continuationCommand") or {}
            t = ic.get("token")
        if t:
            out.append(urllib.parse.unquote(t))
    return out


def grid_cont_token(d):
    """Sekme/playlist gövde continuation'ı (çip token'larından ayır:
    gövde token'ları 4qmFsgK / 4qmFsgL öneki taşır)."""
    for t in cont_tokens(d):
        if t.startswith("4qmFsgK") or t.startswith("4qmFsgL"):
            return t
    return None


def chip_tokens(d):
    """Sekme sıralama çipleri: {'Latest': t, 'Popular': t, 'Oldest': t}."""
    out = {}
    for cb in _walk(d, "chipBarViewModel"):
        for chip in (cb.get("chips") or []):
            cv = chip.get("chipViewModel") or {}
            txt = cv.get("text")
            tap = (cv.get("tapCommand") or {}).get("innertubeCommand") or {}
            tok = (tap.get("continuationCommand") or {}).get("token")
            if txt and tok:
                out[txt] = urllib.parse.unquote(tok)
    return out


# ------------------------------------------------------------------ kanal çözümleme

def resolve_channel(target, http):
    """@handle / URL / UC-id / düz ad → (channel_id, başlık)."""
    t = (target or "").strip()
    if not t:
        return None, None
    m = re.search(r"(UC[\w-]{22})", t)
    if m:
        return m.group(1), None
    # handle / URL biçimleri
    if not t.startswith("http") and "/" not in t and not t.startswith("@"):
        t = "@" + t
    for url in (t if t.startswith("http")
                else f"https://www.youtube.com/{t}"):
        try:
            d = http.post(PATH_RESOLVE, {"url": url})
            be = ((d.get("endpoint") or {}).get("browseEndpoint") or {})
            if be.get("browseId", "").startswith("UC"):
                return be["browseId"], None
        except Exception:
            pass
    # düz ad → arama (type=channel)
    try:
        d = http.post(PATH_SEARCH, {"query": target, "params": "EgIQAg=="})
        for ch in _walk(d, "channelRenderer"):
            if ch.get("channelId"):
                return ch["channelId"], (ch.get("title") or {}).get("simpleText")
    except Exception:
        pass
    return None, None


def channel_header(cid, http):
    """Kanal üst bilgisi: başlık, abone, beyan edilen video sayısı."""
    info = {"channel_id": cid, "title": None, "subscribers": None,
            "declared_videos": None}
    try:
        d = http.post(PATH_BROWSE, {"browseId": cid})
        for t in _walk(d, "videosCountText"):
            runs = t.get("runs") if isinstance(t, dict) else None
            txt = (runs[0].get("text") if runs else
                   (t if isinstance(t, str) else None))
            if txt:
                info["declared_videos"] = txt
                break
        for vm in _walk(d, "pageHeaderViewModel")[:1]:
            for c in _walk(vm, "content"):
                if isinstance(c, str) and "subscriber" in c.lower():
                    info["subscribers"] = c
                if isinstance(c, str) and c.lower().endswith("videos"):
                    info["declared_videos"] = info["declared_videos"] or c
        for md in _walk(d, "channelMetadataRenderer")[:1]:
            info["title"] = md.get("title")
        # c4TabbedHeader (eski)
        for h in _walk(d, "c4TabbedHeaderRenderer")[:1]:
            info["title"] = info["title"] or h.get("title")
            info["subscribers"] = info["subscribers"] or \
                (h.get("subscriberCountText") or {}).get("simpleText")
    except Exception:
        pass
    return info


# ------------------------------------------------------------------ A) playlist pencere katmanı

class PlaylistWindow:
    """VL playlist browse + offset zanaati (100/sayfa, rastgele erişim)."""

    def __init__(self, plid, key, store, stats, pace, wall_sleep, wall_tries):
        self.plid = plid
        self.key = key          # uu/uulf/uush/uulv
        self.store = store
        self.stats = stats
        self.pace = pace
        self.wall_sleep = wall_sleep
        self.wall_tries = wall_tries

    def _page(self, http, offset):
        """Bir sayfa: 100 item ya da None (delik/son)."""
        try:
            d = http.post(PATH_BROWSE, {"browseId": "VL" + self.plid,
                                        "params": offset_params(offset)})
        except _Http403:
            self.stats.wall_hits += 1
            if self.wall_sleep > 0:
                log(f"[{self.key}] 403 duvarı — {self.wall_sleep} sn uyku")
                time.sleep(self.wall_sleep)
                return self._page(http, offset)
            raise
        return parse_items(d)

    def probe_end(self, http, lo=0, hi=30000):
        """İkili aramayla pencere sonunu bul (delikleri atlayarak)."""
        items = self._page(http, lo)
        if not items:
            return 0
        # hi'yi deliğe takılmadan büyüt
        while True:
            st_items = self._page(http, hi)
            if st_items:
                lo = hi
                hi *= 2
                if hi > 2_000_000:
                    return lo + 100
            else:
                break
        while hi - lo > 100:
            mid = max(lo + 100, (lo + hi) // 2 // 100 * 100)
            if self._page(http, mid):
                lo = mid
            else:
                hi = mid
        return lo + 100

    def walk(self, http, start, end, stop_flag=None):
        """[start, end) aralığını yürü; deliği atla, duruma göre erken kes."""
        off = start
        empty_streak = 0
        while off < end:
            if stop_flag is not None and stop_flag.is_set():
                break
            try:
                items = self._page(http, off)
            except Exception:
                self.stats.err()
                time.sleep(1)
                continue
            if not items:
                empty_streak += 1
                if empty_streak == 1:
                    # delik mi? +200 ve +500 atla
                    for jump in (200, 500, 1000):
                        ahead = off + jump
                        if ahead >= end:
                            break
                        try:
                            ahead_items = self._page(http, ahead)
                        except Exception:
                            continue
                        if ahead_items:
                            self.stats.holes.append((self.key, off,
                                                     ahead))
                            log(f"[{self.key}] delik [{off}, {ahead}) — "
                                f"atlandı ({ahead_items[0][0]}...)")
                            off = ahead
                            empty_streak = 0
                            break
                    if empty_streak == 0:
                        continue
                if empty_streak >= 2:
                    break  # gerçek son
                off += 100
                continue
            empty_streak = 0
            self.stats.page(self.key)
            self.store.add(items, self.key, self.plid)
            off += len(items)
        return off


# ------------------------------------------------------------------ B) sekme katmanı

class TabWalk:
    """Sekme continuation yürüyüşü (sınırsız derinlik, seri).

    root:
      "latest" — sekmenin doğal başı (yeni→eski)
      "oldest" — 'Oldest' çip token'ından (eski→yeni; videos sekmesinde var)
    known_stop K: üst üste K tamamen-bilinen sayfa → erken dur (buluşma).
    suppress_pages: known_stop'un ilk N sayfa devre dışı (Latest yürüyüşü
    pencere bölgesinden geçerken bilinen itemler NORMALDİR)."""

    def __init__(self, cid, tab, store, stats, pace, wall_sleep, known_stop=4,
                 suppress_pages=0, root="latest", chip_token=None):
        self.cid = cid
        self.tab = tab
        self.store = store
        self.stats = stats
        self.pace = pace
        self.wall_sleep = wall_sleep
        self.known_stop = known_stop
        self.suppress_pages = suppress_pages
        self.root = root
        self.chip_token = chip_token

    def _post(self, http, body):
        try:
            return http.post(PATH_BROWSE, body)
        except _Http403:
            self.stats.wall_hits += 1
            if self.wall_sleep > 0:
                log(f"[tab_{self.tab}] 403 duvarı — {self.wall_sleep} sn uyku")
                time.sleep(self.wall_sleep)
                return self._post(http, body)
            raise

    def walk(self, http, stop_flag=None, max_new=None):
        key = "tab_" + self.tab + ("_old" if self.root == "oldest" else "")
        if self.root == "oldest" and self.chip_token:
            d = self._post(http, {"continuation": self.chip_token})
        else:
            d = self._post(http, {"browseId": self.cid,
                                  "params": urllib.parse.unquote(
                                      TAB_PARAMS[self.tab])})
        items = parse_items(d)
        new = self.store.add(items, key, self.tab)
        self.stats.page(key)
        tok = grid_cont_token(d)
        known_pages = 0 if new else 1
        pages = 1
        while tok:
            if stop_flag is not None and stop_flag.is_set():
                break
            try:
                d = self._post(http, {"continuation": tok})
            except Exception:
                self.stats.err()
                time.sleep(1)
                continue
            items = parse_items(d)
            if not items:
                # bir kez tekrar dene (geçici delik)
                time.sleep(1)
                try:
                    d = self._post(http, {"continuation": tok})
                    items = parse_items(d)
                except Exception:
                    pass
                if not items:
                    break
            new = self.store.add(items, key, self.tab)
            self.stats.page(key)
            known_pages = 0 if new else known_pages + 1
            # Latest yürüyüşü pencere bölgesini bilinen-olarak geçer;
            # suppress_pages sonrasında bilinen = diğer uçla buluşma
            if (self.known_stop and pages > self.suppress_pages
                    and known_pages >= self.known_stop):
                log(f"[{key}] buluşma ({pages} sayfa) — erken dur")
                break
            if max_new and self.store.count() >= max_new:
                break
            tok = grid_cont_token(d)
            pages += 1
        return pages


# ------------------------------------------------------------------ depo / çıktı

class Store:
    """Küresel tekilleştirme + akış çıkışı."""

    def __init__(self, out_path, fmt, channel, cid):
        self.lock = threading.Lock()
        self.seen = set()
        self.n = 0
        self.out_path = out_path
        self.fmt = fmt
        self.channel = channel
        self.cid = cid
        self.rows = []
        self.fh = None
        if out_path and fmt == "jsonl":
            self.fh = open(out_path, "w", encoding="utf-8", buffering=1)

    def add(self, items, source, _ctx):
        """Yeni item sayısını döndürür (zaten-bilinen testi için)."""
        new = 0
        with self.lock:
            for vid, title, length in items:
                if vid in self.seen:
                    continue
                self.seen.add(vid)
                new += 1
                row = {"video_id": vid, "title": title,
                      "length_s": length,
                      "length": _fmt_len(length), "source": source,
                      "channel": self.channel, "channel_id": self.cid}
                self.rows.append(row)
                if self.fh:
                    self.fh.write(json.dumps(row, ensure_ascii=False) + "\n")
            self.n = len(self.seen)
        return new

    def count(self):
        with self.lock:
            return len(self.seen)

    def close(self):
        if self.fh:
            self.fh.close()

    def write(self):
        """json/csv/txt'yi yaz (jsonl akışla yazıldı)."""
        if not self.out_path:
            return
        if self.fmt == "jsonl":
            return
        with open(self.out_path, "w", encoding="utf-8") as f:
            if self.fmt == "json":
                f.write(json.dumps(self.rows, ensure_ascii=False, indent=1))
            elif self.fmt == "csv":
                buf = io.StringIO()
                w = csv.writer(buf, lineterminator="\n")
                w.writerow(FIELDS)
                for r in self.rows:
                    w.writerow([r.get(fl) for fl in FIELDS])
                f.write(buf.getvalue())
            else:  # txt
                for r in self.rows:
                    f.write(f"{r['video_id']}\t{r['length'] or '?':>8}\t"
                            f"{r['title']}\n")


def _fmt_len(s):
    if s is None:
        return None
    h, rem = divmod(s, 3600)
    m, sec = divmod(rem, 60)
    if h:
        return f"{h}:{m:02d}:{sec:02d}"
    return f"{m}:{sec:02d}"


# ------------------------------------------------------------------ ana

def main():
    ap = argparse.ArgumentParser(
        prog="youtube_channel_videos_fast.py",
        description="Bir YouTube kanalının TÜM videolarını çeker "
                    "(pencere ~20K hızlı katman + sınırsız sekme yürüyüşü).",
        epilog="Örnek: python3 youtube_channel_videos_fast.py @TED "
               "--out ted.jsonl --stats")
    ap.add_argument("channel",
                    help="kanal: @handle, URL, UC-id veya düz ad")
    ap.add_argument("--threads", type=int, default=16,
                    help="playlist pencere zincir sayısı (varsayılan 16)")
    ap.add_argument("--tabs", default=DEFAULT_TABS,
                    help="yürünecek sekmeler (varsayılan: videos,shorts,live;"
                         " 'none' = sekmeler kapalı; 'force,...' = pencere "
                         "kapsasa da zorla yürüt)")
    ap.add_argument("--no-tabs", action="store_true",
                    help="sekme yürüyüşünü kapat (sadece hızlı pencere)")
    ap.add_argument("--max", type=int, default=0,
                    help="toplam hedef video sayısı (0 = sınırsız)")
    ap.add_argument("--out", help="çıktı dosyası")
    ap.add_argument("--format", choices=["jsonl", "json", "csv", "txt"],
                    default="jsonl")
    ap.add_argument("--pace", type=float, default=0,
                    help="küresel istek/sn tavanı (0 = sınırsız)")
    ap.add_argument("--wall-sleep", dest="wall_sleep", type=int, default=60,
                    help="403 duvarında uyku sn (varsayılan 60; 0 = uyuma)")
    ap.add_argument("--window-probe", dest="window_probe", action="store_true",
                    help="sadece pencere sonunu ölç (çekmeden)")
    ap.add_argument("--stats", action="store_true",
                    help="istatistik raporu yazdır")
    args = ap.parse_args()
    if not args.channel:
        ap.error("kanal ver")
    tabs = [] if (args.no_tabs or args.tabs == "none") else \
        [t.strip() for t in args.tabs.split(",") if t.strip()]
    bad = [t for t in tabs if t not in TAB_PARAMS and t != "force"]
    if bad:
        ap.error(f"bilinmeyen sekme: {bad} (videos|shorts|live)")

    stats = Stats()
    pace = Pace(args.pace) if args.pace > 0 else None
    http0 = KeepAlive(stats, pace)

    # ---- kanal çözümle
    cid, title_hint = resolve_channel(args.channel, http0)
    if not cid:
        log(f"kanal bulunamadı: {args.channel!r}")
        sys.exit(3)
    info = channel_header(cid, http0)
    title = info.get("title") or title_hint or args.channel
    log(f"kanal: {title}  ({cid})")
    log(f"beyan edilen: {info.get('declared_videos') or '?'} video, "
        f"abone: {info.get('subscribers') or '?'}")

    store = Store(args.out, args.format, title, cid)
    stop_flag = threading.Event()

    # ---- A) playlist pencereleri (paralel zincirler)
    pl_workers = []
    pl_threads = []
    total_t0 = time.time()

    def run_window(plid, key):
        w = PlaylistWindow(plid, key, store, stats, pace,
                           args.wall_sleep, 0)
        http = KeepAlive(stats, pace)
        try:
            end = w.probe_end(http)
            log(f"[{key}] pencere sonu: {end} item")
            if args.window_probe:
                return
            # paralel bölge zincirleri (worker başına kendi bağlantısı)
            n = max(1, args.threads)
            zone = max(500, ((end + n - 1) // n + 99) // 100 * 100)

            def worker(s0, s1):
                h = KeepAlive(stats, pace)
                try:
                    w.walk(h, s0, s1, stop_flag)
                finally:
                    h.close()

            off = 0
            ths = []
            while off < end:
                s1 = min(off + zone, end)
                ths.append(threading.Thread(target=worker, args=(off, s1)))
                off = s1
            for t in ths:
                t.start()
            for t in ths:
                t.join()
        finally:
            http.close()

    pl_specs = [(pfx + cid[2:], key) for key, pfx in PLAYLIST_PREFIXES]
    if args.window_probe:
        run_window(pl_specs[0][0], pl_specs[0][1])
        log(json.dumps(stats.snapshot(), ensure_ascii=False))
        return

    for plid, key in pl_specs:
        t = threading.Thread(target=run_window, args=(plid, key))
        t.start()
        pl_threads.append(t)

    # pencere işleri bitince sekmeler
    for t in pl_threads:
        t.join()
    log(f"pencere katmanı bitti: {store.count()} tekil video, "
        f"{time.time()-total_t0:.1f} sn")

    # ---- B) sekme yürüyüşleri (derin katman)
    declared_n = _num_from_text(info.get("declared_videos") or "")
    skip_tabs = (not tabs) or (
        declared_n and store.count() >= declared_n * 0.98
        and "force" not in tabs and args.tabs == DEFAULT_TABS)
    if not tabs or skip_tabs:
        if tabs and skip_tabs:
            log("pencere beyan edilenin ~%98'ini kapsadı — sekmeler atlandı "
                "(zorla: --tabs force,videos,shorts,live)")
    elif not args.max or store.count() < args.max:
        # videos sekmesi İKİ UÇTAN (Latest + Oldest çipi), diğerleri tek uçlu
        tab_specs = []
        for tab in tabs:
            if tab == "force":
                continue
            tab_specs.append((tab, "latest"))
            if tab == "videos":
                tab_specs.append((tab, "oldest"))
        # pencere bölgesi = Latest yürüyüşünde bilinenlerin normal olduğu aralık
        win_pages = 0
        try:
            d = http0.post(PATH_BROWSE, {"browseId": cid, "params":
                            urllib.parse.unquote(TAB_PARAMS["videos"])})
            chips = chip_tokens(d)
        except Exception:
            chips = {}
        tab_ths = []
        for tab, root in tab_specs:
            kw = dict(known_stop=0 if (tab != "videos" and root == "latest")
                      else 4)
            if root == "latest":
                kw["suppress_pages"] = 700   # 20K pencere / 30 item payı
            tw = TabWalk(cid, tab, store, stats, pace, args.wall_sleep,
                         root=root,
                         chip_token=chips.get("Oldest") if root == "oldest"
                         else None, **kw)

            def run_tab(tw=tw):
                h = KeepAlive(stats, pace)
                try:
                    tw.walk(h, stop_flag, args.max or None)
                finally:
                    h.close()

            t = threading.Thread(target=run_tab)
            t.start()
            tab_ths.append(t)
        for t in tab_ths:
            t.join()

    # ---- rapor
    dt = time.time() - total_t0
    store.write()
    store.close()
    snap = stats.snapshot()
    if args.stats:
        log("\n===== İSTATİSTİK =====")
        log(f"tekil video     : {store.count():,}")
        log(f"kanal           : {title} ({cid})")
        log(f"beyan edilen    : {info.get('declared_videos') or '?'}")
        log(f"süre            : {dt:.1f} sn  "
            f"({store.count()/max(dt,0.001):,.0f} video/sn)")
        log(f"istek           : {snap['req_done']:,}")
        log(f"sayfalar        : {json.dumps(snap['pages'])}")
        if snap["holes"]:
            log("delikler        : " + "; ".join(
                f"{k}[{a},{b})" for k, a, b in snap["holes"]))
        log(f"hata            : {snap['errors']}  403: {snap['wall_hits']}")
        if args.out:
            log(f"çıktı           : {args.out} ({args.format})")
    if store.count() == 0:
        log("hiç video çekilemedi")
        sys.exit(3)


if __name__ == "__main__":
    main()
