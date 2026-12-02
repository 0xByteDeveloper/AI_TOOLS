#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_comments_fast.py — YouTube yorum çekici v1.1.0 "FAST"
Kalıcı (keep-alive) HTTPS bağlantısı + çok kanallı (multi-thread) mimari.
Kardeşi youtube_comments.py (v2.1, curl-tabanlı) ile AYNI çıktı biçimi,
ama 5-20 KAT daha hızlı. Tek dosya, sıfır bağımlılık (stdlib).

v1.1.0 yenilikleri — duvar-farkında zamanlama (SPEEDMODS.md speedmod_5 / mod_5):
  --wall-sleep SN : kalıcı 403 duvarında SN sn uyu, AYNI token'la devam
                    (token idempotent → aynı sayfa güvenli; checkpoint korur)
  --wall-tries N  : zincir başına en fazla N duvar uykusu (varsayılan 3)
  --pace İST/SN  : küresel istek hızı tavanı; sürdürülebilir ~50 ist/sn duvarı
                    tetiklediği için güvenli bölge ~30-35 ist/sn
                    (günlük IP bütçesi ~73K istek → 1M yorum ≈ 50K istek
                    TEK GÜN bütçesine sığar: --pace 32 → ~26 dk)

NEDEN HIZLI? (ölçümlü — bkz. YouTube_Video/BENCHMARK_yorumlar.md §5)
--------------------------------------------------------------------
youtube_comments.py her istek için YENİ curl süreci doğurur:
  TLS handshake + süreç doğumu ≈ 0,05-0,15 sn EK maliyet / istek.
Bu araç thread başına TEK HTTPS bağlantısı açar ve onu YENİDEN KULLANIR:
  gecikme 0,12-0,23 sn → 0,076 sn/istek düştü, hız 114 → 262 yorum/sn (tek zincir).
Ve zincirler PARALEL akar (IP başına ölçülen eşzamanlılık duvarı yok):
  1 thread   ≈   262 yorum/sn  (tek zincir, benzersiz)
  8 thread   ≈ 1.931 yorum/sn  (0 hata / 0 429, gecikme değişmedi)
  24 thread  ≈ 5.434 yorum/sn  (0 hata / 0 429)
  48 thread  ≈ 6.055 yorum/sn  (2 CPU çekirdeğinde GIL'e dayanıyor)

ZİNCİR MODELİ (önemli)
----------------------
Bir videonun üst yorum sayfaları DOĞAL OLARAK SERİDİR: sayfa N+1'in token'ı
sayfa N'in içinden çıkar. Bu yüzden TEK videoda "benzersiz" üst yorum hızı
tek zincirle sınırlıdır (~262/sn). Paralelliği şöyle açarız:
  (a) birden çok video — her video bağımsız zincir → doğrusal ölçeklenir
  (b) newest + top — aynı videoda 2 bağımsız kök zincir
  (c) YANIT zincirleri — her üst yorumun yanıtları AYRI bağımsız zincirdir
      (~10 yanıt/istek): --replies ile sınırsız paralelleşir
  (d) aynı zinciri çok kez çekmek (duplicate) — token'lar idempotent olduğu
      için güvenlidir; 48 eşzamanlı akışta bile 0 hata / 0 429 ölçtük
      (analiz/istatistik için değil veri çekmek için kullanmayın).

KULLANIM
--------
    # klasik: tek video, tek zincir (262/sn), 100K üst yorum
    python3 youtube_comments_fast.py jNQXAC9IVRw --max 100000 \\
        --checkpoint c.jsonl --stats

    # BÜYÜK ÇEKİM: 15 video × paylaşımlı 1M hedef, 16 thread (~4-5 dk!)
    python3 youtube_comments_fast.py VIDEO1 VIDEO2 ... --max 1000000 \\
        --threads 16 --checkpoint c.jsonl --stats

    # tek video + yanıtlar (yanıt zincirleri paralel akar)
    python3 youtube_comments_fast.py VIDEO --max 50000 --replies 20 \\
        --threads 12 --checkpoint c.jsonl

    # timeout yedi? aynı komut + --resume: kaydedilmiş token'dan devam
    ... --resume

ÇIKTILAR: youtube_comments.py ile aynı alanlar (id, text, published, author,
author_channel_id, likes, replies, ...); yanıtlarda ek "parent" alanı.
Çok videolu çekimde her satıra "video" alanı eklenir.

NOTLAR
------
- --proxy HENÜZ YOK (v1.0): proxy gerekiyorsa youtube_comments.py kullanın.
- 429 / boş sayfa: üstel geri çekilme + aynı token'ı tekrar (idempotent, güvenli).
- Checkpoint: satırlar anında JSONL'ye yazılır, durum atomik kaydedilir;
  --resume kayıtlı token'dan kaldığı yerden sürer.

Çıkış kodları: 0 başarı · 2 argüman hatası · 3 hiçbir video çekilemedi
"""

import argparse
import csv
import gzip
import http.client
import json
import os
import queue
import re
import ssl
import sys
import threading
import time

VERSION = "1.2.0"

WEB_CLIENT = {"clientName": "WEB", "clientVersion": "2.20260708.00.00"}
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")
HOST = "www.youtube.com"
PATH = "/youtubei/v1/next?prettyPrint=false"
SSL_CTX = ssl.create_default_context()

SORT_ALIASES = {
    "top": ("top", ("top", "en popüler", "en populer", "popüler", "populer",
                    "best", "en iyi")),
    "newest": ("newest", ("newest", "son", "yeni", "son yorumlar",
                          "newest first", "en yeni")),
}

# ---------------------------------------------------------------- http

class Pace:
    """Küresel istek hız sınırlayıcı: saniyede en fazla R istek (0 = sınırsız).

    Ölçüm (BENCHMARK §6): sürdürülebilir ağır tempo (~54 ist/sn × 10 dk) next
    uç noktasında HTTP 403 duvarını tetikliyor. --pace 32 gibi bir tavan,
    günlük ~73K istek bütçesini duvara takılmadan harcatır.
    """

    __slots__ = ("rate", "lock", "next_t")

    def __init__(self, rate):
        self.rate = float(rate) if rate else 0.0
        self.lock = threading.Lock()
        self.next_t = time.time()

    def acquire(self):
        if not self.rate:
            return
        while True:
            with self.lock:
                now = time.time()
                if now >= self.next_t:
                    self.next_t = now + 1.0 / self.rate
                    return
                w = self.next_t - now
            time.sleep(min(w, 0.25))


class KeepAlive:
    """Thread başına tek HTTPS bağlantısı; koparsa yeniden kurar."""

    __slots__ = ("conn", "reconnects", "stats", "pace")

    def __init__(self, stats=None, pace=None):
        self.conn = None
        self.reconnects = 0
        self.stats = stats
        self.pace = pace

    def _connect(self):
        self.conn = http.client.HTTPSConnection(HOST, timeout=25, context=SSL_CTX)
        self.reconnects += 1
        if self.stats is not None:
            with self.stats.lock:
                self.stats.reconnects += 1

    def close(self):
        if self.conn is not None:
            try:
                self.conn.close()
            except Exception:
                pass
            self.conn = None

    def post(self, body, retries=3):
        last = None
        for attempt in range(retries + 1):
            if self.pace is not None:
                self.pace.acquire()
            if self.conn is None:
                self._connect()
            t0 = time.time()
            try:
                self.conn.request("POST", PATH, body=json.dumps(body), headers={
                    "Content-Type": "application/json",
                    "User-Agent": UA,
                    "Accept-Encoding": "gzip",
                })
                r = self.conn.getresponse()
                raw = r.read()
                code = r.status
                if self.stats is not None:
                    with self.stats.lock:
                        self.stats.lat_sum += time.time() - t0
                        self.stats.lat_n += 1
                if code == 429:
                    raise _Http429()
                if code != 200:
                    raise OSError(f"HTTP {code}")
                if r.getheader("Content-Encoding") == "gzip":
                    raw = gzip.decompress(raw)
                if not raw:
                    raise OSError("boş yanıt gövdesi")
                return json.loads(raw)
            except _Http429 as e:
                last = e
                self.close()
                if self.stats is not None:
                    with self.stats.lock:
                        self.stats.throttled += 1
                if attempt >= retries:
                    raise
                time.sleep(min(1.5 * (2 ** attempt), 30))
            except (OSError, http.client.HTTPException, json.JSONDecodeError) as e:
                last = e
                self.close()
                if self.stats is not None:
                    with self.stats.lock:
                        self.stats.errors += 1
                if attempt >= retries:
                    raise
                time.sleep(min(1.0 * (2 ** attempt), 20))
        raise last


class _Http429(Exception):
    pass

# ---------------------------------------------------------------- çözümleme
# (youtube_comments.py ile aynı mantık — kanıtlanmış)

def num_from_text(t):
    if t is None:
        return None
    m = re.search(r"([\d.,]+)\s*([KMB]|Mn|Bn|bin)?", str(t))
    if not m:
        return None
    num, suf = m.group(1), (m.group(2) or "").lower()
    parts = re.split(r"[.,]", num)
    if suf in ("k", "m", "mn", "b", "bn", "bin") and len(parts) > 1 and len(parts[-1]) == 1:
        val = float("".join(parts[:-1]) + "." + parts[-1])
    else:
        val = int("".join(parts))
    if suf in ("k", "bin"):
        val *= 1_000
    elif suf in ("m", "mn"):
        val *= 1_000_000
    elif suf in ("b", "bn"):
        val *= 1_000_000_000
    return int(val)


def entity_store(d):
    store = {}
    for m in d.get("frameworkUpdates", {}).get("entityBatchUpdate", {}).get("mutations", []):
        p = m.get("payload", {})
        if "commentEntityPayload" in p and p["commentEntityPayload"].get("key"):
            store[p["commentEntityPayload"]["key"]] = p["commentEntityPayload"]
    return store


def comment_from_payload(p, video=None, parent=None):
    if not p:
        return None
    props, author, toolbar = p.get("properties", {}), p.get("author", {}), p.get("toolbar", {})
    c = {
        "id": props.get("commentId"),
        "text": props.get("content", {}).get("content"),
        "published": props.get("publishedTime"),
        "author": author.get("displayName"),
        "author_channel_id": author.get("channelId"),
        "author_avatar": author.get("avatarThumbnailUrl"),
        "verified": bool(author.get("isVerified")),
        "is_creator": bool(author.get("isCreator")),
        "likes": (toolbar.get("likeCountNotliked") or toolbar.get("likeCountLiked") or "0").strip() or "0",
        "replies": toolbar.get("replyCount"),
    }
    if video:
        c["video"] = video
    if parent:
        c["parent"] = parent
    return c


def parse_page(d):
    """Bir continuation yanıtını çözümler.
    Döner: (comments, next_token, reply_jobs)
      comments    — bu sayfanın yorum sözlükleri (üst veya yanıt)
      next_token  — aynı zincirin sonraki sayfası (yoksa None)
      reply_jobs  — [(parent_id, token)] bu sayfadaki üst yorumların
                    YANIT zinciri kök token'ları
    """
    comments, next_token, reply_jobs = [], None, []
    for ep in d.get("onResponseReceivedEndpoints", []):
        for cmd_name in ("reloadContinuationItemsCommand",
                         "appendContinuationItemsCommand",
                         "appendContinuationItemsAction"):
            cmd = ep.get(cmd_name)
            if not cmd:
                continue
            for it in cmd.get("continuationItems", []):
                if "commentThreadRenderer" in it:
                    tr = it["commentThreadRenderer"]
                    vm = tr.get("commentViewModel", {}).get("commentViewModel", {})
                    key = vm.get("commentKey") or vm.get("sharedKey")
                    comments.append(("key", key))
                    rep = tr.get("replies", {}).get("commentRepliesRenderer", {})
                    for cit in rep.get("contents", []):
                        tok = (cit.get("continuationItemRenderer", {})
                               .get("continuationEndpoint", {})
                               .get("continuationCommand", {}).get("token"))
                        if tok and key:
                            reply_jobs.append((key, tok))
                elif "commentViewModel" in it:
                    vm = it["commentViewModel"]
                    comments.append(("key", vm.get("commentKey") or vm.get("sharedKey")))
                elif "continuationItemRenderer" in it:
                    cir = it["continuationItemRenderer"]
                    tok = (cir.get("continuationEndpoint", {})
                           .get("continuationCommand", {}).get("token"))
                    if not tok:  # "Show more replies" butonu içinde taşınır
                        tok = (cir.get("button", {}).get("buttonRenderer", {})
                               .get("command", {}).get("continuationCommand", {}).get("token"))
                    if tok:
                        next_token = tok
    return comments, next_token, reply_jobs

# ---------------------------------------------------------------- durum

class Stats:
    def __init__(self):
        self.lock = threading.Lock()
        self.started = time.time()
        self.lat_sum = 0.0
        self.lat_n = 0
        self.errors = 0
        self.throttled = 0
        self.reconnects = 0
        self.total = 0            # yazılan yorum (üst + yanıt)
        self.toplevel = 0
        self.replies = 0
        self.pages = 0
        self.empty_pages = 0
        self.wall_sleeps = 0       # 403 duvarı uykuları (--wall-sleep)

    def lat_avg(self):
        return self.lat_sum / self.lat_n if self.lat_n else None


class Store:
    """Yazıcı kuyruğu + küresel ID dedup + durum dosyası.

    --checkpoint F: yorumlar her zaman F'ye JSONL olarak eklenir (varsa
    --out ayrıca istenen biçimde ikinci dosyaya yazılır).
    """

    def __init__(self, out_path, fmt, ckpt, state, stats, want_video,
                 author=None):
        self.q = queue.Queue(maxsize=20000)
        self.known = set()
        self.known_lock = threading.Lock()
        self.out_path, self.fmt = out_path, fmt
        self.ckpt = ckpt
        self.state = state          # dict: video -> sort -> {token, count}
        self.state_lock = threading.Lock()
        self.state_path = ckpt + ".state" if ckpt else None
        self.stats = stats
        self.stop = threading.Event()
        self.want_video = want_video
        self.author = author          # --author: UC-id (tam) veya isim (alt dizi)
        self._fh = None      # --out (biçim: jsonl|json|csv|txt)
        self._csv = None
        self._ckpt_fh = None  # --checkpoint (her zaman jsonl, append)

    # ---- dedup + kuyruğa it (zincir/yanıt işçileri çağırır)
    def emit(self, comments):
        """Yorum sözlüklerini (halihazırda çözümlenmiş) dedup'la kuyruğa iter.
        --author varsa yalnız o yazarın yorumları (v1.2.0: kullanıcının
        kanaldaki yorumları için pratik yol — API ucunun yerini tutar)."""
        for c in comments:
            if self.author:
                a = self.author
                cid = c.get("author_channel_id") or ""
                name = c.get("author") or ""
                if a.startswith("UC"):
                    if cid != a:
                        continue
                elif a.lower() not in name.lower():
                    continue
            cid = c.get("id")
            if not cid:
                continue
            with self.known_lock:
                if cid in self.known:
                    continue
                self.known.add(cid)
            self.q.put(c)
            with self.stats.lock:
                self.stats.total += 1
                if c.get("parent"):
                    self.stats.replies += 1
                else:
                    self.stats.toplevel += 1

    def save_state_token(self, video, sortkey, token, count):
        with self.state_lock:
            self.state.setdefault(video, {})[sortkey] = {"token": token, "count": count}
        self._flush_state()

    def _flush_state(self):
        if not self.state_path:
            return
        tmp = self.state_path + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(self.state, f, ensure_ascii=False)
        os.replace(tmp, self.state_path)

    # ---- yazıcı thread
    def writer(self):
        ckpt_same_out = self.ckpt and self.ckpt == self.out_path and self.fmt == "jsonl"
        if self.ckpt and not ckpt_same_out:
            self._ckpt_fh = open(self.ckpt, "a", encoding="utf-8")
        if self.out_path:
            append = self.fmt == "jsonl" and self.ckpt == self.out_path
            if self.fmt == "csv":
                self._fh = open(self.out_path, "a" if append else "w", encoding="utf-8", newline="")
                self._csv = csv.DictWriter(
                    self._fh, fieldnames=["id", "text", "published", "author",
                                          "author_channel_id", "likes", "replies",
                                          "verified", "is_creator"]
                    + (["video"] if self.want_video else []) + ["parent"])
                if not append:
                    self._csv.writeheader()
            elif self.fmt == "json":
                self._fh = open(self.out_path, "w", encoding="utf-8")
            else:
                self._fh = open(self.out_path, "a" if append else "w", encoding="utf-8")
            if self.fmt == "json":
                self._fh.write("[")
        n = 0
        while True:
            try:
                c = self.q.get(timeout=0.5)
            except queue.Empty:
                if self.stop.is_set():
                    break
                continue
            if c is None:
                break
            if self._ckpt_fh is not None:
                self._ckpt_fh.write(json.dumps(c, ensure_ascii=False) + "\n")
            if self._fh is not None and self._ckpt_fh is not self._fh:
                if self.fmt == "csv":
                    row = dict(c)
                    row["verified"] = int(bool(row.get("verified")))
                    row["is_creator"] = int(bool(row.get("is_creator")))
                    row["likes"] = row.get("likes") or "0"
                    self._csv.writerow({k: row.get(k, "") for k in self._csv.fieldnames})
                elif self.fmt == "json":
                    self._fh.write((",\n" if n else "\n") + json.dumps(c, ensure_ascii=False))
                elif self.fmt == "jsonl":
                    self._fh.write(json.dumps(c, ensure_ascii=False) + "\n")
                elif self.fmt == "txt":
                    who = c.get("author") or "?"
                    self._fh.write(f"{who}: {c.get('text','')}\n")
            n += 1
            if n % 2000 == 0:
                if self._fh is not None:
                    self._fh.flush()
                if self._ckpt_fh is not None:
                    self._ckpt_fh.flush()
        if self._fh is not None:
            if self.fmt == "json":
                self._fh.write("\n]\n")
            self._fh.flush()
            self._fh.close()
        if self._ckpt_fh is not None:
            self._ckpt_fh.flush()
            self._ckpt_fh.close()

    # ---- checkpoint yükle
    @staticmethod
    def load_checkpoint(ckpt, resume):
        """Checkpoint'ten: bilinen ID'ler, durum (token'lar)."""
        known, state = set(), {}
        if ckpt and os.path.exists(ckpt) and resume:
            with open(ckpt, "r", encoding="utf-8") as f:
                for line in f:
                    line = line.strip()
                    if not line:
                        continue
                    try:
                        c = json.loads(line)
                    except json.JSONDecodeError:
                        continue  # yarım son satır
                    if c.get("id"):
                        known.add(c["id"])
        sp = (ckpt + ".state") if ckpt else None
        if resume and sp and os.path.exists(sp):
            try:
                state = json.load(open(sp, encoding="utf-8"))
            except (json.JSONDecodeError, OSError):
                state = {}
        return known, state

# ---------------------------------------------------------------- işçiler

def get_sort_token(cli, video_id, sort, ctx):
    """Video seviyesi çağrı: künye + sıralama token'ları."""
    d = cli.post({"context": {"client": ctx}, "videoId": video_id})
    panel = None
    for p in d.get("engagementPanels", []):
        r = p.get("engagementPanelSectionListRenderer", {})
        menu = (r.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
                .get("menu", {}).get("sortFilterSubMenuRenderer", {}).get("subMenuItems", []))
        if menu:
            panel = r
            break
    if panel is None:
        return None, None, None
    runs = (panel.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
            .get("contextualInfo", {}).get("runs", []))
    count_text = runs[0].get("text") if runs else None
    total = num_from_text(count_text)
    want, aliases = SORT_ALIASES.get(sort, SORT_ALIASES["top"])
    chosen = None
    for i, it in enumerate(menu):
        t = (it.get("title") or "").lower()
        if any(a in t for a in aliases) or (want == "top" and i == 0) \
                or (want == "newest" and i == 1):
            chosen = it
            break
    if chosen is None:
        chosen = menu[0]
    token = chosen["serviceEndpoint"]["continuationCommand"]["token"]
    return token, total, count_text


class ChainWorker(threading.Thread):
    """Bir video × bir sıralama = bir üst yorum zinciri."""

    def __init__(self, video, sort, store, stats, args, ctx, reply_q, pace=None):
        super().__init__(daemon=True, name=f"chain:{video[:6]}:{sort}")
        self.video, self.sort = video, sort
        self.store, self.stats, self.args, self.ctx, self.reply_q = store, stats, args, ctx, reply_q
        self.cli = KeepAlive(stats, pace)
        self.dead = None

    def run(self):
        try:
            self._run()
        except Exception as e:  # video başına izolasyon
            self.dead = str(e)
            sys.stderr.write(f"[{self.name}] zincir durdu: {e}\n")

    def _run(self):
        delay = self.args.delay
        st = self.store.state.get(self.video, {}).get(self.sort, {})
        token = st.get("token")
        pulled = st.get("count", 0)
        if token is None:
            token, total, _ = get_sort_token(self.cli, self.video, self.sort, self.ctx)
            if token is None:
                sys.stderr.write(f"[{self.name}] yorum paneli yok (kapalı?)\n")
                return
        maxper = self.args.max
        empty = 0
        wall_n = 0
        wall_sleep = getattr(self.args, "wall_sleep", 0) or 0
        wall_tries = getattr(self.args, "wall_tries", 3) or 3
        while token and not self.store.stop.is_set():
            if self.stats.total >= maxper:
                break
            try:
                d = self.cli.post({"context": {"client": self.ctx},
                                   "continuation": token},
                                  retries=self.args.retries)
            except Exception as e:
                # token bayat olabilir (resume): taze baştan dene
                if pulled == 0:
                    token, _, _ = get_sort_token(self.cli, self.video, self.sort, self.ctx)
                    if token is None:
                        return
                    continue
                # 403 DUVARI: token idempotent → uyu ve AYNI sayfayı yeniden dene
                if wall_sleep > 0 and wall_n < wall_tries:
                    wall_n += 1
                    with self.stats.lock:
                        self.stats.wall_sleeps += 1
                    sys.stderr.write(
                        f"[{self.name}] 403 duvarı ({e}) — {wall_sleep:.0f} sn uyu "
                        f"({wall_n}/{wall_tries}), aynı token'la devam\n")
                    time.sleep(wall_sleep)
                    continue
                raise
            items, token2, reply_jobs = parse_page(d)
            if not items and not token2:
                empty += 1
                # yumuşak kısıt (boş sayfa): token idempotent — bekleyip AYNI
                # token'ı tekrar çağırmak güvenli; zinciri asla atlamaz.
                if empty >= 8:
                    sys.stderr.write(f"[{self.name}] {empty} boş sayfa — bırakılıyor\n")
                    break
                time.sleep(min(2.0 * empty, 10.0))
                continue
            empty = 0
            store = entity_store(d)
            comments = []
            for kind, key in items:
                c = comment_from_payload(store.get(key), video=self.video)
                if c:
                    comments.append(c)
            self.store.emit(comments)
            if self.args.replies > 0 and reply_jobs:
                for parent_key, tok in reply_jobs:
                    if self.store.stop.is_set():
                        break
                    self.reply_q.put((self.video, parent_key, tok,
                                      comment_from_payload(store.get(parent_key),
                                                           video=self.video)))
            pulled += len(items)
            with self.stats.lock:
                self.stats.pages += 1
                if not items and token2:
                    self.stats.empty_pages += 1
            token = token2
            # durumu her sayfada değil, 4 sayfada bir kaydet (io maliyeti düşsün)
            if self.stats.pages % 4 == 0:
                self.store.save_state_token(self.video, self.sort, token, pulled)
            if delay:
                time.sleep(delay)
        self.store.save_state_token(self.video, self.sort, token, pulled)


class ReplyWorker(threading.Thread):
    """Yanıt zincirlerini paralel çeker (her üst yorum bağımsız zincir)."""

    def __init__(self, store, stats, args, ctx, reply_q, name, pace=None):
        super().__init__(daemon=True, name=name)
        self.store, self.stats, self.args, self.ctx, self.reply_q = store, stats, args, ctx, reply_q
        self.cli = KeepAlive(stats, pace)

    def run(self):
        while not self.store.stop.is_set() and not self.store.all_stop.is_set():
            try:
                video, parent_key, tok, parent_c = self.reply_q.get(timeout=0.5)
            except queue.Empty:
                if self.store.chains_done.is_set():
                    break
                continue
            got = 0
            empty = 0
            while tok and got < self.args.replies and not self.store.stop.is_set():
                if self.stats.total >= self.args.max:
                    self.store.stop.set()
                    break
                try:
                    d = self.cli.post({"context": {"client": self.ctx},
                                       "continuation": tok},
                                      retries=self.args.retries)
                except Exception:
                    break
                items, tok2, _ = parse_page(d)
                if not items:
                    empty += 1
                    if empty >= 2:
                        break
                    time.sleep(1.0)
                    continue
                empty = 0
                store = entity_store(d)
                comments = [comment_from_payload(store.get(k), video=video,
                                                  parent=parent_c.get("id") if parent_c else parent_key)
                            for kind, k in items]
                comments = [c for c in comments if c]
                self.store.emit(comments)
                got += len(comments)
                tok = tok2
            self.reply_q.task_done()

# ---------------------------------------------------------------- ana

def main():
    ap = argparse.ArgumentParser(
        description="YouTube yorum çekici FAST (keep-alive + çok thread): "
                    "aynı çıktı, 5-20 kat hız.",
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("videos", nargs="+",
                    help="video URL'leri veya 11 karakterli ID'ler (birden çok = paralel zincirler)")
    ap.add_argument("--max", type=int, default=100000,
                    help="toplam hedef yorum sayısı (varsayılan 100000; videolar "
                         "arası paylaştırılır, hedefe ulaşınca durur)")
    ap.add_argument("--threads", type=int, default=8,
                    help="toplam iş parçacığı sayısı (varsayılan 8; zincirler "
                         "önce, kalanlar yanıt işçisi olur)")
    ap.add_argument("--sort", default="newest",
                    help="newest (varsayılan) | top | both (both = videoda 2 bağımsız zincir)")
    ap.add_argument("--author", default=None,
                    help="yalnız bu yazarın yorumları: UC... kanal id (tam "
                         "eşleşme) veya isim parçası (küçük harf duyarısız) — "
                         "'kullanıcının kanaldaki tüm yorumları' sorgusu")
    ap.add_argument("--replies", type=int, default=0,
                    help="her üst yorumun en fazla N yanıtını da çek (yanıt "
                         "zincirleri paralel akar)")
    ap.add_argument("--delay", type=float, default=0.0,
                    help="istekler arası bekleme saniyesi (varsayılan 0)")
    ap.add_argument("--retries", type=int, default=3,
                    help="429/hata yeniden deneme (varsayılan 3)")
    ap.add_argument("--wall-sleep", type=float, default=0.0, metavar="SANİYE",
                    help="kalıcı 403 (duvar) durumunda SN sn uyu ve AYNI token'la "
                         "devam et (token idempotent → güvenli; ölçülen soğuma "
                         "~20 dk → öneri --wall-sleep 1200; 0 = kapalı)")
    ap.add_argument("--wall-tries", type=int, default=3,
                    help="zincir başına en fazla duvar uykusu sayısı (varsayılan 3)")
    ap.add_argument("--pace", type=float, default=0.0, metavar="İST/SN",
                    help="küresel istek/sn tavanı (0 = sınırsız). Duvar tetiği "
                         "sürdürülebilir ~50 ist/sn: güvenli bölge ~30-35 "
                         "(örn. --pace 32 → ~640 yorum/sn, duvarsız)")
    ap.add_argument("--lang", help="arayüz dili (örn. tr)")
    ap.add_argument("--checkpoint", help="yorumları bu JSONL dosyasına akıt + durum kaydet")
    ap.add_argument("--resume", action="store_true",
                    help="--checkpoint'teki çekime devam et (token'dan sürer)")
    ap.add_argument("--out", help="çıkış dosyası (yoksa yalnız --checkpoint'a yazılır)")
    ap.add_argument("--format", choices=["jsonl", "json", "csv", "txt"], default="jsonl")
    ap.add_argument("--stats", action="store_true", help="istatistikleri yazdır")
    ap.add_argument("--json-meta", help="meta + istatistikleri bu JSON dosyasına yaz")
    ap.add_argument("--version", action="version", version=f"%(prog)s {VERSION}")
    args = ap.parse_args()

    if getattr(args, "proxy", None):
        ap.error("--proxy henüz yok: proxy için youtube_comments.py kullanın")

    videos = []
    for v in args.videos:
        m = re.search(r"(?:v=|youtu\.be/|shorts/)([A-Za-z0-9_-]{11})", v) or \
            re.match(r"^[A-Za-z0-9_-]{11}$", v.strip())
        if not m:
            ap.error(f"video okunamadı: {v}")
        videos.append(m.group(1) if m.lastindex else v.strip())
    videos = list(dict.fromkeys(videos))[:32]  # en fazla 32 zincir grubu

    ctx = dict(WEB_CLIENT)
    if args.lang:
        ctx["hl"] = args.lang
        ctx["gl"] = "US"

    ckpt = args.checkpoint
    if not ckpt and args.out and args.format == "jsonl":
        ckpt = args.out  # --out jsonl = aynı zamanda checkpoint
    if not ckpt and not args.out:
        sys.stderr.write("UYARI: --checkpoint veya --out verilmedi; "
                         "veri hiçbir yere yazılmayacak (yalnızca hız testi).\n")

    stats = Stats()
    store = Store(args.out, args.format, ckpt, {}, stats, want_video=len(videos) > 1,
                  author=args.author)
    store.chains_done = threading.Event()
    store.all_stop = threading.Event()

    known, state = Store.load_checkpoint(ckpt, args.resume)
    store.known |= known
    store.state = state if args.resume else {}

    # --- zincir işçileri
    sorts = ["newest", "top"] if args.sort == "both" else [args.sort]
    if args.sort not in ("newest", "top", "both"):
        ap.error("--sort: newest | top | both")
    pace = Pace(args.pace)
    reply_q = queue.Queue()
    chains = []
    for v in videos:
        for s in sorts:
            chains.append(ChainWorker(v, s, store, stats, args, ctx, reply_q, pace))
    nchains = len(chains)
    nreply = max(0, args.threads - nchains) if args.replies > 0 else 0
    if args.replies > 0 and nreply == 0:
        nreply = 1
    # ---- ölçek güvenliği: akış sayısı sınırsız denecek kadar aptal olmayalım
    nreply = min(nreply, 32)

    t0 = time.time()
    # yazıcı
    wt = threading.Thread(target=store.writer, daemon=True, name="writer")
    wt.start()
    # zincirler
    for c in chains:
        c.start()
    # yanıt işçileri
    rws = [ReplyWorker(store, stats, args, ctx, reply_q, f"reply:{i}", pace)
           for i in range(nreply)]
    for r in rws:
        r.start()

    # ana izleyici: hedefe ulaşınca durdur
    try:
        while True:
            if stats.total >= args.max:
                store.stop.set()
                break
            if not any(c.is_alive() for c in chains):
                store.chains_done.set()
                if args.replies == 0:
                    break
                if reply_q.empty() and not any(r.is_alive() for r in rws):
                    break
            time.sleep(0.25)
    except KeyboardInterrupt:
        store.stop.set()
        sys.stderr.write("\nkesildi — checkpoint kaydedildi, --resume ile devam edin\n")

    for c in chains:
        c.join(timeout=2.0)
    if args.replies > 0:
        store.chains_done.set()
        deadline = time.time() + 30
        while time.time() < deadline and not reply_q.empty():
            time.sleep(0.2)
        store.all_stop.set()
        for r in rws:
            r.join(timeout=2.0)
    store.stop.set()
    store.q.put(None)
    wt.join(timeout=5.0)
    elapsed = time.time() - t0

    dead = [c.name for c in chains if c.dead]
    meta = {
        "tool": "youtube_comments_fast.py", "version": VERSION,
        "videos": videos, "threads": nchains + nreply, "chains": nchains,
        "reply_workers": nreply, "max": args.max, "sort": args.sort,
        "replies": args.replies,
        "stats": {
            "total": stats.total, "toplevel": stats.toplevel,
            "replies_fetched": stats.replies,
            "pages": stats.pages, "empty_pages": stats.empty_pages,
            "avg_latency": round(stats.lat_avg(), 4) if stats.lat_n else None,
            "requests": stats.lat_n, "errors": stats.errors,
            "throttled": stats.throttled, "reconnects": stats.reconnects,
            "wall_sleeps": stats.wall_sleeps, "pace": args.pace,
            "wall_sleep": args.wall_sleep,
            "elapsed": round(elapsed, 2),
            "comments_per_sec": round(stats.total / elapsed, 1) if elapsed else None,
            "unique_ids": len(store.known),
            "dead_chains": dead,
        },
    }
    if args.json_meta:
        with open(args.json_meta, "w", encoding="utf-8") as f:
            json.dump(meta, f, ensure_ascii=False, indent=1)
    if args.stats:
        s = meta["stats"]
        print(f"\n== FAST İSTATİSTİK ==", file=sys.stderr)
        print(f"yorum        : {s['total']:,} (üst {s['toplevel']:,} + yanıt {s['replies_fetched']:,})"
              f"  hedef {args.max:,}", file=sys.stderr)
        print(f"istek        : {s['requests']:,} sayfa | ort. gecikme {s['avg_latency']} sn/istek",
              file=sys.stderr)
        print(f"süre         : {s['elapsed']} sn  ({s['comments_per_sec']} yorum/sn)",
              file=sys.stderr)
        print(f"hata/429     : {s['errors']} hata, {s['throttled']} throttle, "
              f"{s['reconnects']} yeniden bağlantı, {s['empty_pages']} boş sayfa",
              file=sys.stderr)
        if s.get("wall_sleeps"):
            print(f"duvar uykusu : {s['wall_sleeps']} (403 soğuma atlatıldı)",
                  file=sys.stderr)
        print(f"benzersiz ID : {s['unique_ids']:,} | ölü zincir: {dead or 'yok'}", file=sys.stderr)
    if stats.total == 0:
        sys.exit(3)


if __name__ == "__main__":
    main()
