#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
cdp_sidecar.py — Chrome'a İKİNCİ, HAM CDP bağlantısı (tur-2'ün anahtarı).

TEŞHİS ZİNCİRİ (hepsi ham websocket testleriyle kanıtlandı)
----------------------------------------------------------
1. patchright: add_init_script + kendi CDP script'i BLOKLU (felsefesi).
2. nodriver 0.50.8: addScriptToEvaluateOnNewDocument kaydı navigasyonlarda
   sessizce çalışmıyor; run_immediate=True iphey CSP'sine takılıyor.
3. Chrome 158: --load-extension KALDIRILDI (gerçek Chrome + playwright
   chromium'unda ölçüldü) → uzantı yolu ölü.
4. Page.enable ÇAĞRILMADAN addScriptToEvaluateOnNewDocument çalışmıyor.
5. Script, yalnız KAYDI YAPAN istemcinin açtığı NAVİGASYONLARDA çalışıyor
   (playwright/nodriver navigasyonunda değil — __MINE__ testiyle kanıt).
6. playwright evaluate İZOLE DÜNYADA çalışır; DOM paylaşımlıdır.

ÇÖZÜM (attach_by_url): sayfayı benzersiz bir marker URL'ine aç (#SCARM),
/json/list'ten O target'ı bul, DOĞRUDAN target websocket'ine bağlan,
Page.enable + addScriptToEvaluateOnNewDocument + UA/TZ override kur, ve
NAVİGASYONU da sidecar yapar. Okuma/tıklama ana sürücüde kalır (DOM
paylaşımlı). Runtime.enable HİÇ çağrılmaz → hasCDP=false kalır.
"""

import json
import threading
import time
import urllib.request

import websocket


class Sidecar:
    """Tek page target'a doğrudan bağlı ham CDP istemcisi."""

    def __init__(self):
        self._ws = None
        self._id = 0
        self._lock = threading.Lock()
        self.target_id = None
        self.port = None

    # ------------------------------------------------------------ bağlanma

    @classmethod
    def attach_by_url(cls, port, url_suffix, timeout=25):
        """URL sonekiyle eşleşen page target'a doğrudan bağlan.

        Neden url soneki? /json/list'in İLK page target'ı genelde yanlış
        sekme (about:blank pencere target'ı). Marker (#SCARM) tek doğru
        sekmeyi garantiler.
        """
        deadline = time.time() + timeout
        tgt = None
        while time.time() < deadline:
            try:
                with urllib.request.urlopen(
                        f"http://127.0.0.1:{port}/json/list", timeout=5) as r:
                    targets = json.loads(r.read().decode())
                cand = [t for t in targets
                        if t.get("type") == "page"
                        and t.get("url", "").endswith(url_suffix)]
                if cand:
                    tgt = cand[0]
                    break
            except Exception:
                pass
            time.sleep(0.4)
        if not tgt:
            raise RuntimeError(f"sidecar: target bulunamadı ({url_suffix})")
        sc = cls()
        sc.port = port
        sc.target_id = tgt["id"]
        sc._ws = websocket.create_connection(
            tgt["webSocketDebuggerUrl"], timeout=15)
        sc._ws.settimeout(60)
        return sc

    # ----------------------------------------------------------------- CDP

    def send(self, method, params=None, timeout=30):
        """Komut gönder, kendi id'sinin yanıtını bekle (olayları atla)."""
        with self._lock:
            self._id += 1
            mid = self._id
            msg = {"id": mid, "method": method, "params": params or {}}
        self._ws.send(json.dumps(msg))
        deadline = time.time() + timeout
        while time.time() < deadline:
            raw = self._ws.recv()
            d = json.loads(raw)
            if d.get("id") == mid:
                if "error" in d:
                    raise RuntimeError(f"CDP hata {method}: {d['error']}")
                return d.get("result", {})
            # diğer yanıtlar/olaylar: atla
        raise TimeoutError(f"CDP zaman aşımı: {method}")

    # ---------------------------------------------------------------- kurma

    def arm(self, script=None, user_agent=None, platform=None,
            accept_language=None, timezone=None, user_agent_metadata=None):
        """Page.enable + init script + UA (+UA-CH) + TZ (hepsi bu oturumdan).

        TUR-7 DÜZELTMESİ (kanıt: worker_probe): Chrome 158 (8127.107)
        ham CDP oturumlarında addScriptToEvaluateOnNewDocument'ı yalnız
        'runImmediately' ile ateşliyor — aksi halde kayıt sessizce HİÇ
        çalışmıyor (minik __MIN__=1 testiyle kanıt: null döndü).
        runImmediately mevcut dokümanda da anında çalışır → about:blank
        arming sayfasında bir kez, sonra her navigasyonda document_start'ta.
        """
        self.send("Page.enable", {})
        if script:
            self.send("Page.addScriptToEvaluateOnNewDocument",
                      {"source": script, "runImmediately": True})
        if user_agent:
            p = {"userAgent": user_agent}
            if platform:
                p["platform"] = platform
            if accept_language:
                p["acceptLanguage"] = accept_language
            if user_agent_metadata:
                # UA-CH tam metadata (brands, platformVersion, bitness, ...)
                p["userAgentMetadata"] = user_agent_metadata
            self.send("Emulation.setUserAgentOverride", p)
        if timezone:
            self.send("Emulation.setTimezoneOverride",
                      {"timezoneId": timezone})

    def navigate(self, url):
        """Navigasyonu BİZ yapalım — init script'in çalışması için bu şart
        (kanıt: script yalnız kayıt yapan istemcinin navigasyonlarında
        document_start'ta çalışıyor)."""
        return self.send("Page.navigate", {"url": url})

    def evaluate(self, expr):
        """(test) Runtime.evaluate — Runtime.enable YOK, hasCDP=false kalır."""
        return self.send("Runtime.evaluate",
                         {"expression": expr, "returnByValue": True})

    def close(self):
        try:
            if self._ws:
                self._ws.close()
        except Exception:
            pass
        self._ws = None


def free_debug_port(lo=20000, hi=29999):
    """Boş bir debug portu bul."""
    import random
    import socket
    for _ in range(50):
        p = random.randint(lo, hi)
        s = socket.socket()
        try:
            s.bind(("127.0.0.1", p))
            s.close()
            return p
        except OSError:
            s.close()
    raise RuntimeError("boş port yok")
