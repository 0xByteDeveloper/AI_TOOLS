#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_comments.py — YouTube yorum çekici v2.0.0
"En Popüler" / "Son Yorumlar" sıralaması, SINIRSIZ sayfalama,
CHECKPOINT + KESİNTİSİZ DEVAM (incremental resume), hız/limit kontrolü.
Tek dosya, sıfır bağımlılık (yalnız curl).

v2.0.0 YENİLİKLERİ (canlı testlerle kanıtlandı — bkz. TEST_RESULTS.md §9.4)
--------------------------------------------------------------------
- **--checkpoint dosya.jsonl**: her sayfadan sonra yorumları JSONL'ye yazar,
  imleç durumunu (son token, sınır ID'si, sayfa sayısı) dosya.state'a kaydeder.
  Çekim yarıda kalsa (kapanma, ağ kopması, bot engeli) HİÇBİR ŞEY KAYBOLMAZ.
- **--resume dosya.jsonl**: kesintiden sonra DEVAM:
    1. DELTA fazı: taze p1'den yürür, son checkpoint'in en yeni yorumuna
       (sınır ID'si) denk gelene kadar SADECE YENİ yorumları toplar.
    2. SIÇRAMA fazı: kayıtlı "derin token" hâlâ geçerliyse (token'lar
       idempotent/stateless cursor'dur — iki kez çağrılsalar bile aynı sayfayı
       döndürürler) doğrudan bilinen bölgenin dibine atlar ve derinden sürer.
       Token eskimişse (sessizce 0 yorum döner) otomatik olarak delta fazının
       doğal imleciyle devam eder — doğruluk her koşulda korunur.
  Böylece "dün p1..p220 çekmiştim, bugün 218 yeni yorum gelmiş" durumu:
  yeni 218'i al → eski p220'nin kaldığı yerden sürdür → ID ile birleştir
  (kopya yok, boşluk yok).
- **ID bazlı dedup** her yerde: aynı yorum asla iki kez yazılmaz.
- Top-sort pencere sınırı otomatik algılanır ("En Popüler" ≈ ilk ~1220 yorumu
  verir, sonra token kendiliğinden biter — 61 sayfa × 20).
- Boş sayfa = yumuşak kısıt şüphesi → 10 sn bekleyip aynı token'ı tekrar
  dener (token idempotent olduğu için güvenli), yine boşsa yorulmuş sayar.

Diğer yetenekler
----------------
- TOPLAM yorum sayısı (YouTube'un gösterdiği değer, ör. "10M") + video künyesi
- İKİ SIRALAMA: top = "En Popüler", newest = "Son Yorumlar"
- --max N: hedef yorum sayısı (100000 bile olur; ~5000 istek ≈ 25-35 dk)
- Yorum başına: metin, yazar, kanal ID, tarih (göreli), beğeni, yanıt sayısı,
  doğrulanmış/kalp/kanal sahibi bayrakları, ID
- --replies N: her yorumun en fazla N yanıtını da çeker
- --delay SN (örn. 0.25), --retries N (429 için üstel geri çekilme)
- --stats: istek/gecikme/hız/throttle istatistikleri
- `next` uç noktası: player/watch bloklansa bile çoğu IP'de açıktır;
  --proxy ile her proxy'den geçirilebilir
- Çıktı: json | jsonl | csv | txt

Örnekler
--------
    # kesintisiz 100 bin yorum (check-point'li, isterse yarım kalırsa devam et)
    python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \\
        --checkpoint cekim.jsonl --stats

    # aynı komut tekrar = kaldığı yerden devam + arada gelen YENİ yorumları da al
    python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \\
        --resume cekim.jsonl --stats

    # çekiliş/analiz: sonucu CSV'ye dök
    python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \\
        --resume cekim.jsonl --format csv --out cekilis.csv

Çıkış kodları
-------------
    0  başarı
    1  genel hata
    2  geçersiz argüman / video URL'si okunamadı
    3  video bulunamadı / özel
    4  yorumlar kapalı
    5  ağ hatası (limit: --retries doldu)
"""

import argparse
import csv
import io
import json
import os
import re
import subprocess
import sys
import time

VERSION = "2.1.0"

WEB_CLIENT = {"clientName": "WEB", "clientVersion": "2.20260708.00.00"}
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

SORT_ALIASES = {
    "top": ("top", ("top", "en popüler", "en populer", "popüler", "populer",
                    "best", "en iyi", "en İyi")),
    "newest": ("newest", ("newest", "son", "yeni", "son yorumlar",
                          "newest first", "en yeni")),
}


# ---------------------------------------------------------------- http

class HttpError(Exception):
    def __init__(self, code, detail=""):
        self.code = code
        super().__init__(f"HTTP {code} {detail}")


def curl_post(url, body, proxy=None, timeout=30, verbose=False):
    cmd = ["curl", "-s", "--max-time", str(timeout), "-w", "\n%{http_code}"]
    if proxy:
        cmd += ["--proxy", proxy]
    cmd += ["-X", "POST", url,
            "-H", "Content-Type: application/json",
            "-H", f"User-Agent: {UA}",
            "-d", json.dumps(body)]
    if verbose:
        print(f"[curl] POST {url}" + (f" (proxy {proxy})" if proxy else ""),
              file=sys.stderr)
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


def next_api(body, proxy=None, retries=3, verbose=False, stats=None):
    """`next` çağrısı + 429/hata için üstel geri çekilme. istatistikleri toplar."""
    delay = 1.5
    for attempt in range(retries + 1):
        t0 = time.time()
        try:
            d = curl_post("https://www.youtube.com/youtubei/v1/next?prettyPrint=false",
                          body, proxy=proxy, verbose=verbose)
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


# ---------------------------------------------------------------- çözümleme

def find_panels(d):
    """next yanıtından (videoPrimaryInfo, videoSecondaryInfo, yorum paneli) çıkarır."""
    pri = sec = comments_panel = None
    try:
        contents = d["contents"]["twoColumnWatchNextResults"]["results"]["results"]["contents"]
        for c in contents:
            if "videoPrimaryInfoRenderer" in c:
                pri = c["videoPrimaryInfoRenderer"]
            elif "videoSecondaryInfoRenderer" in c:
                sec = c["videoSecondaryInfoRenderer"]
    except (KeyError, TypeError):
        pass
    for panel in d.get("engagementPanels", []):
        r = panel.get("engagementPanelSectionListRenderer", {})
        hdr = r.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
        title = "".join(x.get("text", "") for x in hdr.get("title", {}).get("runs", []))
        if "comment" in title.lower() or "yorum" in title.lower():
            comments_panel = r
    return pri, sec, comments_panel


def num_from_text(t):
    """'13K' -> 13000; '2.4M' -> 2400000 (son ayraç ondalık)."""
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


def page_items(d):
    """Bir continuation yanıtından (yorum anahtarları+yanıt token'ları, sonraki token) çıkarır."""
    items, token = [], None
    for ep in d.get("onResponseReceivedEndpoints", []):
        for cmd_name in ("reloadContinuationItemsCommand", "appendContinuationItemsCommand",
                         "appendContinuationItemsAction"):
            cmd = ep.get(cmd_name)
            if not cmd:
                continue
            for it in cmd.get("continuationItems", []):
                if "commentThreadRenderer" in it:
                    tr = it["commentThreadRenderer"]
                    vm = tr.get("commentViewModel", {}).get("commentViewModel", {})
                    key = vm.get("commentKey") or vm.get("sharedKey")
                    replies_tok = None
                    rep = tr.get("replies", {}).get("commentRepliesRenderer", {})
                    for cit in rep.get("contents", []):
                        tok = (cit.get("continuationItemRenderer", {})
                               .get("continuationEndpoint", {})
                               .get("continuationCommand", {}).get("token"))
                        if tok:
                            replies_tok = tok
                    items.append({"key": key, "replies_token": replies_tok})
                elif "commentViewModel" in it:
                    # yanıt sayfaları: çıplak commentViewModel (sarmasız)
                    vm = it["commentViewModel"]
                    items.append({"key": vm.get("commentKey") or vm.get("sharedKey"),
                                  "replies_token": None})
                elif "continuationItemRenderer" in it:
                    cir = it["continuationItemRenderer"]
                    tok = (cir.get("continuationEndpoint", {})
                           .get("continuationCommand", {}).get("token"))
                    if not tok:
                        # YANIT ZİNCİRLERİ: devam token'ı "Show more replies"
                        # butonunun içinde taşınır (continuationEndpoint'te DEĞİL) —
                        # bundan habersiz kodlar her başlıktan sadece ilk 10 yanıtı görür.
                        tok = (cir.get("button", {}).get("buttonRenderer", {})
                               .get("command", {}).get("continuationCommand", {}).get("token"))
                    if tok:
                        token = tok
    return items, token


def entity_store(d):
    store = {}
    for m in d.get("frameworkUpdates", {}).get("entityBatchUpdate", {}).get("mutations", []):
        p = m.get("payload", {})
        if "commentEntityPayload" in p and p["commentEntityPayload"].get("key"):
            store[p["commentEntityPayload"]["key"]] = p["commentEntityPayload"]
    return store


def comment_from_payload(p):
    """commentEntityPayload -> sözlük (temiz alan adları)."""
    if not p:
        return None
    props = p.get("properties", {})
    author = p.get("author", {})
    toolbar = p.get("toolbar", {})
    return {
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


# ---------------------------------------------------------------- checkpoint

def state_path(ckpt_file):
    return ckpt_file + ".state"


def load_checkpoint(ckpt_file):
    """Checkpoint'ten (üst yorumlar, bilinen ID'ler, durum, üst-başına yanıtlar) yükler.
    'parent' alanlı satırlar YANIT satırlarıdır (ayrı tutulur)."""
    known, comments, replies_by_parent = set(), [], {}
    if ckpt_file and os.path.exists(ckpt_file):
        with open(ckpt_file, "r", encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                try:
                    c = json.loads(line)
                except json.JSONDecodeError:
                    continue  # yarım kalmış son satır: atla (yarım yazım güvenli)
                if not c.get("id") or c["id"] in known:
                    continue
                known.add(c["id"])
                if c.get("parent"):
                    replies_by_parent.setdefault(c["parent"], []).append(c)
                else:
                    comments.append(c)
    state = {}
    sp = state_path(ckpt_file) if ckpt_file else None
    if sp and os.path.exists(sp):
        try:
            state = json.load(open(sp, encoding="utf-8"))
        except (json.JSONDecodeError, OSError):
            state = {}
    return comments, known, state, replies_by_parent


def save_state(ckpt_file, state):
    sp = state_path(ckpt_file)
    tmp = sp + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(state, f, ensure_ascii=False)
    os.replace(tmp, sp)  # atomik: yarım durum dosyası imkânsız


def append_comments(ckpt_file, comments):
    """Checkpoint'e satır ekler. '_' ile başlayan iç alanlar
    (_replies_token, _new) dosyaya yazılmaz — checkpoint temiz kalır."""
    with open(ckpt_file, "a", encoding="utf-8") as f:
        for c in comments:
            row = {k: v for k, v in c.items() if not k.startswith("_")}
            f.write(json.dumps(row, ensure_ascii=False) + "\n")


# ---------------------------------------------------------------- çekim

def get_sort_token(video_id, sort, ctx, proxy, retries, verbose, stats):
    """Video seviyesi next çağrısı: künye + TOPLAM yorum sayısı + sıralama token'ları."""
    d = next_api({"context": {"client": ctx}, "videoId": video_id},
                 proxy, retries, verbose, stats)
    pri, sec, panel = find_panels(d)
    if pri is None and panel is None:
        raise SystemExit(3)

    meta = {"video_id": video_id,
            "url": f"https://www.youtube.com/watch?v={video_id}",
            "title": "".join(r.get("text", "") for r in (pri or {}).get("title", {}).get("runs", [])),
            "sort": sort}
    own = (sec or {}).get("owner", {}).get("videoOwnerRenderer", {})
    meta["channel"] = "".join(r.get("text", "") for r in own.get("title", {}).get("runs", []))
    if panel:
        runs = (panel.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
                .get("contextualInfo", {}).get("runs", []))
        if runs:
            meta["comment_count_text"] = runs[0].get("text")
            meta["comment_count"] = num_from_text(runs[0].get("text"))

    if panel is None:
        raise SystemExit(4)
    menu = (panel.get("header", {}).get("engagementPanelTitleHeaderRenderer", {})
            .get("menu", {}).get("sortFilterSubMenuRenderer", {}).get("subMenuItems", []))
    if not menu:
        raise SystemExit(4)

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
    meta["sort_available"] = [it.get("title") for it in menu]
    token = chosen["serviceEndpoint"]["continuationCommand"]["token"]
    return token, meta


def fetch_page(token, ctx, proxy, retries, verbose, stats):
    """Bir sayfa: (yorum sözlükleri, sonraki token). Yorum sözlüklerine
    _replies_token alanı iliştirilir (yanıtı olan üst yorumlar için). Boş sayfada
    yumuşak kısıt şüphesiyle bir kez 10 sn bekleyip AYNI token'ı tekrar dener."""
    for attempt in range(2):
        d = next_api({"context": {"client": ctx}, "continuation": token},
                     proxy, retries, verbose, stats)
        items, tok2 = page_items(d)
        store = entity_store(d)
        comments = []
        for it in items:
            c = comment_from_payload(store.get(it["key"]))
            if c:
                c["_replies_token"] = it.get("replies_token")
                comments.append(c)
        if comments or attempt or not tok2:
            return comments, tok2
        # token var ama sayfa boş geldi → yumuşak kısıt olabilir: 10 sn bekle, tekrar
        stats["empty_pages"] += 1
        if verbose:
            print("[uyarı] boş sayfa (yumuşak kısıt şüphesi) — 10 sn bekleyip "
                  "aynı token tekrar deneniyor", file=sys.stderr)
        time.sleep(10)
    return [], tok2


def run(video_id, sort="top", max_comments=100, replies_limit=0, delay=0.0,
        proxy=None, lang=None, retries=3, verbose=False, on_page=None,
        checkpoint=None, resume=False, replies_sweep=False):
    """Ana akış. (meta, yorumlar[newest-first sıralı], istatistik) döndürür.

    checkpoint verilirse: yorumlar dosyaya akıtılır, her sayfadan sonra durum
    kaydedilir. resume=True ise: eski yorumlar dosyadan yüklenir, DELTA fazı
    (yeni gelenler) + SIÇRAMA (kayıtlı derin token) uygulanır.
    """
    stats = {"requests": 0, "errors": 0, "throttled": 0, "latencies": [],
             "pages": 0, "empty_pages": 0, "started": time.time(),
             "delta_new": 0, "resumed_from": 0, "token_jump_ok": None,
             "reply_requests": 0, "replies_fetched": 0}
    ctx = dict(WEB_CLIENT)
    if lang:
        ctx.update({"hl": lang, "gl": "US"})

    token, meta = get_sort_token(video_id, sort, ctx, proxy, retries,
                                 verbose, stats)
    meta["max"] = max_comments

    # checkpoint yükle
    ckpt_comments, known, state, replies_by_parent = ([], set(), {}, {})
    if checkpoint:
        if resume:
            ckpt_comments, known, state, replies_by_parent = load_checkpoint(checkpoint)
            stats["resumed_from"] = len(ckpt_comments)
            # kayıtlı yanıtları üstlerine geri tak (ID dedup korunur)
            if replies_by_parent:
                for c in ckpt_comments:
                    rd = replies_by_parent.get(c["id"])
                    if rd:
                        c["replies_data"] = rd
            if verbose:
                print(f"[resume] {len(ckpt_comments)} eski yorum "
                      f"({sum(len(v) for v in replies_by_parent.values())} yanıtıyla), "
                      f"derin token: {'VAR' if state.get('last_token') else 'YOK'}",
                      file=sys.stderr)
        elif os.path.exists(checkpoint):
            # checkpoint var ama --resume denmemiş: üstüne yazmak kayıp olur → uyar
            print(f"UYARI: {checkpoint} zaten var ({len(load_checkpoint(checkpoint)[0])} "
                  f"yorum). Devam etmek için --resume ekleyin; şimdi SIFIRDAN çekiliyor.",
                  file=sys.stderr)

    fresh_token = token  # her zaman güncel p1 token'ı (delta fazı bunu kullanır)
    all_comments = list(ckpt_comments)   # newest-first: yeniler önde
    boundary_id = state.get("boundary_id")
    start_token = fresh_token
    token_jump = None

    # ---- RESUME: DELTA fazı — yeniler (gün 1'den sonra gelen yorumlar) ----
    if known and resume and sort == "newest" and boundary_id:
        walked_token = None
        delta = []
        while start_token and len(delta) < max_comments:
            cs, tok2 = fetch_page(start_token, ctx, proxy, retries, verbose, stats)
            stats["pages"] += 1
            fresh = [c for c in cs if c["id"] not in known]
            delta.extend(fresh)
            hit_boundary = any(c["id"] == boundary_id for c in cs)
            if on_page:
                on_page(stats["pages"], len(fresh), len(all_comments) + len(delta), faz="delta")
            walked_token = tok2
            if hit_boundary or (cs and not fresh):
                break          # eski bilinen bölgeye ulaştık → delta bitti
            if not tok2:
                break
            start_token = tok2
            if delay > 0:
                time.sleep(delay)
        # delta'yı listenin başına koy (en yeniler)
        for c in delta:
            c["_new"] = True
            if c["id"] not in known:
                known.add(c["id"])
        all_comments = delta + all_comments
        stats["delta_new"] = len(delta)
        if checkpoint and delta:
            append_comments(checkpoint, delta)

        # ---- SIÇRAMA fazı — kayıtlı derin token geçerli mi? ----
        deep_token = state.get("last_token")
        if deep_token:
            cs, tok2 = fetch_page(deep_token, ctx, proxy, retries, verbose, stats)
            stats["pages"] += 1
            if cs:
                token_jump = "OK"
                start_token = tok2 or walked_token
                # atlama sayfasındaki yeni yorumları da işle (ID dedup koruması)
                deep_fresh = [c for c in cs if c["id"] not in known]
                for c in deep_fresh:
                    known.add(c["id"])
                    all_comments.append(c)
                if checkpoint and deep_fresh:
                    append_comments(checkpoint, deep_fresh)
            else:
                # token eskimiş (sessiz ölüm: 0 yorum) → doğal imleçle devam
                token_jump = "ESKİMİŞ (fallback: delta imleciyle devam)"
                start_token = walked_token
        else:
            start_token = walked_token
        stats["token_jump"] = token_jump
    elif resume and known and sort == "top":
        print("NOT: 'En Popüler' sıralamasında yeni yorumlar araya girer; "
              "delta algoritması yalnızca 'Son Yorumlar' (newest) için anlamlıdır. "
              "Bilinenler ID ile ayıklanarak tam yeniden çekim yapılıyor.", file=sys.stderr)

    # ---- DERİN faz: bilinen bölgenin dibinden hedefe kadar ----
    target = max_comments + (len(ckpt_comments) if resume else 0)
    # resume'da max_comments "YENİ eklenen" değil "toplam hedef" olarak yorumlanır
    target = len(ckpt_comments) + max(max_comments - len(ckpt_comments), 0) if resume \
        else max_comments
    page_new = []
    while start_token and len(all_comments) < target:
        cs, tok2 = fetch_page(start_token, ctx, proxy, retries, verbose, stats)
        stats["pages"] += 1
        fresh = [c for c in cs if c["id"] not in known]
        for c in fresh:
            known.add(c["id"])
        all_comments.extend(fresh)
        page_new.extend(fresh)
        if on_page:
            on_page(stats["pages"], len(fresh), len(all_comments), faz="derin")
        if checkpoint and fresh:
            append_comments(checkpoint, fresh)
            if not boundary_id and all_comments and not ckpt_comments:
                boundary_id = all_comments[0]["id"]  # ilk çekimin en yeni yorumu
        if not fresh and not tok2:
            # yeni yorum kalmadı VE token de yok → bitti (top pencere sonu dahil)
            if sort == "top" and len(all_comments) < 1500:
                stats["top_window"] = len(all_comments)
            break
        if not tok2:
            if sort == "top":
                # En Popüler pencere sınırı: token tükendi, ~1220 yorum
                stats["top_window"] = len(all_comments)
            break
        start_token = tok2
        # checkpoint durumu: her sayfadan sonra imleci kaydet
        if checkpoint:
            save_state(checkpoint, {
                "video_id": video_id, "sort": sort,
                "boundary_id": boundary_id,
                "last_token": tok2,
                "known_count": len(known),
                "pages": stats["pages"],
                "updated_at": time.strftime("%Y-%m-%d %H:%M:%S"),
                "meta": {k: meta.get(k) for k in
                         ("title", "channel", "comment_count_text", "comment_count")},
            })
        if delay > 0:
            time.sleep(delay)

    # ---- YANIT fazı (--replies N): bu oturumda geçen üst yorumların yanıtları ----
    # Yanıt zincirleri ana p1..pN saygısına GİRMEZ: her üst yorumun yanıtları kendi
    # zincirinde ~10 yanıt/istek sayfalanır ("Show more replies" buton token'ı).
    if replies_limit > 0:
        for c in all_comments:
            tok_r = c.pop("_replies_token", None)
            if tok_r and "replies_data" not in c:
                rd = _fetch_replies(tok_r, ctx, proxy, replies_limit, retries,
                                   verbose, stats, parent_id=c["id"], known=known)
                if rd:
                    c["replies_data"] = rd
                    if checkpoint:
                        append_comments(checkpoint, rd)
        # --replies-sweep: checkpoint'te yanıtsız kalmış üst yorumlar (yarım çekim
        # onarımı) — ana zincir yeniden taranır (1 istek / 20 üst yorum)
        if resume and checkpoint and replies_sweep:
            missing = {c["id"] for c in all_comments
                       if (num_from_text(str(c.get("replies") or "0")) or 0) > 0
                       and "replies_data" not in c}
            if missing:
                print(f"[sweep] {len(missing)} üst yorumun yanıtı checkpoint'te yok — "
                      f"ana zincir taranıyor", file=sys.stderr)
                t = fresh_token
                while t and missing:
                    cs, tok2 = fetch_page(t, ctx, proxy, retries, verbose, stats)
                    stats["pages"] += 1
                    for c in cs:
                        if c["id"] in missing and c.get("_replies_token"):
                            rd = _fetch_replies(c["_replies_token"], ctx, proxy,
                                                replies_limit, retries, verbose,
                                                stats, parent_id=c["id"], known=known)
                            if rd:
                                for cc in all_comments:
                                    if cc["id"] == c["id"]:
                                        cc["replies_data"] = rd
                                        break
                                append_comments(checkpoint, rd)
                            missing.discard(c["id"])
                        c.pop("_replies_token", None)
                    if not tok2:
                        break
                    t = tok2
                    if delay > 0:
                        time.sleep(delay)
                if missing:
                    print(f"[sweep] {len(missing)} üst yorum ana zincirde bulunamadı "
                          f"(silinmiş olabilir) — atlandı", file=sys.stderr)
    for c in all_comments:
        c.pop("_replies_token", None)

    if checkpoint:
        save_state(checkpoint, {
            "video_id": video_id, "sort": sort,
            "boundary_id": boundary_id,
            "last_token": None if not start_token else start_token,
            "known_count": len(known),
            "pages": stats["pages"],
            "updated_at": time.strftime("%Y-%m-%d %H:%M:%S"),
            "meta": {k: meta.get(k) for k in
                     ("title", "channel", "comment_count_text", "comment_count")},
        })

    stats["elapsed"] = time.time() - stats["started"]
    stats["total"] = len(all_comments)
    stats["avg_latency"] = (sum(stats["latencies"]) / len(stats["latencies"])
                            if stats["latencies"] else None)
    stats["comments_per_sec"] = (stats["total"] / stats["elapsed"]
                                 if stats["elapsed"] > 0 else None)
    stats["batch_per_request"] = (stats["total"] / stats["pages"] if stats["pages"] else None)
    stats["latencies"] = [round(x, 2) for x in stats["latencies"][:10]] + (
        ["..."] if len(stats["latencies"]) > 10 else [])
    meta["fetched"] = stats["total"]
    return meta, all_comments, stats


def _fetch_replies(token, ctx, proxy, limit, retries, verbose, stats, parent_id, known=None):
    """Bir üst yorumun yanıtlarını çeker (en fazla `limit` tane).

    Yanıt zinciri ana zincirden BAĞIMSIZDIR: kendi continuation token'larıyla
    ~10 yanıt/istek sayfalanır; devam token'ı 'continuationItemRenderer.button.
    buttonRenderer.command' içinde ("Show more replies") taşınır. `known` verilirse
    ID dedup uygulanır (resume'da zaten kayıtlı yanıtlar atlanır).
    """
    out = []
    while token and len(out) < limit:
        cs, token2 = fetch_page(token, ctx, proxy, retries, verbose, stats)
        stats["reply_requests"] += 1
        for r in cs:
            if not r.get("id") or (known is not None and r["id"] in known):
                continue
            if known is not None:
                known.add(r["id"])
            r["parent"] = parent_id
            out.append(r)
            stats["replies_fetched"] += 1
            if len(out) >= limit:
                break
        if not token2:
            break
        token = token2
    return out


# ---------------------------------------------------------------- çıktı

def to_txt(meta, comments):
    b = io.StringIO()
    total = meta.get("comment_count_text", "?")
    b.write(f"# {meta.get('title', meta['video_id'])} — yorumlar "
            f"(sıralama: {meta['sort']}, toplam ≈ {total}, çekilen: {len(comments)})\n\n")
    for i, c in enumerate(comments, 1):
        flags = []
        if c.get("verified"):
            flags.append("✓doğrulanmış")
        if c.get("is_creator"):
            flags.append("KANAL SAHİBİ")
        if c.get("_new"):
            flags.append("YENİ")
        fl = ("  [" + ", ".join(flags) + "]") if flags else ""
        b.write(f"[{i}] {c['author']}{fl}  |  {c['published']}  |  "
                f"❤ {c.get('likes') or 0} beğeni  |  {c.get('replies') or 0} yanıt\n")
        b.write((c["text"] or "").strip() + "\n")
        for r in c.get("replies_data", []) or []:
            b.write(f"     └─ {r['author']}  |  {r['published']}  |  "
                    f"❤ {r.get('likes') or 0}\n        {(r['text'] or '').strip()}\n")
        b.write("\n")
    return b.getvalue()


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="YouTube yorum çekici v2: 'En Popüler'/'Son Yorumlar', "
                    "checkpoint + kesintisiz devam (incremental resume).")
    ap.add_argument("video", help="video URL'si veya 11 karakterli ID")
    ap.add_argument("--sort", default="top",
                    help="top = En Popüler (varsayılan), newest = Son Yorumlar")
    ap.add_argument("--max", type=int, default=100,
                    help="hedef toplam yorum sayısı (varsayılan: 100; 100000 gibi)")
    ap.add_argument("--delay", type=float, default=0.0,
                    help="istekler arası bekleme saniyesi (örn. 0.25 = 250 ms; varsayılan: 0)")
    ap.add_argument("--replies", type=int, default=0,
                    help="her üst yorumun en fazla N yanıtını da çek (varsayılan: 0). "
                    "Yanıtlar ana sayfalamaya GİRMEZ: her üst yorumun yanıtları kendi "
                    "zincirinde ~10 yanıt/istek ek istekle gelir")
    ap.add_argument("--replies-sweep", action="store_true",
                    help="--replies ile resume'da: checkpoint'te yanıtsız kalmış üst "
                    "yorumları onarmak için ana zinciri yeniden tara")
    ap.add_argument("--format", choices=["json", "jsonl", "csv", "txt"], default="txt",
                    help="çıktı biçimi (varsayılan: txt)")
    ap.add_argument("--stats", action="store_true",
                    help="istek istatistiklerini (hız, gecikme, throttle) yazdır")
    ap.add_argument("--json-meta", help="meta + istatistikleri bu JSON dosyasına yaz")
    ap.add_argument("--lang", help="arayüz dili (örn. tr) — tarih metinlerini etkiler")
    ap.add_argument("--proxy", help="http:// | https:// | socks5://kullanici:sifre@sunucu:port")
    ap.add_argument("--retries", type=int, default=3,
                    help="429/hata yeniden deneme (varsayılan: 3)")
    ap.add_argument("--checkpoint", help="yorumları bu JSONL dosyasına akıt + durum kaydet")
    ap.add_argument("--resume", action="store_true",
                    help="--checkpoint dosyasındaki çekime devam et (delta + siçrama)")
    ap.add_argument("--out", help="dosyaya yaz (varsayılan: stdout)")
    ap.add_argument("--verbose", action="store_true", help="istek detaylarını stderr'e yaz")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args(argv)

    m = re.search(r"(?:v=|/shorts/|youtu\.be/|/embed/|/live/)([A-Za-z0-9_-]{11})", args.video)
    vid = (m.group(1) if m else
           (args.video.strip() if re.fullmatch(r"[A-Za-z0-9_-]{11}", args.video.strip())
            else None))
    if not vid:
        print("HATA: video URL'si veya 11 karakterli ID verin", file=sys.stderr)
        return 2
    sort = args.sort.lower()
    if sort not in SORT_ALIASES:
        print(f"HATA: --sort {args.sort} bilinmiyor (top | newest)", file=sys.stderr)
        return 2
    if args.resume and not args.checkpoint:
        print("HATA: --resume için --checkpoint dosyası gerekir", file=sys.stderr)
        return 2

    def on_page(page, fresh, total, faz=""):
        print(f"  sayfa {page} [{faz}]: +{fresh} yorum (toplam {total})", file=sys.stderr)

    try:
        meta, comments, stats = run(
            vid, sort=sort, max_comments=args.max,
            replies_limit=args.replies, replies_sweep=args.replies_sweep,
            delay=args.delay,
            proxy=args.proxy, lang=args.lang, retries=args.retries,
            verbose=args.verbose, on_page=on_page if args.verbose else None,
            checkpoint=args.checkpoint, resume=args.resume)
    except SystemExit as e:
        code = e.code
        print({3: "HATA: video bulunamadı / özel",
               4: "HATA: yorumlar kapalı (sıralama menüsü yok)",
               5: "HATA: ağ / API erişilemedi"}.get(code, f"HATA: {code}"),
              file=sys.stderr)
        return code

    # yanıt çekimi run() içinde yapılır (bu oturumda geçen üst yorumlar için;
    # checkpoint'te kayıtlı yanıtlar --resume ile geri yüklenir)

    if args.format == "json":
        out = json.dumps({"meta": meta, "stats": stats, "comments": comments},
                         ensure_ascii=False, indent=2)
    elif args.format == "jsonl":
        out = "\n".join(json.dumps(c, ensure_ascii=False) for c in comments)
    elif args.format == "csv":
        buf = io.StringIO()
        w = csv.writer(buf)
        w.writerow(["i", "id", "author", "author_channel_id", "published", "likes",
                    "replies", "verified", "is_creator", "is_new", "text"])
        for i, c in enumerate(comments, 1):
            w.writerow([i, c["id"], c["author"], c["author_channel_id"],
                        c["published"], c.get("likes") or 0, c.get("replies") or 0,
                        "1" if c.get("verified") else "",
                        "1" if c.get("is_creator") else "",
                        "1" if c.get("_new") else "",
                        (c["text"] or "").replace("\r", " ").replace("\n", " ")])
        out = buf.getvalue()
    else:
        out = to_txt(meta, comments)

    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(out + "\n")
        print(f"yazıldı: {args.out}", file=sys.stderr)
    else:
        print(out)

    if args.json_meta:
        with open(args.json_meta, "w", encoding="utf-8") as f:
            json.dump({"meta": meta, "stats": stats}, f, ensure_ascii=False, indent=2)
        print(f"meta: {args.json_meta}", file=sys.stderr)

    if args.stats:
        print("\n== İSTATİSTİK ==", file=sys.stderr)
        print(f"yorum        : {stats['total']}  (toplam ≈ {meta.get('comment_count_text', '?')})"
              + (f"  [devam edilen: {stats['resumed_from']}, yeni gelen: {stats['delta_new']}]"
                 if stats["resumed_from"] else ""), file=sys.stderr)
        print(f"istek        : {stats['requests']}  ({stats['pages']} sayfa, "
              f"ort. {stats['batch_per_request']:.1f} yorum/istek)"
              if stats["batch_per_request"] else "istek: ?", file=sys.stderr)
        if stats.get("token_jump"):
            print(f"siçrama      : {stats['token_jump']}", file=sys.stderr)
        if stats.get("top_window"):
            print(f"pencere      : 'En Popüler' sınırına ulaşıldı "
                  f"(~{stats['top_window']} yorum — YouTube popülerlik penceresi)",
                  file=sys.stderr)
        if stats["avg_latency"]:
            print(f"gecikme      : ort. {stats['avg_latency']:.2f} sn/istek "
                  f"(ilk 10: {stats['latencies']})", file=sys.stderr)
        print(f"süre         : {stats['elapsed']:.1f} sn  "
              f"({stats['comments_per_sec']:.1f} yorum/sn)", file=sys.stderr)
        print(f"hata/429     : {stats['errors']} hata, {stats['throttled']} throttle, "
              f"{stats['empty_pages']} boş sayfa", file=sys.stderr)
        if stats["reply_requests"]:
            print(f"yanıtlar      : {stats['replies_fetched']} yanıt / "
                  f"{stats['reply_requests']} ayrı yanıt isteği (ana zincirden bağımsız, "
                  f"~10 yanıt/istek)", file=sys.stderr)
        if args.checkpoint:
            print(f"checkpoint   : {args.checkpoint} "
                  f"({os.path.getsize(args.checkpoint) // 1024} KB)", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
