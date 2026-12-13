#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_hardcore.py — GithubEater MOD-14 "HARDCORE_EAT" — VM_DETEKT uyarlaması (firstscan koşusu)
=========================================================================
100 binlerce repoyu İNDİR + kaynak kodunu SATIR SATIR ANALİZ et + yöntemleri
kendi projemize (FIRSTSCAN_LAB → REPO_COLLECTION_AI/virtualmachine_detect/DEV)
ekle. Tek proje yapabilecek güçte uçtan uca mod.

TEMA (PROMPT_SABLON; HEDEF=DEV): VM tespit/engelleme/bypass — CPUID vendor,
RDTSC, SIDT, WMI/SMBIOS, MAC OUI, artefaktlar, anti-debug, hook/bypass, .vmx.
Havuz: firstscan.md KALAN havuzu — REPO_COLLECTION_AI/virtualmachine_detect/
firstscan.md (60.737 benzersiz evren; parti zinciri + hardcore_vm_detect koşusu
36.308'ini yedi; kalanlar pool_sample.txt ile verilir — 0 repo yeniden indirilir).
Fazlar (varsayılan: hepsi sırayla):
  ingest  — kaynak MD'lerden (raw kanal) repo havuzu çıkar:
            paralel raw indirme → regex → dedupe → örneklem (--sample N)
  run     — N paralel worker: codeload tarball (0 API kotası, keep-alive)
            → bellekte akıştır → HER KOD DOSYASI pattern taraması (satır satır sayım)
            → teknik matrisi + fonksiyon hasadı + snippet hasadı + puanlama
            → repos.ndjson / snippets.ndjson (crash-safe, resume'lu)
  report  — teknik matrisi + top repo sıralaması + ALGORITMA_KATALOGU.md
            + FIRSTSCAN_LAB/ projesi (ölçülmüş verilere göre üretilir)

Kullanım:
  python3 gh_hardcore.py -o results/hardcore_firstscan --pool-file kalan.txt --workers 24
  python3 gh_hardcore.py -o results/hardcore_firstscan --phase run --smoke 100  # hız testi
  python3 gh_hardcore.py -o results/hardcore_firstscan --phase report           # sadece rapor
  python3 gh_hardcore.py -o results/hardcore_firstscan --phase run              # kaldığı yerden

Sıfır bağımlılık (yalnız stdlib). Kota: codeload + raw = 0 API puanı.
"""
import argparse, http.client, io, json, os, random, re, socket, sys, tarfile, threading, time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed

U = "gh_hardcore"

# ────────────────────────────── ANALİZ MOTORU ──────────────────────────────
CEXTS = {
    ".py": "py", ".js": "js", ".ts": "ts", ".tsx": "tsx", ".jsx": "jsx",
    ".java": "java", ".c": "c", ".h": "c", ".cpp": "cpp", ".cc": "cpp", ".hpp": "cpp",
    ".cs": "cs", ".go": "go", ".rb": "rb", ".php": "php", ".rs": "rs", ".kt": "kt",
    ".swift": "swift", ".m": "objc", ".sh": "sh", ".ps1": "ps1", ".lua": "lua",
    ".r": "r", ".ipynb": "ipynb", ".vue": "vue", ".dart": "dart", ".scala": "scala",
}
MAX_MEMBER = 1_500_000        # dosya başına analiz tavanı (1.5 MB — minified/devre dışı)
ANALYZE_BYTE_CAP = 2_000_000  # repo başına PATTERN TARAMASI tavanı (satır sayımı tam kalır)
SNIP_MAX_CHARS = 900          # snippet başına karakter
SNIP_PER_REPO = 6             # repo başına snippet adaylığı
SNIP_MIN_SCORE = 22.0         # snippet hasadı için min repo puanı
SNIP_GLOBAL_CAP = 20000       # global snippet tavanı (güvenlik supabı)
REQ_FILE_RE = re.compile(r"requirements[^/\s]*\.txt|Pipfile|pyproject\.toml$", re.I)

# Teknikler → DÜZ LITERAL anahtar kelimeler: str.count SIMD taraması (GB/sn)
# ile sayılır — sre alternasyonundan ~30× hızlı (ölçülen ders: 40 dallı tek regex
# 4,7MB'de 11.2s; 30 ayrı findall 1.23s; literal str.count ~0.1s).
# (alt-string kapsama: "upx" → UPXUnpacker/upx_decompress'i de sayar)
# TEMA: VM tespit/engelleme/bypass — virtualmachine_detect.md bölüm-30 F1-F17 aileleri
# + bypass/hasat yardımcı aileleri. DÜZ literal: str.count SIMD (mega-regex YASAK, §2/1).
# (alt-string kapsama: "vmx" → vmxnet/vmware-vmx'i de sayar)
TECH_LITERALS = {
    "cpuid_vendor":   ("cpuid", "CPUID", "Cpuid", "__get_cpuid", "0x40000000", "KVMKVMKVM", "VMwareVMware", "VBoxVBoxVBox", "XenVMMXenVMM", "Microsoft Hv", "prl hyperv", "TCGTCGTCG", "BHYVEBHYVE"),
    "hyperv_leaf":    ("0x40000001", "0x40000002", "0x40000003", "hv#1", "hv#2"),
    "io_backdoor":    ("VMXh", "0x5658", "0x564D5868", "0x564d5868", "backdoor", "Backdoor", "in eax, dx"),
    "rdtsc_probe":    ("rdtsc", "RDTSC", "Rdtsc"),
    "sidt_sgdt":      ("SIDT", "sidt", "SGDT", "sgdt", "SLDT", "sldt", "SMSW", "smsw", "IDTR", "GDT", "LGDT", "redpill", "red pill"),
    "registry_probe": ("RegOpenKeyEx", "RegQueryValueEx", "RegCreateKeyEx", "RegEnumKeyEx", "NtOpenKey", "NtQueryValueKey", "SystemBiosVersion", "VideoBiosVersion", "SystemBiosDate", "CurrentVersion", "VBoxGuestAdditions"),
    "mac_oui":        ("GetAdaptersInfo", "GetAdaptersAddresses", "MACAddress", "mac_address", "PhysicalAddress", "00:0C:29", "00:0c:29", "00:05:69", "00:1C:14", "00:1c:14", "00:50:56", "08:00:27", "0A:00:27", "00:15:5D", "00:15:5d", "00:1C:42", "00:1c:42", "52:54:00", "00:16:3E", "00:16:3e"),
    "smbios_wmi":     ("SMBIOS", "smbios", "RSMB", "GetSystemFirmwareTable", "EnumSystemFirmwareTables", "dmidecode", "Win32_ComputerSystem", "Win32_BIOS", "Win32_BaseBoard", "Win32_DiskDrive", "Win32_Processor", "CIMV2", "cimv2", "winmgmts", "WMI", "wmi", "wmic", "WMIC", "WQL", "wql", "ManagementObjectSearcher", "/sys/class/dmi"),
    "file_artifact":  ("vmtoolsd", "VMTools", "vmtools", "VBoxService", "VBoxTray", "qemu-ga", "xenservice", "prl_tools", "vmmouse", "vboxvideo", "vmci", "vsock", "vmxnet", "vboxsf", "VBoxGuest", "vboxguest", "VBoxMouse", "VBoxVideo", "VBoxSF", "vmware.log", "vmdk", "VMUserAgent", "vmacthlp", "xenstore"),
    "proc_window":    ("CreateToolhelp32Snapshot", "Process32First", "Process32Next", "EnumProcesses", "EnumWindows", "FindWindow", "OpenSCManager", "QueryServiceStatus", "EnumServicesStatus", "vmware.exe", "vbox.exe", "vmware-vmx", "qemu-system"),
    "disk_bios":      ("IOCTL_STORAGE", "DeviceIoControl", "virtio", "VIRTIO", "Virtio", "nvme", "NVMe", "SCSI", "scsi", "GetVolumeInformation", "VolumeSerialNumber", "Virtual disk", "VBOX HARDDISK", "QEMU HARDDISK", "VMware Virtual", "disk_serial"),
    "timing_att":     ("QueryPerformanceCounter", "GetTickCount", "GetTickCount64", "timeGetTime", "NtDelayExecution", "clock_gettime"),
    "anti_debug":     ("IsDebuggerPresent", "CheckRemoteDebuggerPresent", "BeingDebugged", "NtGlobalFlag", "OutputDebugString", "KdDebuggerEnabled", "ProcessDebugPort", "ProcessDebugObjectHandle", "ThreadHideFromDebugger", "NtSetInformationThread", "NtQueryInformationProcess", "NtQuerySystemInformation", "NtQueryObject", "SystemKernelDebuggerInformation", "NtClose"),
    "vm_strings":     ("VMware", "vmware", "VMWARE", "VirtualBox", "virtualbox", "VIRTUALBOX", "VBox", "vbox", "VBOX", "QEMU", "qemu", "Qemu", "KVM", "kvm", "Xen", "xen", "XEN", "Hyper-V", "hyperv", "Parallels", "parallels", "bhyve", "Bhyve"),
    "hwid_fp":        ("hwid", "HWID", "Hwid", "fingerprint", "Fingerprint", "FINGERPRINT", "MachineGuid", "machine_id", "MachineID", "ProductID", "HardwareID", "hardware_id"),
    "vmcall_port":    ("vmcall", "vm_call", "VMMCALL", "vmmcall", "hypercall", "hyper_call", "vmport", "vm_port", "vmexit", "vm_exit", "vmcs", "VMCS", "vmread", "vmwrite"),
    "brand_strings":  ("VMware, Inc.", "innotek", "Bochs", "bochs", "OVMF", "ovmf", "SeaBIOS", "seabios", "i440fx"),
    "hook_bypass":    ("Detour", "detour", "trampoline", "Trampoline", "minhook", "MinHook", "funchook", "Detours", "polyhook", "safetyhook", "easyhook", "LD_PRELOAD", "bypass", "Bypass", "spoof", "Spoof"),
    "vmx_patch":      ("vmx", "vmrun", "SMBIOS.reflectHost", "isolation.tools", "monitor_control", "hypervisor.cpuid.v0", "virtualHW", "vhv.enable"),
    "binary_ops":     ("struct.pack", "struct.unpack", "ctypes.windll", "ctypes.WinDLL", ">H", ">I", "bytes.fromhex"),
    "gui_tool":       ("PyQt", "tkinter", "Dear", "imgui", "ImGui", "QtWidgets"),
}
TECH_W = {
    "cpuid_vendor": 3.0, "hyperv_leaf": 2.5, "io_backdoor": 3.0,
    "rdtsc_probe": 2.5, "sidt_sgdt": 2.5, "registry_probe": 3.0,
    "mac_oui": 2.5, "smbios_wmi": 3.0, "file_artifact": 2.5,
    "proc_window": 2.0, "disk_bios": 2.0, "timing_att": 2.0,
    "anti_debug": 2.5, "vm_strings": 2.0, "hwid_fp": 2.0,
    "vmcall_port": 2.5, "brand_strings": 1.5, "hook_bypass": 2.5,
    "vmx_patch": 2.0, "binary_ops": 1.0, "gui_tool": 0.5,
}
# VM tespit temasında "çekirdek" sayılan aileler (unpacker OCR_SET muadili) — MD F1/F6/F7/F8/F9/F14
CORE_SET = {"cpuid_vendor", "registry_probe", "mac_oui", "smbios_wmi", "file_artifact", "vm_strings"}

FUNC_PY = re.compile(r"^[ \t]*(?:async[ \t]+)?def[ \t]+([A-Za-z_]\w*)", re.M)
FUNC_JS = re.compile(r"function[ \t]+([A-Za-z_$][\w$]*)")
CLASS_RE = re.compile(r"^[ \t]*class[ \t]+([A-Za-z_]\w*)", re.M)
HOT_FUNC = re.compile(
    r"detect|check|is_vm|virtual|vm_|vmdetect|hyperv|cpuid|rdtsc|sidt|sgdt|wmi|"
    r"registr|bios|smbios|mac_|adapter|artifact|process|window|debug|anti|bypass|"
    r"hook|patch|backdoor|disk|serial|pnp|pci|probe|fingerp|snapshot|qemu|kvm|xen|"
    r"vbox|vmware|hyper|scan|spoof|hide|fake|emul|guest|firmware|oui|query|escape|hwid|vmx", re.I)
PY_IMPORT = re.compile(r"^[ \t]*(?:import|from)[ \t]+([\w.]+)", re.M)
JS_REQ = re.compile(r"""(?:require\(\s*['"]([\w@/.\-]+)['"]\s*\)|from\s+['"]([\w@/.\-]+)['"])""")

# ────────────────────────────── yardımcılar ───────────────────────────────
GH_URL_RE = re.compile(
    r"github\.com/([A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?)/"
    r"([A-Za-z0-9_.\-]+?)(?:\.git)?(?=[/)\s\"'<>\]#,:;|&?}]|$)", re.I)
NON_REPO_SEG = {
    "topics", "features", "settings", "orgs", "about", "pricing", "enterprise",
    "explore", "trending", "collections", "sitemap", "notifications", "login",
    "join", "signup", "session", "watch", "new", "codespaces", "market",
    "customer-stories", "readme", "read", "security", "site-policy", "git-guides",
    "globals", "apps", "events", "sponsors", "footer", "contact", "press"}

def _log(msg):
    sys.stdout.write(msg + "\n"); sys.stdout.flush()

def fmt_n(x):
    for u, d in ((1e9, "G"), (1e6, "M"), (1e3, "K")):
        if x >= u:
            return "%.1f%s" % (x / u, d)
    return str(int(x))

def fmt_hms(s):
    s = int(s); h, r = divmod(s, 3600); m, sec = divmod(r, 60)
    return ("%dh%02dm" % (h, m)) if h else ("%dm%02ds" % (m, sec)) if m else ("%ds" % sec)

# ────────────────────────────── HTTP (keep-alive) ──────────────────────────
TL = threading.local()

def _codeload_conn():
    c = getattr(TL, "cl", None)
    if c is None:
        c = http.client.HTTPSConnection("codeload.github.com", timeout=60)
        TL.cl = c
    return c

def fetch_tarball(repo, max_bytes, tries=3):
    """codeload tar.gz/HEAD → (status, data|None, nbytes, ms).
    status: ok | dead(404) | gone | oversize | err"""
    path = "/%s/tar.gz/HEAD" % repo
    for attempt in range(tries):
        t0 = time.time()
        try:
            conn = _codeload_conn()
            conn.request("GET", path, headers={
                "User-Agent": U + "/1.0", "Accept": "*/*",
                "Connection": "keep-alive"})
            resp = conn.getresponse()
            code = resp.status
            if code == 200:
                chunks = []; total = 0
                while True:
                    b = resp.read(262144)
                    if not b:
                        break
                    total += len(b)
                    if total > max_bytes:
                        # TAVAN: indirdiğimiz kısım ANALİZ edilir ("partial") —
                        # kesik gzip akışı tarfile'da üye üye akar, son üyede hata
                        # verse bile öncekiler sayılmıştır → hiçbir bayt boşa gitmez
                        conn.close()
                        return ("partial", b"".join(chunks), total,
                                (time.time() - t0) * 1000)
                    chunks.append(b)
                return ("ok", b"".join(chunks), total, (time.time() - t0) * 1000)
            resp.read(8192)                  # gövdeyi tüket (keep-alive)
            if code in (429, 503):
                time.sleep(min(30.0, 5.0 * (2 ** attempt)))
                continue
            if code == 404:
                return ("dead", None, 0, (time.time() - t0) * 1000)
            if code in (403, 451):
                return ("gone", None, 0, (time.time() - t0) * 1000)
            if 500 <= code < 600:
                time.sleep(2.0 * (attempt + 1)); continue
            return ("err", None, 0, (time.time() - t0) * 1000)
        except (http.client.HTTPException, socket.error, OSError):
            try:
                _codeload_conn().close()
            except Exception:
                pass
            TL.cl = None
            time.sleep(1.0 * (attempt + 1))
    return ("err", None, 0, -1)

# ────────────────────────────── ANALİZ ─────────────────────────────────────
class _StopMember(Exception):
    pass

def _snip_from(text, start):
    out = []; n = 0
    for line in text[start:start + SNIP_MAX_CHARS * 2].splitlines(True):
        out.append(line); n += len(line)
        if n >= SNIP_MAX_CHARS:
            break
    return "".join(out)[:SNIP_MAX_CHARS]

def analyze_tarball(data, repo, snip_quota, partial=False):
    """tarball baytlarını satır satır tarar → (repo_kaydı, snippetler).
    partial=True ise kesik akışta (tavan indirme) eldeki veriyle devam eder."""
    hits = Counter(); langs = Counter(); deps = set(); funcs = []; classes = []
    lines = 0; code_bytes = 0; code_files = 0; files = 0
    scanned = 0
    snips = []
    try:
        with tarfile.open(fileobj=io.BytesIO(data), mode="r|gz") as tf:
            try:
                for m in tf:
                    if not m.isfile():
                        continue
                    files += 1
                    base = os.path.basename(m.name).lower()
                    ext = os.path.splitext(base)[1]
                    if ext in CEXTS:
                        f = tf.extractfile(m)
                        if f is None:
                            continue
                        try:
                            raw = f.read(MAX_MEMBER)
                        except (tarfile.TarError, EOFError, OSError):
                            raise _StopMember()
                        if not raw or b"\x00" in raw[:1024]:
                            continue
                        text = raw.decode("utf-8", "ignore")
                        lang = CEXTS[ext]
                        code_files += 1; code_bytes += len(text)
                        lines += text.count("\n") + 1
                        langs[lang] += 1
                        if scanned < ANALYZE_BYTE_CAP:
                            room = ANALYZE_BYTE_CAP - scanned
                            chunk = text if len(text) <= room else text[:room]
                            scanned += len(chunk)
                            for t, lits in TECH_LITERALS.items():
                                c = 0
                                for kw in lits:
                                    c += chunk.count(kw)
                                if c:
                                    hits[t] += c
                            if lang == "py":
                                for mm in PY_IMPORT.finditer(chunk):
                                    deps.add(mm.group(1).split(".")[0].lower())
                                for mm in FUNC_PY.finditer(chunk):
                                    fn = mm.group(1)
                                    if HOT_FUNC.search(fn):
                                        funcs.append(fn)
                                        if len(snips) < snip_quota:
                                            snips.append(("py", fn, _snip_from(chunk, mm.start())))
                            if lang in ("js", "ts", "tsx", "jsx"):
                                for mm in JS_REQ.finditer(chunk):
                                    deps.add((mm.group(1) or mm.group(2) or "").split("/")[0].lower())
                                for mm in FUNC_JS.finditer(chunk):
                                    fn = mm.group(1)
                                    if HOT_FUNC.search(fn):
                                        funcs.append(fn)
                                        if len(snips) < snip_quota:
                                            snips.append(("js", fn, _snip_from(chunk, mm.start())))
                            for mm in CLASS_RE.finditer(chunk):
                                cn = mm.group(1)
                                if HOT_FUNC.search(cn):
                                    classes.append(cn)
                    elif base == "package.json":
                        f = tf.extractfile(m)
                        if f is None:
                            continue
                        try:
                            pj = json.loads(f.read(400_000).decode("utf-8", "ignore"))
                        except Exception:
                            pj = {}
                        # CANLI DERS (869K koşusu, 337547038/react): package.json kök-dizi
                        # veya dependencies dizisi olabilen çöp depolarda .get() patlar,
                        # repo kayda hiç yazılamadan düşerdi → isinstance muhafızları
                        for sec in ("dependencies", "devDependencies", "peerDependencies"):
                            d = pj.get(sec) if isinstance(pj, dict) else None
                            if isinstance(d, dict):
                                deps.update(d.keys())
                    elif REQ_FILE_RE.search(base):
                        f = tf.extractfile(m)
                        if f is None:
                            continue
                        try:
                            dep_txt = f.read(200_000).decode("utf-8", "ignore")
                        except (tarfile.TarError, EOFError, OSError):
                            continue
                        for ln in dep_txt.splitlines():
                            ln = ln.split("#")[0].split("//")[0].strip()
                            mm = re.match(r"^[A-Za-z][\w.\-]{1,40}", ln)
                            if mm:
                                d = mm.group(0).split("==")[0].split(">=")[0].split("<=")[0]
                                d = d.split("~=")[0].split("!=")[0].split(">")[0].split("<")[0].strip()
                                if 2 <= len(d) <= 45 and not d[0].isdigit():
                                    deps.add(d.lower())
            except _StopMember:
                pass          # kısmi indirmede son üye kesildi → öncekiler geçerli
    except (tarfile.TarError, EOFError, OSError, ValueError):
        if not partial:
            return None
        # kısmi: akışın sonunda patladı → eldeki veriyle kayıt üret
    # puan: teknik yoğunluğu + sıcak fonksiyonlar + OCR/CV mevcudiyeti
    score = 0.0
    for tn, c in hits.items():
        score += min(c, 25) * TECH_W[tn]
    score += 4.0 * min(len(set(funcs)), 10)
    if any(t in hits for t in CORE_SET):
        score += 5.0
    if any(t in hits for t in ("io_backdoor", "sidt_sgdt", "vmcall_port", "vmx_patch")):
        score += 2.0
    rec = {
        "fn": repo, "st": "ok", "bytes": None, "files": files,
        "code_files": code_files, "lines": lines, "code_bytes": code_bytes,
        "langs": dict(langs.most_common(6)), "t": dict(hits.most_common()),
        "deps": sorted(deps)[:40], "funcs": sorted(set(funcs))[:25],
        "classes": sorted(set(classes))[:15], "score": round(score, 1),
    }
    return rec, snips

# ────────────────────────────── INGEST ─────────────────────────────────────
def _token(args):
    tok = args.token or os.environ.get("GH_TOKEN")
    if not tok:
        for p in ("/home/z/my-project/.ghtoken", os.path.expanduser("~/.ghtoken")):
            if os.path.exists(p):
                with open(p) as f:
                    tok = f.read().strip(); break
    return tok

def list_md_files(repo, dirc, token):
    conn = http.client.HTTPSConnection("api.github.com", timeout=30)
    conn.request("GET", "/repos/%s/contents/%s" % (repo, dirc),
                 headers={"Authorization": ("Bearer " + token) if token else "",
                          "User-Agent": U, "Accept": "application/vnd.github+json"})
    r = conn.getresponse(); body = r.read().decode("utf-8", "ignore"); conn.close()
    if r.status != 200:
        raise RuntimeError("contents API %s: %s" % (r.status, body[:200]))
    return [f["name"] for f in json.loads(body)
            if f["type"] == "file" and f["name"].lower().endswith(".md")]

def _fetch_raw(repo, name, dirc):
    for attempt in range(3):
        try:
            conn = http.client.HTTPSConnection("raw.githubusercontent.com", timeout=60)
            conn.request("GET", "/%s/main/%s/%s" % (repo, dirc, name),
                         headers={"User-Agent": U})
            r = conn.getresponse()
            body = r.read()
            conn.close()
            if r.status == 200:
                return name, body.decode("utf-8", "ignore")
        except (http.client.HTTPException, socket.error, OSError):
            time.sleep(1 + attempt)
    return name, ""

def phase_ingest(args):
    os.makedirs(args.out, exist_ok=True)
    pool_path = os.path.join(args.out, "pool_all.txt")
    if os.path.exists(pool_path) and not args.refresh:
        pool = [l.strip() for l in open(pool_path) if l.strip()]
        _log("[%s] ingest: havuz zaten var (%s repo) — atlanıyor" % (U, fmt_n(len(pool))))
    else:
        token = _token(args)
        md_names = list_md_files(args.md_repo, args.md_dir, token)
        _log("[%s] ingest: %s MD dosyası listelendi" % (U, len(md_names)))
        seen = set(); dupes = 0; n_file = 0; t0 = time.time()
        lock = threading.Lock()
        def work(name):
            nonlocal dupes, n_file
            name_, text = _fetch_raw(args.md_repo, name, args.md_dir)
            cnt = 0
            with lock:
                if not text:
                    _log("  ! %s indirilemedi" % name); return
            for mm in GH_URL_RE.finditer(text):
                owner, repo = mm.group(1), mm.group(2)
                if owner.lower() in NON_REPO_SEG or not repo:
                    continue
                key = (owner + "/" + repo).lower()
                with lock:
                    if key in seen:
                        dupes += 1
                    else:
                        seen.add(key); cnt += 1
            with lock:
                n_file += 1
                _log("  ✓ %-28s +%-6s (havuz %s, %.1f dosya/sn)" %
                     (name, fmt_n(cnt), fmt_n(len(seen)), n_file / (time.time() - t0)))
        with ThreadPoolExecutor(max_workers=12) as ex:
            list(ex.map(work, md_names))
        pool = sorted(seen)
        with open(pool_path, "w") as f:
            f.write("\n".join(pool) + "\n")
        _log("[%s] ingest: %s benzersiz repo (%s dupelik elendi) → %s [%.1fs]" %
             (U, fmt_n(len(pool)), fmt_n(dupes), pool_path, time.time() - t0))
    if args.sample and len(pool) > args.sample:
        sample = sorted(random.Random(args.seed).sample(pool, args.sample))
        sp = os.path.join(args.out, "pool_sample.txt")
        with open(sp, "w") as f:
            f.write("\n".join(sample) + "\n")
        _log("[%s] ingest: %s / %s repo seçildi (seed=%s) → %s" %
             (U, fmt_n(args.sample), fmt_n(len(pool)), args.seed, sp))
        return sample
    return pool

# ────────────────────────────── RUN ────────────────────────────────────────
class RunState:
    def __init__(self, outdir):
        self.outdir = outdir
        self.repos_path = os.path.join(outdir, "repos.ndjson")
        self.snips_path = os.path.join(outdir, "snippets.ndjson")
        self.done = set(); self.snips_n = 0
        if os.path.exists(self.repos_path):
            with open(self.repos_path) as f:
                for ln in f:
                    try:
                        self.done.add(json.loads(ln)["fn"])
                    except Exception:
                        pass
        self.rlock = threading.Lock(); self.slock = threading.Lock()
        self.rf = open(self.repos_path, "a", buffering=1)
        self.sf = open(self.snips_path, "a", buffering=1)
        self.status = Counter(); self.tech = Counter(); self.deps = Counter()
        self.lines = 0; self.code_bytes = 0; self.dl_bytes = 0
        self.t0 = time.time(); self.n = 0

    def write_repo(self, rec, snips):
        with self.rlock:
            self.rf.write(json.dumps(rec, ensure_ascii=False) + "\n")
            self.done.add(rec["fn"]); self.n += 1
            self.status[rec["st"]] += 1
            if rec["st"] in ("ok", "partial"):
                self.lines += rec.get("lines", 0)
                self.code_bytes += rec.get("code_bytes", 0)
                self.dl_bytes += rec.get("bytes") or 0
                for k, v in rec.get("t", {}).items():
                    self.tech[k] += v
                for d in rec.get("deps", []):
                    self.deps[d] += 1
        if snips:
            with self.slock:
                if self.snips_n < SNIP_GLOBAL_CAP:
                    tags = list(rec.get("t", {}))[:5]
                    for lang, name, code in snips:
                        if self.snips_n >= SNIP_GLOBAL_CAP:
                            break
                        self.sf.write(json.dumps(
                            {"fn": rec["fn"], "lang": lang, "name": name,
                             "code": code, "score": rec["score"], "tags": tags},
                            ensure_ascii=False) + "\n")
                        self.snips_n += 1

def _worker(repo, args, st):
    status, data, nbytes, ms = fetch_tarball(repo, args.max_mb * 1024 * 1024)
    rec = {"fn": repo, "st": status, "bytes": nbytes, "dl_ms": round(ms, 1)}
    snips = []
    if status in ("ok", "partial") and data:
        t0 = time.time()
        res = analyze_tarball(data, repo, SNIP_PER_REPO, partial=(status == "partial"))
        if res is None:
            rec["st"] = "err"
        else:
            rec, snips = res
            rec["bytes"] = nbytes; rec["dl_ms"] = round(ms, 1)
            rec["an_ms"] = round((time.time() - t0) * 1000, 1)
            if rec["score"] < SNIP_MIN_SCORE:
                snips = []
    st.write_repo(rec, snips)

def phase_run(args, pool):
    st = RunState(args.out)
    todo = [r for r in pool if r not in st.done]
    total = len(pool); skip = total - len(todo)
    if args.smoke:
        todo = todo[:args.smoke]
    _log("[%s] run: %s / %s repo (atlandı: %s zaten tamamlanmış) · %s worker · tavan %s MB" %
         (U, fmt_n(len(todo)), fmt_n(total), fmt_n(skip), args.workers, args.max_mb))
    if not todo:
        st.rf.close(); st.sf.close()
        return
    last_log = time.time()
    lock = threading.Lock()

    def progress_line():
        el = time.time() - st.t0
        r = st.n / el if el > 0 else 0
        eta = (len(todo) - st.n) / r if r > 0 else 0
        _log("[%s] %s/%s (%.1f repo/sn · %.1f MB/sn) · satır %s · kod %s MB · "
             "dead %s partial %s err %s · snippet %s · ETA %s" %
             (U, fmt_n(st.n), fmt_n(len(todo)), r, st.dl_bytes / el / 1e6,
              fmt_n(st.lines), fmt_n(st.code_bytes / 1e6),
              st.status.get("dead", 0), st.status.get("partial", 0),
              st.status.get("err", 0), st.snips_n, fmt_hms(eta)))

    with ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = {ex.submit(_worker, repo, args, st): repo for repo in todo}
        for fu in as_completed(futs):
            try:
                fu.result()
            except Exception as e:
                _log("  ! %s → %r" % (futs[fu], e))
            with lock:
                if time.time() - last_log > 30:
                    last_log = time.time()
                    progress_line()
    progress_line()
    _log("[%s] run BİTTİ: %s repo · %s satır · %s MB kod · süre %s" %
         (U, fmt_n(st.n), fmt_n(st.lines), fmt_n(st.code_bytes / 1e6),
          fmt_hms(time.time() - st.t0)))
    st.rf.close(); st.sf.close()

# ────────────────────────────── REPORT ─────────────────────────────────────
PY_STDLIB = {
    "os", "sys", "re", "json", "io", "time", "threading", "collections", "random",
    "argparse", "base64", "hashlib", "urllib", "http", "socket", "struct", "typing",
    "pathlib", "datetime", "math", "functools", "itertools", "subprocess", "logging",
    "asyncio", "abc", "copy", "csv", "glob", "pickle", "queue", "shutil", "signal",
    "sqlite3", "string", "tempfile", "textwrap", "traceback", "unittest", "uuid",
    "warnings", "wave", "zlib", "gzip", "tarfile", "zipfile", "contextlib",
    "dataclasses", "enum", "operator", "platform", "pprint", "secrets",
    "statistics", "xml", "email", "html", "codecs", "binascii", "array", "ctypes",
    "inspect", "importlib", "types", "ssl", "select", "__future__"}

# bağımlılık gürültüsü filtresi: göreli importlar, TOML anahtarları, JS çekirdeği
DEP_JUNK = {
    "name", "version", "description", "author", "dependencies", "devdependencies",
    "peerdependencies", "requires", "build-backend", "python", "requires-python",
    "module", "packages", "license", "keywords", "classifiers", "urls", "readme",
    "homepage", "entry-points", "include", "exclude", "scripts", "tool", "project",
    "poetry", "concurrent", "", "@", ".", "..", "_", "_future", "future",
    "fs", "path", "http", "url", "crypto", "os", "child_process", "util", "stream",
    "events", "net", "tls", "zlib", "buffer", "querystring", "assert", "cluster",
    "dns", "dgram", "vm", "worker_threads", "process", "console", "string_",
    "node", "main", "index", "src", "lib", "dist", "app", "config", "utils",
    "src", "test", "tests", "setup", "build", "common", "core", "types", "babel",
}
DEP_OK_RE = re.compile(r"^[@a-z0-9][a-z0-9_.\-/@]*[a-z0-9]$")

def _clean_deps(counter, k=30):
    out = []
    for d, _ in counter.most_common(400):
        d = (d or "").strip().lower()
        if (d in DEP_JUNK or d in PY_STDLIB or not DEP_OK_RE.match(d)
                or d.startswith((".", "_")) or ".." in d or len(d) < 2):
            continue
        out.append(d)
        if len(out) >= k:
            break
    return out

def _load_ndjson(path):
    out = []
    if not os.path.exists(path):
        return out
    with open(path) as f:
        for ln in f:
            try:
                out.append(json.loads(ln))
            except Exception:
                pass
    return out

def phase_report(args):
    outdir = args.out
    recs = _load_ndjson(os.path.join(outdir, "repos.ndjson"))
    snips = _load_ndjson(os.path.join(outdir, "snippets.ndjson"))
    ok = [r for r in recs if r.get("st") in ("ok", "partial")]
    if not ok:
        _log("[%s] rapor: analiz edilmiş repo yok — önce run fazı" % U)
        return
    status = Counter(r["st"] for r in recs)
    tech = Counter(); deps = Counter(); langs = Counter()
    lines = sum(r.get("lines", 0) for r in ok)
    code_bytes = sum(r.get("code_bytes", 0) for r in ok)
    code_files = sum(r.get("code_files", 0) for r in ok)
    files = sum(r.get("files", 0) for r in ok)
    dl_mb = sum(r.get("bytes") or 0 for r in ok) / 1e6
    an_ms = sum(r.get("an_ms") or 0 for r in ok)
    for r in ok:
        for k, v in r.get("t", {}).items():
            tech[k] += v
        for d in r.get("deps", []):
            deps[d] += 1
        for lg, c in r.get("langs", {}).items():
            langs[lg] += c
    trepo = {k: sum(1 for r in ok if k in r.get("t", {})) for k in tech}
    ok.sort(key=lambda r: -r.get("score", 0))
    with open(os.path.join(outdir, "technique_matrix.tsv"), "w") as f:
        f.write("teknik\ttoplam_vurus\trepo_sayisi\n")
        for k, v in sorted(tech.items(), key=lambda kv: -trepo.get(kv[0], 0)):
            f.write("%s\t%s\t%s\n" % (k, v, trepo.get(k, 0)))
    with open(os.path.join(outdir, "top_repos.tsv"), "w") as f:
        f.write("sira\trepo\tpuan\tsatir\tkod_dosya\tbaslica_teknikler\tfonksiyonlar\n")
        for i, r in enumerate(ok[:args.top], 1):
            f.write("%d\t%s\t%s\t%s\t%s\t%s\t%s\n" %
                    (i, r["fn"], r.get("score", 0), fmt_n(r.get("lines", 0)),
                     r.get("code_files", 0), ",".join(list(r.get("t", {}))[:6]),
                     ",".join(r.get("funcs", [])[:8])))
    rep = {
        "total_processed": len(recs), "ok": len(ok), "status": dict(status),
        "lines_analyzed": lines, "code_bytes": code_bytes, "code_files": code_files,
        "files": files, "download_mb": round(dl_mb, 1),
        "analyze_cpu_s": round(an_ms / 1000.0, 1),
        "technique_matrix": dict(tech.most_common()),
        "technique_repos": trepo,
        "top_deps": _clean_deps(deps),
        "langs": dict(langs.most_common(10)),
        "top10_repos": [[r["fn"], r.get("score", 0)] for r in ok[:10]],
        "snippets_kept": len(snips),
    }
    with open(os.path.join(outdir, "hardcore_report.json"), "w") as f:
        json.dump(rep, f, ensure_ascii=False, indent=1)
    _write_catalog(outdir, ok, snips, rep, args)
    _log("[%s] rapor: %s repo · %s satır · matris → %s/technique_matrix.tsv · "
         "katalog+proje → %s/FIRSTSCAN_LAB/" % (U, fmt_n(len(ok)), fmt_n(lines), outdir, outdir))

def _esc(s):
    return (s or "").replace("|", "\\|")

def _write_catalog(outdir, ok, snips, rep, args):
    proj = os.path.join(outdir, "FIRSTSCAN_LAB")
    docs = os.path.join(proj, "docs"); src = os.path.join(proj, "src")
    harvest = os.path.join(proj, "harvest")
    for d in (docs, src, harvest):
        os.makedirs(d, exist_ok=True)
    tech = rep["technique_matrix"]; trepo = rep["technique_repos"]; nr = rep["ok"]
    def W(p, s):
        with open(p, "w", encoding="utf-8") as f:
            f.write(s)
    L = []; A = L.append
    A("# ALGORİTMA KATALOĞU (FIRSTSCAN_LAB) — %s repo, %s satır canlı analizden üretildi\n" %
      (fmt_n(nr), fmt_n(rep["lines_analyzed"])))
    A("> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: firstscan.md KALAN havuzu (60.737 benzersiz evren − 36.308 öncece işlenen) · tema: VM tespit/engelleme/bypass (CPUID, WMI/SMBIOS, MAC, artefakt, anti-debug, hook)\n")
    A("\n## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)\n")
    A("| teknik | vuruş | repo | repo % |\n|---|---|---|---|")
    for k, v in sorted(tech.items(), key=lambda kv: -trepo.get(kv[0], 0)):
        A("| %s | %s | %s | %.1f%% |" % (k, fmt_n(v), fmt_n(trepo.get(k, 0)),
                                         100.0 * trepo.get(k, 0) / max(nr, 1)))
    A("\n## 2. Bağımlılık sıralaması (kütüphane ekosistemi)\n")
    A("`" + "`, `".join(rep["top_deps"][:25]) + "`\n")
    A("\n## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)\n")
    A("| # | repo | puan | satır | teknikler |\n|---|---|---|---|---|")
    for i, r in enumerate(ok[:25], 1):
        A("| %d | %s | %s | %s | %s |" %
          (i, r["fn"], r.get("score", 0), fmt_n(r.get("lines", 0)),
           _esc(",".join(list(r.get("t", {}))[:5]))))
    A("\n## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)\n")
    groups = {}
    for s in snips:
        nm = (s.get("name") or "").lower()
        for key, rxs in (
                ("cpuid_io", ("cpuid", "hyperv", "vendor", "sig", "leaf", "backdoor", "vmxh", "vmx")),
                ("wmi_smbios", ("wmi", "smbios", "bios", "win32", "registr", "dmidecode", "firmware", "rsmb")),
                ("timing_idt", ("rdtsc", "timing", "sidt", "sgdt", "idt", "gdt", "tsc")),
                ("artifact_mac", ("artifact", "mac", "adapter", "process", "service", "window", "file", "driver", "vmtools", "vbox", "disk")),
                ("bypass_hook", ("hook", "detour", "patch", "bypass", "spoof", "trampoline", "hide", "fake", "reflect", "isolation", "hypercall")),
                ("anti_debug", ("debug", "tracer", "breakpoint", "dbg", "ptrace"))):
            if any(x in nm for x in rxs):
                groups.setdefault(key, []).append(s); break
        else:
            groups.setdefault("diger", []).append(s)
    for g in ("cpuid_io", "wmi_smbios", "timing_idt", "artifact_mac", "bypass_hook", "anti_debug", "diger"):
        items = sorted(groups.get(g, []), key=lambda s: -s.get("score", 0))[:4]
        if not items:
            continue
        A("\n### %s\n" % g.upper())
        for s in items:
            A("**`%s`** — %s (puan %s):\n" % (s.get("name"), s.get("fn"), s.get("score")))
            A("```%s\n%s\n```\n" % (s.get("lang"), (s.get("code") or "").rstrip()[:700]))
    W(os.path.join(docs, "ALGORITMA_KATALOGU.md"), "\n".join(L))
    # ---- harvest/: en iyi snippetler gerçek dosya olarak (kaynak atıflı) ----
    top_snips = sorted(snips, key=lambda s: (-s.get("score", 0), s.get("fn") or ""))[:150]
    seen_code = set(); kept_py = 0; kept_js = 0
    fpy = open(os.path.join(harvest, "top_snippets_%s.py" % args.tag), "w", encoding="utf-8")
    fjs = open(os.path.join(harvest, "top_snippets_%s_js.txt" % args.tag), "w", encoding="utf-8")
    fpy.write('# -*- coding: utf-8 -*-\n"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek '
              'VM tespit/engelleme/bypass kodları.\nKaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""\n\n')
    for s in top_snips:
        code = (s.get("code") or "").strip()
        if not code or hash(code) in seen_code:
            continue
        seen_code.add(hash(code))
        if s.get("lang") == "py":
            fpy.write("# " + "-" * 68 + "\n# KAYNAK: github.com/%s (puan %s)\n" %
                      (s.get("fn"), s.get("score")))
            fpy.write(code + "\n\n"); kept_py += 1
        else:
            fjs.write("// " + "-" * 66 + "\n// KAYNAK: github.com/%s (puan %s)\n" %
                      (s.get("fn"), s.get("score")))
            fjs.write(code + "\n\n"); kept_js += 1
    fpy.close(); fjs.close()
    # ---- src/ iskeleti (ölçülmüş sıralamaya göre) ----
    top_eng = [k for k in ("smbios_wmi", "cpuid_vendor", "registry_probe", "mac_oui", "file_artifact", "vm_strings")
               if k in tech]
    top_eng.sort(key=lambda k: -rep["technique_repos"].get(k, 0))   # ölçülen yaygınlık sırası
    top_eng = top_eng or ["smbios_wmi"]
    W(os.path.join(src, "vmdetect.py"), PRE_TPL
      .replace("@@NR@@", fmt_n(nr))
      .replace("@@WMI@@", fmt_n(trepo.get("smbios_wmi", 0)))
      .replace("@@REG@@", fmt_n(trepo.get("registry_probe", 0)))
      .replace("@@CPUID@@", fmt_n(trepo.get("cpuid_vendor", 0)))
      .replace("@@MAC@@", fmt_n(trepo.get("mac_oui", 0))))
    W(os.path.join(src, "engine.py"), OCR_TPL
      .replace("@@NR@@", fmt_n(nr)).replace("@@TOP@@", ", ".join(top_eng[:3])))
    W(os.path.join(src, "lab.py"), SOLVER_TPL
      .replace("@@DBG@@", fmt_n(trepo.get("anti_debug", 0)))
      .replace("@@DEPS@@", ", ".join(rep["top_deps"][:8]))
      .replace("@@NR@@", fmt_n(nr)))
    W(os.path.join(proj, "README.md"), PROJ_README
      .replace("@@NR@@", fmt_n(nr)).replace("@@LINES@@", fmt_n(rep["lines_analyzed"]))
      .replace("@@MB@@", fmt_n(rep["download_mb"]))
      .replace("@@CF@@", fmt_n(rep["code_files"]))
      .replace("@@ENG@@", top_eng[0])
      .replace("@@SNIP@@", str(kept_py + kept_js)))
    reqs = ["pywin32", "wmi", "construct"]
    W(os.path.join(proj, "requirements.txt"),
      "\n".join(r for r in reqs if r) + "\n")

PRE_TPL = '''# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB çekirdek — @@NR@@ repodan ölçülmüş en yaygın tespit zinciri.
Evren taraması: wmi/smbios @@WMI@@ repo, registry @@REG@@, cpuid @@CPUID@@, mac @@MAC@@."""
import ctypes, platform


def bios_vendor() -> str:
    """SMBIOS üreticisi — ölçülen 1 numaralı aile: smbios_wmi (RSMB / /sys/class/dmi)."""
    if platform.system() == "Windows":
        import ctypes.wintypes as wt
        g = ctypes.windll.kernel32.GetSystemFirmwareTable
        g.argtypes = [wt.DWORD, wt.DWORD, ctypes.POINTER(ctypes.c_char), wt.DWORD]
        need = g(0x52534D42, 0, None, 0)            # 'RSMB'
        if need:
            buf = ctypes.create_string_buffer(need)
            g(0x52534D42, 0, buf, need)
            txt = buf.raw.decode("utf-8", "ignore").lower()
            for sig in ("vmware", "innotek", "virtualbox", "qemu", "xen", "hyper-v", "parallels"):
                if sig in txt:
                    return sig
        return ""
    for p in ("/sys/class/dmi/id/sys_vendor", "/sys/class/dmi/id/product_name"):
        try:
            return open(p).read().strip().lower()
        except OSError:
            continue
    return ""


def is_vm() -> bool:
    """Birleşik sezgi: SMBIOS üreticisi biliniyorsa VM.
    Ölçülen çekirdek aileler: cpuid_vendor + smbios_wmi (bkz. docs/ALGORITMA_KATALOGU.md)."""
    return bios_vendor() != ""
'''

OCR_TPL = '''# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB motor seçici — @@NR@@ repoda ölçülen en yaygın sıralama: @@TOP@@.
Adaptor deseni: mevcut ilk kanalı otomatik seçer (wmi/smbios → registry → cpuid)."""


def make_engine(prefer=None):
    import importlib
    prefer = prefer or "wmi"
    for name in (prefer, "wmi", "winreg", "ctypes"):
        try:
            return importlib.import_module(name), name
        except ImportError:
            continue
    return None, "yok"


if __name__ == "__main__":
    print("make_engine(prefer) → (modül, ad); ayrıntı: docs/ALGORITMA_KATALOGU.md")
'''

SOLVER_TPL = '''# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.
Ölçüm: anti-debug @@DBG@@ repoda görüldü (IsDebuggerPresent/NtQuery*).
Evren: @@NR@@ repo · Yaygın ekosistem: @@DEPS@@"""
from vmdetect import bios_vendor, is_vm
from engine import make_engine


def run():
    mod, name = make_engine()
    return {"vm": is_vm(), "vendor": bios_vendor(), "engine": name}


if __name__ == "__main__":
    print(run())
'''

PROJ_README = '''# FIRSTSCAN_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **@@NR@@ repo / @@LINES@@ satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Kaynak: firstscan.md KALAN havuzu (60.737 benzersiz evrenin öncece işlenmemiş kısmı;
parti zinciri + hardcore_vm_detect koşusu 36.308'ini yedi).
Tema: VM tespit/engelleme/bypass — CPUID, RDTSC, SIDT, WMI/SMBIOS, MAC OUI,
artefaktlar, anti-debug, hook/bypass, .vmx yamaları.

- Analiz kapsamı: @@MB@@ MB tarball indirildi, @@CF@@ kod dosyası satır satır tarandı.
- Ölçülen en yaygın kanal: `@@ENG@@`
- `harvest/`: analiz sırasında hasat edilen @@SNIP@@ gerçek VM tespit/bypass kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre bios_vendor → is_vm → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
'''

# ────────────────────────────── main ────────────────────────────────────────
def main():
    ap = argparse.ArgumentParser(
        description="HARDCORE_EAT — 100 binlerce repoyu indirip satır satır analiz et",
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-o", "--out", default="results/hardcore_firstscan")
    ap.add_argument("--phase", choices=("ingest", "run", "report", "all"), default="all")
    ap.add_argument("--md-repo", default="0xByteDeveloper/REPO_COLLECTION_AI",
                    help="MD koleksiyonunun bulunduğu repo (owner/name)")
    ap.add_argument("--md-dir", default="virtualmachine_detect", help="repo içindeki MD klasörü")
    ap.add_argument("--sample", type=int, default=100000, help="havuzdan seçilecek repo sayısı")
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--workers", type=int, default=24)
    ap.add_argument("--max-mb", type=int, default=12, help="repo başına tarball tavanı (MB)")
    ap.add_argument("--smoke", type=int, default=0, help="yalnız ilk N repo (hız testi)")
    ap.add_argument("--top", type=int, default=1000, help="top_repos.tsv satır sayısı")
    ap.add_argument("--tag", default="firstscan", help="harvest dosya etiketi")
    ap.add_argument("--token", default=None)
    ap.add_argument("--pool-file", default=None,
                    help="kendi repo listem (shard paralel süreçler için; phase=run/report)")
    ap.add_argument("--refresh", action="store_true", help="ingest havuzunu yeniden oluştur")
    args = ap.parse_args()

    if args.phase in ("ingest", "all"):
        pool = phase_ingest(args)
        if args.phase == "ingest":
            return
    else:
        pf = args.pool_file or os.path.join(args.out, "pool_sample.txt")
        with open(pf) as f:
            pool = [l.strip() for l in f if l.strip()]
        _log("[%s] havuz: %s (%s)" % (U, fmt_n(len(pool)), pf))
    if args.phase in ("run", "all"):
        phase_run(args, pool)
        if args.phase == "run":
            return
    phase_report(args)

if __name__ == "__main__":
    main()
