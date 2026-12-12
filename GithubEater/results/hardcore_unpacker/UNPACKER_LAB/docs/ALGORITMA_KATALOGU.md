# ALGORİTMA KATALOĞU (UNPACKER_LAB) — 29.8K repo, 608.1M satır canlı analizden üretildi

> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: CAPTCHA_COZ koleksiyonu · tema: unpacker (UPX, hook, IAT, opcode)


## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)

| teknik | vuruş | repo | repo % |
|---|---|---|---|
| section_dumper | 771.9K | 16.6K | 55.5% |
| iat_rebuild | 332.9K | 13.1K | 44.0% |
| python_bin | 84.0K | 7.1K | 23.6% |
| patch_bytes | 140.4K | 5.3K | 17.7% |
| opcode_table | 61.3K | 3.5K | 11.9% |
| unp_generic | 53.9K | 3.0K | 10.1% |
| disasm | 25.1K | 3.0K | 10.0% |
| attach_ptr | 10.1K | 1.8K | 6.1% |
| vm_emulate | 20.2K | 1.8K | 6.0% |
| pe_parse | 13.8K | 1.2K | 4.1% |
| gui_tool | 49.0K | 1.1K | 3.8% |
| loader_manual | 8.1K | 1.0K | 3.5% |
| polymorphic | 8.7K | 870 | 2.9% |
| emu_cpu | 5.2K | 577 | 1.9% |
| mem_scan | 1.7K | 419 | 1.4% |
| packer_detect | 2.7K | 411 | 1.4% |
| packer_upx | 15.2K | 404 | 1.4% |
| i32_stubs | 3.5K | 324 | 1.1% |
| anti_dump | 2.2K | 317 | 1.1% |
| hook_inline | 3.1K | 249 | 0.8% |
| vm_detect | 2.2K | 201 | 0.7% |
| hook_lib | 202 | 32 | 0.1% |
| dbg_engine | 67 | 16 | 0.1% |

## 2. Bağımlılık sıralaması (kütüphane ekosistemi)

`@types/node`, `typescript`, `@vitejs`, `@types/react`, `numpy`, `@types/react-dom`, `react`, `vite`, `eslint`, `react-dom`, `dotenv`, `axios`, `fastapi`, `requests`, `@vitejs/plugin-react`, `pil`, `@vitejs/plugin-vue`, `pydantic`, `vue`, `httpx`, `pytest`, `autoprefixer`, `tailwindcss`, `dev`, `pandas`


## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | mucheng2007/catarmprotect | 662.5 | 30.3K | opcode_table,patch_bytes,loader_manual,python_bin,iat_rebuild |
| 2 | tianqing108/crft | 621.0 | 84.6K | i32_stubs,patch_bytes,iat_rebuild,emu_cpu,unp_generic |
| 3 | enkianssus/awoomusicbot | 616.5 | 64.3K | hook_inline,i32_stubs,iat_rebuild,section_dumper,pe_parse |
| 4 | j-10cc/mipswin_loongson2f | 578.0 | 35.4K | python_bin,patch_bytes,unp_generic,vm_emulate,iat_rebuild |
| 5 | ljm-233/xbgtasix | 573.5 | 56.2K | patch_bytes,i32_stubs,python_bin,unp_generic,iat_rebuild |
| 6 | 10086-chinesemove/wt-offline | 569.5 | 51.1K | opcode_table,patch_bytes,iat_rebuild,section_dumper,disasm |
| 7 | qq1254870524/mumu-clipboard-isolation | 562.5 | 106.2K | disasm,iat_rebuild,loader_manual,section_dumper,unp_generic |
| 8 | chaos-module/chaos-module-core | 553.5 | 51.7K | python_bin,unp_generic,patch_bytes,vm_emulate,section_dumper |
| 9 | narmi924/nilufar_restaurant_system | 550.5 | 79.1K | packer_upx,python_bin,unp_generic,gui_tool,patch_bytes |
| 10 | imperva-hiteshkmurali/oeluek76 | 527.0 | 1.2M | opcode_table,vm_emulate,vm_detect,attach_ptr,patch_bytes |
| 11 | galtransl/galtransl-galgamereverse-skill | 516.0 | 74.7K | python_bin,unp_generic,opcode_table,patch_bytes,section_dumper |
| 12 | alcurt/yuanzhitrainer | 514.0 | 27.4K | opcode_table,i32_stubs,hook_inline,python_bin,unp_generic |
| 13 | boonxiong2/deshab-os-forked1 | 510.5 | 87.5K | iat_rebuild,vm_emulate,opcode_table,patch_bytes,loader_manual |
| 14 | actions-marketplace-validations/gangmu-sbom_gangmu | 501.5 | 52.6K | python_bin,disasm,unp_generic,section_dumper,patch_bytes |
| 15 | 5ec1cff/myinjector | 489.0 | 41.6K | section_dumper,iat_rebuild,opcode_table,loader_manual,python_bin |
| 16 | jojojoinme/pci-mmio-notes | 489.0 | 94.4K | vm_emulate,loader_manual,iat_rebuild,python_bin,disasm |
| 17 | www15o/tw-shogun2-battle-observer | 475.5 | 12.5K | python_bin,i32_stubs,unp_generic,patch_bytes,iat_rebuild |
| 18 | huanyuejue/cloudredirect | 474.5 | 72.0K | hook_inline,patch_bytes,python_bin,section_dumper,iat_rebuild |
| 19 | dastuer/realme-gt-integrity | 460.5 | 137.1K | patch_bytes,hook_lib,loader_manual,hook_inline,attach_ptr |
| 20 | yhalo-wyh/newcyber | 460.5 | 67.0K | section_dumper,python_bin,iat_rebuild,opcode_table,disasm |
| 21 | betesla/pal4_script | 453.5 | 21.9K | opcode_table,section_dumper,patch_bytes,emu_cpu,disasm |
| 22 | yaonikaixin999999/bloodborne_pc_windows | 451.0 | 191.9K | opcode_table,unp_generic,iat_rebuild,patch_bytes,python_bin |
| 23 | starryskymouse1/momentumblur | 447.0 | 45.7K | opcode_table,iat_rebuild,patch_bytes,i32_stubs,hook_inline |
| 24 | naominet/nyadecrypt | 446.0 | 6.1K | unp_generic,iat_rebuild,patch_bytes,section_dumper,python_bin |
| 25 | tangchushan/q_asys | 442.0 | 207.3K | patch_bytes,unp_generic,python_bin,opcode_table,iat_rebuild |

## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)


### HOOK

**`dispatchBiliRoomConnectionEvent`** — enkianssus/awoomusicbot (puan 616.5):

```js
function dispatchBiliRoomConnectionEvent(
  event: BiliRoomConnectionEvent
): void {
  const previousSession = biliRoomState.session;
  const previousRoom = biliRoomState.realRoomId || biliRoomState.requestedRoomId;
  const previousStatus = biliRoomState.status;
  biliRoomState = reduceBiliRoomConnectionState(biliRoomState, event);
  const room = biliRoomState.realRoomId || biliRoomState.requestedRoomId;
  if (previousSession !== biliRoomState.session || previousRoom !== room
      || (previousStatus === 'connected' && biliRoomState.status !== 'connected')) {
    danmakuReceptionTracker.resetSession(biliRoomState.session, room);
  }
}

function getBiliRoomConnectionInfo() {
  return {
    re
```

**`hook`** — chaos-module/chaos-module-core (puan 553.5):

```py
    def hook(cpu,address,size,data):
        if address==entry:
            args=tuple(cpu.reg_read(r) for r in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))
            gap=struct.unpack('<i',cpu.mem_read(cpu.reg_read(UC_ARM_REG_SP),4))[0]
            aligned.append((*args,gap))
        elif address not in stubs:return
        cpu.reg_write(UC_ARM_REG_R0,0);cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
    for address in stubs+[entry]:m.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    m.reg_write(UC_ARM_REG_SP,0x201ff000);m.reg_write(UC_ARM_REG_R7,0x201ff008)
    m.reg_write(UC_ARM_REG_R4,slots);m.reg_write(UC_ARM_REG_R8,0x20080000)
    m.reg_write(UC_ARM_RE
```

**`hook`** — chaos-module/chaos-module-core (puan 553.5):

```py
    def hook(cpu,address,size,data):
        if address==stop:cpu.emu_stop();return
        if address in stubs or address==0x20008000:
            calls.append((address,cpu.reg_read(UC_ARM_REG_R0),cpu.reg_read(UC_ARM_REG_R1)))
            cpu.reg_write(UC_ARM_REG_R0,status if address==0x20008000 else stubs[address]);cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
    m.hook_add(UC_HOOK_CODE,hook)
    # N67 prologue recovered by the dispatcher entry before its file+16 lookup.
    entry=0xc0c80bc if n67 else 0xc1ae8c8
    for status in (0,(-5)&0xffffffff):
        calls.clear();m.reg_write(UC_ARM_REG_SP,0x201ff000);m.reg_write(UC_ARM_REG_LR,stop|1)
        for reg,value in zip((UC_AR
```

**`hook`** — chaos-module/chaos-module-core (puan 553.5):

```py
    def hook(self,uc,address,size,data):
        name=self.functions.get(address);a,b,*_=self.args()
        if name=='image_cache_drop':
            assert not any(node.get('native_image',(None,))[0]==a for node in self.nodes.values())
            self.invalidated.add(a);return self.ret(0)
        if name=='nuttx_unlink' and self.string(a) in self.unlink_failures:return self.ret(-5)
        if name=='nuttx_read':
            path,_=self.handles[a]
            if path.startswith('@directory'):
                body=bytearray(self.files[path])
                for offset in range(0,len(body),98):
                    filename=bytes(body[offset+1:offset+98]).split(b'\0',1)[0].decode()
           
```


### IAT_OEP

**`normalizeFoliaToken`** — enkianssus/awoomusicbot (puan 616.5):

```js
function normalizeFoliaToken(value: unknown): string {
  if (typeof value === 'string') return value;
  return typeof value === 'number' && Number.isFinite(value) ? String(value) : '';
}

function oneOf<T extends string>(value: unknown, allowed: readonly T[], fallback: T): T {
  return typeof value === 'string' && (allowed as readonly string[]).includes(value)
    ? value as T
    : fallback;
}

/**
 * Coerces a saved or posted sysConfig. The result is a new object; `raw` is
 * not modified. Use it both when loading the file and after merging a POST
 * /api/config body, so the two paths cannot drift apart again.
 */
export function normalizeSysConfig(
  raw: unknown,
  options: NormalizeSysC
```

**`relocs`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
    def relocs(self):
        for s in self.sections:
            if s[1] != 9 or not (self.sections[s[7]][2] & 2):
                continue
            data = self.content(s)
            yield [(off, info & 255, info >> 8) for off, info in struct.iter_unpack('<II', data)]

def relocation_blocks(entries):
    pages = {}
    for rva, kind, extra in entries:
        page = rva & ~4095
        slots = pages.setdefault(page, [])
        slots.append((kind << 12) | (rva & 4095))
        if extra is not None:
            slots.append(extra & 65535)
    result = b''
    for page, slots in sorted(pages.items()):
        if len(slots) % 2:
            slots.append(0)
        result += struct.pack('<I
```

**`relocation_blocks`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
def relocation_blocks(entries):
    pages = {}
    for rva, kind, extra in entries:
        page = rva & ~4095
        slots = pages.setdefault(page, [])
        slots.append((kind << 12) | (rva & 4095))
        if extra is not None:
            slots.append(extra & 65535)
    result = b''
    for page, slots in sorted(pages.items()):
        if len(slots) % 2:
            slots.append(0)
        result += struct.pack('<II' + 'H' * len(slots), page, 8 + len(slots) * 2, *slots)
    return result

def rebase(blob, entries, delta):
    b = bytearray(blob)
    for rva, kind, extra in entries:
        if kind == 3:
            struct.pack_into('<I', b, rva, (struct.unpack_from('<I', b, rva)[0] + 
```

**`relocations`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
    def relocations(self):
        rva, size = self.directory(5)
        cursor = 0
        while cursor < size:
            page, length = self.read("<II", rva + cursor)
            if length < 8 or length % 2 or cursor + length > size:
                raise ValueError("invalid base relocation block")
            entry = 8
            while entry < length:
                value, = self.read("<H", rva + cursor + entry)
                kind = value >> 12
                yield kind, page + (value & 0xFFF)
                # HIGHADJ uses a second slot for its signed adjustment.
                entry += 4 if kind == 4 else 2
            if entry != length:
                raise ValueError("trunca
```


### DISASM_EMU

**`disasm`** — hhhbwc/pico4-paper-etfr (puan 363.0):

```py
    def disasm(addr,n,label):
        print(f"===== {label} @0x{addr:x} =====")
        off=addr-base; code=data[off:off+n*4] if 0<=off<len(data) else b''
        for ins in md.disasm(code,addr):
            print(f"  0x{ins.address:08x}: {ins.mnemonic:8s} {ins.op_str}")
    disasm(0x3ab74, 50, "AlgorithmManager::getInstance")
    disasm(0x3ac8c, 75, "AlgorithmManager::getAlgType")
print("done")
```

**`disasm`** — hhhbwc/pico4-paper-etfr (puan 363.0):

```py
    def disasm(addr, n, label):
        print(f"\n===== {label} @0x{addr:x} =====")
        off=addr-base; code=data[off:off+n*4] if 0<=off<len(data) else b''
        for ins in md.disasm(code,addr):
            print(f"  0x{ins.address:08x}: {ins.mnemonic:8s} {ins.op_str}")

    # CameraManager::addImageListener (image entry) 0x3492c sz264
    disasm(0x3492c, 66, "CameraManager::addImageListener")
    # CameraManager::openCamera 0x34b18 sz1624
    disasm(0x34b18, 80, "CameraManager::openCamera (top)")
    # TrackingService::onFrameAvailable 0x2efc8 sz200
    disasm(0x2efc8, 50, "TrackingService::onFrameAvailable")
print("done")
```

**`disasm`** — hhhbwc/pico4-paper-etfr (puan 363.0):

```py
    def disasm(addr, n, label):
        print(f"\n===== {label} @0x{addr:x} =====")
        off=addr-base; code=data[off:off+n*4] if 0<=off<len(data) else b''
        for ins in md.disasm(code,addr):
            print(f"  0x{ins.address:08x}: {ins.mnemonic:8s} {ins.op_str}")

    disasm(0x31aa0, 60, "CameraManager::initPhoenixDefaultCamList (1020)")
    disasm(0x316a4, 90, "CameraManager::initTobiiDefaultCamList (1020)")
print("done")
```

**`disasm`** — hhhbwc/pico4-paper-etfr (puan 363.0):

```py
    def disasm(addr, n, label):
        print(f"\n===== {label} @0x{addr:x} =====")
        off=addr-base; code=data[off:off+n*4] if 0<=off<len(data) else b''
        for ins in md.disasm(code,addr):
            print(f"  0x{ins.address:08x}: {ins.mnemonic:8s} {ins.op_str}")

    # GetEyeTrackingData family
    for a,n in sorted(addrs.items()):
        if n.endswith('GetEyeTrackingData') and 'TrackingClient' in n:
            print(f"\n### {n} @ 0x{a:x}")
            disasm(a, 90, n)
print("done")
```


### UNPACKER

**`lzss_decompress`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
def lzss_decompress(src: bytes, raw_size: int) -> bytes:
    out = bytearray()
    si = 0
    sn = len(src)
    while len(out) < raw_size:
        if si >= sn:
            raise ValueError("Truncated LZSS stream (flag)")
        fl = src[si]
        si += 1
        for bit in range(8):
            if len(out) >= raw_size:
                break
            if (fl & (1 << bit)) == 0:
                if si >= sn:
                    raise ValueError("Truncated LZSS stream (literal)")
                out.append(src[si])
                si += 1
            else:
                if si + 1 >= sn:
                    raise ValueError("Truncated LZSS stream (match)")
                b0 = src[si]
    
```

**`unpack`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
    def unpack(self, fmt, offset):
        if offset < 0 or offset + struct.calcsize(fmt) > len(self.data):
            raise ValueError(f"file offset {offset:#x} outside image")
        return struct.unpack_from(fmt, self.data, offset)

    def directory(self, index):
        return self.directories[index] if index < len(self.directories) else (0, 0)

    def offset(self, rva, size):
        if 0 <= rva and rva + size <= min(self.headers_size, len(self.data)):
            return rva
        for section in self.sections:
            displacement = rva - section.rva
            if 0 <= displacement and displacement + size <= section.raw_size:
                offset = section.raw_offset + disp
```

**`unpack`** — galtransl/galtransl-galgamereverse-skill (puan 516.0):

```py
def unpack(data: bytes) -> tuple[list[tuple[str, int, bytes]], bytes]:
    pos, entries = 0, []
    while pos < len(data):
        if len(data) - pos < 4:
            raise ValueError("truncated size")
        size = struct.unpack_from("<I", data, pos)[0]
        if size == 0:
            return entries, data[pos:]
        if len(data) - pos < 10:
            raise ValueError("truncated record")
        counter, n = struct.unpack_from("<IH", data, pos + 4)
        if not 1 <= n <= 256 or pos + 10 + n + size > len(data):
            raise ValueError("invalid name/payload length")
        name = data[pos + 10:pos + 10 + n].decode("utf-8")
        pos += 10 + n
        entries.append((name, cou
```

**`unpack`** — galtransl/galtransl-galgamereverse-skill (puan 516.0):

```py
def unpack(data):
    """Inflate an AI2 file; the declared sizes must match exactly."""
    if not isinstance(data, bytes) or len(data) < HEADER_SIZE + 2:
        raise ValueError("AI2 too small")
    if data[:4] != MAGIC:
        raise ValueError("not an AI2 container")
    raw_size, stored_size = (int.from_bytes(data[8:12], "little"),
                             int.from_bytes(data[12:16], "little"))
    if not 0 < raw_size <= MAX_RAW:
        raise ValueError("AI2 uncompressed size out of range")
    if stored_size and stored_size != len(data) - HEADER_SIZE:
        raise ValueError("AI2 stored size disagrees with the file length")
    stream = zlib.decompressobj()
    raw = stream.decom
```


### SCAN

**`_scan_text`** — actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5):

```py
def _scan_text(data: bytes, rel: str, runtimes: Dict[str, RuntimeHit],
               embedded: List[EmbeddedModel], compiled=None) -> None:
    offsets: Optional[List[int]] = None
    for rt, regexes in (BUILTIN_RULES.compiled if compiled is None else compiled):
        for regex in regexes:
            for m in regex.finditer(data):
                if offsets is None:
                    offsets = [x.start() for x in re.finditer(b"\n", data)]
                hit = runtimes.setdefault(rt.key, RuntimeHit(rt))
                hit.count += 1
                if len(hit.occurrences) < MAX_OCCURRENCES:
                    hit.occurrences.append(Occurrence(
                        rel, _line_of(of
```

**`scan_aibom`** — actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5):

```py
def scan_aibom(root: Path, include_tests: bool = False,
               declarations: Optional[Declarations] = None,
               rules: Optional[AibomRules] = None) -> AibomResult:
    root = Path(root).resolve()
    rules = rules or BUILTIN_RULES
    models: List[ModelFile] = []
    embedded: List[EmbeddedModel] = []
    runtimes: Dict[str, RuntimeHit] = {}
    scanned = 0
    for here, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS and d.lower() not in DOC_DIRS)
        rel_parts = Path(here).relative_to(root).parts
        if not include_tests and any(p.lower() in FIXTURE_DIRS for p in rel_parts):
            continue
        for name in sor
```

**`_scan`** — jojojoinme/pci-mmio-notes (puan 489.0):

```py
def _scan(args: argparse.Namespace) -> int:
    inventory = scan_linux_sysfs(
        sysfs_root=Path(args.sysfs_root),
        proc_cmdline=Path(args.proc_cmdline),
        interrupt_remapping=args.interrupt_remapping,
        selected_bdfs=args.device,
    )
    _write_json(inventory.to_dict(), args.output)
    return 0


def _allocate(args: argparse.Namespace) -> int:
    inventory = _load_inventory(args.inventory)
    requested = [bdf.lower() for bdf in args.device]
    missing = [bdf for bdf in requested if bdf not in inventory.devices]
    if missing:
        raise ValueError(f"devices absent from inventory: {', '.join(missing)}")
    bars = tuple(bar for bdf in requested for bar in in
```

**`_scan_device`** — jojojoinme/pci-mmio-notes (puan 489.0):

```py
def _scan_device(
    device_path: Path,
    *,
    acs_override_active: bool,
    unsafe_noiommu_mode_enabled: bool,
    vfio_root: Path,
) -> DeviceInventory:
    bdf = device_path.name.lower()
    config = _read_config(device_path / "config")
    header_type = (
        config[PCI_HEADER_TYPE] & 0x7F if len(config) > PCI_HEADER_TYPE else 0x7F
    )
    role = _function_role(device_path, header_type)
    group = _iommu_group(device_path)
    dma_isolation_mode, dma_isolation_source = _dma_isolation(
        device_path,
        group,
        vfio_root=vfio_root,
        unsafe_noiommu_mode_enabled=unsafe_noiommu_mode_enabled,
    )
    native_isolation = _read_optional_bool(device_path / 
```


### DEBUG

**`shouldAttachInternalToken`** — enkianssus/awoomusicbot (puan 616.5):

```js
function shouldAttachInternalToken({
  isInternalApiUrl,
  webContentsId,
  trustedWebContentsIds,
  frame,
  isAppRendererUrl
}: TokenAttachmentInput): boolean {
  if (!isInternalApiUrl) return false;
  if (webContentsId === undefined || !trustedWebContentsIds.includes(webContentsId)) {
    return false;
  }
  // Electron reports no frame for a request that outlives it, such as the
  // keepalive settings flush sent while a trusted window closes.
  if (!frame) return true;
  // Sub-frames (the Mod preview and its sandboxed content) never get the token.
  return frame.isMainFrame && isAppRendererUrl(frame.url);
}

/** Constant-time comparison of the token header with the expected token. */
e
```

**`confirm_attached`** — jojojoinme/pci-mmio-notes (puan 489.0):

```py
    def confirm_attached(
        self, transaction_id: str, expected_revision: int
    ) -> EnvelopeRecord:
        transaction = self._identifier("transaction_id", transaction_id)
        expected = self._expected_revision(expected_revision)
        hint = self.get(transaction)
        if (
            hint.state is EnvelopeState.RECOVERY_REQUIRED
            and hint.recovery_origin_state is not EnvelopeState.COMMIT_INTENT_DURABLE
        ):
            raise EnvelopeStoreError(
                EnvelopeReason.INVALID_STATE_TRANSITION,
                "only COMMIT_INTENT recovery can confirm ATTACHED",
            )
        if hint.state not in {
            EnvelopeState.COMMIT_INTENT_DUR
```

**`load_trace_events`** — betesla/pal4_script (puan 453.5):

```py
def load_trace_events(csb_path: Path, function_name: str, max_steps: int) -> dict[int, dict[str, Any]]:
    payload = run_runtime_json("run", str(csb_path), "--function-name", function_name, "--max-steps", str(max_steps))
    events: dict[int, dict[str, Any]] = {}
    for event in payload.get("events", []):
        events[int(event["offset"])] = event
    return events


def normalize_runtime_string_entry(text: str) -> str:
    if not text.startswith("hex:"):
        return text
    hex_text = text[4:].strip()
    if not hex_text:
        return text
    try:
        blob = bytes(int(part, 16) for part in hex_text.split())
    except ValueError:
        return text
    decoded = blob.decode(
```

**`format_trace_snapshot`** — betesla/pal4_script (puan 453.5):

```py
def format_trace_snapshot(event: dict[str, Any] | None) -> str:
    snapshot = event_stack_snapshot(event)
    if not snapshot:
        return "Array.Empty<string>()"
    values = ", ".join(csharp_string(item) for item in snapshot)
    return f"new[] {{ {values} }}"


def extract_string_evidence(event: dict[str, Any] | None) -> list[str]:
    if not event:
        return []

    is_string_builder = int(event.get("api_id", 0)) == -19 or str(event.get("api_name", "")) == "StringBuffer_CreateWithCString"
    if is_string_builder:
        snapshot_strings: list[str] = []
        for item in event_stack_snapshot(event):
            if item.startswith("str:"):
                snapshot_strings.appe
```


### DIGER

**`resolveEnvInternalPort`** — enkianssus/awoomusicbot (puan 616.5):

```js
function resolveEnvInternalPort(options: SysConfigOptions): number {
  return normalizeLocalApiPort(options.envInternalPort, DEFAULT_INTERNAL_API_PORT);
}

export function createDefaultCooldowns(): Cooldowns {
  return { Normal: 0, Captain: 0, Admiral: 0, Governor: 0 };
}

/**
 * The permission the danmaku command check applies when none is saved:
 * managers may always act, and only the queue-forcing commands are limited
 * to managers and super users.
 */
export function createDefaultPermission(key: string): PermissionConfig {
  return {
    AllowManager: true,
    MinGuardType: key === 'ForceControlPermission' ? -1 : 0,
    MinMedalLevel: 0
  };
}

export function createDefaultSysConfig(o
```

**`resolveInside`** — enkianssus/awoomusicbot (puan 616.5):

```js
function resolveInside(parent: string, target: string): string {
  const parentPath = `${path.resolve(parent)}${path.sep}`;
  const targetPath = path.resolve(target);
  if (!targetPath.startsWith(parentPath)) {
    throw new Error(`拒绝删除连接器目录外路径：${targetPath}`);
  }
  return targetPath;
}

function delay(milliseconds: number): Promise<void> {
  return new Promise(resolve => setTimeout(resolve, milliseconds));
}

function isPathInside(parent: string, target: string): boolean {
  const normalize = (value: string) => process.platform === 'win32'
    ? value.toLowerCase()
    : value;
  const parentPath = normalize(`${path.resolve(parent)}${path.sep}`);
  return normalize(path.resolve(target)).st
```

**`resolveDevUserDataDir`** — enkianssus/awoomusicbot (puan 616.5):

```js
function resolveDevUserDataDir(
  env: Readonly<Record<string, string | undefined>>,
  allowMultipleInstances: boolean
): string | null {
  const requestedPath = env['AWOO_DEV_USER_DATA_DIR']?.trim();
  if (!requestedPath) return null;

  if (!allowMultipleInstances) {
    throw new Error(
      'AWOO_DEV_USER_DATA_DIR requires development or multiple-instance mode.'
    );
  }

  // On Windows, \folder and /folder are rooted on the current drive, but
  // are not fully qualified paths suitable for an explicit isolation target.
  const root = path.parse(requestedPath).root;
  const driveRelativeRoot = path.sep === '\\' && (root === '\\' || root === '/');
  if (requestedPath.includes('\0') ||
```

**`imports`** — j-10cc/mipswin_loongson2f (puan 578.0):

```py
    def imports(self):
        rva, size = self.directory(1)
        result = {}
        for offset in range(0, size - 19, 20):
            lookup, stamp, chain, name, iat = self.read("<IIIII", rva + offset)
            if not (lookup or stamp or chain or name or iat):
                return result
            name = self.string(name)
            symbols = []
            table = lookup or iat
            for index in range(len(self.data) // 4):
                value, = self.read("<I", table + index * 4)
                if value == 0:
                    break
                if value & 0x80000000:
                    symbols.append(value & 0xFFFF)
                else:
                    sy
```
