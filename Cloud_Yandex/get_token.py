#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
get_token.py — Yandex Disk OAuth token alma yardımcısı (tek dosya, stdlib).

Hangi kimlik ne işe yarar (gerçek API üzerinde test edilmiştir):
  - ClientID + Client secret : Disk'e erişemez. Bunlarla alınan "app token"
    kullanıcı verisine yetkisizdir (Disk API 401 döner). Yalnızca OAuth
    akışlarında kullanılırlar.
  - Tarayıcı cookie'ları      : cloud-api.yandex.net'e DOĞRUDAN gönderilemez
    (401). ANCAK oauth.yandex.com.tr'deki yetkilendirme sayfasında geçerlidir:
    bu script cookie'lerle onay formunu otomatik onaylayıp GERÇEK bir OAuth
    token üretir.
  - OAuth token (y0__...)     : Disk API'nin kabul ettiği tek şey budur.

Kullanım:

1) OTOMATİK — tarayıcı cookie'leriyle (önerilen):
     python3 get_token.py --cookies cookies.json
   cookies.json biçimlerinden herhangi biri kabul edilir:
     * {" .yandex.com.tr": {"Session_id": "...", ...}}   (tarayıcıdan kopya)
     * {"Session_id": "...", ...}                        (düz sözlük)
     * "Session_id=...; yandex_login=..."                (çıplak cookie satırı)
   Token alınır -> yandex_token.txt dosyasına yazılır -> Disk API ile
   doğrulanır (kota + kullanıcı bilgisi basılır).

2) MANUEL — tarayıcıyla:
     python3 get_token.py            # yetkilendirme URL'sini yazdırır
     # Tarayıcıda URL'yi aç, giriş yap, izin ver; adres çubuğundaki SON URL'yi
     # kopyala (içinde #access_token=... vardır) ve şununla işle:
     python3 get_token.py --paste    # URL'yi (veya token'ı) yapıştır

Bayraklar:
  --cookies DOSYA   cookie dosyasından otomatik akış
  --client-id ID    varsayılan uygulama yerine başka OAuth uygulaması
  --all-scopes      yalnızca disk izinleri yerine uygulamanın TÜM izinlerini
                    onayla (varsayılan: sadece cloud_api:disk.* — daha güvenli)
  --host HOST       oauth sunucusu (otomatik: cookie alanından; ör. yandex.com.tr)
  --out DOSYA       token'ı farklı dosyaya yaz (öntanımlı: yandex_token.txt)
  --no-save         token'ı dosyaya yazma, sadece ekrana yaz
"""

import argparse
import http.client
import json
import os
import re
import sys
import urllib.parse

DEFAULT_CLIENT_ID = "86b6fc45ef624e86a7cae043eb78aa60"
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/138.0.0.0 Safari/537.36")
API = "https://cloud-api.yandex.net"


# --------------------------------------------------------------------------
# Minimal HTTP istemcisi (cookie kavanozlu, yönlendirmeyi otomatik izlemez)
# --------------------------------------------------------------------------

class TinyClient(object):
    def __init__(self, cookies=None):
        self.cookies = dict(cookies or {})

    def _cookie_header(self):
        return "; ".join("%s=%s" % kv for kv in self.cookies.items())

    def _absorb_set_cookies(self, headers):
        for k, v in headers:
            if k.lower() != "set-cookie":
                continue
            first = v.split(";", 1)[0]
            if "=" in first:
                name, _, val = first.partition("=")
                self.cookies[name.strip()] = val.strip()

    def request(self, method, url, body=None, extra_headers=None,
                timeout=30):
        u = urllib.parse.urlsplit(url)
        conn_cls = (http.client.HTTPSConnection if u.scheme != "http"
                    else http.client.HTTPConnection)
        conn = conn_cls(u.hostname, u.port or (443 if u.scheme != "http" else 80),
                        timeout=timeout)
        path = u.path or "/"
        if u.query:
            path += "?" + u.query
        headers = {"User-Agent": UA, "Accept": "*/*"}
        if self.cookies:
            headers["Cookie"] = self._cookie_header()
        if extra_headers:
            headers.update(extra_headers)
        if body is not None:
            headers["Content-Type"] = "application/x-www-form-urlencoded"
            body = urllib.parse.urlencode(body, doseq=True).encode("utf-8")
            headers["Content-Length"] = str(len(body))
        conn.request(method, path, body=body, headers=headers)
        r = conn.getresponse()
        data = r.read()
        hdrs = r.getheaders()
        status = r.status
        conn.close()
        self._absorb_set_cookies(hdrs)
        return status, [(k.lower(), v) for k, v in hdrs], \
            data.decode("utf-8", "replace")


def hdr_get(headers, name):
    for k, v in headers:
        if k == name:
            return v
    return None


# --------------------------------------------------------------------------
# Cookie dosyası okuma (üç biçimi de destekler)
# --------------------------------------------------------------------------

def load_cookies(path):
    raw = open(path, encoding="utf-8").read().strip()
    cookies = {}
    domain_hint = None
    # 1) JSON denemesi
    try:
        data = json.loads(raw)
    except ValueError:
        data = None
    if isinstance(data, dict):
        for key, val in data.items():
            if isinstance(val, dict):          # {".yandex.com.tr": {...}}
                domain_hint = domain_hint or key
                cookies.update(val)
            elif isinstance(val, str) and "=" not in key and \
                    key.lower() in ("cookie", "cookies"):
                for pair in val.split(";"):    # {"cookie": "k=v; k2=v2"}
                    if "=" in pair:
                        n, _, v = pair.partition("=")
                        cookies[n.strip()] = v.strip()
            else:                              # {"Session_id": "..."}
                cookies[key] = val
    else:                                      # "k=v; k2=v2" metni
        for pair in raw.replace("\n", ";").split(";"):
            if "=" in pair:
                n, _, v = pair.partition("=")
                cookies[n.strip()] = v.strip()
    cookies.pop("yandex_360_session_exp_cache", None)
    if not cookies:
        raise SystemExit("Cookie dosyasında geçerli veri yok: %s" % path)
    return cookies, domain_hint


def oauth_host_for(domain_hint, override):
    if override:
        return override
    d = (domain_hint or "").lower()
    if "yandex.com.tr" in d:
        return "yandex.com.tr"
    if "yandex.ru" in d:
        return "yandex.ru"
    return "yandex.com"


# --------------------------------------------------------------------------
# Otomatik akış: authorize -> consent -> token
# --------------------------------------------------------------------------

def parse_consent_form(html_text):
    """AuthorizeApp formunu çözümler: (action, fields, scopes_all,
    scopes_checked) döndürür; form yoksa None."""
    import html as htmlmod
    m = re.search(r'<form class="AuthorizeApp-form".*?</form>',
                  html_text, re.S)
    if not m:
        return None
    form = m.group(0)
    action = re.search(r'action="([^"]+)"', form).group(1)
    fields, all_sc, checked = [], [], []
    for tag in re.finditer(r"<input[^>]+>", form):
        t = tag.group(0)
        name = (re.search(r'name="([^"]*)"', t) or [None, ""])[1]
        val = htmlmod.unescape((re.search(r'value="([^"]*)"', t) or
                                [None, ""])[1])
        if not name:
            continue
        if name == "granted_scopes":
            all_sc.append(val)
            if "checked" in t:
                checked.append(val)
        else:
            fields.append((name, val))
    return action, fields, all_sc, checked


def extract_token_from_response(client, status, headers, body):
    """30x zincirini elle izler; URL ya da gövdedeki access_token'ı arar."""
    for _ in range(8):
        m = re.search(r"access_token=([A-Za-z0-9_\-\.]+)",
                      hdr_get(headers, "location") or "")
        if m:
            return m.group(1)
        if status not in (301, 302, 303, 307, 308):
            break
        loc = hdr_get(headers, "location")
        if not loc:
            break
        status, headers, body = client.request("GET", loc)
    m = (re.search(r"#access_token=([A-Za-z0-9_\-\.]+)", body) or
         re.search(r"access_token=([A-Za-z0-9_\-\.]+)", body) or
         re.search(r"(y0__[A-Za-z0-9_\-]{20,})", body))
    return m.group(1) if m else None


def run_cookie_flow(cookies, client_id, host, all_scopes, quiet=False):
    base = "https://oauth." + host
    client = TinyClient(cookies)

    # 1) Yetkilendirme sayfası (giriş yapılmış olmalı)
    status, headers, body = client.request(
        "GET", base + "/authorize?response_type=token&client_id=" + client_id,
        extra_headers={"Accept": "text/html"})
    if status in (301, 302, 303, 307, 308):
        raise SystemExit(
            "Oturum bulunamadı: cookie'ler geçersiz veya süresi dolmuş "
            "(login sayfasına yönlendirildi). Tarayıcıdan cookie'leri "
            "güncelleyip tekrar deneyin.")
    if status != 200:
        raise SystemExit("authorize sayfası HTTP %s döndü" % status)

    parsed = parse_consent_form(body)
    if not parsed:
        # Form yoksa sayfa belki zaten token'a yönlendirmiştir
        tok = extract_token_from_response(client, status, headers, body)
        if tok:
            return tok
        open("authorize_debug.html", "w", encoding="utf-8").write(body)
        raise SystemExit(
            "Onay formu bulunamadı (authorize_debug.html kaydedildi). "
            "Cookie'ler oturum açmış görünüyor mu kontrol edin.")
    action, fields, all_scopes_list, checked = parsed

    disk_scopes = [s for s in all_scopes_list
                   if s.startswith("cloud_api:disk")]
    missing = [s for s in ("cloud_api:disk.read", "cloud_api:disk.write",
                           "cloud_api:disk.info") if s not in all_scopes_list]
    if missing:
        print("UYARI: uygulama şu izinleri istemiyor: %s" % ", ".join(missing))
        print("  oauth.%s -> uygulamayı düzenle -> Yandex.Disk REST API "
              "bölümünden bu izinleri işaretleyip kaydedin." % host)
    selected = all_scopes_list if all_scopes else (
        checked + [s for s in disk_scopes if s not in checked])
    if not selected:
        selected = list(all_scopes_list)

    # 2) Onay formunu gönder
    data = list(fields) + [("granted_scopes", s) for s in selected]
    referer = base + "/authorize?response_type=token&client_id=" + client_id
    status2, headers2, body2 = client.request(
        "POST", action if action.startswith("http") else base + action,
        body=data,
        extra_headers={"Referer": referer, "Origin": base})

    token = extract_token_from_response(client, status2, headers2, body2)
    if token:
        return token

    # 3) Düşen seçimle (yalnız disk izinleri) olmadıysa tüm izinlerle tekrar
    if not all_scopes:
        print("Disk izinleriyle onay alınamadı; tüm izinlerle tekrar "
              "deneniyor...")
        return run_cookie_flow(client.cookies, client_id, host, True, quiet)
    open("allow_debug.html", "w", encoding="utf-8").write(body2)
    raise SystemExit("Token alınamadı (allow_debug.html kaydedildi).")


# --------------------------------------------------------------------------
# Token doğrulama + kaydetme
# --------------------------------------------------------------------------

def verify_token(token):
    c = TinyClient()
    status, headers, body = c.request(
        "GET", API + "/v1/disk/",
        extra_headers={"Authorization": "OAuth " + token})
    if status != 200:
        return None, "HTTP %s: %s" % (status, body[:150])
    d = json.loads(body)
    return d, None


def save_token(token, out_path, no_save):
    masked = token[:10] + "..." + token[-6:]
    if no_save:
        print("Token (kaydedilmedi): %s" % token)
        return
    with open(out_path, "w") as f:
        f.write(token + "\n")
    print("Token kaydedildi: %s  (%s)" % (out_path, masked))
    print("yandex_tool.py bu dosyayı otomatik bulur; hemen kullanabilirsiniz:")
    print("  python3 yandex_tool.py info")


# --------------------------------------------------------------------------
# Manuel mod
# --------------------------------------------------------------------------

MANUAL_HELP = """\
Tarayıcıyla token almak için:

1. Şu adresi açın (gerekirse Yandex hesabınıza giriş yapın):
   %(url)s
2. İzin ekranında onay verin.
3. Tarayıcının adres çubuğundaki SON adresi kopyalayın; şuna benzer:
   https://oauth.yandex.com/verification_code#access_token=y0__...
4. Şu komutu çalıştırıp URL'yi (veya yalnızca token'ı) yapıştırın:
   python3 get_token.py --paste
"""


def manual_url(client_id, host):
    return ("https://oauth.%s/authorize?response_type=token&client_id=%s"
            % (host, client_id))


def parse_pasted(text):
    text = text.strip()
    m = (re.search(r"access_token=([A-Za-z0-9_\-\.]+)", text) or
         re.search(r"^(y0__[A-Za-z0-9_\-]{20,})$", text) or
         re.search(r"(y0__[A-Za-z0-9_\-]{20,})", text))
    return m.group(1) if m else None


# --------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(
        description="Yandex Disk OAuth token alma yardımcısı")
    ap.add_argument("--cookies", help="tarayıcı cookie dosyası (otomatik akış)")
    ap.add_argument("--client-id", default=DEFAULT_CLIENT_ID)
    ap.add_argument("--all-scopes", action="store_true",
                    help="yalnız disk izinleri yerine tüm izinleri onayla")
    ap.add_argument("--host", help="oauth sunucusu (ör. yandex.com.tr)")
    ap.add_argument("--out", default="yandex_token.txt")
    ap.add_argument("--no-save", action="store_true")
    ap.add_argument("--paste", action="store_true",
                    help="tarayıcıdan kopyalanan URL/token'ı oku")
    a = ap.parse_args()

    if a.paste:
        print("Tarayıcıdan gelen URL'yi veya token'ı yapıştırın:")
        token = parse_pasted(sys.stdin.readline())
        if not token:
            raise SystemExit("İçinde access_token / y0__... bulunamadı.")
    elif a.cookies:
        cookies, domain_hint = load_cookies(a.cookies)
        host = oauth_host_for(domain_hint, a.host)
        print("Cookie'lerle otomatik akış başlıyor (oauth.%s)..." % host)
        token = run_cookie_flow(cookies, a.client_id, host, a.all_scopes)
    else:
        host = a.host or "yandex.com.tr"
        print(MANUAL_HELP % {"url": manual_url(a.client_id, host)})
        return 0

    print("Token alındı: %s" % (token[:10] + "..." + token[-6:]))
    info, err = verify_token(token)
    if err:
        print("DOĞRULAMA BAŞARISIZ: %s" % err)
        return 2
    used = info.get("used_space", 0) / 2 ** 30
    total = info.get("total_space", 0) / 2 ** 30
    print("Doğrulandı: %s kullanılmış / %.2f GB toplam alan"
          % ("%.2f GB" % used, total))
    save_token(token, a.out, a.no_save)
    return 0


if __name__ == "__main__":
    sys.exit(main() or 0)
