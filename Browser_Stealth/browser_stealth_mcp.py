#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
browser_stealth_mcp.py — TUR-7: Browser_Stealth MCP SUNUCUSU (ajana bağlantı)
==============================================================================
antibot.md §6-8: "browser-use motoru olarak Browser_Stealth + MCP server".

Model Context Protocol (MCP) stdio sunucusu — harici bağımlılık YOK
(yalnız stdlib; newline-ayraçlı JSON-RPC 2.0). Her MCP istemcisi
(Claude Desktop / agent çerçeveleri) şu şekilde bağlanır:

    python3 /yol/Browser_Stealth/browser_stealth_mcp.py

ARAÇLAR (tools/list):
  stealth_open    {engine, vpn, url, seconds}  → bir kez aç, başlık+UA+shot
  stealth_check   {engine, vpn}                → 7-sitelik hızlı kontrol
  stealth_audit   {engine, vpn, settle}         → 13-sitelik sızıntı pili
  stealth_ip      {}                            → çıkış IP'si + ASN raporu
  profile_zoo     {n, urls, vpn}                → paralel çoklu profil ajanları
  methods_lookup  {keyword}                     → METHODS.md arama

Ayarlanabilir motorlar: patchright-god (varsayılan), nodriver-god,
patchright-lvp, camoufox, patchright-ultra, nodriver-hard, ... (resolve_engine).
Not: sunucu tek istemceye hizmet eder; araç çağrıları senkron koşar.
"""
import datetime
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

METHODS_PATH = os.path.join(HERE, "METHODS.md")

TOOLS = [
    {
        "name": "stealth_open",
        "description": "Gizli tarayıcı aç: URL'ye git, başlık/UA/ekran "
                       "görüntüsü al. Motor: patchright-god önerilir.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "url": {"type": "string"},
                "engine": {"type": "string",
                           "default": "patchright-god"},
                "vpn": {"type": "string", "default": "opera",
                        "enum": ["opera", "warp", "hola", "none"]},
                "seconds": {"type": "number", "default": 8},
            },
            "required": ["url"],
        },
    },
    {
        "name": "stealth_check",
        "description": "7-sitelik hızlı antibot kontrolü (sannysoft, botd, "
                       "browserscan, tlspeet, ipwho, iphey, pixelscan).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "engine": {"type": "string", "default": "patchright-god"},
                "vpn": {"type": "string", "default": "opera"},
            },
        },
    },
    {
        "name": "stealth_audit",
        "description": "13-sitelik tam sızıntı pili + bypass skoru + "
                       "hangi sinyalin nerede yakalandığı teşhisi.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "engine": {"type": "string", "default": "patchright-god"},
                "vpn": {"type": "string", "default": "opera"},
                "settle": {"type": "number", "default": None},
            },
        },
    },
    {
        "name": "stealth_ip",
        "description": "Mevcut çıkış IP'si, ASN, konum, hosting işareti.",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "profile_zoo",
        "description": "N tane paralel izole ajan (kalıcı profiller) "
                       "doğar ve URL listesini gezinir.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "n": {"type": "number", "default": 3},
                "urls": {"type": "array", "items": {"type": "string"}},
                "vpn": {"type": "string", "default": "opera"},
            },
        },
    },
    {
        "name": "methods_lookup",
        "description": "METHODS.md içinde anahtar kelime ara (yöntem "
                       "bilgi tabanı: 25+ bölüm).",
        "inputSchema": {
            "type": "object",
            "properties": {"keyword": {"type": "string"}},
            "required": ["keyword"],
        },
    },
    {
        "name": "stealth_request",
        "description": "TUR-9: Chrome-TLS'li HIZLI istek (curl_cffi, JA4 "
                       "birebir) veya JS-challenge'ı gizli tarayıcıda ÇÖZÜP "
                       "oturumu request'e taşı (solve→get hibrit). "
                       "action: get|solve|check.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {"type": "string", "enum": ["get", "solve", "check"],
                            "default": "get"},
                "url": {"type": "string"},
                "vpn": {"type": "string", "default": "opera"},
                "engine": {"type": "string", "default": "ungoogled-god"},
                "session": {"type": "string", "description": "solve çıktısı "
                             "session.json yolu (get ile birlikte)"},
            },
            "required": ["action"],
        },
    },
    {
        "name": "stealth_engines",
        "description": "TÜM kullanılabilir motorların listesi + ne zaman "
                       "hangi motorun seçileceği karar notları (TUR-9 dahil: "
                       "ungoogled-god, shard-god, sbase-uc, invisible-fox, "
                       "rebrowser-hard, mullvad, camoufox, patchright-god...).",
        "inputSchema": {"type": "object", "properties": {}},
    },
]


def _out(obj):
    sys.stdout.write(json.dumps(obj, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def _result_text(text):
    return {"content": [{"type": "text", "text": text}]}


def tool_open(args):
    import time
    import stealth_combo as sc
    import lvp_persona
    engine = args.get("engine", "patchright-god")
    vpn = args.get("vpn", "opera")
    url = args["url"]
    seconds = int(args.get("seconds", 8))
    proxy = sc.VPNS.get(vpn) if vpn and vpn != "none" else None
    eng = sc.resolve_engine(engine)
    sess = eng(proxy, "windows")
    try:
        sess.goto(url, settle=0)
        for _ in range(seconds):
            time.sleep(1)
        body = ""
        try:
            if getattr(sess, "page", None) is not None:
                body = sess.page.evaluate(
                    "() => document.body.innerText") or ""
            else:
                body = sess.loop.run_until_complete(
                    sess.tab.evaluate("document.body.innerText")) or ""
        except Exception:
            pass
        return _result_text(json.dumps({
            "engine": engine, "vpn": vpn, "url": url,
            "title_hint": body[:300]}, ensure_ascii=False))
    finally:
        sess.close()


def tool_check(args):
    import stealth_combo as sc
    import lvp_persona
    engine = args.get("engine", "patchright-god")
    vpn = args.get("vpn", "opera")
    proxy = sc.VPNS.get(vpn) if vpn and vpn != "none" else None
    res = sc.run_check(engine, proxy)
    ok = sum(1 for v in res.values() if v.get("ok") is True)
    lines = [f"{engine}+{vpn}: {ok}/7"]
    for k, v in res.items():
        lines.append(f"  {k:12s} {'PASS' if v.get('ok') else 'FAIL'} "
                     f"{str(v.get('score'))[:60]}")
    return _result_text("\n".join(lines))


def tool_audit(args):
    import godmode_audit
    engine = args.get("engine", "patchright-god")
    vpn = args.get("vpn", "opera")
    settle = args.get("settle")
    rep = godmode_audit.audit(engine, vpn, os.path.join(HERE, "evidence", "godmode_audit"), settle)
    b = rep["bypass"]
    lines = [f"BYPASS: {b['passed']}/{b['known']} "
             f"({(b['rate'] or 0) * 100:.0f}%) — {b['total_sites']} site"]
    for k, s in rep["sites"].items():
        v = s.get("verdict", {})
        mark = {"True": "PASS", "False": "FAIL"}.get(str(v.get("pass")), " ·  ")
        lines.append(f"  {mark} {k:12s} {', '.join(v.get('signals') or [])[:60]}")
    return _result_text("\n".join(lines))


def tool_ip(_args):
    import urllib.request
    try:
        with urllib.request.urlopen(
                "https://ipwho.is/", timeout=15) as r:
            d = json.loads(r.read().decode())
        return _result_text(json.dumps({
            "ip": d.get("ip"), "asn": d.get("connection", {}).get("asn"),
            "org": d.get("connection", {}).get("org"),
            "country": d.get("country"), "city": d.get("city")},
            ensure_ascii=False))
    except Exception as e:
        return _result_text(f"IP sorgusu hatası: {e}")


def tool_zoo(args):
    import profile_zoo
    n = int(args.get("n", 3))
    urls = args.get("urls") or ["https://bot.sannysoft.com/"]
    vpn = args.get("vpn", "opera")
    rep = profile_zoo.spawn(n, urls, vpn, tag="mcp")
    s = rep["summary"]
    return _result_text(
        f"PROFILE ZOO: {s['agents_ok']}/{n} ajan sağlıklı, "
        f"{s['urls_ok']}/{s['urls_total']} url tamam")


def tool_methods(args):
    kw = args.get("keyword", "")
    if not kw or not os.path.exists(METHODS_PATH):
        return _result_text("anahtar kelime yok / METHODS.md bulunamadı")
    hits = []
    pat = re.compile(re.escape(kw), re.I)
    with open(METHODS_PATH, encoding="utf-8") as f:
        for ln, line in enumerate(f, 1):
            if pat.search(line):
                hits.append(f"{ln}: {line.strip()[:120]}")
                if len(hits) >= 25:
                    break
    return _result_text("\n".join(hits) or "eşleşme yok")


def tool_request(args):
    """TUR-9: request_stealth.py köprüsü — get/solve/check."""
    action = args.get("action", "get")
    vpn = args.get("vpn", "opera")
    engine = args.get("engine", "ungoogled-god")
    url = args.get("url")
    session = args.get("session")
    cmd = [sys.executable, os.path.join(HERE, "request_stealth.py"), action]
    if action == "get" and url:
        cmd += [url, "--proxy", vpn, "--json"]
        if session:
            cmd += ["--session", session]
    elif action == "solve" and url:
        cmd += [url, "--engine", engine, "--proxy", vpn,
                "--out", os.path.join(os.getcwd(), "session.json")]
    elif action == "check":
        cmd += ["--proxy", vpn, "--json"]
    else:
        return _result_text("action=get|solve|check + url gerekli")
    try:
        r = subprocess.run(cmd, capture_output=True, text=True,
                           timeout=240, cwd=HERE)
        tail = (r.stdout or r.stderr)[-1500:]
        return _result_text(f"RC={r.returncode}\n{tail}")
    except subprocess.TimeoutExpired:
        return _result_text("zaman aşımı (240s) — solve modunda artır")


def tool_engines(args):
    """TUR-9: tüm motorlar + karar notları."""
    import stealth_combo as sc
    import browser_zoo      # noqa: F401
    import tur9_zoo         # noqa: F401
    notes = {
        "camoufox": "ŞAMPİYON 7/7×3 (WARP/Hola/Opera) — Firefox C++ motor",
        "patchright-god": "günlük iş atı: sannysoft 57/57, 0 FAIL",
        "ungoogled-god": "TUR-9: upstream ungoogled + tam god yığını (kullanıcı tarifi)",
        "shard-god": "TUR-9: C++ motor + p0f TCP sahteciliği (TLS/TCP duvarı)",
        "sbase-uc": "TUR-9: SeleniumBase UC — CF Turnstile canlı çözer",
        "invisible-fox": "TUR-9: Firefox motor-seviye ~200 alan, headless-safe",
        "rebrowser-hard": "TUR-9: rebrowser CDP yamaları + SC2 v5",
        "mullvad": "TUR-9: RFP referans (herkes-aynı parmak izi)",
        "nodriver-god": "CDP-saf, chromedriver'sız",
    }
    rows = [f"- {k}: {notes.get(k, '')}" for k in sorted(sc.ALL_ENGINES)]
    return _result_text("MOTORLAR (" + str(len(sc.ALL_ENGINES)) + "):\n"
                        + "\n".join(rows))


TOOL_FN = {
    "stealth_open": tool_open,
    "stealth_check": tool_check,
    "stealth_audit": tool_audit,
    "stealth_ip": tool_ip,
    "profile_zoo": tool_zoo,
    "methods_lookup": tool_methods,
    "stealth_request": tool_request,
    "stealth_engines": tool_engines,
}


def handle(msg):
    m = msg.get("method", "")
    rid = msg.get("id")
    if m == "initialize":
        return {"jsonrpc": "2.0", "id": rid, "result": {
            "protocolVersion": "2024-11-05",
            "capabilities": {"tools": {}},
            "serverInfo": {"name": "browser-stealth",
                           "version": "1.0.0",
                           "detail": "AI_TOOLS Browser_Stealth MCP (tur-7)"}}}
    if m == "notifications/initialized":
        return None                      # bildirim → yanıt yok
    if m == "ping":
        return {"jsonrpc": "2.0", "id": rid, "result": {}}
    if m == "tools/list":
        return {"jsonrpc": "2.0", "id": rid,
                "result": {"tools": TOOLS}}
    if m == "tools/call":
        name = msg.get("params", {}).get("name", "")
        args = msg.get("params", {}).get("arguments", {}) or {}
        fn = TOOL_FN.get(name)
        if not fn:
            return {"jsonrpc": "2.0", "id": rid, "error": {
                "code": -32601, "message": f"bilinmeyen araç: {name}"}}
        try:
            return {"jsonrpc": "2.0", "id": rid, "result": fn(args)}
        except Exception as e:
            return {"jsonrpc": "2.0", "id": rid, "result": {
                "content": [{"type": "text",
                             "text": f"HATA: {type(e).__name__}: {e}"}],
                "isError": True}}
    if rid is not None:
        return {"jsonrpc": "2.0", "id": rid, "error": {
            "code": -32601, "message": f"bilinmeyen metod: {m}"}}
    return None


def main():
    """stdio döngüsü: her satır bir JSON-RPC mesajı (MCP stdio taşıması)."""
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except json.JSONDecodeError:
            continue
        try:
            resp = handle(msg)
        except Exception as e:               # asla ölme — protokol şartı
            resp = {"jsonrpc": "2.0",
                    "id": msg.get("id"),
                    "error": {"code": -32603, "message": str(e)[:200]}}
        if resp is not None:
            _out(resp)


if __name__ == "__main__":
    main()
