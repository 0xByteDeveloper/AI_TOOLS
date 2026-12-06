#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
TEXT_TO_VOICE v1.1.0 — ücretsiz metin→ses motorları TEK araçta (AI/Python sürümü)

YouTube panel v1.5.2'deki seslendirme yöntemleri (Edge Nöral + Google Klasik TTS)
buraya taşındı ve yeni motorlarla genişletildi:

  edge        S   Microsoft Edge Nöral (Azure sinir sesleri) — anahtarsız, ücretsiz
                  315 ses / 75 dil (TR: Ahmet, Emel). Ham WebSocket + Sec-MS-GEC v2.
  gemini      S   Google Gemini 3.8/2.5 TTS — API anahtarı (AI Studio ücretsiz kotası),
                  130+ dil (TR dahil), 30 stüdyo sesi, stil kontrolü
  elevenlabs  S   ElevenLabs multilingual v2 — API anahtarı, 10.000 kredi/ay ücretsiz
  openai      S   OpenAI TTS (ÜCRETLİ — ~$15/1M karakter; "ChatGPT ücretsiz sesli
                  sohbet" API olarak AÇIK DEĞİLDİR; bu uç ödeme ister — referans için)
  groq        A   Groq x CanopyLabs Orpheus — API anahtarı (ücretsiz kota), EN/AR
  ttsmp3      A   ttsmp3.com (AWS Polly sesleri; TR: Filiz) — anahtarsız, günlük kotalı
  kokoro      A   Kokoro-82M (yerel, çevrimdışı, Apache-2.0) — EN+8 dil (TR yok)
  piper       A-  Piper (yerel, çevrimdışı) — hızlı CPU; TR: tr_TR-dfki-medium
  gtranslate  B+  Google Klasik TTS (translate_tts) — anahtarsız, 40+ dil, robotik ton
  espeak      C   eSpeak-NG (yerel, çevrimdışı) — her dil ama robotik (TR zayıf)

v1.1.0 YENİ motorlar (anahtarlı ücretsiz kota):
  deepgram    A   Deepgram Aura-2 — $200 ücretsiz kredi (console.deepgram.com);
                  EN sesleri, düşük gecikme, 200+ dilde STT ile aynı konsol
  googlecloud S   Google Cloud TTS (WaveNet/Chirp3) — 1M karakter/ay ücretsiz kota;
                  TR: WaveNet A-E + Standard (tr-TR); --list-voices googlecloud

Kullanım:
  python3 text_to_voice.py "Merhaba dünya"                        # edge/Ahmet (TR)
  python3 text_to_voice.py "Hello world" -e edge -v en-US-AriaNeural
  python3 text_to_voice.py "Cümleler." -e gtranslate -l tr
  python3 text_to_voice.py "Metin." -e ttsmp3 -v Filiz
  python3 text_to_voice.py "Kitap oku." --file kitap.txt -o kitap.mp3
  python3 text_to_voice.py -e gemini -v Kore --api-key AIza... "Merhaba"
  python3 text_to_voice.py --list-engines
  python3 text_to_voice.py --list-voices edge
  python3 text_to_voice.py --json "..."        # makine tarafından okunur çıktı

Kütüphane olarak:
  from text_to_voice import synthesize
  r = synthesize("Merhaba", engine="edge", voice="tr-TR-EmelNeural")
  open(r["file"], "wb")  # veya r["audio"] baytları
"""
from __future__ import annotations

import argparse
import base64
import json
import os
import re
import socket
import ssl
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

__version__ = "1.1.0"

# ======================================================================
# Ortak: yeniden denemeli HTTP (429/5xx → üstel geri çekilme)
# ======================================================================

_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
       "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")


def _retry_urlopen(req, timeout=30, tries=3, backoff=(0.5, 1.5, 4.0)):
    """urlopen + 429/5xx için üstel geri çekilme (v1.5.1 dersleri)."""
    last = None
    for i in range(tries):
        try:
            return urllib.request.urlopen(req, timeout=timeout)
        except urllib.error.HTTPError as e:
            if e.code == 429 or e.code >= 500:
                last = e
                if i + 1 < tries:
                    time.sleep(backoff[min(i, len(backoff) - 1)])
                    continue
            raise
        except (urllib.error.URLError, socket.timeout, ConnectionError, ssl.SSLError) as e:
            last = e
            if i + 1 < tries:
                time.sleep(backoff[min(i, len(backoff) - 1)])
                continue
            raise
    raise last


def _save(path, data):
    with open(path, "wb") as f:
        f.write(data)
    return path


# ======================================================================
# gecv2 — Sec-MS-GEC v2 DRM anahtarı (yt_tts.cpp'teki kendi C++ portumun
# Python geri çevirisi; protokol tanımı, kırma değil). Edge ucu bunu ister.
# ======================================================================

_U32 = 0xFFFFFFFF

_INIT = [0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A,
         0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19]
_STATE = [0xFD9FBEA2, 0x91243CE7, 0xBE499094, 0xCD2E1E0A,
          0x6C006F49, 0x04BD35AB, 0xFEB0A7E4, 0x03EFFBD2]
_SCHED = [0xEB24BF9E, 0x1558691F, 0xA0C09EE2, 0x0CFA32BA, 0xA622EE8C, 0xD1DD9491,
          0xC0DD25A0, 0xF9E70AB6, 0xF0C31573, 0x7058CE4E, 0x7188E606, 0x00E5AB33,
          0xD258B060, 0x72766564]
_ROUND = [0x428A2F98, 0x71374491, 0xB5C0FBCF, 0xE9B5DBA5, 0x3956C25B, 0x59F111F1,
          0x923F82A4, 0xAB1C5ED5, 0xD807AA98, 0x12835B01, 0x243185BE, 0x550C7DC3,
          0x72BE5D74, 0x80DEB1FE, 0x9BDC06A7, 0xC19BF174, 0xE49B69C1, 0xEFBE4786,
          0x0FC19DC6, 0x240CA1CC, 0x2DE92C6F, 0x4A7484AA, 0x5CB0A9DC, 0x76F988DA,
          0x983E5152, 0xA831C66D, 0xB00327C8, 0xBF597FC7, 0xC6E00BF3, 0xD5A79147,
          0x06CA6351, 0x14292967, 0x27B70A85, 0x2E1B2138, 0x4D2C6DFC, 0x53380D13,
          0x650A7354, 0x766A0ABB, 0x81C2C92E, 0x92722C85, 0xA2BFE8A1, 0xA81A664B,
          0xC24B8B70, 0xC76C51A3, 0xD192E819, 0xD6990624, 0xF40E3585, 0x106AA070,
          0x19A4C116, 0x1E376C08, 0x2748774C, 0x34B0BCB5, 0x391C0CB3, 0x4ED8AA4A,
          0x5B9CCA4F, 0x682E6FF3, 0x748F82EE, 0x78A5636F, 0x84C87814, 0x8CC70208,
          0x90BEFFFA, 0xA4506CEB, 0xBEF9A3F7, 0xC67178F2]
_ADJUST = 0xC9DC06A7
_SIG0_ADJ = 0x059C0B80
_SIG1_ADJ = 0x000B92C0

_CS64_COEFF = [(0xE82E91B1, 0xB32700D0), (0x44DE24C6, 0x88DFF51D), (0x3BEB65BC, 0x29514038),
               (0xC89C5933, 0xB328CBDF), (0x8D1EC211, 0xD405B4D5), (0x314EF5D5, 0x26E55F3C),
               (0xE92491B1, 0x607801C6), (0xF0A5B9D5, 0x82B2C1FB), (0x06064CF3, 0xFA51A3DA),
               (0xDA79FA60, 0x207CC464), (0xBED20560, 0x3C3C74F3), (0x89F9C9F8, 0xD2D14B61),
               (0x35FA38C6, 0xBB04A2C1), (0xCB49E3C6, 0xC5626167)]
_CS64_FACTOR = 0x82893933
_CS64_ADJ0 = 0xF2F90B1A
_CS64_ADJ1 = 0x0B1A0000


def _rotr32(v, n):
    return ((v >> n) | (v << (32 - n))) & _U32


def _rol16(v):
    return ((v << 16) | (v >> 16)) & _U32


def _sigma0(v):
    return _rotr32(v, 7) ^ _rotr32(v, 18) ^ (v >> 3)


def _sigma1(v):
    return _rotr32(v, 17) ^ _rotr32(v, 19) ^ (v >> 10)


def _expand_schedule(words, first_word):
    for i in range(first_word, 64):
        v = (_sigma1(words[i - 2]) + words[i - 7] +
             _sigma0(words[i - 15]) + words[i - 16]) & _U32
        words.append(v)


def _rounds(st, words, first_round, use_block):
    """Özel başlangıç durumu + tur sabitleriyle SHA-256 sıkıştırması."""
    a, b, c, d, e, f, g, h = st
    for i in range(first_round, 64):
        k = _ADJUST if (use_block and i == 14) else _ROUND[i]
        s1 = _rotr32(e, 6) ^ _rotr32(e, 11) ^ _rotr32(e, 25)
        ch = (e & f) ^ (~e & g)
        t1 = (h + s1 + ch + k + words[i]) & _U32
        s0 = _rotr32(a, 2) ^ _rotr32(a, 13) ^ _rotr32(a, 22)
        maj = (a & b) ^ (a & c) ^ (b & c)
        t2 = (s0 + maj) & _U32
        h, g, f, e = g, f, e, (d + t1) & _U32
        d, c, b, a = c, b, a, (t1 + t2) & _U32
    return [a, b, c, d, e, f, g, h]


def _sha256_init7(salt):
    """İlk 7 bayt (tuz) ile başlangıç durumu."""
    words = [0] * 14
    words.append((salt[0] << 16) | (salt[1] << 8) | salt[2])
    words.append((salt[3] << 24) | (salt[4] << 16) | (salt[5] << 8) | salt[6])
    for i in range(16, 30):
        value = _SCHED[i - 16]
        if i - 2 >= 14:
            s1 = _sigma1(words[i - 2])
            if i == 16:
                s1 ^= _SIG1_ADJ
            value = (value + s1) & _U32
        if i - 7 >= 14:
            value = (value + words[i - 7]) & _U32
        if i - 15 >= 14:
            s0 = _sigma0(words[i - 15])
            if i == 29:
                s0 ^= _SIG0_ADJ
            value = (value + s0) & _U32
        words.append(value & _U32)
    words.append((_sigma1(words[28]) + words[23] + _sigma0(words[15]) +
                  words[14] + _ADJUST + _U32 + 1 - _ROUND[14]) & _U32)
    _expand_schedule(words, 31)
    work = _rounds(_STATE, words, 14, True)
    return [(_INIT[i] + work[i]) & _U32 for i in range(8)]


def _sha256_digest_salted(data: bytes):
    """Tuzlanmış SHA-256 (tek/çok blok) → 32 bayt."""
    state = _sha256_init7(data[:7])
    length = 57 + len(data)
    padded = data[7:]
    padded += b"\x80"
    zeros = ((55 - length) % 64 + 64) % 64
    padded += b"\x00" * zeros
    padded += ((length * 8).to_bytes(8, "big"))
    for off in range(0, len(padded), 64):
        block = padded[off:off + 64]
        words = [int.from_bytes(block[i * 4:i * 4 + 4], "big") for i in range(16)]
        _expand_schedule(words, 16)
        work = _rounds(state, words, 0, False)
        state = [(state[i] + work[i]) & _U32 for i in range(8)]
    out = bytearray()
    for s in state:
        out += s.to_bytes(4, "big")
    return bytes(out)


def _words_le4_even(data: bytes):
    padded = data + b"\x00" * ((4 - len(data) % 4) % 4)
    words = [int.from_bytes(padded[i:i + 4], "little") for i in range(0, len(padded), 4)]
    if len(words) % 2:
        words.append(0)
    return words


def _cs64_digest(data: bytes, digest: bytes):
    key_a = int.from_bytes(digest[0:4], "little") | 1
    key_b = int.from_bytes(digest[4:8], "little") | 1
    factors = [(key_a * _CS64_FACTOR) & _U32, (key_b * _CS64_FACTOR) & _U32]
    terms, offsets = [], []
    for i in range(14):
        terms.append((_CS64_COEFF[i][0] * factors[i % 2]) & _U32)
        offsets.append(_CS64_COEFF[i][1])
    wd = _words_le4_even(b"\x00" + data)
    for i, w in enumerate(wd):
        term = (w * (key_a if i % 2 == 0 else key_b))
        offset = _rol16(w) * (0xEF0569FB if i % 2 == 0 else 0xC31713DB)
        if i == 0:
            term += _CS64_ADJ0 * factors[0]
            offset += _CS64_ADJ1
        terms.append(term & _U32)
        offsets.append(offset & _U32)
    swap_acc = swap_last = state = acc = 0
    for i in range(0, len(terms) - 1, 2):
        x, y = terms[i], terms[i + 1]
        t = _rol16((offsets[i] + x) & _U32)
        q = (t * 0x76F50F34) & _U32
        swap_acc += ((_rol16(q) * 0xC3EFEA97) + q) & _U32
        t = _rol16((offsets[i + 1] + y) & _U32)
        q = (t * 0x1881CE3C) & _U32
        swap_last = ((_rol16(q) * 0x35BD1EC9) + q) & _U32
        swap_acc = (swap_acc + swap_last) & _U32
        state = (state * key_a + x) & _U32
        for m in (0xCF98B111, 0x87085B9F, 0x12CEB96D, 0x257E1D83):
            state = (_rol16(state) * m) & _U32
        acc = (acc + state) & _U32
        t2 = (state * key_b + y) & _U32
        t2 = (_rol16(t2) * 0xA27416F5) & _U32
        t2 = (_rol16(t2) * 0xD38396FF) & _U32
        r1 = (_rol16(t2) * 0x7C932B89) & _U32
        state = (_rol16(r1) * 0xBFA49F69) & _U32
        acc = (acc + state) & _U32
    return (swap_last ^ state) & _U32, (swap_acc ^ acc) & _U32


def gecv2_generate(token: str, unix_sec: float) -> str:
    """Sec-MS-GEC v2 anahtarı üret."""
    ticks = unix_sec + 11644473600.0
    ticks -= ticks % 300.0
    ts = "%d" % int(ticks * 1e7)
    to_hash = ts + token
    raw = to_hash.encode("utf-8")
    dg = _sha256_digest_salted(raw)
    cs0, cs1 = _cs64_digest(raw, dg)
    cs = cs0.to_bytes(4, "little") + cs1.to_bytes(4, "little")
    return cs.hex().upper() + "-" + dg.hex().upper()


# ======================================================================
# WsClient — ham WebSocket istemcisi (stdlib; yt_tts.cpp WsClient çevirisi)
# ======================================================================

class WsError(Exception):
    pass


class WsClient:
    def __init__(self, host, port=443, timeout=30):
        self.host, self.port, self.timeout = host, port, timeout
        self.sock = None
        self.err = ""
        self.handshake_text = ""

    def connect(self, path_and_query, origin, extra_headers=None):
        raw = socket.create_connection((self.host, self.port), timeout=self.timeout)
        ctx = ssl.create_default_context()
        self.sock = ctx.wrap_socket(raw, server_hostname=self.host)
        self.sock.settimeout(self.timeout)
        key = base64.b64encode(os.urandom(16)).decode()  # 16 bayt → 24 b64
        hdrs = {
            "Host": self.host,
            "Upgrade": "websocket",
            "Connection": "Upgrade",
            "Sec-WebSocket-Key": key,
            "Sec-WebSocket-Version": "13",
            "User-Agent": _UA,
            "Accept-Encoding": "gzip, deflate, br, zstd",
            "Accept-Language": "en-US,en;q=0.9",
            "Origin": origin,
            "Pragma": "no-cache",
            "Cache-Control": "no-cache",
        }
        if extra_headers:
            hdrs.update(extra_headers)
        req = "GET %s HTTP/1.1\r\n%s\r\n\r\n" % (
            path_and_query, "\r\n".join("%s: %s" % kv for kv in hdrs.items()))
        self.sock.sendall(req.encode())
        # durum satırı + başlıklar
        buf = b""
        while b"\r\n\r\n" not in buf:
            chunk = self.sock.recv(1)
            if not chunk:
                self.err = "WS el sıkışması yanıt okunamadı"
                return False
            buf += chunk
            if len(buf) > 8192:
                break
        self.handshake_text = buf.decode("latin-1", "ignore")
        if " 101" not in self.handshake_text.split("\r\n")[0]:
            code = self.handshake_text.split(" ")[1] if " " in self.handshake_text else "?"
            self.err = "WS el sıkışması reddedildi (HTTP %s)" % code
            return False
        return True

    def send_text(self, payload: str):
        data = payload.encode("utf-8")
        frame = bytearray([0x81])
        mask = os.urandom(4)
        n = len(data)
        if n < 126:
            frame.append(0x80 | n)
        elif n < 65536:
            frame.append(0xFE)
            frame += n.to_bytes(2, "big")
        else:
            frame.append(0xFF)
            frame += n.to_bytes(8, "big")
        frame += mask
        frame += bytes(b ^ mask[i % 4] for i, b in enumerate(data))
        self.sock.sendall(bytes(frame))

    def _recv_exact(self, n):
        buf = b""
        while len(buf) < n:
            chunk = self.sock.recv(n - len(buf))
            if not chunk:
                raise WsError("bağlantı kapandı")
            buf += chunk
        return buf

    def recv_frame(self):
        """→ (opcode, payload). opcode: 1 metin, 2 ikili, 8 kapanış."""
        hdr = self._recv_exact(2)
        opcode = hdr[0] & 0x0F
        masked = bool(hdr[1] & 0x80)
        ln = hdr[1] & 0x7F
        if ln == 126:
            ln = int.from_bytes(self._recv_exact(2), "big")
        elif ln == 127:
            ln = int.from_bytes(self._recv_exact(8), "big")
        if ln > (64 << 20):
            raise WsError("çok büyük çerçeve")
        if masked:  # sunucu çerçeveleri normalde maskesizdir
            self._recv_exact(4)
        return opcode, self._recv_exact(ln)

    def close(self):
        try:
            if self.sock:
                self.sock.close()
        except OSError:
            pass
        self.sock = None


# ======================================================================
# Motor 1: EDGE NÖRAL (anahtarsız, ücretsiz — YouTube panel v1.5.2'den taşıma)
# ======================================================================

_EDGE_TOKEN = "6A5AA1D4EAFF4E9FB37E23D68491D6F4"
_EDGE_ORIGIN = "chrome-extension://jdiccldimpdaibmpdkjnbmckianbfold"
# Resmi istemci başlık takımı (edge-tts 7.4.2 ile aynı — UA'da Edg/143 ŞART)
_EDGE_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
            "(KHTML, like Gecko) Chrome/143.0.0.0 Safari/537.36 Edg/143.0.0.0")


def _parse_http_date(text):
    import calendar
    m = re.search(r"[Dd]ate:\s*\w{3},\s*(\d{1,2})\s+(\w{3})\s+(\d{4})\s+"
                  r"(\d{2}):(\d{2}):(\d{2})", text)
    if not m:
        return None
    months = {mm: i + 1 for i, mm in enumerate(
        ["jan", "feb", "mar", "apr", "may", "jun",
         "jul", "aug", "sep", "oct", "nov", "dec"])}
    day, mon, year, hh, mi, ss = m.groups()
    mon = months.get(mon.lower())
    if not mon:
        return None
    return calendar.timegm((int(year), mon, int(day), int(hh), int(mi), int(ss)))


def _xml_escape(s):
    return (s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
             .replace('"', "&quot;").replace("'", "&apos;"))


def _js_timestamp(t):
    return time.strftime("%a %b %d %Y %H:%M:%S GMT+0000 (Coordinated Universal Time)",
                         time.gmtime(t))


def edge_speak(text, voice="tr-TR-AhmetNeural", rate=None, pitch=None, timeout=30):
    """Edge Nöral TTS → (mp3 baytları, 'mp3')."""
    if not text:
        raise RuntimeError("metin boş")
    if len(text.encode("utf-8")) > 6000:  # uzun metin: cümlelerden parçala
        out = b""
        for p in _split_sentences(text, 2000):
            audio, _ = edge_speak(p, voice, rate, pitch, timeout)
            out += audio
        return out, "mp3"
    lang = "-".join(voice.split("-")[:2])
    skew = 0.0
    last_err = None
    for attempt in range(2):
        gec = gecv2_generate(_EDGE_TOKEN, time.time() + skew)
        path = ("/consumer/speech/synthesize/readaloud/edge/v1"
                "?TrustedClientToken=" + _EDGE_TOKEN +
                "&ConnectionId=" + os.urandom(16).hex() +
                "&Sec-MS-GEC=" + gec +
                "&Sec-MS-GEC-Version=2-143.0.3650.75")
        ws = WsClient("speech.platform.bing.com", 443, timeout)
        muid = os.urandom(16).hex().upper()
        if not ws.connect(path, _EDGE_ORIGIN,
                          {"Cookie": "muid=" + muid + ";",
                           "User-Agent": _EDGE_UA}):
            last_err = ws.err
            # 403 + Date → saat sapmasını düzelt, bir kez daha dene
            if attempt == 0:
                srv = _parse_http_date(ws.handshake_text)
                now = time.time()
                if srv and abs(srv - now) > 0.5:
                    skew = srv - now
                    continue
            raise RuntimeError("Edge servisine bağlanılamadı: " + last_err)
        try:
            ts = _js_timestamp(time.time() + skew)
            ws.send_text("X-Timestamp:" + ts +
                         "\r\nContent-Type:application/json; charset=utf-8\r\n"
                         "Path:speech.config\r\n\r\n" +
                         '{"context":{"synthesis":{"audio":{"metadataoptions":'
                         '{"sentenceBoundaryEnabled":"false","wordBoundaryEnabled":"false"},'
                         '"outputFormat":"audio-24khz-48kbitrate-mono-mp3"}}}}\r\n')
            prosody = ""
            if rate:
                prosody += ' rate="%s"' % (rate if rate.startswith(("+", "-")) else "+" + rate)
            if pitch:
                prosody += ' pitch="%s"' % (pitch if pitch.startswith(("+", "-")) else "+" + pitch)
            inner = _xml_escape(text)
            if prosody:
                inner = "<prosody%s>%s</prosody>" % (prosody, inner)
            ws.send_text("X-RequestId:" + os.urandom(16).hex() +
                         "\r\nContent-Type:application/ssml+xml\r\nX-Timestamp:" + ts + "Z\r\n"
                         "Path:ssml\r\n\r\n" +
                         "<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' "
                         "xml:lang='" + lang + "'><voice name='" + voice + "'>" +
                         inner + "</voice></speak>")
            audio = b""
            while True:
                op, payload = ws.recv_frame()
                if op == 8:
                    raise RuntimeError("bağlantı erken kapandı (ses üretilmedi)")
                if op == 1:
                    if b"Path:turn.end" in payload:
                        break
                    continue
                if op == 2 and len(payload) > 2:
                    hl = int.from_bytes(payload[0:2], "big")
                    audio += payload[hl + 2:]
            if not audio:
                raise RuntimeError("ses verisi boş döndü")
            return audio, "mp3"
        finally:
            ws.close()
    raise RuntimeError("Edge servisine bağlanılamadı: " + str(last_err))


def edge_voices(timeout=30):
    """Edge ses listesi (315 ses / 75 dil) — canlı uç."""
    gec = gecv2_generate(_EDGE_TOKEN, time.time())
    url = ("https://speech.platform.bing.com/consumer/speech/synthesize/readaloud/"
           "voices/list?trustedclienttoken=" + _EDGE_TOKEN +
           "&Sec-MS-GEC=" + gec + "&Sec-MS-GEC-Version=2-143.0.3650.75")
    muid = os.urandom(16).hex().upper()
    req = urllib.request.Request(url, headers={
        "User-Agent": _EDGE_UA,
        "Accept-Language": "en-US,en;q=0.9",
        "Origin": _EDGE_ORIGIN,
        "Cookie": "muid=" + muid + ";",
    })
    with _retry_urlopen(req, timeout=timeout) as r:
        data = json.loads(r.read().decode("utf-8"))
    return [{"voice": v.get("ShortName", ""), "name": v.get("FriendlyName", ""),
             "gender": v.get("Gender", ""), "locale": v.get("Locale", "")}
            for v in data]


# ======================================================================
# Motor 2: GOOGLE KLASİK TTS (translate_tts — v1.5.2'den taşıma)
# ======================================================================

def gtranslate_speak(text, lang="tr", timeout=30):
    """Google Klasik TTS → (mp3, 'mp3'). ~190 karakter/istek; parçala + birleştir."""
    if not text:
        raise RuntimeError("metin boş")
    chunks = _split_chunks(text, 190)
    if not chunks or len(chunks) > 40:
        raise RuntimeError("metin çok uzun (%d parça, en çok 40)" % len(chunks or []))
    audio = b""
    for i, ch in enumerate(chunks):
        q = urllib.parse.quote(ch)
        url = ("https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob"
               "&tl=%s&q=%s&total=%d&idx=%d" % (lang, q, len(chunks), i))
        req = urllib.request.Request(url, headers={
            "User-Agent": _UA, "Referer": "https://translate.google.com/", "Accept": "*/*"})
        with _retry_urlopen(req, timeout=timeout) as r:
            body = r.read()
        if len(body) < 64:
            raise RuntimeError("Google TTS parça %d/%d boş döndü" % (i + 1, len(chunks)))
        audio += body
        if len(chunks) > 1 and i + 1 < len(chunks):
            time.sleep(0.30)  # 429'a düşmemek için nefes
    return audio, "mp3"


# ======================================================================
# Motor 3: TTSMP3 (AWS Polly sesleri — anahtarsız; TR: Filiz)
# ======================================================================

def ttsmp3_speak(text, voice="Filiz", timeout=30):
    """ttsmp3.com iç ucu (Polly/Azure sesleri) → (mp3, 'mp3')."""
    if not text:
        raise RuntimeError("metin boş")
    if len(text) > 3000:
        raise RuntimeError("metin çok uzun (site günlük kotası ~3000 karakter)")
    data = urllib.parse.urlencode({"msg": text, "lang": voice, "source": "ttsmp3"}).encode()
    req = urllib.request.Request("https://ttsmp3.com/makemp3_new.php", data=data, headers={
        "User-Agent": _UA,
        "Accept": "application/json, text/javascript, */*; q=0.01",
        "Accept-Language": "tr-TR,tr;q=0.9,en;q=0.8",
        "Origin": "https://ttsmp3.com",
        "Referer": "https://ttsmp3.com/",
        "X-Requested-With": "XMLHttpRequest"})
    with _retry_urlopen(req, timeout=timeout) as r:
        j = json.loads(r.read().decode("utf-8"))
    if j.get("Error") or not j.get("URL"):
        raise RuntimeError("ttsmp3 hatası: %s" % json.dumps(j, ensure_ascii=False)[:120])
    req2 = urllib.request.Request(j["URL"], headers={"User-Agent": _UA,
                                                     "Referer": "https://ttsmp3.com/"})
    with _retry_urlopen(req2, timeout=timeout) as r:
        audio = r.read()
    if len(audio) < 200:
        raise RuntimeError("ttsmp3 sesi boş döndü")
    return audio, "mp3"


# ======================================================================
# Motor 4: ESPEAK-NG (yerel, çevrimdışı)
# ======================================================================

def espeak_speak(text, lang="tr", speed=155, pitch=50, timeout=120):
    """eSpeak-NG → (wav baytları, 'wav'). Yerel; espeak-ng kurulu olmalı."""
    if not text:
        raise RuntimeError("metin boş")
    import tempfile
    fd, path = tempfile.mkstemp(suffix=".wav")
    os.close(fd)
    try:
        subprocess.run(["espeak-ng", "-v", lang, "-s", str(speed), "-p", str(pitch),
                        "-w", path, text], check=True, capture_output=True, timeout=timeout)
        with open(path, "rb") as f:
            return f.read(), "wav"
    finally:
        try:
            os.unlink(path)
        except OSError:
            pass


# ======================================================================
# Motor 5: PIPER (yerel, çevrimdışı — pip install piper-tts)
# ======================================================================

_PIPER_CACHE = os.path.join(os.path.expanduser("~"), ".text_to_voice", "piper")


def urlretrieve_quiet(url, path):
    req = urllib.request.Request(url, headers={"User-Agent": _UA})
    with _retry_urlopen(req, timeout=240, tries=3) as r:
        data = r.read()
    if len(data) < 1000:
        raise RuntimeError("indirme boş: " + url)
    tmp = path + ".part"
    _save(tmp, data)
    os.replace(tmp, path)


def piper_speak(text, voice="tr_TR-dfki-medium", model_dir=None, timeout=600):
    """Piper TTS → (wav, 'wav'). Ses dosyası yoksa HuggingFace'ten otomatik indirir."""
    if not text:
        raise RuntimeError("metin boş")
    try:
        try:  # piper-tts >= 2.0 modül adı
            from piper_tts import PiperVoice, SynthesisConfig
        except ImportError:  # 1.x eski adı (kullanımdan kaldırma uyarısı verir)
            from piper import PiperVoice, SynthesisConfig
    except ImportError:
        raise RuntimeError("piper-tts kurulu değil: pip install piper-tts")
    d = model_dir or _PIPER_CACHE
    os.makedirs(d, exist_ok=True)
    onnx = os.path.join(d, voice + ".onnx")
    if not os.path.exists(onnx):
        # dilkod-ULKE-ad-kalite → HF yolu: tr/tr_TR/dfki/medium/tr_TR-dfki-medium.onnx
        m = re.match(r"([a-z]{2})_([A-Za-z]{2})-(.+?)-(low|medium|x_low|high)$", voice)
        if not m:
            raise RuntimeError("piper ses adı çözümlenemedi: %s" % voice)
        base = "https://huggingface.co/rhasspy/piper-voices/resolve/main"
        remote = "%s/%s/%s_%s/%s/%s/%s.onnx" % (base, m.group(1), m.group(1), m.group(2),
                                                m.group(3), m.group(4), voice)
        print("[piper] ses indiriliyor: %s" % voice, file=sys.stderr)
        urlretrieve_quiet(remote, onnx)
        urlretrieve_quiet(remote + ".json", onnx + ".json")
    import io
    import wave as wavmod
    v = PiperVoice.load(onnx)
    buf = io.BytesIO()
    with wavmod.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(v.config.sample_rate)
        for chunk in v.synthesize(text, SynthesisConfig()):
            w.writeframes(chunk.audio_int16_bytes)
    return buf.getvalue(), "wav"


# ======================================================================
# Motor 6: KOKORO (yerel, çevrimdışı — pip install kokoro-onnx)
# ======================================================================

_KOKORO_CACHE = os.path.join(os.path.expanduser("~"), ".text_to_voice", "kokoro")
_KOKORO_MODEL = ("https://github.com/thewh1teagle/kokoro-onnx/releases/"
                 "download/model-files-v1.0/kokoro-v1.0.onnx")
_KOKORO_VOICES = ("https://github.com/thewh1teagle/kokoro-onnx/releases/"
                  "download/model-files-v1.0/voices-v1.0.bin")


def kokoro_speak(text, voice="af_heart", speed=1.0, model_dir=None, timeout=900):
    """Kokoro-82M → (wav, 'wav'). EN+8 dil (TR DESTEĞİ YOK)."""
    if not text:
        raise RuntimeError("metin boş")
    try:
        from kokoro_onnx import Kokoro
    except ImportError:
        raise RuntimeError("kokoro-onnx kurulu değil: pip install kokoro-onnx")
    d = model_dir or _KOKORO_CACHE
    os.makedirs(d, exist_ok=True)
    onnx = os.path.join(d, "kokoro-v1.0.onnx")
    vbin = os.path.join(d, "voices-v1.0.bin")
    if not os.path.exists(onnx):
        print("[kokoro] model indiriliyor (~310 MB, yalnız ilk kez)...", file=sys.stderr)
        urlretrieve_quiet(_KOKORO_MODEL, onnx)
    if not os.path.exists(vbin):
        urlretrieve_quiet(_KOKORO_VOICES, vbin)
    import io
    import wave as wavmod
    import numpy as np
    k = Kokoro(onnx, vbin)
    samples, sr = k.create(text, voice=voice, speed=speed, lang="en-us")
    pcm = (np.clip(samples, -1.0, 1.0) * 32767).astype("<i2").tobytes()
    buf = io.BytesIO()
    with wavmod.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm)
    return buf.getvalue(), "wav"


# ======================================================================
# Motor 7: GEMINI TTS (API anahtarı — AI Studio ücretsiz kotası)
# ======================================================================

GEMINI_VOICES = ["Zephyr", "Puck", "Charon", "Kore", "Fenrir", "Leda", "Orus", "Aoede",
                 "Callirrhoe", "Autonoe", "Enceladus", "Iapetus", "Umbriel", "Algieba",
                 "Despina", "Erinome", "Algenib", "Rasalgethi", "Laomedeia", "Achernar",
                 "Alnilam", "Schedar", "Gacrux", "Pulcherrima", "Achird", "Zubenelgenubi",
                 "Vindemiatrix", "Sadachbia", "Sadaltager", "Sulafat"]
_GEMINI_MODELS = ["gemini-2.5-flash-preview-tts", "gemini-2.5-pro-preview-tts",
                  "gemini-3.8-flash-lite-tts", "gemini-3.8-flash-tts"]


def _wrap_wav(pcm, sample_rate=24000, channels=1, bits=16):
    import io
    import wave as wavmod
    buf = io.BytesIO()
    with wavmod.open(buf, "wb") as w:
        w.setnchannels(channels)
        w.setsampwidth(bits // 8)
        w.setframerate(sample_rate)
        w.writeframes(pcm)
    return buf.getvalue()


def gemini_speak(text, api_key, voice="Kore", model=None, style=None, timeout=120):
    """Gemini TTS (generateContent) → (wav, 'wav'). Anahtar: aistudio.google.com"""
    if not text:
        raise RuntimeError("metin boş")
    models = [model] if model else _GEMINI_MODELS
    last_err = None
    for m in models:
        url = ("https://generativelanguage.googleapis.com/v1beta/models/"
               "%s:generateContent" % m)
        spoken = ("%s: %s" % (style, text)) if style else text
        body = json.dumps({
            "contents": [{"parts": [{"text": spoken}]}],
            "generationConfig": {
                "responseModalities": ["AUDIO"],
                "speechConfig": {"voiceConfig": {
                    "prebuiltVoiceConfig": {"voiceName": voice}}},
            },
        }).encode()
        req = urllib.request.Request(url, data=body, method="POST", headers={
            "Content-Type": "application/json", "x-goog-api-key": api_key})
        try:
            with _retry_urlopen(req, timeout=timeout, tries=1) as r:
                j = json.loads(r.read().decode("utf-8"))
        except urllib.error.HTTPError as e:
            last_err = "HTTP %s (%s): %s" % (e.code, m, e.read()[:160])
            continue
        try:
            data = j["candidates"][0]["content"]["parts"][0]["inlineData"]["data"]
            raw = base64.b64decode(data)
            if raw[:4] == b"RIFF":          # 3.8 modelleri tam WAV döndürür
                return raw, "wav"
            return _wrap_wav(raw), "wav"    # 2.5 modelleri ham PCM döndürür
        except (KeyError, IndexError, ValueError) as e:
            last_err = "yanıt çözümlenemedi (%s): %s" % (m, str(e))
            continue
    raise RuntimeError("Gemini TTS başarısız: " + str(last_err))


# ======================================================================
# Motor 8: GROQ TTS (API anahtarı — ücretsiz kota; EN/AR)
# ======================================================================

GROQ_VOICES = ["troy", "hannah", "austin", "jess", "josh", "annamarie", "brian", "river"]


def groq_speak(text, api_key, voice="troy",
               model="canopylabs/orpheus-v1-english", timeout=120):
    """Groq x CanopyLabs Orpheus → (wav, 'wav'). Türkçe YOK (EN/AR)."""
    if not text:
        raise RuntimeError("metin boş")
    url = "https://api.groq.com/openai/v1/audio/speech"
    body = json.dumps({"model": model, "input": text, "voice": voice,
                       "response_format": "wav"}).encode()
    req = urllib.request.Request(url, data=body, method="POST", headers={
        "Authorization": "Bearer " + api_key,
        "Content-Type": "application/json"})
    with _retry_urlopen(req, timeout=timeout) as r:
        audio = r.read()
    if len(audio) < 200 or audio[:4] != b"RIFF":
        raise RuntimeError("Groq TTS beklenmeyen yanıt (%d bayt)" % len(audio))
    return audio, "wav"


# ======================================================================
# Motor 9: ELEVENLABS (API anahtarı — 10.000 kredi/ay ücretsiz)
# ======================================================================

ELEVENLABS_VOICES = {
    "Rachel": "21m00Tcm4TlvDq8ikWAM", "Domi": "AZnzlk1XvdvUeBnXmlld",
    "Bella": "EXAVITQu4vr4xnSDxMaL", "Antoni": "ErXwobaYiN019PkySvjV",
    "Elli": "MF3mGyEYCl7XYWbV9V6O", "Josh": "TxGEqnHWrfWFTfGW9XjX",
    "Arnold": "VR6AewLTigWG4xSOukaG", "Adam": "pNInz6obpgDQGcFmaJgB",
    "Sam": "yoZ06aMxZJJ28mfd3POQ",
}


def elevenlabs_speak(text, api_key, voice="Rachel", model_id="eleven_multilingual_v2",
                     timeout=120):
    """ElevenLabs → (mp3, 'mp3'). TR dahil çok dilli; ücretsiz kota 10k kredi/ay."""
    if not text:
        raise RuntimeError("metin boş")
    vid = ELEVENLABS_VOICES.get(voice, voice)  # ad veya doğrudan ID
    url = "https://api.elevenlabs.io/v1/text-to-speech/" + vid
    body = json.dumps({"text": text[:5000], "model_id": model_id}).encode()
    req = urllib.request.Request(url, data=body, method="POST", headers={
        "xi-api-key": api_key, "Content-Type": "application/json",
        "Accept": "audio/mpeg"})
    with _retry_urlopen(req, timeout=timeout) as r:
        audio = r.read()
    if len(audio) < 200:
        raise RuntimeError("ElevenLabs boş yanıt")
    return audio, "mp3"


# ======================================================================
# Motor 10: OPENAI TTS (ÜCRETLİ — "ChatGPT'nin ücretsiz sesli sohbeti"
# API olarak açık DEĞİLDİR; bu uç ödeme ister. Referans amaçlı.)
# ======================================================================

OPENAI_VOICES = ["alloy", "ash", "ballad", "coral", "echo", "fable", "nova",
                 "onyx", "sage", "shimmer", "verse"]


def openai_speak(text, api_key, voice="alloy", model="gpt-4o-mini-tts", timeout=120):
    """OpenAI TTS → (mp3, 'mp3'). ÜCRETLİ: ~$15/1M karakter."""
    if not text:
        raise RuntimeError("metin boş")
    url = "https://api.openai.com/v1/audio/speech"
    body = json.dumps({"model": model, "input": text[:4096], "voice": voice}).encode()
    req = urllib.request.Request(url, data=body, method="POST", headers={
        "Authorization": "Bearer " + api_key,
        "Content-Type": "application/json"})
    with _retry_urlopen(req, timeout=timeout) as r:
        audio = r.read()
    if len(audio) < 200:
        raise RuntimeError("OpenAI TTS boş yanıt")
    return audio, "mp3"


# ======================================================================
# Motor 11: DEEPGRAM AURA-2 — ANAHTARLI ÜCRETSİZ KOTA ($200 kredi)
# ======================================================================

DEEPGRAM_VOICES = ["aura-2-thalia-en", "aura-2-andromeda-en", "aura-2-asteria-en",
                   "aura-apollo-en", "aura-arcas-en", "aura-amalthea-en"]


def deepgram_speak(text, api_key, voice="aura-2-thalia-en", timeout=120):
    """Deepgram Aura-2 → (mp3, 'mp3'). Ücretsiz $200 kredi (console.deepgram.com).
    EN ağırlıklı (aura-2 sesleri İngilizce)."""
    if not text:
        raise RuntimeError("metin boş")
    url = "https://api.deepgram.com/v1/speak?model=%s&encoding=mp3" % voice
    body = json.dumps({"text": text[:2000]}).encode()
    req = urllib.request.Request(url, data=body, method="POST", headers={
        "Authorization": "Token " + api_key,
        "Content-Type": "application/json"})
    with _retry_urlopen(req, timeout=timeout) as r:
        audio = r.read()
    if len(audio) < 200:
        raise RuntimeError("Deepgram boş yanıt")
    return audio, "mp3"


# ======================================================================
# Motor 12: GOOGLE CLOUD TTS — ANAHTARLI ÜCRETSİZ KOTA (1M karakter/ay)
# ======================================================================

GOOGLECLOUD_VOICES = {
    "tr-wavenet-a": ("tr-TR", "tr-TR-Wavenet-A"),   # TR: WaveNet A (kadın)
    "tr-wavenet-b": ("tr-TR", "tr-TR-Wavenet-B"),   # TR: WaveNet B (erkek)
    "tr-wavenet-c": ("tr-TR", "tr-TR-Wavenet-C"),
    "tr-wavenet-d": ("tr-TR", "tr-TR-Wavenet-D"),
    "tr-wavenet-e": ("tr-TR", "tr-TR-Wavenet-E"),
    "tr-standard": ("tr-TR", "tr-TR-Standard-A"),
    "en-neural-journey": ("en-US", "en-US-Neural2-J"),
    "en-chirp3-hd": ("en-US", "en-US-Chirp3-HD-Achird"),
}


def googlecloud_speak(text, api_key, voice="tr-wavenet-a", speed=1.0, timeout=120):
    """Google Cloud TTS → (mp3, 'mp3'). Ücretsiz kota: 1M karakter/ay
    (WaveNet) + 4M (Standard). Anahtar: console.cloud.google.com →
    Text-to-Speech API → kimlik bilgisi."""
    if not text:
        raise RuntimeError("metin boş")
    lc, name = GOOGLECLOUD_VOICES.get(voice, (voice[:5], voice))
    url = "https://texttospeech.googleapis.com/v1/text:synthesize?key=%s" % api_key
    body = json.dumps({
        "input": {"text": text[:4900]},
        "voice": {"languageCode": lc, "name": name},
        "audioConfig": {"audioEncoding": "MP3",
                        "speakingRate": max(0.25, min(4.0, speed))}}).encode()
    req = urllib.request.Request(url, data=body, method="POST", headers={
        "Content-Type": "application/json"})
    with _retry_urlopen(req, timeout=timeout) as r:
        data = json.loads(r.read().decode("utf-8", "replace"))
    audio = base64.b64decode(data.get("audioContent", "") or "")
    if len(audio) < 200:
        raise RuntimeError("Google Cloud TTS boş yanıt")
    return audio, "mp3"


# ======================================================================
# Motor kaydı + otomatik seçim (auto: edge → gtranslate → ttsmp3 → espeak)
# ======================================================================

ENGINES = {
    "edge":        dict(tier="S",  key=False, tr=True,  desc="Microsoft Edge Nöral — anahtarsız, 315 ses/75 dil (TR: Ahmet, Emel)"),
    "gemini":      dict(tier="S",  key=True,  tr=True,  desc="Google Gemini TTS — AI Studio ücretsiz kotası, 130+ dil, 30 stüdyo sesi"),
    "elevenlabs":  dict(tier="S",  key=True,  tr=True,  desc="ElevenLabs multilingual v2 — 10.000 kredi/ay ücretsiz"),
    "openai":      dict(tier="S",  key=True,  tr=True,  desc="OpenAI TTS — ÜCRETLİ (~$15/1M karakter); ücretsiz kota yok"),
    "googlecloud": dict(tier="S", key=True,  tr=True,  desc="Google Cloud TTS (WaveNet/Chirp3) — 1M karakter/ay ücretsiz kota; TR WaveNet A-E"),
    "groq":        dict(tier="A",  key=True,  tr=False, desc="Groq x CanopyLabs Orpheus — ücretsiz kota, EN/AR"),
    "ttsmp3":      dict(tier="A",  key=False, tr=True,  desc="ttsmp3.com (AWS Polly; TR: Filiz) — anahtarsız, günlük kotalı"),
    "deepgram":    dict(tier="A",  key=True,  tr=False, desc="Deepgram Aura-2 — $200 ücretsiz kredi; EN sesleri, düşük gecikme"),
    "kokoro":      dict(tier="A",  key=False, tr=False, desc="Kokoro-82M — yerel/çevrimdışı, Apache-2.0, EN+8 dil (TR yok)"),
    "piper":       dict(tier="A-", key=False, tr=True,  desc="Piper — yerel/çevrimdışı, hızlı CPU, TR: tr_TR-dfki-medium"),
    "gtranslate":  dict(tier="B+", key=False, tr=True,  desc="Google Klasik TTS — anahtarsız, 40+ dil, robotik ton"),
    "espeak":      dict(tier="C",  key=False, tr=True,  desc="eSpeak-NG — yerel/çevrimdışı, her dil, robotik"),
}

AUTO_CHAIN = ["edge", "gtranslate", "ttsmp3", "espeak"]


def _split_chunks(text, mx):
    words, cur, chunks = text.split(), "", []
    for w in words:
        if cur and len(cur) + 1 + len(w) > mx:
            chunks.append(cur)
            cur = w
        else:
            cur = (cur + " " + w).strip()
    if cur:
        chunks.append(cur)
    return chunks


def _split_sentences(text, mx):
    """Cümle sınırlarından parçala (Edge uzun metin için)."""
    parts, cur = [], ""
    for s in re.split(r"(?<=[.!?…])\s+", text):
        if len(cur) + len(s) + 1 <= mx:
            cur = (cur + " " + s).strip()
        else:
            if cur:
                parts.append(cur)
            cur = s if len(s) <= mx else s[:mx]
    if cur:
        parts.append(cur)
    return parts


def _looks_turkish(text):
    return bool(re.search(r"[çğıöşüÇĞİÖŞÜ]", text))


def synthesize(text, engine="auto", voice=None, lang=None, api_key=None,
               model=None, style=None, rate=None, pitch=None, speed=1.0,
               out=None, model_dir=None, timeout=120, fallback=True):
    """Ana giriş noktası → dict(ok, engine, voice, audio, ext, file, bytes, ms, tried)."""
    t0 = time.time()
    chain = AUTO_CHAIN if engine in ("auto", None, "") else [engine]
    if not fallback:
        chain = chain[:1]
    tried = []
    last_err = None
    for eng in chain:
        try:
            audio, ext, used_voice = _run_engine(eng, text, voice, lang, api_key,
                                                 model, style, rate, pitch, speed,
                                                 model_dir, timeout)
            file = _write_out(out, audio, ext, eng)
            return dict(ok=True, engine=eng, voice=used_voice, audio=audio, ext=ext,
                        file=file, bytes=len(audio),
                        ms=int((time.time() - t0) * 1000), tried=tried)
        except Exception as e:  # zincirdeki sıradaki motora geç
            tried.append({"engine": eng, "error": str(e)})
            last_err = e
    return dict(ok=False, engine=None, voice=None, audio=None, ext=None, file=None,
                bytes=0, ms=int((time.time() - t0) * 1000), tried=tried,
                error=str(last_err))


def _run_engine(eng, text, voice, lang, api_key, model, style, rate, pitch, speed,
                model_dir, timeout):
    tr = _looks_turkish(text) if lang is None else lang.startswith("tr")
    if eng == "edge":
        v = voice or ("tr-TR-AhmetNeural" if tr else "en-US-AriaNeural")
        a, e = edge_speak(text, v, rate=rate, pitch=pitch, timeout=timeout)
        return a, e, v
    if eng == "gtranslate":
        l = lang or ("tr" if tr else "en")
        a, e = gtranslate_speak(text, l, timeout=timeout)
        return a, e, l
    if eng == "ttsmp3":
        v = voice or ("Filiz" if tr else "Brian")
        a, e = ttsmp3_speak(text, v, timeout=timeout)
        return a, e, v
    if eng == "espeak":
        l = lang or ("tr" if tr else "en")
        a, e = espeak_speak(text, l, speed=int(120 + 55 * speed))
        return a, e, l
    if eng == "piper":
        v = voice or ("tr_TR-dfki-medium" if tr else "en_US-lessac-medium")
        a, e = piper_speak(text, v, model_dir=model_dir, timeout=timeout)
        return a, e, v
    if eng == "kokoro":
        v = voice or "af_heart"
        a, e = kokoro_speak(text, v, speed=speed, model_dir=model_dir, timeout=timeout)
        return a, e, v
    if eng == "gemini":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli: --api-key veya GEMINI_API_KEY")
        v = voice or "Kore"
        a, e = gemini_speak(text, api_key, v, model=model, style=style, timeout=timeout)
        return a, e, v
    if eng == "groq":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli: --api-key veya GROQ_API_KEY")
        v = voice or "troy"
        a, e = groq_speak(text, api_key, v, model=model, timeout=timeout)
        return a, e, v
    if eng == "elevenlabs":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli: --api-key veya ELEVENLABS_API_KEY")
        v = voice or "Rachel"
        a, e = elevenlabs_speak(text, api_key, v, model=model, timeout=timeout)
        return a, e, v
    if eng == "openai":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli (ÜCRETLİ): --api-key veya OPENAI_API_KEY")
        v = voice or "alloy"
        a, e = openai_speak(text, api_key, v, model=model, timeout=timeout)
        return a, e, v
    if eng == "deepgram":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli: --api-key veya DEEPGRAM_API_KEY "
                               "($200 ücretsiz kredi: console.deepgram.com)")
        v = voice or "aura-2-thalia-en"
        a, e = deepgram_speak(text, api_key, v, timeout=timeout)
        return a, e, v
    if eng == "googlecloud":
        if not api_key:
            raise RuntimeError("API anahtarı gerekli: --api-key veya "
                               "GOOGLECLOUD_API_KEY (1M karakter/ay ücretsiz)")
        v = voice or ("tr-wavenet-a" if tr else "en-neural-journey")
        a, e = googlecloud_speak(text, api_key, v, speed=speed, timeout=timeout)
        return a, e, v
    raise RuntimeError("bilinmeyen motor: %s" % eng)


def _write_out(out, audio, ext, eng):
    path = out or ("ses_%s.%s" % (eng, ext))
    _save(path, audio)
    return path


# ======================================================================
# CLI
# ======================================================================

def _play_file(path):
    """Mümkünse sesi çal (en iyi çaba; yoksa sessizce atla)."""
    import shutil
    try:
        if shutil.which("ffplay"):
            subprocess.Popen(["ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet", path])
            return True
        if sys.platform == "darwin" and shutil.which("afplay"):
            subprocess.Popen(["afplay", path])
            return True
        if sys.platform == "win32":
            os.startfile(path)  # Windows varsayılan oynatıcı
            return True
    except Exception:
        pass
    return False


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog="text_to_voice",
        description="TEXT_TO_VOICE v%s — ücretsiz TTS motorları tek araçta (TR dahil)" % __version__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("text", nargs="*", help="okunacak metin")
    ap.add_argument("-e", "--engine", default="auto",
                    help="motor: auto, %s (öntanımlı: auto = %s zinciri)"
                         % (",".join(ENGINES), " → ".join(AUTO_CHAIN)))
    ap.add_argument("-v", "--voice", help="ses adı (motora göre; --list-voices)")
    ap.add_argument("-l", "--lang", help="dil kodu (gtranslate/espeak: tr, en...)")
    ap.add_argument("--rate", help="Edge konuşma hızı (yüzde): +10, -15...")
    ap.add_argument("--pitch", help="Edge perde: +10, -20...")
    ap.add_argument("--speed", type=float, default=1.0, help="hız çarpanı (espeak/kokoro)")
    ap.add_argument("--style", help="Gemini konuşma tarzı ('cheerful', 'whispered'...)")
    ap.add_argument("--model", help="model adını elle seç (gemini/groq/openai/elevenlabs)")
    ap.add_argument("--api-key", help="API anahtarı (gemini/groq/elevenlabs/openai)")
    ap.add_argument("--api-key-env", help="anahtarı bu ortam değişkeninden oku")
    ap.add_argument("-o", "--out", help="çıktı dosyası (öntanımlı: ses_<motor>.<uzantı>)")
    ap.add_argument("--file", "-f", help="metni dosyadan oku")
    ap.add_argument("--stdin", action="store_true", help="metni stdin'den oku")
    ap.add_argument("--json", action="store_true", help="JSON çıktı (audio baytları hariç)")
    ap.add_argument("--play", action="store_true", help="bittiğinde çal (en iyi çaba)")
    ap.add_argument("--no-fallback", action="store_true", help="diğer motorlara düşme")
    ap.add_argument("--piper-dir", help="piper ses klasörü")
    ap.add_argument("--kokoro-dir", help="kokoro model klasörü")
    ap.add_argument("--list-engines", action="store_true", help="motor tablosunu göster")
    ap.add_argument("--list-voices", metavar="ENGINE",
                    help="motorun seslerini listele (edge: canlı liste)")
    args = ap.parse_args(argv)

    if args.list_engines:
        print("%-12s %-4s %-9s %s" % ("MOTOR", "TIER", "ANAHTAR", "AÇIKLAMA"))
        for name, info in ENGINES.items():
            print("%-12s %-4s %-9s %s" % (name, info["tier"],
                                          "gerekli" if info["key"] else "gerekmez",
                                          info["desc"]))
        print("\nauto zinciri: " + " → ".join(AUTO_CHAIN))
        return 0

    if args.list_voices:
        eng = args.list_voices
        if eng == "edge":
            for v in edge_voices():
                print("%-28s %-8s %-6s %s" % (v["voice"], v["locale"], v["gender"], v["name"]))
        elif eng == "gemini":
            print(" ".join(GEMINI_VOICES))
        elif eng == "groq":
            print(" ".join(GROQ_VOICES))
        elif eng == "elevenlabs":
            for k, vid in ELEVENLABS_VOICES.items():
                print("%-12s %s" % (k, vid))
        elif eng == "openai":
            print(" ".join(OPENAI_VOICES))
        else:
            print("bu motor için sabit ses listesi yok — --voice ile dene")
        return 0

    if args.stdin:
        text = sys.stdin.read()
    elif args.file:
        with open(args.file, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
    elif args.text:
        text = " ".join(args.text)
    else:
        ap.error("metin verin: argüman / --file / --stdin")
        return 2
    text = text.strip()
    if not text:
        print("hata: metin boş", file=sys.stderr)
        return 2

    api_key = args.api_key
    if not api_key and args.api_key_env:
        api_key = os.environ.get(args.api_key_env)
    if not api_key:
        for env in ("GEMINI_API_KEY", "GOOGLE_API_KEY", "GROQ_API_KEY",
                     "ELEVENLABS_API_KEY", "OPENAI_API_KEY",
                     "DEEPGRAM_API_KEY", "GOOGLECLOUD_API_KEY"):
            if os.environ.get(env):
                api_key = os.environ[env]
                break

    res = synthesize(text, engine=args.engine, voice=args.voice, lang=args.lang,
                     api_key=api_key, model=args.model, style=args.style,
                     rate=args.rate, pitch=args.pitch, speed=args.speed,
                     out=args.out, model_dir=args.piper_dir or args.kokoro_dir,
                     fallback=not args.no_fallback)
    if not res["ok"]:
        print("hata: %s" % res.get("error"), file=sys.stderr)
        for t in res.get("tried", []):
            print("  -> %s: %s" % (t["engine"], t["error"]), file=sys.stderr)
        return 1
    if args.json:
        print(json.dumps({k: v for k, v in res.items() if k != "audio"},
                         ensure_ascii=False, indent=1))
    else:
        print("[OK] motor=%s ses=%s dosya=%s (%d bayt, %.1f sn)" %
              (res["engine"], res["voice"], res["file"], res["bytes"], res["ms"] / 1000))
        for t in res.get("tried", []):
            print("  -> dusuldu: %s (%s)" % (t["engine"], t["error"]))
    if args.play:
        _play_file(res["file"])
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BrokenPipeError:  # çıktı | head ile erken kapatıldı → sessiz çık
        try:
            sys.stdout.close()
        except Exception:
            pass
        sys.exit(0)
