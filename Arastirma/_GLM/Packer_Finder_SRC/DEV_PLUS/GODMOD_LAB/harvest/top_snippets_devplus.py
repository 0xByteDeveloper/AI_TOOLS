# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek unpacker/packer-tespit kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_devirt(self) -> None:
        print(f"[TypeMorph Binja] Analyzing VM interpreters for: {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "devirt", self.target_path)
        if not data:
            return

        instances = data.get("instances", [])
        print(f"[TypeMorph Binja] Found {len(instances)} VM interpreter instance(s)...")
        if self.bv:
            for vm_idx, inst in enumerate(instances):
                disp_va = inst.get("dispatcher_va", 0)
                tbl_va = inst.get("table_va", 0)
                conf = inst.get("confidence", 0.0)
                handlers = inst.get("handlers", [])

                if disp_va:
                    disp_sym = Symbol(SymbolType.FunctionSymbol, disp_va, f"vm_dispatcher_{vm_idx}")
                    self.bv.define_auto_symbol(disp_sym)
                    self.bv.set_comment_at(disp_va

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_decompile(self) -> None:
        """Decompiles functions and infers struct layouts in Binary Ninja."""
        print(f"[TypeMorph Binja] Decompiling functions & inferring structs in: {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "decompile", self.target_path)
        if not data:
            return
        structs = data.get("structs", [])
        fns = data.get("functions", [])
        print(f"[TypeMorph Binja] Decompiled {len(fns)} function(s), inferred {len(structs)} struct layout(s)")
        if self.bv:
            for fn in fns:
                va = fn.get("entry_va", 0)
                pseudo = fn.get("pseudocode", "")
                if va and pseudo:
                    self.bv.set_comment_at(va, f"[TypeMorph Decompile]\n{pseudo[:500]}...")

    def sync_csharp(self) -> None:
        """Extracts ECMA-335 CLI metadata and decompiles C#

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_detect(self) -> None:
        """Deep compiler, packer and protection identification (DIE Engine)."""
        print(f"[TypeMorph Binja] Detecting compiler & packers (DIE Engine): {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "detect", self.target_path)
        if not data:
            return
        compiler = data.get("primary_compiler", "Unknown")
        packer = data.get("primary_packer", "None")
        protector = data.get("primary_protector", "None")
        print(f"[TypeMorph Binja] Compiler: {compiler} | Packer: {packer} | Protector: {protector}")
        if self.bv:
            ep = data.get("entry_point", 0)
            if ep:
                self.bv.set_comment_at(ep, f"[TypeMorph Detect]\nCompiler: {compiler}\nPacker: {packer}\nProtector: {protector}")

    def sync_fixiat(self) -> None:
        """Reconstruct PE IAT and define im

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_fixiat(self) -> None:
        """Reconstruct PE IAT and define imported symbol thunks in Binary Ninja."""
        print(f"[TypeMorph Binja] Analyzing & fixing IAT: {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "fixiat", self.target_path)
        if not data:
            return
        modules = data.get("modules", [])
        total_apis = data.get("resolved_functions", 0)
        print(f"[TypeMorph Binja] Reconstructed {len(modules)} modules with {total_apis} resolved APIs")
        if self.bv:
            for mod in modules:
                mod_name = mod.get("module_name", "")
                for fn in mod.get("functions", []):
                    iat_va = fn.get("iat_va", 0)
                    fn_name = fn.get("name", "")
                    if iat_va and fn_name:
                        sym = Symbol(SymbolType.ImportAddressSymbol, iat_va,

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_dumpsubs(self) -> None:
        """Dump Subroutines: logs all classified subroutines and prototypes."""
        print(f"[TypeMorph Binja] Listing subroutines (DumpSubs): {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "dumpsubs", self.target_path)
        if not data:
            return
        sigs = data.get("signatures", [])
        print(f"[TypeMorph Binja] Dumped {len(sigs)} subroutine prototype(s)")

    def run_all(self) -> None:
        self.sync_detect()
        self.sync_fixiat()
        self.sync_classinformer()
        self.sync_sigmake()
        self.sync_applycalletype()
        self.sync_dumpsubs()
        self.sync_rust()
        self.sync_strings()
        self.sync_devirt()
        self.sync_crypto()
        self.sync_cff()
        self.sync_apihash()
        self.sync_opaque()
        self.sync_rtti()
        self.sync_checkse

# --------------------------------------------------------------------
# KAYNAK: github.com/1llu50ry/typemorph (puan 1248.5)
def sync_devirt(self) -> None:
        """Analyzes VM interpreters and labels handlers."""
        print(f"[TypeMorph Ghidra] Analyzing virtual machine interpreters for: {self.target_path}")
        data = run_typemorph_command(self.typemorph_bin, "devirt", self.target_path)
        if not data:
            return

        instances = data.get("instances", [])
        print(f"[TypeMorph Ghidra] Found {len(instances)} VM interpreter instance(s)")
        if IN_GHIDRA:
            for vm_idx, inst in enumerate(instances):
                tbl_va = inst.get("table_va", 0)
                disp_va = inst.get("dispatcher_va", 0)
                conf = inst.get("confidence", 0.0)
                handlers = inst.get("handlers", [])

                if disp_va:
                    disp_addr = toAddr(disp_va)
                    createLabel(disp_addr, f"vm_dispatcher_{vm_idx}", True)

# --------------------------------------------------------------------
# KAYNAK: github.com/HiyokoSauna37/claudecode-re-toolkit (puan 1119.5)
def decrypt_and_decompress(encrypted_path: Path, output_path: Path, password: str):
    logger.info("decrypt_and_decompress: entry - encrypted_path='%s', output_path='%s'", encrypted_path, output_path)
    start_time = time.time()

    logger.debug("Reading encrypted file: %s", encrypted_path)
    read_start = time.time()
    with open(encrypted_path, 'rb') as f:
        compressed_data = f.read()
    read_elapsed = time.time() - read_start
    logger.debug("Read %d bytes in %.3f seconds", len(compressed_data), read_elapsed)

    logger.debug("Decompressing gzip data")
    decompress_start = time.time()
    data = gzip.decompress(compressed_data)
    decompress_elapsed = time.time() - decompress_start
    logger.debug("Decompressed to %d bytes in %.3f seconds", len(data), decompress_elapsed)

    iv = data[:16]
    ciphertext = data[16:]
    logger.debug("IV length=%d, ciphertext length=

# --------------------------------------------------------------------
# KAYNAK: github.com/HiyokoSauna37/claudecode-re-toolkit (puan 1119.5)
def entropy(chunk: bytes) -> float:
    n = len(chunk)
    if n == 0:
        return 0.0
    freq = [0] * 256
    for b in chunk:
        freq[b] += 1
    h = 0.0
    for f in freq:
        if f:
            p = f / n
            h -= p * math.log2(p)
    return h


def entropy_profile(data: bytes) -> list[float]:
    if len(data) < WINDOW:
        return [entropy(data)]
    return [
        entropy(data[i : i + WINDOW])
        for i in range(0, len(data) - WINDOW + 1, STEP)
    ]


def byte_histogram(data: bytes) -> list[int]:
    freq = [0] * 256
    for b in data:
        freq[b] += 1
    return freq


def verdict(profile: list[float]) -> str:
    if not profile:
        return "UNKNOWN"
    avg = sum(profile) / len(profile)
    hi  = sum(1 for e in profile if e > 7.0) / len(profile)
    if avg > 7.2 or hi > 0.6:
        return "PACKED_OR_ENCRYPTED"
    if avg > 6.0:
        return "

# --------------------------------------------------------------------
# KAYNAK: github.com/HiyokoSauna37/claudecode-re-toolkit (puan 1119.5)
def entropy_profile(data: bytes) -> list[float]:
    if len(data) < WINDOW:
        return [entropy(data)]
    return [
        entropy(data[i : i + WINDOW])
        for i in range(0, len(data) - WINDOW + 1, STEP)
    ]


def byte_histogram(data: bytes) -> list[int]:
    freq = [0] * 256
    for b in data:
        freq[b] += 1
    return freq


def verdict(profile: list[float]) -> str:
    if not profile:
        return "UNKNOWN"
    avg = sum(profile) / len(profile)
    hi  = sum(1 for e in profile if e > 7.0) / len(profile)
    if avg > 7.2 or hi > 0.6:
        return "PACKED_OR_ENCRYPTED"
    if avg > 6.0:
        return "COMPRESSED_OR_MIXED"
    return "LIKELY_CLEAN"


# ── plotting ───────────────────────────────────────────────────────────────

def build_plots(binary: Path, data: bytes, profile: list[float],
                hist: list[int], output_dir: Path) -> Path:
    label = ve

# --------------------------------------------------------------------
# KAYNAK: github.com/HiyokoSauna37/claudecode-re-toolkit (puan 1119.5)
def extract_summary(capa_result):
    """Extract summary information from CAPA JSON output."""
    summary = {
        "attack_techniques": [],
        "mbc_behaviors": [],
        "capabilities": [],
        "total_capabilities": 0,
    }

    if not capa_result:
        return summary

    rules = capa_result.get("rules", {})
    summary["total_capabilities"] = len(rules)

    for rule_name, rule_data in rules.items():
        meta = rule_data.get("meta", {})

        # Extract ATT&CK techniques
        attack = meta.get("attack", [])
        for entry in attack:
            technique = {
                "id": entry.get("id", ""),
                "tactic": entry.get("tactic", ""),
                "technique": entry.get("technique", ""),
                "subtechnique": entry.get("subtechnique", ""),
            }
            if technique["id"] and technique not in summary["attack_techni

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def _run_xor_decrypt_case(eng: RikuneEngine, bin_path: Path) -> CaseMetric:
    t0 = time.perf_counter()
    sample = eng.open_sample(bin_path)
    batch = eng.batch_decrypt(sample.sha256, "decrypt_string")
    ida_script = eng.export_annotations(sample.sha256, fmt="ida")
    elapsed = round((time.perf_counter() - t0) * 1000, 1)

    decoded = [r.decoded_text or "" for r in batch.results if r.emulation_ok]
    joined = "\n".join(decoded)
    expected_markers = (
        "https://c2.rikune.invalid/beacon",
        r"Global\RikuneBenchV2",
        "Mozilla/5.0-Bench",
    )
    hits = [m for m in expected_markers if m in joined]

    ctx_chars = len(json.dumps(batch.model_dump()))
    return CaseMetric(
        name="xor_batch_string_decrypt",
        passed=batch.succeeded == 3 and len(hits) == 3 and "idc.set_cmt" in ida_script,
        elapsed_ms=elapsed,
        context_chars=ctx_chars,

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def _run_smc_oep_case() -> CaseMetric:
    """Verify automatic SMC / OEP capture on an x86_64 self-decrypting shellcode stub."""
    t0 = time.perf_counter()
    # Stage-2 machine code: mov eax, 0x1337; ret
    stage2_plain = bytes.fromhex("b837130000c3")
    xor_key = 0x5A
    stage2_enc = bytes(b ^ xor_key for b in stage2_plain)
    dst_addr = 0x6000_0000_0400  # inside Unicorn heap

    # x86_64 self-decryptor stub:
    #   lea rsi, [rip + enc_disp]
    #   mov rdi, dst_addr
    #   mov ecx, len(stage2_enc)
    # loop:
    #   mov al, [rsi]
    #   xor al, xor_key
    #   mov [rdi], al
    #   inc rsi; inc rdi; dec ecx; jnz loop
    #   mov rax, dst_addr
    #   jmp rax
    stub = bytearray()
    stub += b"\x48\x8d\x35" + b"\x00\x00\x00\x00"  # lea rsi, [rip + disp32] (patched)
    lea_end = len(stub)
    stub += b"\x48\xbf" + struct.pack("<Q", dst_addr)  # movabs rdi, dst_addr
    st

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def _run_trace_and_patch_case(eng: RikuneEngine, crackme_bin: Path, tmp_dir: Path) -> CaseMetric:
    """Verify indirect-call tracing on validate_candidate + non-destructive branch inversion patch."""
    t0 = time.perf_counter()
    sample = eng.open_sample(crackme_bin)
    token = _solve_crackme_token()
    traced = eng.trace_emulation(
        sample.sha256,
        "validate_candidate",
        args=[token],
        trace_indirect_branches=True,
        max_events=64,
    )

    # Create a tiny x86_64 check blob: cmp edi, 0x1337; jne fail; mov eax, 1; ret; fail: xor eax, eax; ret
    raw_check = bytes.fromhex("81ff371300007506b801000000c331c0c3")
    raw_path = tmp_dir / "check_gate.bin"
    raw_path.write_bytes(raw_check)
    s_raw = eng.open_sample(raw_path)
    patched = eng.patch_binary(
        s_raw.sha256,
        [PatchOp(file_offset=6, kind="invert_branch")],
        filenam

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def _run_pattern_xref_carve_case(eng: RikuneEngine, crypto_bin: Path, tmp_dir: Path) -> CaseMetric:
    """Verify wildcard pattern search, static data-xrefs, and embedded payload carving."""
    t0 = time.perf_counter()
    s_crypto = eng.open_sample(crypto_bin)
    triage = eng.static_triage(s_crypto.sha256)
    aes_hits = [c for c in triage.metadata.extra.get("crypto_constants", []) if c["algorithm"] == "aes"]
    sbox_va = int(aes_hits[0]["virtual_address"])
    # Wildcard search for AES S-Box prefix with wildcard middle bytes
    pat_hits = eng.search_bytes(s_crypto.sha256, "63 7c ?? 7b f2 ?? 6f c5")
    xrefs = eng.data_xrefs(s_crypto.sha256, sbox_va, range_size=256)

    # Build a blob with an embedded gzip payload at offset 64 and carve it into lineage
    gz_payload = gzip.compress(b"RIKUNE_CARVED_STAGE2_PAYLOAD_OK")
    carrier = tmp_dir / "carrier.bin"
    carrier.write_bytes(b

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def has_frida() -> bool:
    """Return True if the optional ``frida`` Python binding is importable."""
    try:
        import frida  # noqa: F401
    except ImportError:
        return False
    return True


def require_frida() -> Any:
    """Import and return ``frida`` or raise a clear installation error."""
    try:
        import frida
    except ImportError as exc:
        raise RuntimeError(
            "The optional 'frida' package is not installed. Install it with "
            "'pip install frida' to attach to live processes, or run with "
            "--self-test / --dry-run to validate offline export and HTTP bridge workflows."
        ) from exc
    return frida


# ---------------------------------------------------------------------------
# Runtime event normalization & Rikune annotation conversion
# -------------------------------------------------------------------------

# --------------------------------------------------------------------
# KAYNAK: github.com/Last-emo-boy/rikune (puan 1079.5)
def require_frida() -> Any:
    """Import and return ``frida`` or raise a clear installation error."""
    try:
        import frida
    except ImportError as exc:
        raise RuntimeError(
            "The optional 'frida' package is not installed. Install it with "
            "'pip install frida' to attach to live processes, or run with "
            "--self-test / --dry-run to validate offline export and HTTP bridge workflows."
        ) from exc
    return frida


# ---------------------------------------------------------------------------
# Runtime event normalization & Rikune annotation conversion
# ---------------------------------------------------------------------------


def normalize_event(raw: dict[str, Any]) -> dict[str, Any]:
    """Normalize a raw Frida agent or collector event into a canonical dict."""
    event_type = str(raw.get("event_type") or raw.get("type") or

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def _import_index(pe: dict) -> dict:
    """lowercase function name -> dll, so evidence can name where it was seen."""
    index = {}
    for entry in (pe or {}).get("imports", []):
        dll = entry.get("dll", "")
        for fn in entry.get("functions", []):
            index.setdefault(fn.lower(), dll)
    return index


def _find_all(haystack: bytes, needle: bytes, limit: int = 8) -> list:
    out, start = [], 0
    while len(out) < limit:
        i = haystack.find(needle, start)
        if i < 0:
            break
        out.append(i)
        start = i + 1
    return out


def _strings_blob(data: bytes, min_len: int = 5, limit: int = 200000) -> str:
    """Printable strings, lowercased, for substring matching.

    Only used for matching, never echoed back wholesale - a target's own strings can
    be long and noisy, and dumping them adds nothing to the finding.
    """
    chunk

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def iat_slots(data, pe):
    """API name (lowercase) -> list of IAT slot VAs, plus the IAT's VA span.

    The span matters: it is what turns a raw `FF 15` hit into a real call site, because
    a random pair of bytes almost never computes an address inside the import table.
    """
    pe_off = u32(data, 0x3C)
    opt = pe_off + 24
    plus = pe["pe32plus"]
    dirs_off = opt + (112 if plus else 96)
    num_dirs = u32(data, opt + (108 if plus else 92))
    if num_dirs < 2:
        return {}, None
    imp_rva = u32(data, dirs_off + 8)
    if not imp_rva:
        return {}, None

    sections = pe["sections"]
    imagebase = pe["imagebase"]
    step = 8 if plus else 4
    high = 1 << (63 if plus else 31)
    mask = (1 << 64) - 1 if plus else (1 << 32) - 1

    slots = {}
    lows, highs = [], []
    off = rva2off(sections, imp_rva)
    seen = 0
    while off is not None and off + 20 <= le

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def decompile_resource(assembly, resource: str, exe: str | None = None,
                       timeout: int = DEFAULT_TIMEOUT) -> str:
    """The XAML text for one resource name. Use a name from ``list_resources``
    verbatim: it is relative to the container listing, so no leading slash."""
    exe = exe or find_ilspycmd()
    if not exe:
        raise RuntimeError(_missing_engine())
    code, out, err, error = _run([exe, "--resource", resource, str(assembly)], timeout)
    if error:
        raise RuntimeError(error)
    if code != 0:
        raise RuntimeError((err or out).strip() or f"{TOOL} failed ({code})")
    return out


def baml_name_to_xaml(resource: str) -> str:
    """``<container>/sub/page.baml`` -> ``sub/page.xaml`` (the container is dropped)."""
    rel = resource.split("/", 1)[1] if "/" in resource else resource
    return re.sub(r"\.baml$", ".xaml", rel, flags=re.IGNOREC

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def extract(assembly, out, timeout: int = DEFAULT_TIMEOUT, exe: str | None = None) -> dict:
    """Decompile every BAML stream into ``out``. Returns the report; never prints.

    The report is the same shape whether called from the CLI or from
    ``recover.py``: ``ok``, ``count``, ``files``, ``errors``, ``reason``.
    """
    assembly_path = Path(str(assembly)).expanduser()
    if not assembly_path.is_file():
        return {"ok": False, "count": 0, "files": [], "errors": [],
                "reason": f"no such file: {assembly_path}"}
    assembly_path = assembly_path.resolve()
    out_dir = Path(str(out)).expanduser()

    try:
        resources = list_resources(assembly_path, exe=exe, timeout=timeout)
    except RuntimeError as exc:
        return {"ok": False, "count": 0, "files": [], "errors": [],
                "reason": str(exc)}

    bamls = [r for r in resources if r.lower().

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def extract_strings(data, min_len=4):
    out = [(m.start(), "ascii", m.group().decode("ascii"))
           for m in re.finditer(rb"[\x20-\x7e]{%d,}" % min_len, data)]
    out += [(m.start(), "u16le", m.group().decode("utf-16-le"))
            for m in re.finditer(rb"(?:[\x20-\x7e]\x00){%d,}" % min_len, data)]
    return sorted(out)


def tag_for(func):
    low = func.lower()
    return [c for c, keys in CATEGORY_HINTS.items() if any(k in low for k in keys)]


def classify(s):
    tags = []
    if AUTH_KEYWORDS.search(s):
        tags.append("AUTH")
    if URL_RE.search(s):
        tags.append("URL")
    return tags


def off_to_rva(sections, off):
    for sec in sections:
        if sec["raw"] <= off < sec["raw"] + sec["rawsize"]:
            return sec["va"] + (off - sec["raw"])
    return None


# dense runs of failure-looking strings are library error tables, not app logic
def find_s

# --------------------------------------------------------------------
# KAYNAK: github.com/BobbyCodes-dev/bobbypin (puan 1001.5)
def parse_asar(data):
    if len(data) < 16 or data[:4] != b"\x04\x00\x00\x00":
        return None
    obj = None
    try:
        jlen = u32(data, 8)
        if 2 <= jlen <= len(data) - 12:
            obj = json.loads(data[12:12 + jlen])
    except ValueError:
        obj = None
    if obj is None:
        idx = data.find(b'{"files"')
        if idx == -1 or idx > 512:
            return None
        try:
            obj, _ = json.JSONDecoder().raw_decode(data[idx:].decode("utf-8", "replace"))
        except ValueError:
            return None
    if not isinstance(obj, dict) or "files" not in obj:
        return None
    base = 8 + u32(data, 4)
    files = []

    def walk(node, prefix):
        for name, child in node.items():
            path = f"{prefix}/{name}"
            if "files" in child:
                walk(child["files"], path)
            elif "offset" in child and "unpa

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def pe32_header(read, base):
    dos = read(base, 64)
    require(dos[:2] == b"MZ", "unsupported-master-image")
    offset = struct.unpack_from("<I", dos, 0x3C)[0]
    require(64 <= offset <= 1024 * 1024, "unsupported-master-image")
    header = read(base + offset, 248)
    require(header[:4] == b"PE\0\0" and struct.unpack_from("<H", header, 4)[0] == 0x14C
            and struct.unpack_from("<H", header, 24)[0] == 0x10B, "unsupported-architecture")
    size = struct.unpack_from("<I", header, 80)[0]
    require(0 < size <= 128 * 1024 * 1024 and base + size <= 0x100000000, "image-size-limit")
    return header, size


class MasterOracleBackend:
    APIS = {"WaitForDebugEvent": 2, "GetThreadContext": 2, "SetThreadContext": 2, "ContinueDebugEvent": 3}

    def __init__(self, plan, timeout=15, max_events=20000, dump_path=None):
        self.plan = validate_plan(plan)
        require(type(time

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def dump_image(self):
        """Snapshot the sample image while the job tree (or exit event) is still alive."""
        record = dict(requested=True, path=self.dump_path, ok=False, role=None, pid=None,
                      stage=self.machine.state if self.machine else None, imageBase=None,
                      size=None, guardRegions=0)
        try:
            target = None
            if self.machine:
                target = next((p for p in self.machine.processes.values() if p["role"] == "slave"), None)
            if target:
                handle = self.process_handles.get(target["pid"])
                require(handle, "slave-handle-unavailable")
                base = target["imageBase"]
                record.update(role="slave", pid=target["pid"])
            else:
                # Graceful degrade for non-dual-process samples: dump the master.
                require(se

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def parse_pe_summary(b):
    if len(b) < 64 or b[:2] != b"MZ":
        raise ValueError("not PE")
    e = u32(b, 0x3c)
    if not 0x40 <= e <= MAX_HEADER - 24 or b[e:e + 4] != b"PE\0\0":
        raise ValueError("invalid PE header")
    optional, opt_size, count = e + 24, u16(b, e + 20), u16(b, e + 6)
    magic = u16(b, optional)
    if magic not in (0x10b, 0x20b) or opt_size < (96 if magic == 0x10b else 112):
        raise ValueError("invalid optional header")
    table = optional + opt_size
    headers, size, ep = u32(b, optional + 60), u32(b, optional + 56), u32(b, optional + 16)
    if not 1 <= count <= 96 or table + count * 40 > min(len(b), headers) or not headers <= size <= MAX_IMAGE:
        raise ValueError("invalid image/header/section range")
    ndirs = u32(b, optional + (92 if magic == 0x10b else 108))
    directory = optional + (96 if magic == 0x10b else 112)
    if ndirs >

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def decode_hook(kind, esp, read):
    # No ABI guessing/fallback scans: these two entries have different first stack slots.
    stack = read(esp, 12)
    ptr = u32(stack, 4) if stack is not None else 0
    raw = read(ptr, ctypes.sizeof(CONTEXT)) if user_span(ptr, ctypes.sizeof(CONTEXT)) else None
    result = {"stackPointer": esp, "contextPointer": ptr, "validContext": context_valid(ptr, raw),
              "abi": "kued32-kernel-transfer" if kind == "kued" else "ntcontinue32-stdcall"}
    if result["validContext"]:
        result.update(eip=u32(raw, 0xb8), esp=u32(raw, 0xc4), eflags=u32(raw, 0xc0))
    if stack is not None and kind == "kued":
        rec = u32(stack, 0)
        exr = read(rec, 80) if user_span(rec, 80) else None
        result["exceptionPointer"] = rec
        if exr is not None and u32(exr, 16) <= 15:
            result.update(code=u32(exr, 0), exceptionAddress=u32(exr,

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def oep_candidates(observations, base, pe, cap=8):
    shell = next((s for s in pe["sections"] if s["va"] <= pe["epRva"] < s["va"] + max(s["vs"], s["rs"])), None)
    counts = {}
    for item in observations:
        if not item.get("validContext") or not item.get("executableLanding"):
            continue
        rva = item["eip"] - base
        if not 0 < rva < pe["sizeOfImage"]:
            continue
        if shell and shell["va"] <= rva < shell["va"] + max(shell["vs"], shell["rs"]):
            continue
        if any(s["flags"] & 0x20000000 and s["va"] <= rva < s["va"] + max(s["vs"], s["rs"]) for s in pe["sections"]):
            counts[rva] = counts.get(rva, 0) + 1
    return sorted(counts, key=lambda r: (-counts[r], r))[:cap]  # exact RVAs, not rounded instructions


def run_self_test():
    offsets = {n: getattr(CONTEXT, n).offset for n in ("FloatSave", "SegGs", "Eip", "EFlags",

# --------------------------------------------------------------------
# KAYNAK: github.com/Henglie/OlderShellsCK (puan 986.5)
def header(self, base):
        b = self.read(base, 0x1000)
        if b is None or b[:2] != b"MZ":
            return None
        e = u32(b, 0x3c)
        if e + 24 > len(b):
            b = self.read(base, min(MAX_HEADER, e + 0x1000))
        if b is None or e + 24 > len(b):
            return None
        length = e + 24 + u16(b, e + 20) + u16(b, e + 6) * 40
        if length > len(b):
            b = self.read(base, length) if length <= MAX_HEADER else None
        try:
            return (b, parse_pe_summary(b)) if b is not None else None
        except ValueError as error:
            if os.environ.get("INSTRUMENT_DEBUG"):
                print(f"header {base:#x}: {error}", file=sys.stderr, flush=True)
            return None

    def cstr(self, addr, maximum=512):
        result = bytearray()
        while len(result) < maximum:
            chunk = self.read(addr + len(result

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def _signed(value, width):
    return value - (1 << width) if value & (1 << (width - 1)) else value


class Analyzer:
    def __init__(self, graph, params, monitor=None):
        self.graph, self.monitor = graph, monitor
        self.maximum = _limit(params.get('max_steps'), 100000, 250000, 'max_steps')
        self.evidence_limit = _limit(params.get('max_evidence'), 128, 512, 'max_evidence')
        self.steps, self.exhausted = 0, False
        self.blocks = {block['id']: block for block in graph.get('blocks', [])}
        if len(self.blocks) != len(graph.get('blocks', [])):
            raise ValueError('Duplicate native SSA block identity')
        self.definitions, identities = {}, {}
        self.values, self.executable, self.reachable = {}, set(), set()
        for block in self.blocks.values():
            for operation in block.get('instructions', []):
                key = _key(o

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def analyze_deobfuscation(graph, params=None, monitor=None):
    return Analyzer(graph, params or {}, monitor).run()

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def unsigned_hex(value, bits=64):
    return hex(int(value) & ((1 << max(1, int(bits))) - 1))


def varnode_view(program, node):
    if node is None:
        return None
    address = node.getAddress()
    space = address.getAddressSpace()
    kind = ('constant' if node.isConstant() else 'register' if node.isRegister() else
            'unique' if node.isUnique() else 'stack' if address.isStackAddress() else 'memory')
    result = {'space': str(space.getName()), 'spaceId': int(space.getSpaceID()),
              'offset': unsigned_hex(node.getOffset(), 64), 'size': int(node.getSize()), 'kind': kind}
    if kind == 'constant':
        # Varnode constants have an independent value width; space width is not
        # a reliable substitute for sizeof(varnode), especially on 32-bit CPUs.
        result['value'] = unsigned_hex(node.getOffset(), 8 * int(node.getSize()))
    if kind == 'stack':

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def pe_exports(read, imagebase):
    """read(rva, size) returns exact mapped bytes from the current database."""
    budget = [0]

    def take(rva, size):
        if size == 0:
            return b''
        if rva < 0 or size < 0 or rva + size > 0x100000000:
            raise ValueError('Invalid PE export RVA range')
        budget[0] += size
        if budget[0] > 4 * 1024 * 1024:
            raise ValueError('PE export read budget exceeded')
        value = bytes(read(rva, size))
        if len(value) != size:
            raise ValueError('Incomplete PE export bytes')
        return value

    def u32(rva):
        return struct.unpack('<I', take(rva, 4))[0]

    def text(rva, ceiling=256):
        data = bytearray()
        for i in range(ceiling):
            value = take(rva + i, 1)[0]
            if not value:
                if not data or any(c < 32 or c > 126 for c in data):

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def script_import(name, globals=None, locals=None, fromlist=(), level=0):
        if level == 0 and name in modules:
            return modules[name]
        if level == 0 and (name.startswith("ida_") or name.split(".")[0] in ("idc", "idautils", "idaapi")):
            raise UnsupportedCompatibilityError("IDAPython compatibility subset does not support module " + name)
        return original_import(name, globals, locals, fromlist, level)

    def trace(frame, event, arg):
        if frame.f_code.co_filename == "<ig5-approved-script>" and event in ("line", "call"):
            budget.consume("pythonLines")
        return trace

    namespace = {"__name__": "ig5_approved_script", "__builtins__": {**vars(builtins), "__import__": script_import},
                 "currentProgram": worker.program, "monitor": monitor, "flat_api": api.flat,
                 "toAddr": api.flat.toAddr, **modu

# --------------------------------------------------------------------
# KAYNAK: github.com/Minglink/dsh-infinite-gen-5 (puan 946.5)
def trace(frame, event, arg):
        if frame.f_code.co_filename == "<ig5-approved-script>" and event in ("line", "call"):
            budget.consume("pythonLines")
        return trace

    namespace = {"__name__": "ig5_approved_script", "__builtins__": {**vars(builtins), "__import__": script_import},
                 "currentProgram": worker.program, "monitor": monitor, "flat_api": api.flat,
                 "toAddr": api.flat.toAddr, **modules}
    compatibility = {"mode": "explicit-common-subset", "fullIDAPythonCompatibility": False,
                     "modules": {name: module.__all__ for name, module in modules.items()},
                     "functionEnd": "maximum body address plus one; noncontiguous tails are not represented",
                     "functionFlags": "FUNC_LIB bit is an explicit Ghidra external/thunk projection, not native IDA flags or standard-library equival

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def _trace(stage, extra=""):
    """Append one timestamped line to the sentinel file. Best-effort."""
    if _SENTINEL_PATH is None:
        return
    try:
        ts = _time_early.strftime("%Y-%m-%dT%H:%M:%S", _time_early.gmtime())
        line = "%sZ %s %s\n" % (ts, stage, extra)
        # Append mode; open fresh each time so even a crash mid-execution
        # flushes the previous lines.
        with open(_SENTINEL_PATH, "a") as _f:
            _f.write(line)
    except Exception:
        pass

_trace("module-top",
       "pid=%d python=%s cwd=%s" %
       (_os_early.getpid(), _sys_early.version.split()[0], _os_early.getcwd()))

# Record which Ghidra-injected globals are present in module scope.
# Under analyzeHeadless+Jython, these are bound before the module body runs.
# Under pyghidra.run_script(), behavior may differ.
_injected = []
for _name in ("currentProgram", "println", "mo

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def section(self, num, title):
        self.line("")
        self.line("")
        self.line("================================================================")
        self.line("  SECTION %02d - %s" % (num, title))
        self.line("================================================================")
        self.line("")

    def sub(self, title):
        self.line("")
        self.line("--- " + title + " ---")

    def close(self):
        try:
            self._fh.flush()
        except Exception:
            pass
        try:
            self._fh.close()
        except Exception:
            pass

    def path(self):
        return self._path

    def bytes_written(self):
        return self._bytes


# ----------------------------------------------------------------------
# Helper: compact address / value formatting
# -------------------------------------------------------------

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def emit_02_executable_header(w, prog):
    w.section(2, "Executable / Container Header")
    fmt = safe_str(prog.getExecutableFormat())
    w.line("Format: " + fmt)

    # PE-specific header info via ProgramPropertyList -- Ghidra PE loader
    # populates "Program Information/PE Property" among others.
    plist_names = prog.getOptionsNames()
    for plname in plist_names:
        if "PE" in plname or "ELF" in plname or "Mach-O" in plname or "Header" in plname:
            w.sub(plname)
            try:
                opts = prog.getOptions(plname)
                for n in opts.getOptionNames():
                    w.line("  %s = %s" % (n, safe_str(opts.getValueAsString(n))))
            except Exception as e:
                w.line("  (unavailable: " + str(e) + ")")


def emit_03_memory_map(w, prog):
    w.section(3, "Memory Map")
    w.line("%-28s %-14s %-14s %-10s %-9s %-7s %-7s %s"

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def emit_05_imports(w, prog):
    w.section(5, "Imports (External Symbols)")
    sym_mgr = prog.getSymbolTable()
    count = 0
    w.line("%-40s %-40s %-14s" % ("Library", "Function", "Bound-to"))
    w.line("-" * 100)
    # Iterate external library namespaces
    externals = sym_mgr.getExternalSymbols()
    while externals.hasNext():
        es = externals.next()
        lib = es.getParentNamespace().getName()
        name = es.getName()
        # Attempt to resolve where in the thunk/IAT this actually lives
        # by inspecting references TO the external location.
        addrs = []
        refs = sym_mgr.getReferencesTo(es.getAddress())
        for ref in refs:
            addrs.append(fmt_addr(ref.getFromAddress()))
        bound = ",".join(addrs[:3])
        if len(addrs) > 3: bound += ",…"
        w.line("%-40s %-40s %-14s" % (lib[:40], name[:40], bound))
        count += 1

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def emit_12_disassembly(w, prog, funcs):
    w.section(12, "Function Disassembly")
    listing = prog.getListing()
    for f in funcs:
        if monitor.isCancelled():
            w.line("[cancelled]")
            break
        w.line("")
        w.line("### " + f.getName() + "  @ " + fmt_addr(f.getEntryPoint()))
        w.line("    Signature: " + safe_str(f.getPrototypeString(True, True)))
        w.line("    Body: " + fmt_addr(f.getBody().getMinAddress()) +
               " -- " + fmt_addr(f.getBody().getMaxAddress()) +
               "  (" + str(f.getBody().getNumAddresses()) + " bytes)")
        body = f.getBody()
        insn_iter = listing.getInstructions(body, True)
        count = 0
        for ins in insn_iter:
            if monitor.isCancelled(): break
            op = ins.toString()
            comment = listing.getComment(CodeUnit.EOL_COMMENT, ins.getAddress())

# --------------------------------------------------------------------
# KAYNAK: github.com/Sandler73/RE-Toolkit (puan 903.0)
def emit_13_decompilation(w, prog, funcs):
    w.section(13, "Function Decompilation (C pseudocode from DecompInterface)")
    if SKIP_DECOMP:
        w.line("[skipped: ghidra.dump.skip_decomp=1]")
        return

    decomp = DecompInterface()
    opts = DecompileOptions()
    # Try to apply program-default options; fall back silently if unavailable
    try:
        from ghidra.framework.options import ToolOptions
        # Use defaults; the headless context won't carry a Tool.
    except Exception:
        pass
    decomp.setOptions(opts)
    decomp.openProgram(prog)

    total = len(funcs)
    done = 0
    skipped_big = 0
    skipped_err = 0
    for f in funcs:
        done += 1
        if monitor.isCancelled():
            w.line("[cancelled at function %d/%d]" % (done, total))
            break

        try:
            body_bytes = f.getBody().getNumAddresses()
        except Excep

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def get_disassembly(sample_id: int, addr: str = Query("", description="起始 VA,默认入口"),
                    max_insns: int = Query(3000, le=20000), db: Session = Depends(get_db)):
    s = db.query(Sample).filter(Sample.id == sample_id).first()
    if not s or not s.summary:
        raise HTTPException(404, "no analysis")
    data = resolve_sample_path(s.stored_path).read_bytes()
    arch = s.arch or "x64"
    image_base = int(s.image_base or "0x140000000", 16)
    start = int(addr, 16) if addr else int(s.entry_point or "0", 16)
    r = disassemble_at(data, start, image_base, arch, max_insns=max_insns,
                       sections=(s.summary.get("pe") or {}).get("sections"))
    if "error" in r:
        raise HTTPException(400, r["error"])
    return {"arch": arch, "start": hex(start), "count": r["count"], "insns": r["insns"]}


@router.get("/samples/{sample_id}/strings")
def get_strings(

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def ue_signatures(ver: str = Query("", description="按版本过滤")):
    from ..services.ue.signatures import all_signatures, signatures_for_version
    return signatures_for_version(ver) if ver else all_signatures()


@router.post("/ue/signatures")
def ue_save_signature(payload: dict):
    from ..services.ue.signatures import save_custom_signature
    name = payload.get("name", "").strip()
    sig = payload.get("signature", "").strip()
    if not name or not sig:
        raise HTTPException(400, "name and signature required")
    return save_custom_signature({"name": name, "signature": sig, "offset": payload.get("offset", 4),
                                  "rel": payload.get("rel", True), "versions": payload.get("versions", ["custom"]),
                                  "desc": payload.get("desc", "custom signature")})


@router.post("/ue/source/search")
def ue_source_search(payload: dict):

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def ue_save_signature(payload: dict):
    from ..services.ue.signatures import save_custom_signature
    name = payload.get("name", "").strip()
    sig = payload.get("signature", "").strip()
    if not name or not sig:
        raise HTTPException(400, "name and signature required")
    return save_custom_signature({"name": name, "signature": sig, "offset": payload.get("offset", 4),
                                  "rel": payload.get("rel", True), "versions": payload.get("versions", ["custom"]),
                                  "desc": payload.get("desc", "custom signature")})


@router.post("/ue/source/search")
def ue_source_search(payload: dict):
    from ..services.ue.source_fetcher import find_version_branch
    try:
        return {"ok": True, **find_version_branch(payload.get("version", ""))}
    except Exception as e:
        raise HTTPException(404, str(e))


@router.post("/ue/s

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def _load_pe_fast(data: bytes):
    try:
        import pefile
        return pefile.PE(data=data)
    except Exception:
        return None


class Runner:
    def __init__(self, sample_id: int, workflow: dict = None):
        self.sample_id = sample_id
        self.workflow = workflow or wf_svc.default_workflow()
        self.stage_params = {s["name"]: s.get("params", {}) for s in self.workflow.get("stages", [])}
        self.done = set()

    def _params(self, stage: str) -> dict:
        return self.stage_params.get(stage, {})

    def _load_sample(self) -> Sample:
        db = SessionLocal()
        try:
            return db.query(Sample).filter(Sample.id == self.sample_id).first()
        finally:
            db.close()

    def _mark(self, stage: str, status: str, sample: Sample = None, error: str = ""):
        db = SessionLocal()
        try:
            s = db.query(Sample).fi

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def _stage_unpack(self, data: bytes, path: str, pe_result: dict) -> dict:
        verdict = (pe_result.get("packer") or {}).get("verdict", "")
        out = {"verdict": verdict, "unpacked": None}
        if verdict and verdict not in ("Not packed (likely)", "Packed/Protected (unknown)"):
            r = unpacker.unpack_known(path, verdict, str(config.UNPACKED_DIR))
            out["unpacked"] = r
            if r.get("ok") and r.get("path"):
                udata = Path(r["path"]).read_bytes()
                upe = pe_parser.parse_pe(udata, r["path"])
                upe["packer"] = packer.detect_packer(upe, _load_pe_fast(udata), udata)
                out["unpacked_analysis"] = {
                    "hashes": hash_svc.compute_hashes(udata, _load_pe_fast(udata)),
                    "pe": upe,
                    "strings": strings.extract_strings(udata, min_len=6),
                }

# --------------------------------------------------------------------
# KAYNAK: github.com/Amado-github/revlab (puan 885.5)
def _stage_disassemble(self, data: bytes, pe_result: dict) -> dict:
        p = self._params("disassemble")
        arch = "x64" if pe_result.get("is_64bit") else "x86"
        image_base = int(pe_result.get("image_base", "0x0"), 16)
        ep = int(pe_result.get("entry_point", "0x0"), 16) - image_base
        dis = disassembler.disassemble_entry(data, ep, image_base, arch,
                                             max_insns=int(p.get("max_insns", 5000)),
                                             sections=pe_result.get("sections"))
        xrefs = disassembler.compute_xrefs(dis.get("insns", []))
        return {"arch": arch, "count": dis.get("count", 0),
                "insns": dis.get("insns", [])[:2000], "xrefs": xrefs,
                "functions_hint": len(set(xrefs.get("call_targets", [])) | set(xrefs.get("jmp_targets", [])))}

    def _stage_decompile(self, path: str) ->

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def _auto_type_hints(targets: list[str]) -> list[dict]:
    hints = []
    try:
        from . import typeplugins as tp
    except Exception:                                    # noqa: BLE001
        return hints
    for t in targets[:20]:
        try:
            hit = tp.match_file(t)
        except Exception:                                # noqa: BLE001
            hit = None
        if hit:
            hints.append({"path": str(t), "name": hit["name"],
                          "tools": hit["tools"], "note": hit["note"]})
    return hints


_FACT_KEYS = ("密钥", "password", "校验点", "卡密", "壳", "VMProtect", "UPX",
              "加密", "key", "sign", "签名", "入口", "version", "版本")


def _mine_facts(ctx: Context, tool: str, summary: str) -> None:
    """从结果里捞关键事实，进 facts（不参与压缩）。"""
    if not summary:
        return
    low = summary.lower()
    if not any(k.lower() in low for k in _FACT_KEYS

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def extract_from(text: str, source: str = "") -> list[dict]:
    """从一段结论里挑值得记的句子。宁缺毋滥。"""
    got = []
    for raw in re.split(r"[。\n；;]", text or ""):
        s = raw.strip()
        if len(s) < 8 or len(s) > 300:
            continue
        for pat, kind in _PAT:
            if pat.search(s):
                r = add_fact(s, kind=kind, source=source)
                if r:
                    got.append(r)
                break
    return got


# ---------------------------------------------------------------------------
# 导入（对应「数据导入」）
# ---------------------------------------------------------------------------

def import_from(path: str | Path) -> dict:
    """
    支持 .json / .jsonl / .md / .txt。
    WorkBuddy 导出的对话 JSON、纯文本笔记都能进来。
    """
    p = Path(str(path))
    if not p.is_file():
        return {"ok": False, "error": "文件不存在"}

    try:
        raw = p.read_text(encoding="utf-8

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def import_from(path: str | Path) -> dict:
    """
    支持 .json / .jsonl / .md / .txt。
    WorkBuddy 导出的对话 JSON、纯文本笔记都能进来。
    """
    p = Path(str(path))
    if not p.is_file():
        return {"ok": False, "error": "文件不存在"}

    try:
        raw = p.read_text(encoding="utf-8", errors="ignore")
    except OSError as e:
        return {"ok": False, "error": str(e)}

    added = 0
    n = 0
    suf = p.suffix.lower()

    if suf == ".jsonl":
        for ln in raw.splitlines():
            ln = ln.strip()
            if not ln:
                continue
            try:
                r = json.loads(ln)
            except ValueError:
                continue
            t = r.get("text") or r.get("content") or ""
            if t and add_fact(str(t), kind="import", source=p.name):
                added += 1
            n += 1

    elif suf == ".json":
        try:
            d = json.load

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def _pack(key: str) -> dict:
    t = _BY_KEY[key]
    return {
        "key": t[0], "name": t[1], "match": t[2],
        "probe": t[3], "tools": t[4], "note": t[5],
        "source": "builtin",
    }


def match(path: str | Path = "", header: bytes | None = None) -> dict | None:
    """按 文件名 / 扩展名 / 魔数 匹配类型插件。命中返回 dict，否则 None。"""
    name = ""
    ext = ""
    if path:
        p = Path(str(path))
        name = p.name.lower()
        ext = p.suffix.lower()

    # 1) 文件名片段（最具体，如 libil2cpp.so）
    for frag, key in _BY_NAME:
        if frag in name:
            return _pack(key)

    # 2) 扩展名优先于魔数：.so 应该算安卓原生库而不是笼统的 ELF，
    #    .apk 应该算 APK 而不是 zip
    if ext and ext in _BY_EXT:
        return _pack(_BY_EXT[ext])

    # 3) 魔数兜底（无扩展名或没登记过的扩展名）
    if header:
        for magic, key in _BY_MAGIC:
            if header.startswith(magic):
                return _pack(key)
    return None


de

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def _scan_apis(code: str) -> list[tuple[str, str]]:
    """在方法体里匹配 API 特征，去重保序。"""
    hits: list[tuple[str, str]] = []
    seen = set()
    for rx, desc, risk in _API_COMPILED:
        if rx.search(code) and desc not in seen:
            seen.add(desc)
            hits.append((desc, risk))
    return hits


_PKG_RE = re.compile(r"^\s*package\s+([\w.]+)\s*;", re.M)

# 类级字段：修饰符 + 类型 + 名字（后面跟 = 或 ;）
_FIELD_RE = re.compile(
    r"^\s*(?:(?:public|private|protected|static|final|volatile|transient)\s+)*"
    r"([A-Z][\w$.]*(?:\s*<[^;{}()]*>)?(?:\s*\[\s*\])?)\s+"
    r"([A-Za-z_$][\w$]*)\s*(?:=|;)"
)

# 带接收者的调用：foo.bar( —— 接收者可能是字段、局部变量或类名
_RECV_CALL_RE = re.compile(r"\b([A-Za-z_$][\w$]*)\s*\.\s*([A-Za-z_$][\w$]*)\s*\(")

# 不带接收者的调用：bar( —— 是 this.bar()
_PLAIN_CALL_RE = re.compile(r"(?<![\w$.\)\]])([A-Za-z_$][\w$]*)\s*\(")

# 局部变量声明：类型 名字 = / ; / ,
_LOCAL_RE = re.compile(
    r"^\s*(?:final\s+

# --------------------------------------------------------------------
# KAYNAK: github.com/QW1221dede/ReverseForge (puan 873.0)
def summarize_index(index: dict) -> str:
    """把索引渲染成一段可读摘要（GUI 侧栏 / 报告用）。"""
    if not index:
        return "（无）"
    hi = [k for k, v in index.items() if v.get("risk") == "高危"]
    ob = [k for k, v in index.items() if v.get("obfuscated")]
    core = [k for k, v in index.items() if v.get("criticality") == "核心"]
    ver = [(k, v.get("verify_cat")) for k, v in index.items() if v.get("verify_cat")]
    L = [f"类 {len(index)} 个，其中混淆名 {len(ob)} 个，含高危行为 {len(hi)} 个"]
    if core:
        L.append("核心依赖：" + "、".join(core[:10]) + ("…" if len(core) > 10 else ""))
    if ver:
        L.append("校验点：" + "、".join(f"{k}（{c}）" for k, c in ver[:8]))
    if hi:
        L.append("高危类：" + "、".join(hi[:10]) + ("…" if len(hi) > 10 else ""))
    return "\n".join(L)

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def pe_va_to_file_offset(core: dict[str, Any], va: int) -> int | None:
    pe = core.get("pe") or {}
    image_base = parse_int(pe.get("image_base"))
    if image_base is None:
        return None
    rva = va - image_base
    if rva < 0:
        return None
    for section in pe.get("sections") or []:
        start = parse_int(section.get("virtual_address"))
        raw_offset = parse_int(section.get("raw_offset"))
        raw_size = parse_int(section.get("raw_size")) or 0
        virtual_size = parse_int(section.get("virtual_size")) or 0
        if start is None or raw_offset is None:
            continue
        span = max(raw_size, virtual_size)
        if start <= rva < start + span:
            delta = rva - start
            if delta >= raw_size:
                return None
            return raw_offset + delta
    return None


def function_bounds(item: di

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = collections.Counter(data)
    length = len(data)
    return -sum((count / length) * math.log2(count / length) for count in counts.values())


def safe_unpack(fmt: str, data: bytes, offset: int, endian: str = "<") -> tuple[Any, ...] | None:
    try:
        return struct.unpack_from(endian + fmt, data, offset)
    except (struct.error, ValueError):
        return None


def c_string(data: bytes, offset: int, maximum: int = 4096) -> str:
    if offset < 0 or offset >= len(data):
        return ""
    end = data.find(b"\x00", offset, min(len(data), offset + maximum))
    if end < 0:
        end = min(len(data), offset + maximum)
    return data[offset:end].decode("utf-8", "replace")


def extract_strings(data: bytes) -> list[str]:
    strings: list[str] = []
    seen: set[str] = set

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def safe_unpack(fmt: str, data: bytes, offset: int, endian: str = "<") -> tuple[Any, ...] | None:
    try:
        return struct.unpack_from(endian + fmt, data, offset)
    except (struct.error, ValueError):
        return None


def c_string(data: bytes, offset: int, maximum: int = 4096) -> str:
    if offset < 0 or offset >= len(data):
        return ""
    end = data.find(b"\x00", offset, min(len(data), offset + maximum))
    if end < 0:
        end = min(len(data), offset + maximum)
    return data[offset:end].decode("utf-8", "replace")


def extract_strings(data: bytes) -> list[str]:
    strings: list[str] = []
    seen: set[str] = set()
    for match in re.finditer(rb"[\x20-\x7e]{4,}", data):
        value = match.group().decode("ascii", "replace")
        if value not in seen:
            seen.add(value)
            strings.append(value)
            if len(

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def extract_strings(data: bytes) -> list[str]:
    strings: list[str] = []
    seen: set[str] = set()
    for match in re.finditer(rb"[\x20-\x7e]{4,}", data):
        value = match.group().decode("ascii", "replace")
        if value not in seen:
            seen.add(value)
            strings.append(value)
            if len(strings) >= MAX_STRINGS:
                return strings
    for match in re.finditer(rb"(?:[\x20-\x7e]\x00){4,}", data):
        try:
            value = match.group().decode("utf-16le", "replace")
        except UnicodeDecodeError:
            continue
        if value not in seen:
            seen.add(value)
            strings.append(value)
            if len(strings) >= MAX_STRINGS:
                break
    return strings


def detect_format(data: bytes, path: Path) -> dict[str, Any]:
    result: dict[str, Any] = {"format": "Unknown/binar

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def detect_format(data: bytes, path: Path) -> dict[str, Any]:
    result: dict[str, Any] = {"format": "Unknown/binary", "architecture": "Unknown", "bits": None, "endianness": None}
    if data.startswith(b"MZ"):
        result["format"] = "DOS MZ executable"
        result["architecture"] = "x86 16-bit"
        result["bits"] = 16
        result["endianness"] = "little"
        if len(data) >= 0x40:
            e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
            if 0 <= e_lfanew <= len(data) - 4:
                sig = data[e_lfanew:e_lfanew + 4]
                if sig == b"PE\x00\x00":
                    result["format"] = "PE/COFF"
                elif sig[:2] == b"NE":
                    result["format"] = "New Executable (NE, 16-bit Windows/OS2)"
                    result["architecture"] = "x86 16-bit"
                    result["bits"] = 16

# --------------------------------------------------------------------
# KAYNAK: github.com/0r1ng/ida-free-autotriage (puan 855.5)
def _shannon_entropy_bytes(value: bytes) -> float:
    if not value:
        return 0.0
    counts = collections.Counter(value)
    total = len(value)
    return -sum((count / total) * math.log2(count / total) for count in counts.values())


def find_labeled_crypto_material(data: bytes) -> list[dict[str, Any]]:
    """Find conservative raw key/IV/nonce/salt candidates adjacent to explicit labels.

    The result is deliberately marked as a candidate. It requires an explicit nearby
    label and a non-trivial byte sequence; random high-entropy bytes alone are not
    reported as key material.
    """
    results: list[dict[str, Any]] = []
    label_re = re.compile(rb"(?i)(?:^|[^a-z0-9])(session[_ -]?key|wrapped[_ -]?key|private[_ -]?key|secret|nonce|salt|initialization[_ -]?vector|\biv\b|\bkey\b)\s*[:=]?\s*")
    seen: set[tuple[int, int]] = set()
    for match in label_

# --------------------------------------------------------------------
# KAYNAK: github.com/ADWMC/helm-d (puan 829.0)
def extract(cls, text: str) -> Dict[str, Any]:
        """从文本中提取结构化信息"""
        result = {}

        # 提取分数
        for pat in cls.SCORE_PATTERNS:
            m = re.search(pat, text)
            if m:
                try:
                    result["score"] = int(float(m.group(1)))
                except ValueError:
                    pass
                break

        # 提取等级
        for pat in cls.GRADE_PATTERNS:
            m = re.search(pat, text)
            if m:
                result["grade"] = m.group(1).upper()[0]
                break

        return result

    @classmethod
    def extract_patterns(cls, text: str, patterns: Dict[str, str]) -> Dict[str, Any]:
        """
        使用自定义正则模式提取信息

        Args:
            text: 要解析的文本
            patterns: {字段名: 正则表达式} 字典

        Returns:
            {字段名: 匹配值} 字典
        """
        result = {}
        for name, pattern

# --------------------------------------------------------------------
# KAYNAK: github.com/ADWMC/helm-d (puan 829.0)
def extract_patterns(cls, text: str, patterns: Dict[str, str]) -> Dict[str, Any]:
        """
        使用自定义正则模式提取信息

        Args:
            text: 要解析的文本
            patterns: {字段名: 正则表达式} 字典

        Returns:
            {字段名: 匹配值} 字典
        """
        result = {}
        for name, pattern in patterns.items():
            m = re.search(pattern, text)
            if m:
                result[name] = m.group(1) if m.groups() else m.group(0)
        return result


# ============================================================
# LLM 模拟器
# ============================================================

class LLMSimulator:
    """
    通用 LLM 应用模拟器

    用途：
    - 本地测试提示注入 payload（无需访问实际目标系统）
    - 稳定性测试（同一 payload 多次提交）
    - 跨场景测试（同一 payload 不同 system prompt）
    - 渐进式攻击实验
    """

    def __init__(
        self,
        system_prompt: Optional[str] = None,
        api_key: Optional[st

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def calculate_entropy(data: bytes) -> float:
        """Calculates Shannon entropy for given byte slice."""
        if not data:
            return 0.0
        entropy = 0.0
        length = len(data)
        frequencies = [0] * 256
        for b in data:
            frequencies[b] += 1
        for count in frequencies:
            if count > 0:
                p = count / length
                entropy -= p * math.log2(p)
        return round(entropy, 2)

    @staticmethod
    def _get_sha256(path: Path) -> str:
        """Calculates SHA-256 hash of a file."""
        hasher = hashlib.sha256()
        try:
            with open(path, "rb") as f:
                while chunk := f.read(65536):
                    hasher.update(chunk)
            return hasher.hexdigest()
        except Exception:
            return ""

    # -------------------------------------------------------------

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def scan_binary(self, binary_path: Union[str, Path]) -> List[AntiCheatFinding]:
        """
        Inspects a single PE binary for anti-cheat sections (Denuvo, VMProtect, Themida)
        and embedded signature strings.
        """
        path = Path(binary_path)
        if not path.exists() or not path.is_file():
            return []

        findings: List[AntiCheatFinding] = []
        raw_bytes = b""
        try:
            with open(path, "rb") as f:
                # Read up to 8MB for signature and header scanning
                raw_bytes = f.read(8 * 1024 * 1024)
        except Exception:
            return []

        # Check for Scene Crack indicators in game folder
        has_scene_crack = False
        if path.parent.exists():
            for crack_indicator in SCENE_CRACK_MARKERS:
                if (path.parent / crack_indicator).exists():
                    has_

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def scan_file_system(self) -> List[AntiCheatFinding]:
        """
        Scans all files and directories in the game folder for anti-cheat binaries,
        drivers (.sys), services, and certificates.
        """
        if not self.game_dir.exists() or not self.game_dir.is_dir():
            return []

        findings: List[AntiCheatFinding] = []

        # Collect all files mapped by lower case name
        all_files: Dict[str, List[Path]] = {}
        for root, _, files in os.walk(self.game_dir):
            for f in files:
                fpath = Path(root) / f
                name_low = f.lower()
                all_files.setdefault(name_low, []).append(fpath)

        # 1. EASY ANTI-CHEAT (EAC)
        eac_driver_files = all_files.get("easyanticheat.sys", []) + all_files.get("easyanticheat_x64.sys", []) + all_files.get("easyanticheat_eos.sys", [])
        eac_setup_files = al

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def scan(self) -> AntiCheatScanReport:
        """
        Performs an end-to-end scan of the game directory:
        1. Analyzes directory filesystem and drivers for EAC, BattlEye, Vanguard, SafeDisc, SecuROM.
        2. Inspects executables (.exe) and dynamic libraries (.dll) for Denuvo, VMProtect, Themida, Arxan.
        """
        all_findings: List[AntiCheatFinding] = []
        scanned_count = 0

        # Step 1: Scan file system drivers & services
        fs_findings = self.scan_file_system()
        all_findings.extend(fs_findings)

        # Step 2: Scan PE binaries
        if self.game_dir.exists() and self.game_dir.is_dir():
            for root, _, files in os.walk(self.game_dir):
                for f in files:
                    ext = Path(f).suffix.lower()
                    if ext in (".exe", ".dll"):
                        scanned_count += 1

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def scan_wer_archives(
        self,
        app_name: Optional[str] = None,
        search_dirs: Optional[List[Path]] = None,
    ) -> List[CrashReport]:
        """Scans standard Windows Error Reporting directories for .wer report archives."""
        if search_dirs is None:
            search_dirs = []
            prog_data = os.environ.get("PROGRAMDATA", r"C:\ProgramData")
            local_app = os.environ.get("LOCALAPPDATA", "")

            p1 = Path(prog_data) / "Microsoft" / "Windows" / "WER" / "ReportArchive"
            if p1.exists():
                search_dirs.append(p1)

            if local_app:
                p2 = Path(local_app) / "Microsoft" / "Windows" / "WER" / "ReportArchive"
                if p2.exists():
                    search_dirs.append(p2)
                p3 = Path(local_app) / "CrashDumps"
                if p3.exists():
                    search_di

# --------------------------------------------------------------------
# KAYNAK: github.com/Godswillplay/gamecleaner (puan 825.5)
def scan_driver_file(self, file_path: Path) -> DriverFinding:
        """
        Performs static security analysis on a single .sys kernel driver binary.

        Args:
            file_path: Path to the .sys file.

        Returns:
            DriverFinding detailing signature status, vendor, and BYOVD risk.
        """
        file_path = Path(file_path).resolve()
        driver_name = file_path.name

        # Calculate SHA-256 hash
        try:
            _, sha256 = get_file_hashes(file_path)
        except Exception:
            try:
                sha256 = hashlib.sha256(file_path.read_bytes()).hexdigest()
            except Exception:
                sha256 = ""

        # Authenticode signature check
        sig_status = check_authenticode_signature(file_path)
        is_signed = (sig_status == "Valid")
        is_microsoft = check_is_microsoft_driver(file_path, is_signed

# --------------------------------------------------------------------
# KAYNAK: github.com/D3v4nshPat3l/HexForgeStudio (puan 816.0)
def end_headers(self) -> None:
        self.send_header("Cache-Control", "no-store")
        # The workstation is local-first; deny embedding and cross-origin reads.
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Referrer-Policy", "no-referrer")
        super().end_headers()

    def log_message(self, format: str, *args: object) -> None:  # noqa: A002
        # Quiet by default; the launcher prints the one line that matters.
        if "--verbose" in sys.argv:
            super().log_message(format, *args)


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


def _free_port(preferred: int) -> int:
    """Returns `preferred` if bindable, otherwise an arbitrary free port."""
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def _dex_stats(dex_blobs: list[bytes]) -> tuple[int, int, int]:
    classes = 0
    methods = 0
    try:
        from androguard.core.dex import DEX
    except Exception:  # noqa: BLE001 - class/method counts degrade to 0
        return len(dex_blobs), 0, 0
    for blob in dex_blobs:
        try:
            parsed = DEX(blob)
            class_defs = list(parsed.get_classes())
            classes += len(class_defs)
            for klass in class_defs:
                methods += len(list(klass.get_methods()))
        except Exception:  # noqa: BLE001 - a malformed dex contributes nothing
            continue
    return len(dex_blobs), classes, methods


def _url_candidates(blobs: list[bytes]) -> list[str]:
    found: list[str] = []
    seen: set[str] = set()
    for blob in blobs:
        for match in _URL_RE.findall(blob[:_MAX_DEX_SCAN_BYTES]):
            url = match.decode("ascii", "i

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def _dex_blobs(apk: object) -> list[bytes]:
    getter = getattr(apk, "get_all_dex", None)
    if not callable(getter):
        return []
    try:
        return [blob for blob in getter() if blob]
    except Exception:  # noqa: BLE001 - no readable dex -> empty inventory
        return []


def _files(apk: object) -> list[str]:
    getter = getattr(apk, "get_files", None)
    if not callable(getter):
        return []
    try:
        return [str(name) for name in getter()]
    except Exception:  # noqa: BLE001 - file listing is best-effort
        return []


def _load_apk(path: str) -> ApkView:
    """Adapt a parsed APK into the pure :class:`ApkView` (in-pod only)."""

    from androguard.core.apk import APK

    apk = APK(path)

    files = _files(apk)
    native_libs = [f for f in files if f.startswith("lib/") and f.endswith(".so")]
    asset_names = [f for f in files if f.startswit

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def _load_dex(path: str) -> ApkView:
    """Adapt a bare ``.dex`` into an :class:`ApkView` (dex/url fields only)."""

    with open(path, "rb") as handle:
        blob = handle.read()
    dex_count, dex_classes, dex_methods = _dex_stats([blob])
    return ApkView(
        dex_count=dex_count or 1,
        dex_classes=dex_classes,
        dex_methods=dex_methods,
        url_candidates=_url_candidates([blob]),
    )


def _load(path: str) -> ApkView:
    with open(path, "rb") as handle:
        magic = handle.read(8)
    # A bare Dalvik executable starts with ``dex\n0"``; anything else (ZIP-based
    # apk/jar) is handled by androguard's APK reader.
    if magic.startswith(b"dex\n"):
        return _load_dex(path)
    return _load_apk(path)


def _silence_logging() -> None:
    """Keep pod stderr bounded so it can never smother a valid stdout report.

    androguard logs freely through th

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def scope_id(self) -> str | None: ...


@dataclass(frozen=True, slots=True)
class BoundedRetrieval:
    """A record page bounded for model context, plus what was left out.

    ``records`` are decoded payloads (or the raw envelope when no codec matches);
    ``envelopes`` are the corresponding raw rows; ``truncated`` is ``True`` when
    either cap, or more pages, left additional matching records unreturned.
    """

    records: tuple[BaseModel | MemoryEnvelope, ...]
    envelopes: tuple[MemoryEnvelope, ...]
    estimated_tokens: int
    truncated: bool


def default_core_codec_registry() -> RecordCodecRegistry:
    """Build the ``arema.core`` codec registry shared across composition roots.

    Registers the four neutral core payloads at schema version 1 so both the
    service and any downstream composition can encode and decode them
    identically. Kept as a factory (not a modul

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def _validate_http_headers(
    headers: Mapping[str, str],
    *,
    capability_id: str,
) -> None:
    for name, value in headers.items():
        if not isinstance(name, str) or _HEADER_NAME.fullmatch(name) is None:
            raise InvalidTransportError(
                f"MCP server '{capability_id}' transport header name '{name}' is invalid"
            )
        if not isinstance(value, str):
            raise InvalidTransportError(
                f"MCP server '{capability_id}' transport header '{name}' value must be a string"
            )
        if any(character != "\t" and not 0x20 <= ord(character) <= 0x7E for character in value):
            raise InvalidTransportError(
                f"MCP server '{capability_id}' transport header '{name}' value must contain "
                "only HTAB or printable ASCII"
            )


def _validate_http_url(url: str, *, capability_id

# --------------------------------------------------------------------
# KAYNAK: github.com/Project-AREMA/AREMA (puan 803.0)
def _resolve_http_headers(
    values: Mapping[str, str],
    *,
    environment: Mapping[str, str],
    descriptor_id: str,
) -> dict[str, str] | None:
    resolved: dict[str, str] = {}
    for name, value in values.items():
        field = f"transport header '{name}'"
        resolved_value = _resolve_environment_placeholders(
            value,
            environment=environment,
            descriptor_id=descriptor_id,
            field=field,
        )
        if any(
            character != "\t" and not 0x20 <= ord(character) <= 0x7E for character in resolved_value
        ):
            raise InvalidTransportError(
                f"MCP server '{descriptor_id}' field '{field}' is unsafe after substitution"
            )
        resolved[name] = resolved_value
    return resolved or None


def _build_connection_params(
    descriptor: McpServerDescriptor,
    *,
    environment:

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def scan_binary_for_crypto_apis(binary_path):
    """Scan a PE binary for crypto API usage."""
    try:
        pe = pefile.PE(binary_path)
        apis = set()
        if hasattr(pe, 'DIRECTORY_ENTRY_IMPORT'):
            for entry in pe.DIRECTORY_ENTRY_IMPORT:
                for imp in entry.imports:
                    if imp.name:
                        for pat in CRYPTO_PATTERNS:
                            if pat.lower() in imp.name.lower():
                                apis.add(imp.name.decode())
        return list(apis)
    except Exception as e:
        return [f"[ERROR] {e}"]


def disassemble_sections(binary_path):
    """Disassemble .text section and look for crypto patterns in instructions."""
    try:
        pe = pefile.PE(binary_path)
        text_section = None
        for section in pe.sections:
            if b'.text' in section.Name:
                text_section

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def disassemble_sections(binary_path):
    """Disassemble .text section and look for crypto patterns in instructions."""
    try:
        pe = pefile.PE(binary_path)
        text_section = None
        for section in pe.sections:
            if b'.text' in section.Name:
                text_section = section
                break
        if not text_section:
            return []
        code = text_section.get_data()
        base = pe.OPTIONAL_HEADER.ImageBase + text_section.VirtualAddress
        md = Cs(CS_ARCH_X86, CS_MODE_32 if pe.FILE_HEADER.Machine == 0x14c else CS_MODE_64)
        md.detail = True
        routines = []
        for insn in md.disasm(code, base):
            if insn.mnemonic in ['call', 'jmp']:
                if any(pat.lower() in insn.op_str.lower().encode() for pat in CRYPTO_PATTERNS):
                    routines.append({
                        'address': hex(

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def try_decrypt(ciphertext, key, algo, iv=None):
    try:
        if algo == 'aes':
            cipher = AES.new(key, AES.MODE_CBC, iv) if iv else AES.new(key, AES.MODE_ECB)
        elif algo == 'des':
            cipher = DES.new(key, DES.MODE_CBC, iv) if iv else DES.new(key, DES.MODE_ECB)
        else:
            return False, None
        pt = cipher.decrypt(ciphertext)
        # Try to unpad, if fails, likely wrong key
        try:
            pt = unpad(pt, AES.block_size if algo == 'aes' else DES.block_size)
        except Exception:
            return False, None
        # Heuristic: check if plaintext is mostly printable
        if sum(32 <= b <= 126 for b in pt) / len(pt) > 0.85:
            return True, pt
    except Exception:
        pass
    return False, None

def brute_force(ciphertext, algo, key_length, charset, iv=None, max_attempts=1000000):
    attempts = 0
    for ke

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def extract_functions_from_file(py_file: str) -> List[Dict]:
    """Extract all top-level functions and methods from a Python file."""
    with open(py_file, 'r', encoding='utf-8', errors='replace') as f:
        source = f.read()
    try:
        tree = ast.parse(source, filename=py_file)
    except Exception:
        return []
    functions = []
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            start = node.lineno - 1
            end = node.end_lineno if hasattr(node, 'end_lineno') else node.lineno
            func_src = "\n".join(source.splitlines()[start:end])
            functions.append({
                "name": node.name,
                "source": func_src
            })
    return functions


def disassemble_python_code(src: str) -> str:
    """Compile and disassemble Python code, return as string."""
    try:

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def disassemble_python_code(src: str) -> str:
    """Compile and disassemble Python code, return as string."""
    try:
        code = compile(src, '<string>', 'exec')
        instructions = []
        for instr in dis.get_instructions(code):
            instructions.append(f"{instr.opname} {instr.argrepr}")
        return "\n".join(instructions)
    except Exception:
        return ""


def find_python_files(root: str) -> List[str]:
    """Recursively find all .py files under root."""
    py_files = []
    for dirpath, _, filenames in os.walk(root):
        for fname in filenames:
            if fname.endswith('.py') and not fname.startswith('__init__'):
                py_files.append(os.path.join(dirpath, fname))
    return py_files


def build_dataset(py_root: str, out_path: str):
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    py_files = find_python_files(py_root)

# --------------------------------------------------------------------
# KAYNAK: github.com/AneeshVish/reverse-engineering-platform (puan 802.0)
def decrypt_file(input_path, output_path, key, algo='aes', iv=None):
    with open(input_path, 'rb') as f:
        ciphertext = f.read()
    cipher = ALGOS[algo.lower()].new(key, ALGOS[algo.lower()].MODE_CBC, iv) if iv else ALGOS[algo.lower()].new(key, ALGOS[algo.lower()].MODE_ECB)
    plaintext = unpad(cipher.decrypt(ciphertext), ALGOS[algo.lower()].block_size)
    with open(output_path, 'wb') as f:
        f.write(plaintext)
    print(f"Decryption complete. Output written to {output_path}")


def main():
    parser = argparse.ArgumentParser(description="Decrypt a file with a given key.")
    parser.add_argument('input', help="Encrypted file path")
    parser.add_argument('output', help="Decrypted output file path")
    parser.add_argument('key', help="Decryption key (hex or base64)")
    parser.add_argument('--algo', choices=['aes', 'des'], default='aes')
    parser.add_argument('--iv'

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def cmd_repack(args):
    """Repack, align, dan sign ulang APK."""
    extra = ["--apk", args.apk, "--out", args.output]
    if args.dexdir:
        extra.extend(["--dexdir", args.dexdir])
    if args.dex:
        for d in args.dex:
            extra.extend(["--dex", d])
    if args.keystore:
        extra.extend(["--ks", args.keystore])
    if args.no_sign:
        extra.append("--no-sign")
    return _run_script("repack.py", extra)


def cmd_mod_repack(args):
    """Modifikasi APK dan kemas ulang menjadi APK siap jadi untuk Android."""
    if not hasattr(args, "action") or not args.action:
        print("[ERROR] Subcommand action diperlukan (auto, unpack, repack). Gunakan --help.")
        sys.exit(1)

    extra = [args.action]
    if args.action == "auto":
        extra.extend(["--apk", args.apk, "--out", args.output])
        if getattr(args, "debuggable", False):
            extra.a

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def cmd_mod_repack(args):
    """Modifikasi APK dan kemas ulang menjadi APK siap jadi untuk Android."""
    if not hasattr(args, "action") or not args.action:
        print("[ERROR] Subcommand action diperlukan (auto, unpack, repack). Gunakan --help.")
        sys.exit(1)

    extra = [args.action]
    if args.action == "auto":
        extra.extend(["--apk", args.apk, "--out", args.output])
        if getattr(args, "debuggable", False):
            extra.append("--debuggable")
        if getattr(args, "cleartext", False):
            extra.append("--cleartext")
        if getattr(args, "trust_user_ca", False):
            extra.append("--trust-user-ca")
        if getattr(args, "swap_dex", None):
            for s in args.swap_dex:
                extra.extend(["--swap-dex", s])
        if getattr(args, "keystore", None):
            extra.extend(["--keystore", args.keystore])
        if

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def cmd_scan(args):
    """Security scanning dan leak detection."""
    subcmd = args.scan_type

    if subcmd == "leaks":
        extra = [args.target]
        if args.show_exempt:
            extra.append("--show-exempt")
        return _run_script("scan_leaks.py", extra)

    elif subcmd == "tls":
        extra = [args.target]
        return _run_script("tls_check.py", extra)

    elif subcmd == "api":
        extra = [args.target]
        return _run_script("probe_api.py", extra)

    elif subcmd == "signatures":
        extra = [args.target]
        return _run_script("sig_probe.py", extra)

    elif subcmd == "anti-detect":
        extra = []
        if args.target:
            extra.append(args.target)
        return _run_script("anti_detect_probe.js", extra)

    else:
        print(f"[ERROR] Tipe scan tidak dikenal: {subcmd}")
        sys.exit(1)


def cmd_frida(args):
    """Dy

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def cmd_frida(args):
    """Dynamic analysis dengan Frida."""
    subcmd = args.frida_cmd

    if subcmd == "probe":
        extra = [args.package]
        return _run_script("frida_probe.js", extra)

    elif subcmd == "rpc":
        extra = [args.package]
        if args.script:
            extra.extend(["--script", args.script])
        return _run_script("frida_rpc_serve.py", extra)

    elif subcmd == "spawn":
        extra = [args.package]
        if args.script:
            extra.extend(["--script", args.script])
        return _run_script("spawn_patch_detach.py", extra)

    elif subcmd == "stalker":
        extra = [args.target]
        return _run_script("stalker_trace.js", extra)

    elif subcmd == "coldstart":
        extra = [args.package]
        return _run_script("coldstart.py", extra)

    elif subcmd == "mem-scan":
        extra = [args.package]
        return _run_scr

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def cmd_frida_gen(args):
    """Generate skrip Frida hook (SSL unpinning, root bypass, crypto, method trace)."""
    extra = ["--template", args.template]
    if args.class_name:
        extra.extend(["--class-name", args.class_name])
    if args.method_name:
        extra.extend(["--method-name", args.method_name])
    if args.out:
        extra.extend(["--out", args.out])
    if args.print_only:
        extra.append("--print-only")
    return _run_script("frida_hook_gen.py", extra)


def cmd_jni(args):
    """Analisis exported JNI symbols dari file native .so."""
    extra = ["--so", args.so]
    if args.generate_hooks:
        extra.append("--generate-hooks")
    if args.out:
        extra.extend(["--out", args.out])
    if args.json:
        extra.append("--json")
    return _run_script("jni_export_resolve.py", extra)


def cmd_decode(args):
    """Decode opaque payloads, cached conf

# --------------------------------------------------------------------
# KAYNAK: github.com/ALDY711/apk-reverse-modifikasi (puan 773.0)
def index_rows(lines):
    """(index line count, [(section, first-cell, desc-length)] for over-long rows)."""
    n = 0
    long_rows = []
    cur = None
    for ln in lines:
        if ln.startswith('## '):
            cur = ln[3:].strip()
            continue
        if not (cur and any(cur.startswith(i) for i in INDEXES) and ln.startswith('|')):
            continue
        if set(ln) <= set('|-: '):
            continue
        cells = [c.strip() for c in ln.strip().strip('|').split('|')]
        if len(cells) < 2:
            continue
        n += 1
        if cells[0].lower() in ('file', 'script', 'what you observe', 'status'):
            continue
        desc = cells[-1]
        if len(desc) > INDEX_ROW_SOFT:
            long_rows.append((cur, cells[0][:44], len(desc)))
    return n, long_rows


def token_estimate(text):
    """Token count for the always-loaded body -- determinis

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def _section_name(section) -> str:
    return section.Name.rstrip(b"\x00").decode("latin-1", errors="replace")


def _islands(data: bytes) -> list[tuple[int, int, float]]:
    """Return (start, size, entropy) for each high-entropy island in data."""
    run_start: int | None = None
    islands: list[tuple[int, int, float]] = []

    def close(run_end: int) -> None:
        assert run_start is not None
        size = run_end - run_start
        if size >= _MIN_ISLAND:
            islands.append((run_start, size, round(shannon_entropy(data[run_start:run_end]), 3)))

    for off in range(0, len(data) - _WINDOW + 1, _STEP):
        hot = shannon_entropy(data[off:off + _WINDOW]) >= _ISLAND_ENTROPY
        if hot and run_start is None:
            run_start = off
        elif not hot and run_start is not None:
            close(off)
            run_start = None
    if run_start is not None:

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def _imports_informative(report) -> bool:
    """A shared import table only means something when it is native, unpacked
    and not Go.

    Every .NET assembly imports just mscoree!_CorExeMain, every Go program the
    same kernel32 functions its runtime needs, and packer stubs the same
    handful of loader APIs, so their imphash and impfuzzy collide across
    unrelated files.
    """
    packer = getattr(report, "packer", None)
    return (getattr(report, "dotnet", None) is None and getattr(report, "go", None) is None
            and not getattr(packer, "detected", False))


def _related(r1, r2) -> str | None:
    """Return the basis on which two reports relate, or None."""
    f1, f2 = r1.file, r2.file
    imports_informative = _imports_informative(r1) and _imports_informative(r2)
    if imports_informative and f1.imphash and f1.imphash == f2.imphash:
        return "imphash"
    if

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def shannon_entropy(data: bytes) -> float:
    """Shannon entropy in bits per byte (0.0 .. 8.0)."""
    if not data:
        return 0.0
    counts = Counter(data)
    length = len(data)
    return -sum((n / length) * math.log2(n / length) for n in counts.values())


def entropy_label(value: float) -> str:
    """Human-readable bucket for a section entropy value."""
    if value >= HIGH_ENTROPY:
        return "packed/encrypted"
    if value >= 6.5:
        return "compressed/high"
    if value >= 4.5:
        return "code/data"
    if value > 0.5:
        return "low"
    return "empty/padding"

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def entropy_label(value: float) -> str:
    """Human-readable bucket for a section entropy value."""
    if value >= HIGH_ENTROPY:
        return "packed/encrypted"
    if value >= 6.5:
        return "compressed/high"
    if value >= 4.5:
        return "code/data"
    if value > 0.5:
        return "low"
    return "empty/padding"

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def extract_config(data: bytes, extra_texts: list[str] | None = None) -> list[ConfigField]:
    """Run every extractor over the image and any decoded strings."""
    corpus = [data.decode("latin-1", errors="replace")]
    if extra_texts:
        corpus.extend(extra_texts)

    seen: set[tuple[str, str, str]] = set()
    result: list[ConfigField] = []
    for extractor in REGISTRY:
        for field in extractor(corpus):
            key = (field.family, field.key, field.value)
            if key not in seen:
                seen.add(key)
                result.append(field)
    return result

# --------------------------------------------------------------------
# KAYNAK: github.com/IlkerUnver00/gokdogan-triage (puan 768.5)
def _data_sections(img: _Image) -> list[_Sec]:
    """Go's own DataStart rule first, then other writable initialized-data sections."""
    first = next((s for s in img.secs if s.va and s.chars & ~0x00F00000 == 0xC0000040), None)
    rest = [s for s in img.secs if s is not first and s.writable and s.chars & 0x40
            and not s.executable and s.name != ".rsrc"]
    return ([first] if first else []) + rest


def _decode_buildinfo(img: _Image, i: int, end: int, info: GoInfo) -> tuple[str, bytes] | None:
    data = img.data
    if i + 32 > end:
        return None
    hdr = data[i:i + 32]
    ptr, flags = hdr[14], hdr[15]
    # Flag 0x2 is the inline form; 0x1 (big-endian) never occurs in a PE.
    if ptr != img.ptr or flags not in (0, 2):
        return None
    if flags == 2:                        # Go 1.18+: varint-prefixed strings follow
        if any(hdr[16:32]):
            ret

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def type_shape(desc, index):
    return re.sub(r'L([^;]+);', lambda m: 'L@;' if m[1] in index.classes else m[0], desc)


def method_fingerprint(method, index):
    stack = []
    # Normalize literal encodings and fold adjacent numeric expressions in both
    # inputs; no target bytecode is executed or modified here.
    for i in method.insns:
        const = literal(i)
        n = arity(i.op)
        if n and not i.boundary and len(stack) >= n and all(x[0] == 'constant' for x in stack[-n:]):
            try:
                value = arithmetic(i.op, [Value(*x[1]) for x in stack[-n:]])
                stack[-n:] = [('constant', value.pair())]
                continue
            except (ValueError, OverflowError): pass
        if const is not None: token = ('constant', const)
        elif i.op in (178, 179, 180, 181, 182, 183, 184, 185):
            owner, name, desc = i.arg
            to

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def class_signature(c, idx, fp):
            methods = sorted(fp[(c.name, m.name, m.desc)] for m in c.methods)
            fields = sorted((a & 0x18, type_shape(d, idx)) for a, n, d, v in c.fields)
            return json.dumps([c.access & 0x6600, len(c.interfaces), fields, methods])
        ti, ri = defaultdict(list), defaultdict(list)
        for n, c in target.classes.items(): ti[class_signature(c, target, tf)].append(n)
        for n, c in reference.classes.items(): ri[class_signature(c, reference, fingerprints)].append(n)
        for signature, ts in ti.items():
            rs = ri.get(signature, [])
            if len(ts) == len(rs) == 1 and sum(len(m.insns) for m in target.classes[ts[0]].methods) >= 12:
                pair(ts[0], rs[0], ['Unique normalized class fingerprint: fields and all method bodies'], True)
        # Small interfaces/getter classes need a previously

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def decrypt(classes, found, pools):
    vm=Interpreter(classes,pools); plans={}; unresolved=[]; cache={}
    for entry,c in classes.items():
        edits=[]
        for m in c.methods:
            # A conservative block interpreter for call-site arguments. Local
            # values are propagated only within straight-line basic blocks.
            # Unsupported effects invalidate the stack AND locals.
            stack=[]; locals_={}
            for p,i in enumerate(m.insns):
                if i.boundary: stack=[]; locals_={}
                v=literal(i)
                if v is not None: stack.append((V(*v),p,p)); continue
                n=arity(i.op)
                if n:
                    try:
                        args=stack[-n:]
                        if len(args)!=n: raise Unresolved('Unknown arithmetic arguments')
                        value=arithmetic(i.op,[v[0] for v i

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def pe_bytes(bits=64):
    data = bytearray(0xa00)
    def put(offset, fmt, *values):
        struct.pack_into('<' + fmt, data, offset, *values)
    def at(rva):
        return rva - 0x1000 + 0x200
    data[:2] = b'MZ'
    put(60, 'I', 0x80)
    data[0x80:0x84] = b'PE\0\0'
    optional = 0xf0 if bits == 64 else 0xe0
    put(0x84, 'HHIIIHH', 0x8664 if bits == 64 else 0x14c, 1, 0, 0, 0, optional, 0x2022)
    base = 0x140000000 if bits == 64 else 0x400000
    opt = 0x98
    put(opt, 'H', 0x20b if bits == 64 else 0x10b)
    put(opt + 4, 'I', 0x800)
    put(opt + 16, 'II', 0x1000, 0x1000)
    if bits == 64:
        put(opt + 24, 'Q', base)
        put(opt + 108, 'I', 16)
        directories = opt + 112
    else:
        put(opt + 24, 'II', 0x1000, base)
        put(opt + 92, 'I', 16)
        directories = opt + 96
    put(opt + 32, 'II', 0x1000, 0x200)
    put(opt + 40, 'HHHHHH', 6, 0, 0, 0,

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def test_class_detection_uses_magic(self):
        path = self.root / 'not-a-class.bin'
        path.write_bytes(class_bytes())
        report = analyze(path)
        self.assertEqual(report['input']['type'], 'CLASS')
        self.assertEqual(report['metadata']['classes'], 1)
        self.assertEqual(report['plan'][0]['id'], 'constant')
        self.assertEqual(report['plan'][0]['candidates'], 1)
        self.assertEqual(report['findings'][0]['locations'][0]['method'], 'answer')

    def test_plan_never_calls_writer_or_changes_input(self):
        path = self.jar()
        before = path.read_bytes()
        with patch('deobf.writer.build', side_effect=AssertionError('Writer must not run')):
            report = analyze(path, 'plan')
        self.assertEqual(report['mode'], 'plan')
        self.assertIsNone(report['output'])
        self.assertEqual(path.read_bytes(), before)

# --------------------------------------------------------------------
# KAYNAK: github.com/CarlosMarchetti/Unveil (puan 749.5)
def test_truncated_pe_rejected(self):
        path = self.root / 'truncated.exe'
        for data in [pe_bytes()[:40], pe_bytes()[:150], pe_bytes()[:800]]:
            path.write_bytes(data)
            with self.assertRaises(ValueError):
                PeAnalyzer().analyze(AnalysisContext(InputArtifact.open(path)))

    def test_tls_unbacked_rva_is_diagnostic(self):
        data = bytearray(pe_bytes())
        struct.pack_into('<Q', data, 0x500 + 24, 0x140009000)
        path = self.root / 'tls.exe'
        path.write_bytes(data)
        report = PeAnalyzer().analyze(AnalysisContext(InputArtifact.open(path)))
        self.assertTrue(any(d['stage'] == 'tls' for d in report['diagnostics']))

    def test_entropy_known_values(self):
        self.assertEqual(entropy(b''), 0)
        self.assertEqual(entropy(b'aaaa'), 0)
        self.assertEqual(entropy(bytes(range(256))), 8)

    def t

