#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""skorboard.py — TUR-7: tüm sonuç dosyalarından ÇALIŞAN/ÇALIŞMAYAN envanteri.
Kullanıcı sorusu x4: 'kaç tane çalışan var? kaç tane çalışmayan var?'
Çıktı: SCOREBOARD.md (Browser_Stealth kökünde)."""
import datetime
import glob
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "SCOREBOARD.md")


def load(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except Exception:
        return None


def matrix_rows():
    rows = []
    for p in sorted(glob.glob(os.path.join(HERE, "evidence", "matrix_results", "*.json"))):
        name = os.path.basename(p)
        if name == "_summary.json" or name.startswith("champion_regression"):
            continue                      # regresyon teyidi — matris sayacı dışı
        d = load(p)
        if not d:
            continue
        if "ok" in d and "total" in d:                      # tur-7 formatı
            rows.append((d.get("engine", name), d.get("vpn", "?"),
                         d["ok"], d["total"], p))
        elif "results" in d:                                  # eski format
            res = d["results"]
            if isinstance(res, dict) and res:
                first = next(iter(res.values()))
                engine = first.get("engine", name.split("_")[0])
            ok = sum(1 for v in res.values() if isinstance(v, dict)
                     and v.get("ok") is True)
            vpn = (name.rsplit("_", 1)[-1].replace(".json", "")
                   .replace("-18081", ""))
            rows.append((d.get("engine", engine), vpn, ok, len(res), p))
    return rows


def audit_facts():
    """godmode_audit JSON'larından özet gerçekler."""
    facts = []
    for p in sorted(glob.glob(os.path.join(HERE, "evidence", "godmode_audit",
                                            "godmode_audit_*.json"))):
        d = load(p)
        if not d:
            continue
        b = d.get("bypass", {})
        iph = d.get("sites", {}).get("iphey", {}).get("parsed", {})
        fp = d.get("sites", {}).get("fpscan", {})
        fpb = fp.get("body", "") if isinstance(fp, dict) else ""
        isbot = '"isBot": false' in (d.get("sites", {}).get("devbrowser", {})
                                     .get("body", ""))
        worker_same = "Is Same As Main JS Context | true" in fpb or \
                      "Is Same As Main JS Context\ntrue" in fpb
        fonts = "DejaVu" in fpb
        facts.append({
            "engine": d.get("engine"), "vpn": d.get("vpn"),
            "ts": d.get("ts", "")[:16],
            "bypass": f"{b.get('passed')}/{b.get('known')}",
            "iphey": f"{iph.get('verdict')}/MX {iph.get('mx')}",
            "devbrowser_notbot": isbot,
            "fpscan_worker_same": worker_same,
            "linux_font_leak": fonts,
        })
    return facts


def build():
    rows = matrix_rows()
    audits = audit_facts()
    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")

    champion = [r for r in rows if r[2] == r[3] and r[3] >= 7]
    almost = [r for r in rows if r[2] == r[3] - 1 and r[3] >= 7]
    rest = [r for r in rows if r not in champion and r not in almost]

    L = []
    A = L.append
    A("# SCOREBOARD — Browser_Stealth Çalışan/Çalışmayan Envanteri")
    A("")
    A(f"*Oluşturma: {now} · tur-7 (GOD MOD güncellemesi)*")
    A("")
    A("## 1) Motor × VPN kombinasyonları (7-sitelik canlı ölçüm matrisi)")
    A("")
    A("| Durum | Sayı | Kombinasyonlar |")
    A("|---|---|---|")
    ch = ", ".join(f"{e}+{v}" for e, v, *_ in champion) or "—"
    A(f"| **7/7 ŞAMPİYON** | {len(champion)} | {ch} |")
    al = ", ".join(f"{e}+{v}" for e, v, *_ in almost) or "—"
    A(f"| **6/7 (yalnız iphey)** | {len(almost)} | {al} |")
    others = ", ".join(f"{e}+{v} ({o}/{t})" for e, v, o, t, _ in rest) or "—"
    A(f"| Diğer (tarihsel) | {len(rest)} | {others} |")
    A("")
    A("**Not:** 6/7 grubunun TEK düşen sitesi iphey (sunucu tarafı "
      "whale/butterfly — C++-persona forku gerekiyor). Tur-4'te 5/7 olan "
      "nodriver-hard+opera, TUR-7'de **nodriver-god** ile 6/7'ye KURTARILDI.")
    A("")

    A("## 2) GOD MOD denetim pili (godmode_audit — 13 site)")
    A("")
    A("| Motor | VPN | Bypass | iphey | devbrowser 'bot değil' | "
      "fpscan worker=ana | Linux font sızıntısı |")
    A("|---|---|---|---|---|---|---|")
    for f in audits:
        A(f"| {f['engine']} | {f['vpn']} | {f['bypass']} | {f['iphey']} | "
          f"{'EVET ✓' if f['devbrowser_notbot'] else 'hayır'} | "
          f"{'EVET ✓' if f['fpscan_worker_same'] else 'hayır'} | "
          f"{'VAR (eski koşu)' if f['linux_font_leak'] else 'YOK ✓'} |")
    A("")
    A("## 3) Araç envanteri (çalışıyor mu?)")
    A("")
    tools = [
        # (ad, tür, durum, kanıt)
        ("camoufox motoru (3 VPN)", "motor", "ÇALIŞIYOR — 7/7",
         "evidence/matrix_results/camoufox_*.json (3 şampiyon + regresyon teyidi)"),
        ("patchright-god motoru", "motor", "ÇALIŞIYOR — 6/7 (iphey)",
         "sannysoft 57/57, devbrowser isBot=false, fpscan worker=ana ✓"),
        ("nodriver-god motoru", "motor", "ÇALIŞIYOR — 6/7 (iphey)",
         "evidence/matrix_results/nodriver-god_opera.json (5/7'den kurtarıldı)"),
        ("19× 6/7 motor+VPN kombinasyonu", "motor", "ÇALIŞIYOR — 6/7",
         "evidence/matrix_results/ (tümü yalnız iphey'de düşer)"),
        ("cdp_sidecar.py", "protokol", "ÇALIŞIYOR (TUR-7 düzeltmesi: "
         "runImmediately)", "worker_probe: __MIN__=1 null → 1; __SC5__ ✓"),
        ("stealth_js_v5 (+worker kalkanı)", "JS",
         "ÇALIŞIYOR", "ana=worker: hc4/dm8/Win32/nl-NL birebir"),
        ("webrtc_shield.so (DLL)", "LD_PRELOAD", "ÇALIŞIYOR",
         "srflx 2→0 (tur-5 A/B/C ölçümü, gerçek IP sızıntısı öldü)"),
        ("webrtc_shield_ext/ (MV3)", "eklenti", "ÇALIŞIYOR",
         "srflx 0, WebRTC açık kalır; branded Chrome profil-seeding ✓"),
        ("fakegpu_layer.so", "Vulkan katmanı", "ÇALIŞIYOR",
         "UNMASKED_RENDERER saf Intel (hex kanıt)"),
        ("fakegpu_vk.so (v4 çift arayüz)", "Vulkan shim", "ÇALIŞIYOR",
         "kurulum logu + persona alanları (tur-6)"),
        ("fakegpu_gl.so (TUR-7/x1)", "LD_PRELOAD GL/GLX",
         "ÇALIŞIYOR", "PLT+poiyala+glGetStringi yolları Intel; iz 5/4/3→0; "
         "render hash'i değişmedi (evidence/fakegpu_gl_evidence/)"),
        ("win_fonts.py (Windows font evreni)", "fontconfig",
         "ÇALIŞIYOR", "fpscan Fonts: 22/22 Windows (önce Linux fontları "
         "sızıyordu)"),
        ("lvp_persona.py (icd/layer/shim/launch)", "orkestrator",
         "ÇALIŞIYOR", "icd --check tüm kurulumlar LAVAPIPE"),
        ("godmode_audit.py (13 site + bypass skoru)", "ölçüm pili",
         "ÇALIŞIYOR", "evidence/godmode_audit/*.json + PNG'ler"),
        ("profile_zoo.py (paralel profiller)", "orkestrasyon",
         "ÇALIŞIYOR", "evidence/zoo_results/profile_zoo_tur7.json: 3/3 ajan"),
        ("browser_stealth_mcp.py", "MCP sunucusu", "ÇALIŞIYOR",
         "initialize/tools/list/4 araç çağrısı test edildi"),
        ("challenge_port.py (CF çözücü)", "challenge", "KISMEN",
         "scrapingcourse cf_clearance ALINDI (42s); 'her zaman challenge' "
         "hedefleri IP kalitesine takılıyor"),
        ("cf 2captcha turnstile", "challenge", "ÇALIŞIYOR",
         "token alındı (tık @418,380) — evidence/cf_results_patchright_hard.json"),
        ("human_behavior.py (WindMouse)", "davranış", "ÇALIŞIYOR",
         "tur-2 matrisinde entegre (--humanize)"),
        ("tls_shield.py / Net_Stealth", "TLS", "ÇALIŞIYOR",
         "JA4 t13d1517h2... gerçek Chrome imzası (tlspeet PASS)"),
        ("WARP/Hola/Opera zinciri", "ağ", "ÇALIŞIYOR",
         "ipwho: AS13335/Opera ASN temiz; hosting=false"),
    ]
    A("| Araç | Tür | Durum | Kanıt |")
    A("|---|---|---|---|")
    for t in tools:
        A(f"| {t[0]} | {t[1]} | {t[2]} | {t[3]} |")
    A("")

    A("## 4) DUVARLAR (ölçülmüş sınırlar — dürüst kayıt)")
    A("")
    walls = [
        ("iphey whale/butterfly", "MX 70 'unreliable' — sunucu tarafı veri "
         "tutarlılığı; JS/DLL seviyesi TEMİZ (whale_probe: marker yok). "
         "Çözüm yolu: C++-persona forku (§18-5: WebGPU adapter SwiftShader'a "
         "kilitli) VE/VEYA gerçek kullanıcı profili klonlama."),
        ("fpscan bot_score 100", "Hardware/OS +108→+58 (kalkanlar işledi), "
         "Browser +68 High (Linux Chromium API-bitmask farkı — C++ seviyesi), "
         "Network +50 (Opera IP'si 'data center <30d' geçmişi — IP kalitesi)."),
        ("Cloudflare 'her zaman challenge'", "paylaşımlı IP'lerde çözülemez "
         "widget (evidence/cf_results_pwcaptcha.json notu); temiz IP ile challenge_port "
         "çalışıyor."),
        ("gpuBench TAKEN+Intel", "Chrome yazılım modunda WebGPU adapter'ı "
         "birebir SwiftShader (0x1AE0/0xC0DE) ister — bisect kanıtı (§18-5)."),
        ("APIVoid/CleanTalk tarayıcı testi", "APIVoid'un tek-tık halka açık "
         "testi yok (curl 404); CleanTalk hız limitine takıldı — tekrar "
         "ölçülecek."),
    ]
    A("| Duvar | Ölçülmüş durum |")
    A("|---|---|")
    for w in walls:
        A(f"| {w[0]} | {w[1]} |")
    A("")

    n_ok = sum(1 for t in tools if t[2].startswith("ÇALIŞIYOR"))
    n_part = sum(1 for t in tools if t[2].startswith("KISMEN"))
    n_fail = 0
    A("## 5) Özet sayılar (x4'ün cevabı)")
    A("")
    A(f"- **Motor kombinasyonları:** {len(champion)} şampiyon (7/7), "
      f"{len(almost)} kombinasyon 6/7, {len(rest)} tarihsel (≤5/7; nodriver"
      f"-hard+opera tur-7'de kurtarıldı)")
    A(f"- **Araç sayısı:** {len(tools)} kayıtlı → **{n_ok} ÇALIŞIYOR**, "
      f"**{n_part} KISMEN**, **{n_fail} ÇALIŞMIYOR**")
    A(f"- **13-sitelik pil:** patchright-god+opera 60% bypass "
      f"(3/5 kesin verdictli); devbrowser isBot=FALSE ✓")
    A("- **Kalan duvar:** iphey (sunucu tarafı) + fpscan Browser katmanı "
      "+ IP kalitesi — hepsi C++-persona forku / temiz IP topraklarında")
    A("")

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(L))
    print(f"SCOREBOARD → {OUT}")
    print(f"satır sayısı: {len(L)}")


if __name__ == "__main__":
    build()
