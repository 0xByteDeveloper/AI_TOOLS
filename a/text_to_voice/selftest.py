#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
selftest.py — TEXT_TO_VOICE canlı motor öz-testi (kanıt üretir).

Anahtarsız motorların hepsini gerçek istekle çalıştırır:
  edge (TR+EN), gtranslate (TR), ttsmp3 (Filiz), espeak (TR+EN),
  piper (TR, kuruluysa), kokoro (EN, kuruluysa)

  --wer   : çıktıları ASR'ye sokup kelime hata oranı ölçer (z-ai asr gerekir)
  --quick : sadece edge + gtranslate
"""
import json
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from text_to_voice import (edge_speak, gtranslate_speak, ttsmp3_speak,
                           espeak_speak, synthesize, __version__)

TR = ("Merhaba! Bu bir metin seste dönüştürme kalite testidir. "
      "Türkçe konuşuyorum ve ücretsiz motorların ses kalitesini ölçüyoruz.")
EN = ("Hello! This is a quality test for free text to speech engines. "
      "Natural sounding voices matter the most.")


def dur(path):
    try:
        r = subprocess.run(["ffprobe", "-v", "quiet", "-show_entries", "format=duration",
                             "-of", "csv=p=0", path], capture_output=True, text=True, timeout=20)
        return round(float(r.stdout.strip()), 2)
    except Exception:
        return None


def norm(s):
    import unicodedata, re
    s = unicodedata.normalize("NFKC", s).lower()
    s = re.sub(r"[^\w\s]", " ", s, flags=re.UNICODE)
    return s.split()


def wer(ref, hyp):
    r, h = norm(ref), norm(hyp)
    if not r:
        return 1.0
    import functools
    prev = [0] * (len(h) + 1)
    for i, rw in enumerate(r, 1):
        cur = [i]
        for j, hw in enumerate(h, 1):
            cur.append(min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (rw != hw)))
        prev = cur
    return prev[-1] / len(r)


def main():
    quick = "--quick" in sys.argv
    want_wer = "--wer" in sys.argv
    out = tempfile.mkdtemp(prefix="ttv_selftest_")
    rows = []
    print("TEXT_TO_VOICE selftest v%s — %s" % (__version__, out))

    cases = [
        ("edge:tr-Ahmet", lambda: edge_speak(TR, "tr-TR-AhmetNeural"), "mp3", TR),
        ("edge:tr-Emel", lambda: edge_speak(TR, "tr-TR-EmelNeural"), "mp3", TR),
        ("edge:en-Aria", lambda: edge_speak(EN, "en-US-AriaNeural"), "mp3", EN),
        ("gtranslate:tr", lambda: gtranslate_speak(TR, "tr"), "mp3", TR),
    ]
    if not quick:
        cases += [
            ("ttsmp3:Filiz", lambda: ttsmp3_speak("Merhaba! Bu bir kalite testidir.", "Filiz"),
             "mp3", "Merhaba! Bu bir kalite testidir."),
            ("espeak:tr", lambda: espeak_speak(TR, "tr"), "wav", TR),
            ("espeak:en", lambda: espeak_speak(EN, "en"), "wav", EN),
            ("piper:tr-dfki", lambda: _piper(TR), "wav", TR),
            ("kokoro:en", lambda: _kokoro(EN), "wav", EN),
        ]

    for name, fn, ext, ref in cases:
        try:
            import time
            t0 = time.time()
            audio, e = fn()
            p = os.path.join(out, name.replace(":", "_") + "." + ext)
            with open(p, "wb") as f:
                f.write(audio)
            row = dict(case=name, ok=True, bytes=len(audio), ms=int((time.time() - t0) * 1000),
                       dur=dur(p), file=p)
            if want_wer:
                row["wer"] = _asr_wer(p, ref)
            rows.append(row)
            print("  [OK ] %-16s %7d B %5dms dur=%s%s" %
                  (name, len(audio), row["ms"], row["dur"],
                   (" WER=%.1f%%" % (row.get("wer", 0) * 100)) if want_wer else ""))
        except Exception as ex:
            rows.append(dict(case=name, ok=False, error=str(ex)))
            print("  [HATA] %-16s %s" % (name, str(ex)[:100]))

    # auto zinciri
    try:
        r = synthesize("Merhaba, otomatik seçim testi.", engine="auto",
                       out=os.path.join(out, "auto.mp3"))
        rows.append(dict(case="auto-chain", ok=r["ok"], engine=r.get("engine"),
                         file=r.get("file")))
        print("  [OK ] auto-chain       → motor=%s (%d bayt)" %
              (r.get("engine"), r.get("bytes", 0)))
    except Exception as ex:
        rows.append(dict(case="auto-chain", ok=False, error=str(ex)))
        print("  [HATA] auto-chain     %s" % str(ex)[:100])

    ok_n = sum(1 for r in rows if r.get("ok"))
    print("\nSONUÇ: %d/%d başarılı" % (ok_n, len(rows)))
    with open(os.path.join(out, "selftest.json"), "w") as f:
        json.dump(rows, f, ensure_ascii=False, indent=1)
    print("kanıt:", os.path.join(out, "selftest.json"))
    return 0 if ok_n == len(rows) else 1


def _piper(text):
    try:
        from piper import PiperVoice, SynthesisConfig  # noqa
    except ImportError:
        raise RuntimeError("piper-tts kurulu değil")
    d = os.path.join(os.path.expanduser("~"), ".text_to_voice", "piper")
    return _local("piper", text, d)


def _kokoro(text):
    try:
        import kokoro_onnx  # noqa
    except ImportError:
        raise RuntimeError("kokoro-onnx kurulu değil")
    d = os.path.join(os.path.expanduser("~"), ".text_to_voice", "kokoro")
    return _local("kokoro", text, d)


def _local(eng, text, d):
    from text_to_voice import piper_speak, kokoro_speak
    if eng == "piper":
        return piper_speak(text, "tr_TR-dfki-medium", model_dir=d)
    return kokoro_speak(text, "af_heart", model_dir=d)


def _asr_wer(path, ref):
    """z-ai asr ile transkripsiyon → WER (yoksa None)."""
    if subprocess.run(["which", "z-ai"], capture_output=True).returncode != 0:
        return None
    wav = path + ".16k.wav"
    subprocess.run(["ffmpeg", "-y", "-v", "quiet", "-i", path, "-ar", "16000", "-ac", "1", wav],
                   check=False)
    jr = path + ".asr.json"
    r = subprocess.run(["z-ai", "asr", "-f", wav, "-o", jr],
                       capture_output=True, text=True, timeout=180)
    try:
        with open(jr) as f:
            return wer(ref, json.load(f)["text"])
    except Exception:
        return None


if __name__ == "__main__":
    sys.exit(main())
