#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
DEEP Full-Sweep Mining Pipeline — 70.866 depo, her satır taranır.
  indir (tar.gz) -> çıkar -> HER SATIR tara -> tespit bilgisini hasat et -> sil
Resumable: state.jsonl. Dalga: --max-seconds S
"""
import argparse, gzip, hashlib, io, json, os, re, shutil, signal, sys, tarfile, threading, time
from collections import Counter, OrderedDict
import requests
from concurrent.futures import ThreadPoolExecutor

BASE = os.path.dirname(os.path.abspath(__file__))
REPOS_TSV = os.path.join(BASE, "repos.tsv")
SHARD = int(os.environ.get("SWEEP_SHARD", "-1"))
SHARDS = int(os.environ.get("SWEEP_SHARDS", "2"))
STATE = os.path.join(BASE, f"state.jsonl" if SHARD < 0 else f"state.shard{SHARD}.jsonl")
KB = os.path.join(BASE, "kb")
KB_FILES = os.path.join(KB, "files")
SIG_JSONL = os.path.join(KB, f"signals.jsonl" if SHARD < 0 else f"signals.shard{SHARD}.jsonl")
FILES_IDX = os.path.join(KB, f"files_index.jsonl" if SHARD < 0 else f"files_index.shard{SHARD}.jsonl")
PROGRESS = os.path.join(BASE, "progress.log")
TMP_ROOT = os.path.join(BASE, "tmp", f"s{SHARD}" if SHARD >= 0 else "s0")
TOKEN = os.environ.get("GH_TOKEN", "")

for d in (KB_FILES, TMP_ROOT):
    os.makedirs(d, exist_ok=True)

# ---------------------------------------------------------------- patternler
PACKER_NAMES = r"""(?:upx|vmprotect|vmp[0-9]?|themida|winlicense|enigma|
aspack|asprotect|armadillo|exe-?cryptor|pecompact|petite|t[e]lock|mpress|
nspack|upack|fsg|mew|molebox|neolite|pelock|svkp|starforce|safedisc|securom|
hackshield|confuserex|eazfuscator|reactor|smartassembly|obfuscar|dotfuscator|
crypto[- ]?obfuscator|spices|xenocode|codeveil|dnguard|ilprotector|clisecure|
maxtocode|goliath|babel|de4dot|dnspy|peid|detect[- ]it[- ]easy|\bdie\b|
pyinstaller|pyarmor|py2exe|nuitka|electron|asar|bytenode|hermes|jsfuck|
obfuscator\.io|autoit|nsis|inno|installshield|wxapkg|binwalk|il2cpp|unity|
renpy|godot|unreal|dex|apk|odex|frida|脱壳|加固|脱壳|梆梆|爱加密|乐固|娜迦|
nagain|ijiami|bangcle|secneo|360加固|腾讯|百度|易盾|顶象|packer|packd|unpac|
ispack|packed|protector|packdetect|entropy)"""

# Tier-B: somut tespit bilgisi taşıyan satırlar
RE_NAME_CMP = re.compile(
    r"""(?:==|!=|\bin\b|contains|startswith|endswith|indexOf|strcmp|StrCmp|
matches|search|find|lower\(\)\s*==|equals)[^"\n]{0,40}["'][^"'\n]{0,60}?""" +
    PACKER_NAMES + r"""[^"'\n]{0,40}["']""", re.IGNORECASE | re.VERBOSE)

RE_HEX_SIG = re.compile(
    r"""(?:\A|[^0-9A-Fa-f])((?:[0-9A-Fa-f]{2}[\s\?]{1,3}){7,}[0-9A-Fa-f]{2})"""
    r"""|((?:[0-9A-Fa-f]{2}\?{0,2}){16,})""")

RE_ENTROPY = re.compile(
    r"""entropy[^0-9\n]{0,30}[<>=!]{1,2}\s*[67]\.\d+|[67]\.\d+[^0-9\n]{0,20}entropy""", re.IGNORECASE)

KNOWN_SECTIONS = set("""upx0 upx1 upx2 upx! .vmp0 .vmp1 .vmp2 .vmp .themida .winlice
.aspack .asprotect .adata .enigma1 .enigma2 .enigmav .petite .telock .pec1 .pec2
.mpress1 .mpress2 .nsp0 .nsp1 .nsp2 .nsp1 .pebundle .peresect .svkp .rezend
.fsg .meW .mew .neolite .pelock .polysec .packed1 .rmnet .seau .shrink1 .shrink2
.spf1 .spf2 .taz .tsuarch .tsustub .uelle .upx0 .vmp0 .vvpack .winlice .wwpack
.xpu .yeza .zdata .zhash .aspack .ecode .enigma1 .exect .mnbvc .nfd .nfo
.phx .sforce .themida .taz .upx .vmp .wpx .yP .GLMP .idata2 .ktext .lZW
.pkware .securtext .aspack .CCG .charmve .cyberbob .DAStub .DBP .eLink92
.FLYA .ghost .handy .hlmast .hzyk .InFoe .jvr .Krypton .LC .nina .pe1
.perplex .prepsi .RLPack .ROSE .s0 .s1 .s2 .secuROM .ShAG .SHAD .srx0 .srx1
.StaD .svkp .swda .tc0 .tc1 .themida .tPELock .UPX0 .UPX1 .UPX2 .UPX!
.vbe .vmp0 .vmp1 .vmp2 .VV. .WinLic .wlock .Wres .xANDx .xckc .xcvr .XdU
.xemu .XeP .xMF .xoR .xtension .xZ .yoda .yP .YPDA .YPO .ysb .zdtk .Zif
Zif zData .zL .ZLock .zP .ZPP""".split())

RE_SEC_CTX = re.compile(r"""(?:section|segment|szname|s_name|hdr\.name|
sectionname|section_name|\.name)\b""", re.IGNORECASE)

RE_YARA_START = re.compile(r"(?:^|\n)\s*(?:private\s+|global\s+)*rule\s+\w")

# DOĞRUSAL hex koşusu (patolojik geri-izleme YOK — sınırlı sınıf taraması)
RE_HEXRUN = re.compile(r"[0-9A-Fa-f?]{32,}")

MAGIC_TOKENS = re.compile(
    r"""["'](?:%s)["']""" % "|".join(re.escape(s) for s in
    ["UPX!", "UPX0", "UPX1", "UPX2", ".vmp", ".vmp0", ".vmp1", ".themida",
     ".winlice", ".enigma1", ".enigma2", ".aspack", ".asprotect", ".adata",
     ".petite", ".tElock", ".pec1", ".pec2", ".MPRESS1", ".MPRESS2",
     ".nsp0", ".nsp1", ".petite", ".sforce", ".ecrypt", ".ecode",
     "MEI\014\013\012\013\016", "PYZ", "AU3!EA06", "AU3!EA05",
     "V1MMWX", "RENPY RPC2", "RPA-3.0", "UnityFS", "UnityWeb",
     "UnityWebData1.0", "CAFEBABE", "dex\n035", "dey\n", "Inno",
     "NullsoftInst", "ISc(", "MSCF", "Rar!", "7z", "SZDD", "KGB_",
     "_FVH", "RPA-2.0", "GLOBAL-METADATA", "confuserex", "ConfuserEx",
     "Themida", "VMProtect", "Enigma", "ASPack", "ASProtect", "UPX",
     "MoleBox", "SECUROM", "SAFEDISC", "StarForce", "MPRESS", "PECompact",
     "NsPack", "FSG", "MEW", "Upack", "tElock", "ExeCryptor", "Armadillo"]))

HIGH_EXT_TXT = (".yara", ".yar", ".yrl", ".sig", ".sg", ".db", ".txt", ".json",
                ".csv", ".ini", ".yaml", ".yml", ".toml", ".conf", ".cfg")
SRC_EXT = (".py", ".js", ".ts", ".cs", ".java", ".cpp", ".cc", ".c", ".cxx",
           ".hpp", ".h", ".go", ".rs", ".rb", ".php", ".ps1", ".lua", ".sh",
           ".pl", ".bat", ".asm", ".kt", ".swift", ".scala", ".m", ".mm")
HIGH_NAME_HINT = re.compile(
    r"""(?:packer|packed|protect|unpack|detect|signature|sigdb|peid|userdb|
yara|magic|entropy|section|packers|protector|die|fingerpr)""", re.IGNORECASE | re.VERBOSE)

def is_text(data: bytes) -> bool:
    if not data:
        return False
    return b"\x00" not in data[:4096]

# ---------------------------------------------------------------- durum
state_lock = threading.Lock()
kb_lock = threading.Lock()
sig_seen = set()
sig_seen_lock = threading.Lock()
kind_counts = Counter()
KIND_CAPS = {"yara_rule": 5_000_000, "peid_sig": 2_000_000, "peid_name": 1_000_000,
             "hex_sig": 4_000_000, "magic": 2_500_000, "name_cmp": 2_000_000,
             "section": 1_000_000, "entropy": 500_000}
done = set()
stats = Counter()
stats_lock = threading.Lock()

def _sig_files():
    import glob
    return sorted(glob.glob(os.path.join(KB, "signals*.jsonl")))

def _state_files():
    import glob
    return sorted(glob.glob(os.path.join(BASE, "state*.jsonl")))

def load_state():
    for sf in _state_files():
        with open(sf, encoding="utf-8") as f:
            for line in f:
                try:
                    j = json.loads(line)
                    done.add(j["repo"])
                except Exception:
                    pass
    for sf in _sig_files():
        with open(sf, encoding="utf-8") as f:
            for line in f:
                try:
                    j = json.loads(line)
                    sig_seen.add(j["h"])
                    kind_counts[j["k"]] += 1
                except Exception:
                    pass

def append_state(obj):
    with state_lock:
        with open(STATE, "a", encoding="utf-8") as f:
            f.write(json.dumps(obj, ensure_ascii=False) + "\n")

# ---------------------------------------------------------------- tar güvenli çıkarma
def safe_extract(tf, dest, max_members=25000, max_bytes=260*1024*1024, max_file=52*1024*1024,
                 tolerate_trunc=False):
    total = 0
    n = 0
    try:
        for m in tf:
            n += 1
            if n > max_members:
                return False
            if not (m.isreg() or m.isdir()):
                continue
            if m.size > max_file:
                continue
            total += m.size
            if total > max_bytes:
                return False
            try:
                tf.extract(m, dest, filter="data")
            except Exception:
                continue
    except (tarfile.TarError, EOFError, OSError, gzip.BadGzipFile):
        # kesik akış (toobig kısmi indirme): şimdiye kadar çıkarılanlar yeterli
        if not tolerate_trunc:
            return False
    return True

# ---------------------------------------------------------------- satır madencisi
def mine_file(path, rel, repo, cat, out_signals, ctx):
    try:
        st = os.stat(path)
    except OSError:
        return
    ext = os.path.splitext(rel)[1].lower()
    name = os.path.basename(rel).lower()
    is_siglike = ext in HIGH_EXT_TXT or HIGH_NAME_HINT.search(name)
    size_cap = (16*1024*1024) if (is_siglike and ext in (".yara", ".yar", ".yrl", ".sig", ".db", ".txt")) else (4*1024*1024)
    if st.st_size > size_cap or st.st_size == 0:
        return
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError:
        return
    if not is_text(data):
        return
    ctx["scanned_bytes"] += len(data)
    if ctx["scanned_bytes"] > 48*1024*1024:
        ctx["truncated"] = True
        return
    try:
        text = data.decode("utf-8", errors="replace")
    except Exception:
        return

    # --- önfiltre bölgesi: 5MB üstü genel dosyalarda baş4MB+kuyruk1MB
    is_sig_ext = ext in (".yara", ".yar", ".yrl", ".sig", ".sg") or "userdb" in name or "peid" in name
    if len(text) > 5*1024*1024 and not is_sig_ext:
        zone = text[:4*1024*1024] + "\n" + text[-1024*1024:]
    else:
        zone = text

    # HIZLI ÖNFİLTRE (doğrusal desenler): eşleşme yoksa satır taraması atla
    if not is_sig_ext:
        if not (MAGIC_TOKENS.search(zone) or RE_HEXRUN.search(zone) or
                RE_NAME_CMP.search(zone) or RE_ENTROPY.search(zone) or
                RE_SEC_CTX.search(zone) or RE_YARA_START.search(zone) or
                ("[" in zone and "]" in zone and ext in (".txt", ".db", ".sig", "")
                 and "signature" in zone[:65536].lower())):
            return

    n_signals = 0
    yara_buf = []
    yara_depth = 0
    in_yara = False
    high_value = False
    hv_tag = None

    # satır taraması bölgesi de sınırlı
    if len(text) > 8*1024*1024 and not is_sig_ext:
        lines = (text[:6*1024*1024] + "\n" + text[-1024*1024:]).splitlines()
    else:
        lines = text.splitlines()
    for i, ln in enumerate(lines):
        ls = ln.strip()
        if not ls or len(ls) > 600:
            continue
        low = ls.lower()

        # --- YARA state machine
        if in_yara is False and "rule" in low and re.match(r"(?:private\s+|global\s+)*rule\s+\w", ls):
            in_yara = True
            yara_depth = ls.count("{") - ls.count("}")
            yara_buf = [ls]
            if yara_depth <= 0 and "{" in ls and "}" in ls:
                # tek satırlık kural
                rule_txt = ls
                if len(rule_txt) < 16384:
                    h = hashlib.md5(("yara_rule" + rule_txt).encode("utf-8", "replace")).hexdigest()
                    if h not in sig_seen:
                        out_signals.append({"k": "yara_rule", "t": rule_txt, "r": repo, "c": cat,
                                            "p": rel, "n": i+1, "h": h})
                        n_signals += 1
                in_yara = False
                yara_buf = []
            continue
        if in_yara:
            yara_buf.append(ls)
            yara_depth += ls.count("{") - ls.count("}")
            if yara_depth <= 0:
                rule_txt = "\n".join(yara_buf)
                if len(rule_txt) < 16384:
                    kind = "yara_rule"
                    h = hashlib.md5((kind + rule_txt).encode("utf-8", "replace")).hexdigest()
                    if h not in sig_seen:
                        out_signals.append({"k": kind, "t": rule_txt, "r": repo, "c": cat,
                                            "p": rel, "n": i+1, "h": h})
                        n_signals += 1
                in_yara = False
                yara_buf = []
            elif len(yara_buf) > 3000:
                in_yara = False
                yara_buf = []
            continue

        # --- PEiD userdb girişi
        if ls.startswith("[") and ls.endswith("]") and ext in (".txt", ".db", ".sig", ""):
            out_signals.append({"k": "peid_name", "t": ls, "r": repo, "c": cat, "p": rel, "n": i+1,
                                "h": hashlib.md5(("peid_name"+ls).encode()).hexdigest()})
            n_signals += 1
            high_value = True
            hv_tag = hv_tag or "peid"
            continue
        if re.match(r"signature\s*=", ls, re.IGNORECASE):
            out_signals.append({"k": "peid_sig", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                "h": hashlib.md5(("peid_sig"+ls).encode()).hexdigest()})
            n_signals += 1
            high_value = True
            hv_tag = hv_tag or "peid"
            continue

        # --- hex imza
        m = RE_HEX_SIG.search(ls)
        if m and (ext in HIGH_EXT_TXT or HV_SRC_NAME(name) or ctx["kw"]):
            frag = m.group(1) or m.group(2) or ""
            if len(frag) >= 16:
                out_signals.append({"k": "hex_sig", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                    "h": hashlib.md5(("hex_sig"+frag).encode()).hexdigest()})
                n_signals += 1
                if ext in HIGH_EXT_TXT:
                    high_value = True
                    hv_tag = hv_tag or "sig"

        # --- magic / isim karşılaştırma / bölüm adı / entropi
        if MAGIC_TOKENS.search(ls):
            out_signals.append({"k": "magic", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                "h": hashlib.md5(("magic"+ls).encode("utf-8","replace")).hexdigest()})
            n_signals += 1
            if ext in SRC_EXT:
                high_value = True
                hv_tag = hv_tag or "src"
        elif RE_NAME_CMP.search(ls):
            out_signals.append({"k": "name_cmp", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                "h": hashlib.md5(("name_cmp"+ls).encode("utf-8","replace")).hexdigest()})
            n_signals += 1
            if ext in SRC_EXT:
                high_value = True
                hv_tag = hv_tag or "src"
        else:
            if RE_SEC_CTX.search(ls):
                toks = set(re.findall(r"[.\w]{2,12}", ls))
                if toks & KNOWN_SECTIONS:
                    out_signals.append({"k": "section", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                        "h": hashlib.md5(("section"+ls).encode("utf-8","replace")).hexdigest()})
                    n_signals += 1
                    high_value = True
                    hv_tag = hv_tag or "src"
            if RE_ENTROPY.search(ls):
                out_signals.append({"k": "entropy", "t": ls[:400], "r": repo, "c": cat, "p": rel, "n": i+1,
                                    "h": hashlib.md5(("entropy"+ls).encode("utf-8","replace")).hexdigest()})
                n_signals += 1
                if ext in SRC_EXT:
                    high_value = True
                    hv_tag = hv_tag or "src"

        if n_signals > 500:
            break

    # --- yüksek değerli dosya: tam içerik kaydet
    is_sig_file = ext in (".yara", ".yar", ".yrl") or "userdb" in name or "peid" in name
    if is_sig_file and len(data) <= 2*1024*1024 and ("rule" in text[:65536].lower() or
            ("[" in text[:65536] and "]" in text[:65536]) or "signature" in text[:65536].lower()):
        high_value = True
        hv_tag = "yara" if ext in (".yara", ".yar", ".yrl") else "peid"
    elif HIGH_NAME_HINT.search(name) and ext in SRC_EXT + HIGH_EXT_TXT and len(data) <= 512*1024:
        if MAGIC_TOKENS.search(text) or RE_HEX_SIG.search(text) or RE_NAME_CMP.search(text):
            high_value = True
            hv_tag = hv_tag or "src"

    if high_value and hv_tag and len(data) <= (2*1024*1024 if is_siglike else 512*1024):
        sha = hashlib.sha256(data).hexdigest()
        fp = os.path.join(KB_FILES, sha[:2], sha)
        saved = False
        if not os.path.exists(fp):
            os.makedirs(os.path.dirname(fp), exist_ok=True)
            try:
                with open(fp, "wb") as f:
                    f.write(data)
                saved = True
            except OSError:
                pass
        with kb_lock:
            with open(FILES_IDX, "a", encoding="utf-8") as f:
                f.write(json.dumps({"r": repo, "c": cat, "p": rel, "s": sha,
                                    "t": hv_tag, "z": len(data), "new": saved},
                                   ensure_ascii=False) + "\n")

def low_head(text):
    return text[:65536].lower()

def HV_SRC_NAME(name):
    return bool(HIGH_NAME_HINT.search(name))

# ---------------------------------------------------------------- depo işleyici
def process_repo(session, fn, cats, deadline):
    url = f"https://github.com/{fn}/archive/HEAD.tar.gz"
    tdir = os.path.join(TMP_ROOT, hashlib.md5(fn.encode()).hexdigest())
    sigs = []
    ctx = {"scanned_bytes": 0, "truncated": False, "kw": True, "stop": False}
    MAX_SCAN = 48*1024*1024
    repo_deadline = min(deadline, time.time() + 150)   # depo başına duvar-saati bütçesi
    try:
        for attempt in (1, 2):
            try:
                r = session.get(url, stream=True, timeout=(10, 60),
                                allow_redirects=True)
                if r.status_code == 404:
                    return {"repo": fn, "cat": cats, "st": "dead"}
                if r.status_code in (403, 429):
                    return {"repo": fn, "cat": cats, "st": "ratelimit"}
                if r.status_code >= 500:
                    time.sleep(3 * attempt)
                    continue
                break
            except requests.RequestException:
                if attempt == 2:
                    return {"repo": fn, "cat": cats, "st": "err"}
                time.sleep(2)
        else:
            return {"repo": fn, "cat": cats, "st": "err"}

        clen = int(r.headers.get("content-length") or 0)
        if clen > 256*1024*1024:
            r.close()
            return {"repo": fn, "cat": cats, "st": "toobig", "z": clen}

        buf = io.BytesIO()
        total = 0
        over = False            # 64MB sınırı/süre aşımı → KISMİ tara (her satır mümkün olduğunca)
        for chunk in r.iter_content(chunk_size=262144):
            if time.time() > repo_deadline:
                over = True
                break
            total += len(chunk)
            if total > 64*1024*1024:
                over = True
                break
            buf.write(chunk)
        r.close()
        if total < 120:
            return {"repo": fn, "cat": cats, "st": "empty", "z": total}

        buf.seek(0)
        nfiles = 0
        try:
            with tarfile.open(fileobj=buf, mode="r:gz") as tf:
                safe_extract(tf, tdir, max_bytes=(80 if over else 120)*1024*1024,
                             tolerate_trunc=over)
        except (tarfile.TarError, OSError, EOFError):
            if not over:
                shutil.rmtree(tdir, ignore_errors=True)
                return {"repo": fn, "cat": cats, "st": "badtar", "z": total}
        if over and time.time() > repo_deadline:
            pass  # süre dolduysa bile çıkarılanlar taranır
        scan_deadline = repo_deadline + (45 if over else 0)   # kısmi tarama için ek süre

        for root, dirs, files in os.walk(tdir):
            if time.time() > scan_deadline:
                ctx["stop"] = True
                break
            dirs[:] = [d for d in dirs if d not in (".git", "node_modules")]
            for fl in files:
                if time.time() > scan_deadline:
                    ctx["stop"] = True
                    break
                p = os.path.join(root, fl)
                rel = os.path.relpath(p, tdir)
                if any(seg.startswith(".") and len(seg) > 1 for seg in rel.split(os.sep)[:1]):
                    pass
                ext = os.path.splitext(fl)[1].lower()
                if ext in (".png", ".jpg", ".jpeg", ".gif", ".ico", ".pdf", ".zip",
                           ".exe", ".dll", ".so", ".bin", ".apk", ".jar", ".woff",
                           ".woff2", ".ttf", ".otf", ".mp4", ".mp3", ".7z", ".rar",
                           ".gz", ".xz", ".bz2", ".class", ".pyc", ".o", ".a",
                           ".lib", ".obj", ".d", ".pyd", ".dylib", ".wasm"):
                    continue
                mine_file(p, rel, fn, cats, sigs, ctx)
                nfiles += 1
        # sinyalleri global dedup ile yaz (tür bazlı kapaklarla)
        nnew = 0
        if sigs:
            with sig_seen_lock:
                uniq = []
                for s in sigs:
                    if kind_counts[s["k"]] >= KIND_CAPS.get(s["k"], 1_000_000):
                        continue
                    if s["h"] not in sig_seen:
                        sig_seen.add(s["h"])
                        kind_counts[s["k"]] += 1
                        uniq.append(s)
                if uniq:
                    with open(SIG_JSONL, "a", encoding="utf-8") as f:
                        for s in uniq:
                            f.write(json.dumps(s, ensure_ascii=False) + "\n")
                    nnew = len(uniq)
        return {"repo": fn, "cat": cats, "st": ("toobig_scan" if over else "ok"),
                "z": total, "f": nfiles, "sg": len(sigs), "sgn": nnew, "trunc": ctx["truncated"] or over}
    except Exception as e:
        return {"repo": fn, "cat": cats, "st": "err", "e": str(e)[:120]}
    finally:
        shutil.rmtree(tdir, ignore_errors=True)

# ---------------------------------------------------------------- ana
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--max-seconds", type=int, default=540)
    ap.add_argument("--workers", type=int, default=12)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--cats", type=str, default="")
    args = ap.parse_args()

    t0 = time.time()
    # SIGTERM: dalga sonunda anında çık (state eklemeleri atomik eklemelerdir)
    signal.signal(signal.SIGTERM, lambda *_: os._exit(0))
    load_state()
    # TEK SEFERLİK migrasyon: eski toobig/badtar → yeni kısmi-tarama mantığıyla kuyruğa geri al
    # KİLİT: migration yalnız bir süreçte çalışır (flock); diğerleri atlar
    marker = os.path.join(BASE, ".migrated_toobig")
    rlist = os.path.join(BASE, "rescan.list")
    rescan = set()
    if os.path.exists(rlist):
        with open(rlist, encoding="utf-8") as f:
            rescan = {l.strip() for l in f if l.strip()}
    elif not os.path.exists(marker):
        import fcntl
        lockf = os.path.join(BASE, ".migrate.lock")
        lk = open(lockf, "w")
        got = False
        try:
            fcntl.flock(lk, fcntl.LOCK_EX | fcntl.LOCK_NB)
            got = True
        except OSError:
            got = False
        if got:
            try:
                if not os.path.exists(rlist) and not os.path.exists(marker):
                    for sf in _state_files():
                        keep = []
                        with open(sf, encoding="utf-8") as f:
                            for line in f:
                                try:
                                    j = json.loads(line)
                                    if j.get("st") in ("toobig", "badtar"):
                                        rescan.add(j["repo"]); continue
                                except Exception:
                                    pass
                                keep.append(line)
                        tmpf = sf + ".tmp"
                        with open(tmpf, "w", encoding="utf-8") as f:
                            f.writelines(keep)
                        os.replace(tmpf, sf)
                    done.difference_update(rescan)
                    with open(rlist, "w", encoding="utf-8") as f:
                        f.write("\n".join(sorted(rescan)))
                    open(marker, "w").write("migrated\n")
                    if rescan:
                        print(f"[wave] migrasyon: {len(rescan)} toobig/badtar kuyruğa geri alındı (en son öncelik)", flush=True)
            finally:
                fcntl.flock(lk, fcntl.LOCK_UN)
                lk.close()
    print(f"[wave] start: done={len(done)} sigseen={len(sig_seen)}", flush=True)

    repos = []
    with open(REPOS_TSV, encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) != 3:
                continue
            fn, url, cats = parts
            repos.append((fn, cats))
    # öncelik: tespit-değeri yüksek kategoriler önce; en son 24 (Diğer) ve toobig kısmi taramaları
    CAT_ORDER = {c: i for i, c in enumerate(
        "12 18 7 5 3 6 10 2 15 22 19 17 16 9 11 21 23 14 13 20 8 1 24 99".split())}
    repos = [r for r in repos if r[0] not in done]
    if SHARD >= 0:
        repos = [r for r in repos if int(hashlib.md5(r[0].encode()).hexdigest()[:8], 16) % SHARDS == SHARD]
    if args.cats:
        want = set(args.cats.split(","))
        repos = [r for r in repos if set(r[1].split(",")) & want]
    # rescan bayrağını EKLE, sonra bayrağa göre sırala
    repos = [(fn, cats, fn in rescan) for fn, cats in repos]
    def prio(item):
        fn, cats, rs = item
        if rs:
            return (98,)
        return (CAT_ORDER.get(cats.split(",")[0], 50),)
    repos.sort(key=prio)
    if args.limit:
        repos = repos[:args.limit]
    print(f"[wave] todo={len(repos)}", flush=True)

    session_local = threading.local()
    def get_session():
        if not hasattr(session_local, "s"):
            s = requests.Session()
            s.headers.update({"User-Agent": "deep-sweep-miner/1.0"})
            if TOKEN:
                s.headers["Authorization"] = f"Bearer {TOKEN}"
            session_local.s = s
        return session_local.s

    ratelimit_event = {"hit": False, "until": 0.0}

    def work(item):
        fn, cats, _rs = item
        if time.time() > deadline:
            return None
        while time.time() < ratelimit_event["until"]:
            time.sleep(2)
        res = process_repo(get_session(), fn, cats, deadline)
        if res["st"] == "cancel":
            return res
        if res["st"] == "ratelimit":
            with stats_lock:
                if not ratelimit_event["hit"]:
                    ratelimit_event["hit"] = True
                    ratelimit_event["until"] = time.time() + 90
                    print("[wave] RATE-LIMIT tespit edildi — 90s global duraklama", flush=True)
            time.sleep(5)
            res = process_repo(get_session(), fn, cats, deadline)
            if res["st"] == "ratelimit":
                res["st"] = "err"
            if res["st"] == "cancel":
                return res
        append_state(res)
        with stats_lock:
            stats[res["st"]] += 1
            stats["sg"] += res.get("sg", 0)
            stats["sgn"] += res.get("sgn", 0)
            stats["bytes"] += res.get("z", 0)
            n = stats["ok"] + stats["dead"] + stats["toobig"] + stats["toobig_scan"] + stats["empty"] + stats["badtar"] + stats["err"]
            if n % 250 == 0:
                print(f"[wave] {n} işlendi: {dict(stats)}", flush=True)
        return res

    deadline = t0 + args.max_seconds
    ex = ThreadPoolExecutor(max_workers=args.workers)
    futs = set()
    import concurrent.futures as cf
    for item in repos:
        if time.time() > deadline - 15:
            break
        futs.add(ex.submit(work, item))
        # kayan pencere: tamamlananları topla (kuyruk şişmesin)
        if len(futs) > args.workers * 4:
            _, futs = cf.wait(futs, timeout=0.2, return_when=cf.FIRST_COMPLETED)
    for f in futs:
        f.cancel()
    ex.shutdown(wait=True, cancel_futures=True)

    print(f"[wave] BİTTİ {int(time.time()-t0)}s: {dict(stats)}", flush=True)
    with open(PROGRESS, "a", encoding="utf-8") as f:
        f.write(json.dumps({"t": time.strftime("%F %T"), "sec": int(time.time()-t0),
                            "done_total": len(done) + stats["ok"] + stats["dead"] + stats["toobig"] + stats["toobig_scan"] + stats["empty"] + stats["badtar"] + stats["err"],
                            "stats": dict(stats)}, ensure_ascii=False) + "\n")

if __name__ == "__main__":
    main()
