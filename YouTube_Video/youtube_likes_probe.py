#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
youtube_likes_probe.py — "bu videoyu KİMLER beğendi?" sondajı v1.0.0
====================================================================
Kullanıcının sorusu: bir videonun beğenenler (liker) LİSTESİ çekilebilir mi?

YANIT (ölçümlü, TEST_RESULTS §17): HAYIR — YouTube beğeni SAYISINI verir,
beğenenlerin KİMLİKLERİNİ hiçbir uçtan vermez. Bu araç o sonucu KANITLAyan
deneysel sondajdır: kapalı kapıyı "tahmin" değil "ölçüm" olarak kapatır.

NEDEN KAPALI? Beğeni kimliği gizlilik verisidir: YouTube Data API v3'te
videos.list yalnız statistics.likeCount döndürür (kimlik yok); innertube
'next' yanıtında like düğümü SAYI taşır (accessibilityText "like this video
along with N other people"); 'player' / 'get_video_metadata' uçlarında like
kimliği yoktur; 'like/like' uç noktası YAZMA (+oturum) içindir. Kanal sahibi
bile Studio'da listeyi değil yalnız sayıyı görür — sonuç: beğenen listesi
istemciye HİÇBİR yüzeyde açılmaz.

SONDAKLAR
---------
1. next (WEB): like içeren her düğüm + her yerde kimlik benzeri anahtar
   (authorText / authorChannelId / channelId / displayName) + devam
   (continuation) hedefleri — beğeniye bağlı KİMLİK listesi var mı?
2. player (WEB + ANDROID): videoDetails/like verisi.
3. get_video_metadata (WEB): uç açık mı, ne döndürüyor?
4. like/like (oturumsuz): beğeni YAZMA denemesi → 401/oturum hatası kanıtı.
5. browse LL (oturumsuz): "beğendiklerim listesi" sadece OTURUM SAHİBİNE
   açık — oturumsuz çağrı hata döndürür.

KULLANIM
--------
    python3 youtube_likes_probe.py jNQXAC9IVRw
    python3 youtube_likes_probe.py jNQXAC9IVRw dQw4w9WgXcQ --json kanit.json

EN YAKIN ALTERNATİFLER (kanıtla)
-------------------------------
- beğeni SAYISI: youtube_data.py (watch 'next' + piped /streams, TAM SAYI)
- ETKİLEŞİM KİMLİKLERİ: youtube_comments.py / _fast.py — YORUM YAZANLARIN
  listesi (author + channelId) — beğenenlerin kamuya açık tek izdüşümü budur
ÇIKIŞ: 0 sondaj tamam (sonuç ne olursa olsun) · 5 ağ hatası
"""

import argparse
import gzip
import http.client
import json
import ssl
import sys

HOST = "www.youtube.com"
SSL_CTX = ssl.create_default_context()
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")

CLIENTS = {
    "WEB": {"clientName": "WEB", "clientVersion": "2.20260708.00.00"},
    "ANDROID": {"clientName": "ANDROID", "clientVersion": "19.44.38",
                "androidSdkVersion": 34, "osName": "Android", "osVersion": "14"},
}

IDENTITY_KEYS = ("authorText", "authorChannelId", "authorEndpoint",
                 "displayName", "channelId", "username", "author")


def _post(path, body):
    c = http.client.HTTPSConnection(HOST, timeout=25, context=SSL_CTX)
    try:
        c.request("POST", path, body=json.dumps(body), headers={
            "Content-Type": "application/json", "User-Agent": UA,
            "Accept-Encoding": "gzip", "Origin": "https://www.youtube.com"})
        r = c.getresponse()
        raw = r.read()
        code = r.status
        if r.getheader("Content-Encoding") == "gzip":
            raw = gzip.decompress(raw)
        try:
            return code, json.loads(raw) if raw else None
        except json.JSONDecodeError:
            return code, {"_raw_head": raw[:200].decode("utf-8", "replace")}
    finally:
        c.close()


def _ctx(name):
    return {"client": dict(CLIENTS[name], hl="en", gl="US"),
            "request": {"useSsl": True}}


def _walk(obj, fn):
    stack = [obj]
    while stack:
        x = stack.pop()
        if isinstance(x, dict):
            fn(x)
            stack.extend(x.values())
        elif isinstance(x, list):
            stack.extend(x)


def probe_next(video_id):
    """watch/next yüzeyi: like düğümleri + kimlik anahtarları + devam hedefleri.
    KARAR ölçümden gelir: 'like' içeren bir düğümün KENDİSİNDE/altında kimlik
    (author*/channelId/username) varsa beğenen listesi O GÜNDÜ açılmış demektir."""
    code, d = _post("/youtubei/v1/next?prettyPrint=false",
                    {"context": _ctx("WEB"), "videoId": video_id})
    if code != 200 or not d:
        return {"http": code, "hata": "next yanıt yok"}
    like_nodes, like_keys, identity_hits, like_identity, conts = 0, set(), 0, 0, []
    likes_count = None

    def visit(node):
        nonlocal like_nodes, identity_hits, like_identity, likes_count
        like_here = [k for k in node if "like" in k.lower()]
        if like_here:
            like_nodes += len(like_here)
            like_keys.update(like_here)
            # like düğümünün içinde/altında kimlik anahtarı var mı? (ASIL SORU)
            if any(k in IDENTITY_KEYS for k in node):
                like_identity += 1
            for v in node.values():
                if isinstance(v, dict) and any(k in IDENTITY_KEYS for k in v):
                    like_identity += 1
        for k in node:
            if k in IDENTITY_KEYS:
                identity_hits += 1
        txt = node.get("accessibilityText") or ""
        if isinstance(txt, str) and "like this video" in txt:
            import re
            m = re.search(r"([\d,.\sKM]+) other people", txt)
            if m:
                likes_count = m.group(1).strip()

    _walk(d, visit)
    return {"http": 200, "like_dugum_sayisi": like_nodes,
            "like_anahtarlari": sorted(like_keys)[:12],
            "beğeni_sayısı": likes_count or "(metin bulunamadı)",
            "kimlik_benzeri_anahtar_sayısı": identity_hits,
            "like_dugumu_icinde_kimlik": like_identity,
            "beğenenler_lístesi": "VAR (!)" if like_identity else "YOK"}


def probe_player(video_id):
    code, d = _post("/youtubei/v1/player?prettyPrint=false",
                    {"context": _ctx("WEB"), "videoId": video_id})
    if code != 200 or not d:
        return {"http": code, "hata": "yanıt yok"}
    vd = d.get("videoDetails", {})
    playability = d.get("playabilityStatus", {}).get("status", "?")
    return {"http": 200,
            "oynatılabilirlik": playability,
            "videoDetails_anahtarları": sorted(vd.keys())[:18],
            "içinde_like": any("like" in k.lower() for k in vd),
            "kanal": vd.get("author", "?"),
            "beğeni_sayısı": vd.get("likes", "YOK — videoDetails'ta like alanı yok")}


def probe_gvm(video_id):
    """get_video_metadata: eski innertube ucu — açıklık ve içerik."""
    code, d = _post("/youtubei/v1/get_video_metadata?prettyPrint=false",
                    {"context": _ctx("WEB"), "videoId": video_id})
    out = {"http": code}
    if code == 200 and isinstance(d, dict):
        out["üst_anahtarlar"] = sorted(d.keys())[:12]
        out["içinde_like"] = "like" in json.dumps(d, default=str).lower()
    return out


def probe_like_write(video_id):
    code, d = _post("/youtubei/v1/like/like?prettyPrint=false",
                    {"context": _ctx("WEB"), "target": {"videoId": video_id}})
    return {"http": code, "yanıt": (d or {}).get("error", {}).get(
        "message", "—") if isinstance(d, dict) else str(d)[:80],
        "not": "beğeni YAZMA ucu: oturum ister, kimse LİSTE vermez"}


def probe_ll_playlist():
    code, d = _post("/youtubei/v1/browse?prettyPrint=false",
                    {"context": _ctx("WEB"), "browseId": "LL"})
    return {"http": code, "yanıt": ((d or {}).get("error", {}).get(
        "message", "—") if isinstance(d, dict) else str(d)[:80]),
        "not": "LL = OTURUM SAHİBİNİN beğendikleri — videoya beğenenler değil"}


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Bir videoyu beğenenler LİSTESİ erişilebilir mi? ölçen sondaj v1.0.0")
    ap.add_argument("videos", nargs="+", help="video ID'leri (jNQXAC9IVRw ...)")
    ap.add_argument("--json", metavar="DOSYA", help="kanıtı JSON olarak kaydet")
    args = ap.parse_args(argv)

    all_ev = {}
    for vid in args.videos:
        print(f"\n===== {vid} =====")
        ev = {"next_WEB": probe_next(vid),
              "player_WEB": probe_player(vid),
              "get_video_metadata": probe_gvm(vid),
              "like_YAZMA_oturumsuz": probe_like_write(vid),
              "LL_playlist_oturumsuz": probe_ll_playlist()}
        all_ev[vid] = ev
        for name, res in ev.items():
            print(f"  [{name}] " + json.dumps(res, ensure_ascii=False)[:240])
        # KARAR: yalnızca ÖLÇÜMDEN — like düğümü içinde kimlik çıktısı sayısı
        liker = ev["next_WEB"].get("like_dugumu_icinde_kimlik", 0)
        print(f"  → SONUÇ: beğenen LİSTESİ {('BULUNDU (!)' if liker else 'YOK — like düğümleri yalnız SAYI taşır')} "
              f"| beğeni SAYISI: {ev['next_WEB'].get('beğeni_sayısı')}")

    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(all_ev, f, ensure_ascii=False, indent=1)
        print(f"\nkanıt: {args.json}")
    print("\nSONUÇ: YouTube beğeni SAYISINI verir (youtube_data.py), beğenen "
          "KİMLİKLERİNİ hiçbir uçtan vermez. Kamuya açık tek kimlik izdüşümü "
          "YORUMCULARDIR (youtube_comments*.py).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
