# ALGORİTMA KATALOĞU (GODMOD_LAB) — 43.2K repo, 727.3M satır canlı analizden üretildi

> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: unpackerlist.md KALAN havuzu (70.864 DEEP evreni − 27.015 öncece işlenen) · tema: unpacker/packer tespiti (VMP/Themida, OEP/IAT, PE meta, entropy, .NET, dex, pyc, asar, JS, wxapkg)


## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)

| teknik | vuruş | repo | repo % |
|---|---|---|---|
| crypto_alg | 1.2M | 21.2K | 48.9% |
| sig_scan | 387.7K | 12.0K | 27.7% |
| binary_ops | 252.2K | 7.8K | 18.1% |
| oep_trace | 68.1K | 7.5K | 17.4% |
| devirt_vm | 520.2K | 6.5K | 14.9% |
| py_unpack | 544.5K | 6.1K | 14.0% |
| pe_meta | 163.5K | 5.8K | 13.4% |
| wxapkg | 290.7K | 5.5K | 12.6% |
| js_deobf | 260.8K | 5.3K | 12.2% |
| firmware | 142.6K | 3.9K | 9.1% |
| classic_pk | 69.6K | 3.8K | 8.8% |
| iat_rebuild | 128.9K | 3.0K | 6.9% |
| asar_elec | 46.1K | 2.9K | 6.7% |
| entropy_an | 87.5K | 2.8K | 6.4% |
| mem_dump | 46.5K | 2.7K | 6.4% |
| emu_unpack | 47.0K | 2.4K | 5.7% |
| game_eng | 115.6K | 2.4K | 5.6% |
| jvm_deobf | 65.8K | 2.3K | 5.3% |
| android_dex | 175.1K | 2.3K | 5.3% |
| detour_hook | 27.4K | 2.0K | 4.5% |
| themida_sig | 28.7K | 1.5K | 3.6% |
| installer | 112.1K | 1.4K | 3.2% |
| anti_debug | 19.2K | 1.4K | 3.2% |
| net_obfus | 88.8K | 1.2K | 2.9% |
| vmp_sig | 9.9K | 1.0K | 2.4% |
| upx_sig | 14.0K | 797 | 1.8% |
| autoit_a3x | 2.8K | 567 | 1.3% |
| enigma_sig | 21.9K | 537 | 1.2% |

## 2. Bağımlılık sıralaması (kütüphane ekosistemi)

`esprima`, `vm2`, `css-tree`, `cssbeautify`, `uglify-es`, `escodegen`, `js-beautify`, `cheerio`, `dis`, `multiprocessing`, `difflib`, `mimetools`, `@types/node`, `marshal`, `setuptools`, `ast`, `authors`, `rfc822`, `getopt`, `errno`, `foo`, `eslint`, `basehttpserver`, `pil`, `typescript`


## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | 1llu50ry/typemorph | 1248.5 | 49.2K | sig_scan,entropy_an,autoit_a3x,crypto_alg,devirt_vm |
| 2 | sjkim1127/Reversecore_MCP | 1197.5 | 171.7K | sig_scan,entropy_an,crypto_alg,binary_ops,firmware |
| 3 | HiyokoSauna37/claudecode-re-toolkit | 1119.5 | 39.2K | crypto_alg,sig_scan,binary_ops,android_dex,entropy_an |
| 4 | Takopipipi/CTPAX | 1113.5 | 26.3K | crypto_alg,binary_ops,py_unpack,sig_scan,android_dex |
| 5 | Last-emo-boy/rikune | 1079.5 | 101.1K | crypto_alg,binary_ops,sig_scan,pe_meta,android_dex |
| 6 | mephisto-mert/OmniReverse-Studio | 1067.5 | 16.0K | binary_ops,sig_scan,android_dex,crypto_alg,pe_meta |
| 7 | xlfj5211/reverse-engineering-project | 1026.5 | 8.4K | android_dex,entropy_an,upx_sig,sig_scan,themida_sig |
| 8 | NetVar1337/SlopStation | 1005.0 | 148.9K | entropy_an,devirt_vm,emu_unpack,crypto_alg,sig_scan |
| 9 | BobbyCodes-dev/bobbypin | 1001.5 | 30.4K | asar_elec,crypto_alg,anti_debug,android_dex,emu_unpack |
| 10 | walkthestars/toothpick | 995.5 | 57.6K | crypto_alg,binary_ops,emu_unpack,pe_meta,game_eng |
| 11 | Henglie/OlderShellsCK | 986.5 | 17.1K | crypto_alg,classic_pk,mem_dump,devirt_vm,upx_sig |
| 12 | xiaobaga281/dsh-rea-restore | 984.0 | 40.9K | crypto_alg,sig_scan,entropy_an,android_dex,anti_debug |
| 13 | president-xd/revula | 975.5 | 34.0K | android_dex,binary_ops,entropy_an,sig_scan,crypto_alg |
| 14 | maya-thorne/dotnet-packer-forensics | 966.5 | 45.8K | binary_ops,pe_meta,entropy_an,crypto_alg,net_obfus |
| 15 | lingbol088-spec/local-binary-index | 957.5 | 6.1K | devirt_vm,crypto_alg,anti_debug,pe_meta,iat_rebuild |
| 16 | sanyin/plainseek | 954.0 | 19.6K | crypto_alg,binary_ops,upx_sig,emu_unpack,sig_scan |
| 17 | TommasoZini/pe-triage-unpacking | 953.0 | 12.6K | crypto_alg,sig_scan,binary_ops,entropy_an,upx_sig |
| 18 | Minglink/dsh-infinite-gen-5 | 946.5 | 85.4K | crypto_alg,binary_ops,devirt_vm,pe_meta,mem_dump |
| 19 | ip2867/ctf-re-tool | 941.5 | 61.3K | crypto_alg,asar_elec,android_dex,sig_scan,entropy_an |
| 20 | eobi/Nemesis_analyst | 941.0 | 14.0K | entropy_an,crypto_alg,pe_meta,autoit_a3x,anti_debug |
| 21 | vlaur-hrep/Nemesis_analyst | 941.0 | 14.0K | entropy_an,crypto_alg,pe_meta,autoit_a3x,anti_debug |
| 22 | sanxiadaba/dsh-re | 937.0 | 19.5K | binary_ops,android_dex,crypto_alg,pe_meta,emu_unpack |
| 23 | jcube3ai/raptor | 936.5 | 12.7K | crypto_alg,entropy_an,binary_ops,sig_scan,pe_meta |
| 24 | aniruddhaadak80/re | 918.5 | 75.4K | android_dex,sig_scan,firmware,crypto_alg,entropy_an |
| 25 | uloaeth/reverse-engineering-assistant | 914.5 | 21.1K | entropy_an,anti_debug,crypto_alg,binary_ops,sig_scan |

## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)


### PE_SWEEP

**`sync_detect`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
         
```

**`entropy`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```py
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
```

**`entropy_profile`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```py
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


# ── plotting ────
```

**`DumpersPanel`** — NetVar1337/SlopStation (puan 1005.0):

```js
function DumpersPanel() {
  const { busy, error, result, run, buildOffsets, diffOffsets, clear } = useDumpers();
  const [dumper, setDumper] = useState<Dumper>("source_dump");
  const [outDir, setOutDir] = useState("");
  const [module, setModule] = useState("eboot.bin");
  const [head, setHead] = useState("");
  const [datamaps, setDatamaps] = useState(true);
  const [gnames, setGnames] = useState("");
  const [gobjects, setGobjects] = useState("");
  const [metadata, setMetadata] = useState("");
  const [offsetsText, setOffsetsText] = useState("");
  const [manifestOut, setManifestOut] = useState("");
  const [oldPath, setOldPath] = useState("");
  const [newPath, setNewPath] = useState(""
```


### VMP_DEVIRT

**`sync_devirt`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
        
```

**`sync_devirt`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
               
```

**`devirtualize`** — NeuroSaki987/tvm-recover (puan 744.0):

```py
def devirtualize(img: PeImage, vm, root: int, handlers: int = 900,
                 steps: int = DEFAULT_STEPS, blocks: int = DEFAULT_BLOCKS,
                 path_sensitive: bool = True, proof_dispatch: bool = True,
                 entry_context=None) -> Function:
    """Devirtualise one function.

    Two recoveries, and the first is not optional: `derive_guest_cache` measures which host
    register carries which guest register by seeding the context with fresh symbols and watching
    where they land. Without it the census refuses every attribution and the listing is empty --
    which round 36 mistook for a property of the map rather than of the configuration.
    """
    probe = Recov
```

**`register_handler`** — AngelDark92/UE4_Location_Data_Processor (puan 639.5):

```py
def register_handler(handler):
    """
    Install application-specific BUFR image handler.

    :param handler: Handler object.
    """
    global _handler
    _handler = handler


# --------------------------------------------------------------------
# Image adapter


def _accept(prefix):
    return prefix[:4] == b"BUFR" or prefix[:4] == b"ZCZC"


class BufrStubImageFile(ImageFile.StubImageFile):

    format = "BUFR"
    format_description = "BUFR"

    def _open(self):

        offset = self.fp.tell()

        if not _accept(self.fp.read(4)):
            raise SyntaxError("Not a BUFR file")

        self.fp.seek(offset)

        # make something up
        self.mode = "F"
        self._si
```


### DUMP_IAT

**`sync_fixiat`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
                 
```

**`sync_dumpsubs`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
        sel
```

**`_run_smc_oep_case`** — Last-emo-boy/rikune (puan 1079.5):

```py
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
    stub = bytearr
```

**`dumpFileName`** — NetVar1337/SlopStation (puan 1005.0):

```js
function dumpFileName(name: string, base: number, ps4: boolean): string {
  if (ps4) return name.toLowerCase().endsWith(".elf") ? name : `${name}.elf`;
  return `${name}_${hex(base, 12)}.dump.${name.toLowerCase().endsWith(".dll") ? "dll" : "exe"}`;
}

export default function ModulesPanel() {
  const t = useT();
  const target = useEngine((s) => s.target);
  const setRail = useUi((s) => s.setRail);
  const ps4 = useEngine((s) => s.backend.ps4);
  // The engine store refreshes this list on every target.changed
  const modules = useTargets((s) => s.modules);
  const refreshModules = useTargets((s) => s.refreshModules);
  const refreshLoaded = useDisasm((s) => s.refreshLoaded);
  const [filter, 
```


### NET_EMUL

**`saveDex`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```js
function saveDex(dexBytes, label) {
        dexCount++;
        var fname = "/sdcard/dumped_dex_" + dexCount + "_" + label + ".dex";
        try {
            var FileOutputStream = Java.use("java.io.FileOutputStream");
            var fos = FileOutputStream.$new(fname);
            fos.write(dexBytes);
            fos.close();
            console.log("[DEX-DUMP] Saved " + dexBytes.length + " bytes → " + fname);
        } catch(e) {
            console.log("[DEX-DUMP] Save failed: " + e);
        }
    }

    // Hook InMemoryDexClassLoader (Android 8+, used by modern packers)
    try {
        var InMemoryDexClassLoader = Java.use("dalvik.system.InMemoryDexClassLoader");
        InMemoryDexC
```

**`has_frida`** — Last-emo-boy/rikune (puan 1079.5):

```py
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


# ------------
```

**`require_frida`** — Last-emo-boy/rikune (puan 1079.5):

```py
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


def n
```

**`EmulatorPanel`** — NetVar1337/SlopStation (puan 1005.0):

```js
function EmulatorPanel() {
  const {
    run,
    session,
    slice,
    busy,
    error,
    emulate,
    backSlice,
    sessionCreate,
    sessionStep,
    sessionDestroy,
    snapshot,
    restore,
  } = useEmulator();
  const [source, setSource] = useState<"hex" | "file_addr" | "target_addr">("hex");
  const [hexText, setHexText] = useState("");
  const [fileAddr, setFileAddr] = useState("");
  const [targetAddr, setTargetAddr] = useState("");
  const [arch, setArch] = useState("x64");
  const [until, setUntil] = useState("");
  const [count, setCount] = useState("1000");
  const [timeoutMs, setTimeoutMs] = useState("5000");
  const [trace, setTrace] = useState(true);
  const [traceMax,
```


### PY_JS

**`sync_decompile`** — 1llu50ry/typemorph (puan 1248.5):

```py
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
                if va
```

**`decompile_resource`** — BobbyCodes-dev/bobbypin (puan 1001.5):

```py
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
    """``<containe
```

**`emit_13_decompilation`** — Sandler73/RE-Toolkit (puan 903.0):

```py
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
        i
```

**`disassemble_python_code`** — AneeshVish/reverse-engineering-platform (puan 802.0):

```py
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
                py_files.append(os.p
```


### CRYPTO_COMP

**`decrypt_and_decompress`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```py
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
    decompress_elapsed = time.time() - decomp
```

**`decrypt_and_decompress`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```py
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
    decompress_elapsed = time.time() - decomp
```

**`_run_xor_decrypt_case`** — Last-emo-boy/rikune (puan 1079.5):

```py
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
    return C
```

**`try_decrypt`** — AneeshVish/reverse-engineering-platform (puan 802.0):

```py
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
 
```


### DIGER

**`extract_summary`** — HiyokoSauna37/claudecode-re-toolkit (puan 1119.5):

```py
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
        
```

**`_run_trace_and_patch_case`** — Last-emo-boy/rikune (puan 1079.5):

```py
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
```

**`_run_pattern_xref_carve_case`** — Last-emo-boy/rikune (puan 1079.5):

```py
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

    # Build a blob
```

**`AccessTracer`** — NetVar1337/SlopStation (puan 1005.0):

```js
function AccessTracer() {
  const t = useT();
  const { sessions, selected, status, error, busy, list, start, poll, stop, select } = useAccess();
  const [addrText, setAddrText] = useState("");
  const [kind, setKind] = useState<AccessKind>("write");
  const [len, setLen] = useState<number>(4);
  const [badAddr, setBadAddr] = useState(false);

  useEffect(() => {
    void list();
  }, [list]);

  const running = status?.running ?? sessions.some((s) => s.id === selected && s.running);
  useEffect(() => {
    if (selected === null || !running) return;
    const id = setInterval(() => void poll(), kPollMs);
    return () => clearInterval(id);
  }, [selected, running, poll]);

  const session = 
```
