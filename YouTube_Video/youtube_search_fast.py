#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_search_fast.py — YouTube arama çekici v1.0.0 "FAST"
Kardeşi youtube_search.py (curl-tabanlı, seri) ile AYNI çıktı biçimi, ama çok
daha hızlı ve çok daha ÇOK sonuç toplar. Çözümleyiciyi (protobuf filtreler +
yanıt ayrıştırma) youtube_search.py'den ithal eder; tek ek dosya, sıfır
bağımlılık (stdlib).

NEDEN HIZLI / NEDEN ÇOK? (SPEEDMODS.md — yorum araçlarından taşınan teknikler)
----------------------------------------------------------------------------
1. KEEP-ALIVE (speedmod_2 analog): youtube_search.py her istekte YENİ curl
   süreci + TLS handshake doğurur. Bu araç thread başına TEK HTTPS bağlantısı
   açar ve yeniden kullanır. ÖLÇÜLEN GERÇEK: keep-alive aramada gecikmeyi
   DÜŞÜRMÜYOR (~0,5-0,66 sn/istek — yorumlardaki 0,12→0,076 düşüşü YOK;
   arama darboğazı sunucu tarafında). Değeri: eşzamanlı 64 bağlantıyı
   verimli taşımak (bağlantı patlaması yok).
2. ÇOK ZİNCİR PARALELLİĞİ (speedmod_3 analogu — ASIL HIZ KAYNAĞI): aramada her
   (sorgu × filtre kombinasyonu) KENDİ BAĞIMSIZ ZİNCİRİDİR — "arama penceresi"
   (~34-38 sayfa, ~610-650 tekil) filtre başına yeniden açılır:
     - birden çok SORGU (positional, istediğin kadar) → doğrusal ölçek
     - --expand single|pairs → filtre pencere genişletmesi OTOMATİK:
         single: temel + type×4 + date×5 + duration×3 + sort×3 + features×11 (27 pencere)
         pairs : single + tüm 2'li çaprazlar (110 pencere)
     - --windows "type=video,date=year" ... → elle istediğin kombinasyon
       (3'lü+ çaprazlar da çalışır: type=video,date=year,duration=long ...)
3. DUVAR-FARKINDA ZAMANLAMA (speedmod_5 analog): --pace N (küresel istek/sn
   tavanı) + --wall-sleep S (kalıcı 403'te uyu ve AYNI istekle devam).

ÖLÇÜLMÜŞ (2026-12-02, tek IP, 2 çekirdek — TEST_RESULTS.md §15)
---------------------------------------------------------------
- Tek zincir: ~0,65 sn/istek, 25-26 tekil/sn (curl kardeşiyle aynı — bkz. 1)
- Paralel: 16 thread 114 · 32 thread 210 · 64 thread 247 tekil/sn
  (kutu tavanı ~50 istek/sn: 2 çekirdek + GIL/JSON; sunucu gecikmesi
  1→64 thread'de SABİT — eşzamanlılık cezası yok)
- Pencere genişletme: tek sorgu 613 tekil (1 pencere) → 4.522 (27 pencere)
  → 10.072 (110 pencere) · 5 sorgu × 110 pencere = 40.462 tekil / 3,3 dk
- Duvar YOK: günlük ~25K arama isteği, 50,8 istek/sn sürekli tempo:
  0 hata / 0 429 / 0 403 (yorumlardaki 403 duvarı burada tetiklenmedi)
- YouTube "10,9M sonuç" gösterir; WEB penceresi ~600-650 tekil — pencere
  sayısını filtre combinasyonlarıyla çoğaltmak TEK yol (bkz. --expand)

KULLANIM
--------
    # klasik hızlı: tek sorgu, tek pencere (temel) ~0,6sn/istek → ölç
    python3 youtube_search_fast.py "python tutorial" --stats

    # PENCERE GENİŞLETME: tek sorguyu 27 pencereye aç (~27 kat derinlik)
    python3 youtube_search_fast.py "python tutorial" --expand single \\
        --threads 12 --out sonuc.jsonl --format jsonl --stats

    # 110 pencere + çok sorgu: binlerce tekil sonuç
    python3 youtube_search_fast.py "müzik" "yemek tarifi" "python dersleri" \\
        --expand pairs --threads 16 --max 20000 --out hepsi.jsonl --stats

    # duvar-farkında: küresel hız tavanı + 403 soğuma uykusu
    python3 youtube_search_fast.py "haber" --expand single \\
        --pace 30 --wall-sleep 1200 --stats

ÇIKIŞ KODLARI: 0 başarı · 2 kötü argüman · 3 sonuç yok · 5 ağ hatası
"""

import argparse
import gzip
import http.client
import json
import queue
import ssl
import sys
import threading
import time

from youtube_search import (DATES, DURATIONS, FEATURES, FIELDS, SORTS, TYPES,
                            UA, encode_params, parse_response, write_output)

VERSION = "1.0.0"
HOST = "www.youtube.com"
PATH = "/youtubei/v1/search?prettyPrint=false"
SSL_CTX = ssl.create_default_context()

DIM_VALUES = {"type": dict(TYPES), "date": dict(DATES),
              "duration": dict(DURATIONS), "sort": {k: v for k, v in SORTS.items()}}


# ------------------------------------------------------------------ hız altyapısı

class Pace:
    """Küresel istek/sn tavanı (speedmod_5 analog)."""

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


class _Http429(Exception):
    pass


class _Http403(Exception):
    pass


class KeepAlive:
    """Thread başına tek HTTPS bağlantısı; koparsa yeniden kurar (speedmod_2)."""

    __slots__ = ("conn", "stats", "pace")

    def __init__(self, stats=None, pace=None):
        self.conn = None
        self.stats = stats
        self.pace = pace

    def _connect(self):
        self.conn = http.client.HTTPSConnection(HOST, timeout=25, context=SSL_CTX)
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
        """429: üstel geri çekilme. 403: anında yukarı fırlat (duvar kararı
        worker'ın: --wall-sleep varsa uyu+devam, yoksa pencereyi bırak)."""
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
                        self.stats.requests += 1
                if code == 429:
                    raise _Http429()
                if code == 403:
                    raise _Http403()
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


class Stats:
    def __init__(self):
        self.lock = threading.Lock()
        self.requests = 0
        self.pages = 0
        self.unique = 0
        self.dupes = 0
        self.empty = 0
        self.errors = 0
        self.throttled = 0
        self.http403 = 0
        self.wall_sleeps = 0
        self.reconnects = 0
        self.lat_sum = 0.0
        self.lat_n = 0
        self.windows_done = 0
        self.windows_nat_end = 0     # token kendiliğinden öldü (pencere sonu)
        self.windows_403 = 0
        self.estimated = []          # pencere başına YouTube "tahmini" toplam

    def lat_avg(self):
        with self.lock:
            return self.lat_sum / self.lat_n if self.lat_n else 0.0


class Store:
    """Küresel ID-dedup + sonuç deposu (tüm zincirler paylaştırır)."""

    def __init__(self, stats, stream_path=None):
        self.lock = threading.Lock()
        self.seen = set()
        self.results = []
        self.stats = stats
        self.stream = open(stream_path, "a", encoding="utf-8") if stream_path else None

    def add(self, items, query, window):
        new = []
        with self.lock:
            for it in items:
                key = it.get("id") or it.get("title") or ""
                if not key or key in self.seen:
                    continue
                self.seen.add(key)
                it["query"] = query
                it["window"] = window
                self.results.append(it)
                new.append(it)
            with self.stats.lock:
                self.stats.unique += len(new)
                self.stats.dupes += len(items) - len(new)
        if self.stream and new:
            for it in new:
                self.stream.write(json.dumps(it, ensure_ascii=False) + "\n")
            self.stream.flush()
        return len(new)

    def close(self):
        if self.stream:
            try:
                self.stream.close()
            except Exception:
                pass


# ------------------------------------------------------------------ pencere kurulumu

def parse_spec(spec):
    """"type=video,date=year,features=4k" -> (encode_params kwargs, isim)."""
    kwargs = {"features": ()}
    parts = [p.strip() for p in spec.split(",") if p.strip()]
    name_parts = []
    for p in parts:
        if "=" not in p:
            raise ValueError(f"pencere öğesi '=' içermiyor: {p!r}")
        k, v = (x.strip() for x in p.split("=", 1))
        if k == "features":
            feats = [f.strip() for f in v.split("+") if f.strip()]
            for f in feats:
                if f not in FEATURES:
                    raise ValueError(f"bilinmeyen özellik: {f}")
            kwargs["features"] = tuple(feats)
            name_parts.append("f=" + "+".join(feats))
            continue
        if k not in DIM_VALUES:
            raise ValueError(f"bilinmeyen filtre: {k} (type/date/duration/sort/features)")
        if v not in DIM_VALUES[k]:
            raise ValueError(f"bilinmeyen değer: {k}={v}")
        kwargs["type_" if k == "type" else k] = v
        name_parts.append(f"{k[:2]}={v}")
    return kwargs, ("temel" if not name_parts else ",".join(name_parts))


def _single_specs():
    """Temel + tüm tek boyutlu filtreler = 27 pencere."""
    specs = [""]  # temel (filtresiz)
    for dim, vals in DIM_VALUES.items():
        for v in vals:
            if dim == "sort" and v == "relevance":
                continue  # relevance = temel
            specs.append(f"{dim}={v}")
    for f in FEATURES:
        specs.append(f"features={f}")
    return specs


def _pair_specs():
    """single + tüm 2'li çaprazlar (type/date/duration/sort) = 27 + 83 = 110."""
    specs = _single_specs()
    dims = list(DIM_VALUES)
    for i, a in enumerate(dims):
        for b in dims[i + 1:]:
            for va in DIM_VALUES[a]:
                if a == "sort" and va == "relevance":
                    continue
                for vb in DIM_VALUES[b]:
                    if b == "sort" and vb == "relevance":
                        continue
                    specs.append(f"{a}={va},{b}={vb}")
    return specs


def build_windows(queries, expand, custom):
    specs = list(custom)
    if expand == "single":
        specs += _single_specs()
    elif expand == "pairs":
        specs += _pair_specs()
    if not specs:
        specs = [""]  # varsayılan: tek temel pencere
    windows = []
    seen = set()
    for q in queries:
        for s in specs:
            if (q, s) in seen:
                continue
            seen.add((q, s))
            kwargs, name = parse_spec(s) if s else ({"features": ()}, "temel")
            windows.append({
                "query": q, "spec": s, "name": name,
                "params": encode_params(**kwargs),
            })
    return windows


# ------------------------------------------------------------------ zincirler

class WindowWorker(threading.Thread):
    """Bir filtre penceresini sonuna kadar (ya da --per-window'a) yürütür."""

    def __init__(self, wid, workq, store, stats, args, stop, ctx):
        super().__init__(daemon=True, name=f"win-{wid}")
        self.cli = KeepAlive(stats=stats, pace=args._pace)
        self.workq = workq
        self.store = store
        self.stats = stats
        self.args = args
        self.stop = stop
        self.ctx = dict(ctx)

    def run(self):
        try:
            while not self.stop.is_set():
                try:
                    win = self.workq.get_nowait()
                except queue.Empty:
                    return
                try:
                    self._walk(win)
                except _Http403:
                    with self.stats.lock:
                        self.stats.windows_403 += 1
                finally:
                    with self.stats.lock:
                        self.stats.windows_done += 1
        finally:
            self.cli.close()

    def _page(self, win, query=None, params=None, continuation=None):
        body = {"context": self.ctx}
        if query is not None:
            body["query"] = query
        if params:
            body["params"] = params
        if continuation:
            body["continuation"] = continuation
        wall_tries = 0
        while True:
            try:
                return self.cli.post(body, retries=self.args.retries)
            except _Http403:
                with self.stats.lock:
                    self.stats.http403 += 1
                if self.args.wall_sleep <= 0 or wall_tries >= self.args.wall_tries:
                    raise
                wall_tries += 1
                with self.stats.lock:
                    self.stats.wall_sleeps += 1
                print(f"[duvar] 403 — {self.args.wall_sleep:.0f}sn uyu "
                      f"({wall_tries}/{self.args.wall_tries}) sonra AYNI istek",
                      file=sys.stderr)
                time.sleep(self.args.wall_sleep)

    def _walk(self, win):
        counters = {"ads": 0, "shelves": 0, "other": 0}
        query, params, continuation = win["query"], win["params"], None
        win_unique, empty, page = 0, 0, 0
        while not self.stop.is_set():
            if self.args.delay:
                time.sleep(self.args.delay)
            d = self._page(win, query=query if continuation is None else None,
                           params=params if continuation is None else None,
                           continuation=continuation)
            with self.stats.lock:
                self.stats.pages += 1
            if page == 0:
                try:
                    est = int(d.get("estimatedResults") or 0)
                except (TypeError, ValueError):
                    est = 0
                with self.stats.lock:
                    if est:
                        self.stats.estimated.append(est)
            items, token = parse_response(d, counters)
            if not items:
                empty += 1
                if empty >= 2 or token is None:
                    # boş sayfa dizisi ya da token'sız boş dönüş: pencerenin
                    # doğal sonu (YouTube arama penceresi tükendi)
                    with self.stats.lock:
                        self.stats.empty += empty
                        self.stats.windows_nat_end += 1
                    return
                continuation = token
                continue
            empty = 0
            new = self.store.add(items, win["query"], win["name"])
            win_unique += new
            page += 1
            if self.args.verbose:
                print(f"[{win['name']}] sayfa {page}: +{new} yeni "
                      f"(pencere {win_unique})", file=sys.stderr)
            if self.args.per_window and win_unique >= self.args.per_window:
                return
            if self.args.max and self.stats.unique >= self.args.max:
                self.stop.set()
                return
            if token:
                continuation, query, params = token, None, None
            else:
                with self.stats.lock:
                    self.stats.windows_nat_end += 1
                return  # token bitti: pencerenin doğal sonu


# ------------------------------------------------------------------ akış

def main(argv=None):
    ap = argparse.ArgumentParser(
        description="YouTube arama çekici FAST (keep-alive + çok zincir + pencere "
                    "genişletme) v" + VERSION,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("queries", nargs="+",
                    help="bir ya da ÇOK sorgu (her biri kendi zincirleriyle paralel)")
    ap.add_argument("--max", type=int, default=1000,
                    help="küresel tekil sonuç hedefi (varsayılan 1000)")
    ap.add_argument("--per-window", type=int, default=0,
                    help="pencere başına en fazla tekil sonuç (0 = pencere sonu)")
    ap.add_argument("--expand", choices=["none", "single", "pairs"], default="none",
                    help="filtre penceresi genişletmesi: single=27, pairs=110 pencere/sorgu")
    ap.add_argument("--windows", action="append", default=[],
                    metavar="SPEC",
                    help="elle pencere: 'type=video,date=year' (tekrarlanabilir)")
    ap.add_argument("--threads", type=int, default=8, help="paralel zincir sayısı")
    ap.add_argument("--pace", type=float, default=0,
                    help="küresel istek/sn tavanı (0 = sınırsız)")
    ap.add_argument("--wall-sleep", type=float, default=0,
                    help="kalıcı 403'te uyunacak saniye (0 = pencereyi bırak)")
    ap.add_argument("--wall-tries", type=int, default=3,
                    help="pencere başına en fazla duvar uykusu")
    ap.add_argument("--delay", type=float, default=0.0,
                    help="istekler arası ek bekleme (sn)")
    ap.add_argument("--retries", type=int, default=3, help="geçici hata yeniden deneme")
    ap.add_argument("--lang", default="tr", help="arayüz dili (varsayılan tr)")
    ap.add_argument("--gl", default="TR", help="ülke kodu (varsayılan TR)")
    ap.add_argument("--format", choices=["json", "jsonl", "csv", "txt"],
                    default="txt", help="çıktı biçimi (varsayılan txt)")
    ap.add_argument("--out", help="dosyaya yaz (varsayılan: stdout)")
    ap.add_argument("--stream-out", action="store_true",
                    help="--out'u JSONL akışına çevir: her yeni sonuç ANINDA diske")
    ap.add_argument("--stats", action="store_true", help="istatistikleri stderr'e yaz")
    ap.add_argument("--verbose", action="store_true", help="pencere/sayfa detayları")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    args._pace = Pace(args.pace) if args.pace > 0 else None
    if args.stream_out and not args.out:
        print("HATA: --stream-out için --out gerekli", file=sys.stderr)
        return 2

    try:
        windows = build_windows(args.queries, args.expand, args.windows)
    except ValueError as e:
        print(f"HATA: {e}", file=sys.stderr)
        return 2

    ctx = {"client": {"clientName": "WEB", "clientVersion": "2.20260708.00.00",
                      "hl": args.lang, "gl": args.gl},
           "request": {"useSsl": True}}

    stats = Stats()
    store = Store(stats, stream_path=args.out if args.stream_out else None)
    stop = threading.Event()
    workq = queue.Queue()
    for w in windows:
        workq.put(w)

    t0 = time.time()
    n_thr = max(1, min(args.threads, len(windows)))
    workers = [WindowWorker(i, workq, store, stats, args, stop, ctx)
               for i in range(n_thr)]
    for w in workers:
        w.start()
    for w in workers:
        w.join()
    duration = time.time() - t0
    store.close()

    results = store.results
    if not results:
        print("Sonuç yok (sorgu çok dar, filtre çok katı ya da güvenli arama).",
              file=sys.stderr)
        return 3

    if not args.stream_out:
        try:
            write_output(results, args.format, args.out)
        except BrokenPipeError:
            pass

    if args.stats:
        est = stats.estimated
        est_avg = (sum(est) / len(est)) if est else 0
        win_avg = stats.unique / max(1, stats.windows_done)
        print(f"[istatistik] istek={stats.requests} sayfa={stats.pages} "
              f"tekil={stats.unique} (kopya {stats.dupes}) süre={duration:.1f}sn "
              f"hız={stats.unique / max(duration, 0.001):.1f} tekil/sn "
              f"ort_gecikme={stats.lat_avg():.3f}sn", file=sys.stderr)
        print(f"[istatistik] pencere={stats.windows_done}/{len(windows)} "
              f"(doğal_son={stats.windows_nat_end} 403={stats.windows_403}) "
              f"429={stats.throttled} hata={stats.errors} "
              f"bağlantı_yeniden={stats.reconnects} duvar_uykusu={stats.wall_sleeps}",
              file=sys.stderr)
        if est:
            print(f"[istatistik] YouTube tahmini (pencere ort.): {est_avg:,.0f} "
                  f"— gerçek pencere ortalaması: {win_avg:.0f} tekil "
                  f"(verim %{100 * win_avg / est_avg:.4f})", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
