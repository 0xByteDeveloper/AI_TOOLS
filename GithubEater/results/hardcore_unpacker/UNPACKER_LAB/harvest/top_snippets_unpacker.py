# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek unpacker kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
        result += struct.pack('<II' + 'H' * len(slots), page, 8 + len(slots) * 2, *slots)
    return result

def rebase(blob, entries, delta):
    b = bytearray(blob)
    for rva, kind, extra in entries:
        if kind == 3:

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
            struct.pack_into('<I', b, rva, (struct.unpack_from('<I', b, rva)[0] + delta) & 0xffffffff)
        elif kind == 5:
            w = struct.unpack_from('<I', b, rva)[0]
            struct.pack_into('<I', b, rva, (w & 0xfc000000) | (((w & 0x3ffffff) + (delta >> 2)) & 0x3ff

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
                b1 = src[si + 1]
                si += 2
                dist = (((b0 >> 4) << 8) | b1) + 1
                mlen = (b0 & 0x0F) + 3
                if dist > len(out):
                    r

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
                offset = section.raw_offset + displacement
                if offset + size <= len(self.data):
                    return offset
        raise ValueError(f"RVA {rva:#x} outside raw image data")

    def read(self, fmt, rva):
        r

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
                    symbols.append(self.string(value + 2))
            else:
                raise ValueError(f"unterminated import lookup table for {name}")
            result[name] = symbols
        if size:

# --------------------------------------------------------------------
# KAYNAK: github.com/j-10cc/mipswin_loongson2f (puan 578.0)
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
                raise ValueError("truncated HIGHADJ pair")
            cursor += length

    def file_version(self):
        resource, size = self.directory(2)
        if not size:
            return None
        start = self.offset(resourc

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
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
    m.reg_write(UC_ARM_REG_R6,5)
    start,end=(0xc2cfdae,0xc2cfefe) if n67 else (0xc54d2d4,0xc54d4b0)
    m.emu_start(start|1,end,count=10000);assert m.reg_read(UC_ARM_REG_PC)==end
    align,group_gap,value_gap=(13,15,5) if

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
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
        for reg,value in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2),(fd,0x1902,buffer)):m.reg_write(reg,value)
        m.emu_start(entry|1,stop,count=10000)
        assert m.reg_read(UC_ARM_REG_PC)==stop
        driver=[c for c in

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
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
                    if '/data/photos/'+filename in self.symlinks:body[offset]=10
                self.files[path]=bytes(body)
        if name=='lv_img_set_src' and self.cpu.mem_read(b,1)[0]==5:
            heade

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
def hook(cpu,address,size,data):
            if address==stop:cpu.emu_stop();return
            if address in lower:
                args=tuple(cpu.reg_read(r) for r in [UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3])
                calls.append((address,args));cpu.reg_write(UC_ARM_REG_R0,lower[address](*args));cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
        m.hook_add(UC_HOOK_CODE,hook)
        def call(address,*args):
            m.reg_write(UC_ARM_REG_SP,0x2001f000);m.reg_write(UC_ARM_REG_LR,stop|1)
            for register,value in zip([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3],args):m.reg_write(register,value)
            m.emu_start(address,stop,count=100000)
            assert m.reg_read(UC_ARM_REG_PC)==stop
            return m.reg_read(UC_ARM_REG_R0)
        assert call(getter,obj)==current
        assert call(get_y,obj)==vertic

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
def hook(self, cpu, address, size, data):
        if self.functions.get(address) == 'lv_obj_get_scroll_bottom':
            return self.ret(self.nodes[self.args()[0]].get('scroll_bottom', 0))
        if self.functions.get(address) == 'lv_indev_get_point':
            _, output, _, _ = self.args()
            cpu.mem_write(output, struct.pack('<hh', *self.pointer))
            return self.ret(0)
        if self.functions.get(address) == 'lv_indev_wait_release':
            self.consumed_swipes += 1
            return self.ret(0)
        if self.functions.get(address) == 'nuttx_clock_gettime':
            clock_id, out, _, _ = self.args()
            assert self.phase == 'ui' and clock_id == 0
            seconds, milliseconds = divmod(self.milliseconds, 1_000)
            cpu.mem_write(out, struct.pack('<qi', seconds, milliseconds * 1_000_000))
            return self.ret(0)
        i

# --------------------------------------------------------------------
# KAYNAK: github.com/chaos-module/chaos-module-core (puan 553.5)
def hook(self,uc,address,size,_):
        name=self.functions.get(address)
        if not name:return
        a,b,c,d=self.args();result=0
        if name=='kmalloc':
            self.allocation_requests.append(('kernel',a))
            # Unlike the old unlimited model, reject bundle-sized Kmem use.
            # Mirage reached mm_malloc.c:310 panic for a 229068-byte request.
            assert a <= 16384+63, 'oversized Kmem request would risk firmware panic'
            if self.variant=='no_memory':return self.ret(0)
            result=self.allocate('kernel',a)
        elif name=='memalign':
            self.allocation_requests.append(('user',b))
            count=sum(kind=='user' for kind,_ in self.allocation_requests)
            if self.variant=='bundle_no_memory' and count==1:return self.ret(0)
            if self.variant=='resident_no_memory' and count==2:return self.ret(0)

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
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
        entries.append((name, counter, data[pos:pos + size]))
        pos += size
    return entries, b""


def pack(entries: list[tuple[str, int, bytes]], trailer: bytes = b"") -> bytes:
    if trailer and (len(trailer) < 4 or trail

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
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
    raw = stream.decompress(data[HEADER_SIZE:], raw_size + 1)
    if len(raw) != raw_size or not stream.eof or stream.unused_data or stream.unconsumed_tail:
        raise ValueError("AI2 zlib stream is truncated, oversized

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
def unpack(data: bytes, *, variant: str, max_output: int = 64 * 1024 * 1024) -> list[tuple[str, bytes]]:
    if variant != "tools-sequential" or len(data) < 16:
        raise ValueError("explicit tools-sequential variant and 16-byte header required")
    pos, result, total_out = 16, [], 0
    while pos < len(data):
        if pos + 28 > len(data):
            raise ValueError("truncated sequential ARCX record")
        total, name_len, header, packed, size = struct.unpack_from("<5I", data, pos)
        flag = data[pos + 27]
        if header < 28 + name_len or total < header or pos + total > len(data):
            raise ValueError("invalid sequential record size (wrong variant?)")
        if flag not in (0, 1):
            raise ValueError("unknown compression flag")
        name = data[pos + 28:pos + 28 + name_len].rstrip(b"\0").decode("cp932")
        raw = data[pos + header:pos + tota

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
def _walk(node, prefix, depth, entries, links, limits):
    if depth > MAX_DEPTH:
        raise FormatError("asar directory tree too deep")
    files = node.get("files")
    if not isinstance(files, dict):
        raise FormatError("asar directory node without a files object")
    for name, child in files.items():
        if not isinstance(name, str) or not name or "/" in name or "\\" in name:
            raise FormatError(f"unsafe asar member name: {name!r}")
        path = f"{prefix}/{name}" if prefix else name
        logical_path(path, max_chars=limits.max_path_chars)
        if not isinstance(child, dict):
            raise FormatError(f"asar node is not an object: {path}")
        if "files" in child:
            _walk(child, path, depth + 1, entries, links, limits)
        elif "link" in child:
            links.append(path)
        else:
            size = child.get("size")

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
def plan_rebuild(index: Index, replacements: dict[str, bytes]) -> tuple[bytes, dict[str, int]]:
    """Return (new header prefix bytes, new relative offsets) for the replacements."""
    packed = {e.path: e for e in index.entries if not e.unpacked}
    for path, data in replacements.items():
        if path not in packed:
            raise FormatError(f"replacement is not a packed asar member: {path}")
        if not isinstance(data, bytes):
            raise FormatError(f"replacement is not bytes: {path}")
    offsets, shift = {}, 0
    for entry in sorted(packed.values(), key=lambda e: (e.offset, e.size)):
        offsets[entry.path] = entry.offset + shift
        if entry.path in replacements:
            shift += len(replacements[entry.path]) - entry.size
    if not replacements:
        header_json, padding = index.header_json, index.header_padding
    else:
        header = deepcop

# --------------------------------------------------------------------
# KAYNAK: github.com/galtransl/galtransl-galgamereverse-skill (puan 516.0)
def decrypt(self, l: int, r: int) -> tuple[int, int]:
        p = self.p
        for i in range(17, 1, -1):
            l = (l ^ p[i]) & 0xFFFFFFFF
            r = (r ^ self._f(l)) & 0xFFFFFFFF
            l, r = r, l
        l, r = r, l
        r = (r ^ p[1]) & 0xFFFFFFFF
        l = (l ^ p[0]) & 0xFFFFFFFF
        return l, r

    def decrypt_block_le(self, buf: bytearray, length: int | None = None) -> None:
        end = len(buf) if length is None else length
        if end % 8 or end > len(buf):
            raise ValueError("blowfish length must be a multiple of 8 within the buffer")
        for i in range(0, end, 8):
            l, r = struct.unpack_from("<II", buf, i)
            l, r = self.decrypt(l, r)
            struct.pack_into("<II", buf, i, l, r)

    def encrypt_block_le(self, buf: bytearray, length: int | None = None) -> None:
        """Inverse of decrypt_block_le (w

# --------------------------------------------------------------------
# KAYNAK: github.com/alcurt/yuanzhitrainer (puan 514.0)
def imports(path):
    b = open(path, 'rb').read()
    if b[:2] != b'MZ': return None
    e = struct.unpack_from('<I', b, 0x3c)[0]
    if b[e:e+4] != b'PE\0\0': return None
    nsec = struct.unpack_from('<H', b, e+6)[0]
    optsz = struct.unpack_from('<H', b, e+20)[0]
    opt = e+24
    pe32p = (struct.unpack_from('<H', b, opt)[0] == 0x20b)
    dd = opt + (112 if pe32p else 96)
    imp_rva = struct.unpack_from('<I', b, dd+8)[0]
    secs = []
    so = opt+optsz
    for i in range(nsec):
        s = so+i*40
        va = struct.unpack_from('<I', b, s+12)[0]
        vs = struct.unpack_from('<I', b, s+8)[0]
        raw = struct.unpack_from('<I', b, s+20)[0]
        secs.append((va, vs, raw))
    def r2o(rva):
        for va, vs, raw in secs:
            if va <= rva < va+max(vs, 1): return raw+(rva-va)
        return None
    out = {}
    if not imp_rva: return out
    o = r2o(imp_rva)
    if

# --------------------------------------------------------------------
# KAYNAK: github.com/alcurt/yuanzhitrainer (puan 514.0)
def walk(paths):
    for p in paths:
        if os.path.isdir(p):
            for root, _, files in os.walk(p):
                for fn in files:
                    if fn.lower().endswith(('.exe', '.dll', '.ads', '.adr', '.ocx', '.moe', '.sys')):
                        yield os.path.join(root, fn)
        else:
            yield p

def main():
    ap = argparse.ArgumentParser(description='直接解析 PE 导入表（不依赖 dumpbin）')
    ap.add_argument('paths', nargs='+', help='文件或目录')
    ap.add_argument('--capture-only', action='store_true', help='只打印带抓屏 API 的文件')
    ap.add_argument('--grep', default=None, help='只打印导入名匹配该正则的文件')
    ap.add_argument('--verbose', action='store_true', help='打印全部导入函数')
    a = ap.parse_args()
    import re
    hits = 0
    for p in walk(a.paths):
        try:
            t = imports(p)
        except Exception as ex:
            print('  %-40s 解析异常 %s' % (os.path.basename

# --------------------------------------------------------------------
# KAYNAK: github.com/alcurt/yuanzhitrainer (puan 514.0)
def iter_imports(pe):
    """产出 (dll, 函数名, IAT 槽 VA)。"""
    data = pe['data']
    base = pe['image_base']
    desc = rva_to_off(pe, pe['import_rva'])
    if desc is None:
        return
    while True:
        oft, ts, fc, name_rva, ft = struct.unpack_from('<IIIII', data, desc)
        if oft == 0 and ft == 0 and name_rva == 0:
            break
        dll_off = rva_to_off(pe, name_rva)
        dll = data[dll_off:data.index(b'\0', dll_off)].decode('latin1') if dll_off else '?'
        thunk_rva = oft if oft else ft
        i = 0
        while True:
            t_off = rva_to_off(pe, thunk_rva + i * 4)
            if t_off is None:
                break
            val = struct.unpack_from('<I', data, t_off)[0]
            if val == 0:
                break
            if val & 0x80000000:
                fname = '#%d' % (val & 0xffff)
            else:
                f_off = rva_to_of

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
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
                        rel, _line_of(offsets, m.start()),
                        m.group(0).decode("ascii", "replace")[:80]))
    m = _EMBEDDED_TFLITE.search(data)
    if m:
        if offsets is None:
            offsets = [x.start() for

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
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
        for name in sorted(files):
            path = Path(here) / name
            if path.is_symlink():
                continue
            rel = path.relative_to(root).as_posix()
            try:
                size =

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
def imported_libraries(blob: Binary) -> List[Embedded]:
    """Libraries the file needs at run time (a DLL import, an assembly reference); the code
    is elsewhere."""
    return [e for e in blob.embedded if e.method in ("imports", "dotnet-reference")]


def declared_dependencies(blob: Binary) -> List[Embedded]:
    """Packages a ``.deps.json`` beside the program lists: exact, but separate files."""
    return [e for e in blob.embedded if e.method == "deps-json"]


def identified_as(blob: Binary) -> List[Embedded]:
    """What the file says it is (a .NET assembly named like a package)."""
    return [e for e in blob.embedded if e.method in SELF_METHODS]


def _shown(items: Sequence[Embedded], with_version: bool, limit: int = 8) -> str:
    names = [((e.display_name + " " + e.version).strip() if with_version else e.display_name)
             for e in items]
    more = f" and {len(names)

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
def _resolve(base: Path, raw: str) -> Path:
    path = Path(raw)
    if not path.is_absolute():
        path = base / path
    try:
        return path.resolve()
    except OSError:
        return path


def load_compile_db(path: Path) -> CompileDB:
    path = Path(path)
    if path.is_dir():
        path = path / "compile_commands.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    db = CompileDB(path=path)
    for raw in data:
        try:
            directory = Path(raw["directory"])
            source = _resolve(directory, raw["file"])
        except (KeyError, TypeError):
            continue
        args: List[str] = raw.get("arguments") or []
        if not args and raw.get("command"):
            try:
                args = shlex.split(raw["command"])
            except ValueError:
                args = raw["command"].split()
        output: Optional[Path] = None

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
def parse_function_sections(path: Path) -> FunctionSections:
    """Function-level kept and discarded sections of a GNU ld map (lld's layout differs and
    is not read; the other formats give no per-function sections here)."""
    out = FunctionSections()
    state = ""                         # "discard" | "map" | ""
    pending = ""
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            if _DISCARD_START.match(line):
                state, pending = "discard", ""
                continue
            if _SECTION_BREAK.match(line):
                state = "map" if _GNU_MAP_START.match(line) else ""
                pending = ""
                continue
            if not state:
                continue
            section = size = file = ""
            m = _SECTION_FULL.match(line)
            if m:
                section, size, file = m.

# --------------------------------------------------------------------
# KAYNAK: github.com/actions-marketplace-validations/gangmu-sbom_gangmu (puan 501.5)
def _resolve(raw: str, project_dir: Path, variables: Dict[str, str]) -> Optional[Path]:
    text = raw.strip().replace("\\", "/")
    if not text:
        return None
    # $PROJ_DIR$ becomes this path; a relative one would be joined to the
    # project directory a second time below and every source would go missing.
    project_dir = Path(project_dir).resolve()

    def sub(match: re.Match) -> str:
        name = match.group(1)
        if name in variables:
            return variables[name]
        if name in ("PROJ_DIR", "ProjectDir", "PROJECT_DIR"):
            return str(project_dir)
        return match.group(0)

    text = _IAR_VAR.sub(sub, text)
    if "$" in text:          # an unresolved toolchain variable: not our source
        return None
    path = Path(text)
    if not path.is_absolute():
        path = project_dir / path
    try:
        return path.resolve()
    except

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def relative_relocations(blob):
    # 虚表在 ELF 文件中的指针为零，加载器通过 RELATIVE 重定位填入 RVA。
    phoff = struct.unpack_from("<Q", blob, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", blob, 54)
    dynamic = {}
    for i in range(phnum):
        p = struct.unpack_from("<IIQQQQQQ", blob, phoff+i*phsize)
        if p[0] == 2:
            for pos in range(p[2], p[2]+p[5], 16):
                tag, value = struct.unpack_from("<QQ", blob, pos)
                if tag == 0:
                    break
                dynamic[tag] = value
    assert dynamic[9] == 24
    table = mapped_bytes(blob, dynamic[7], dynamic[8])
    return {offset: addend for offset, info, addend in struct.iter_unpack("<QQq", table)
            if info & 0xffffffff == 1027}  # R_AARCH64_RELATIVE


def sections(blob):
    offset = struct.unpack_from("<Q", blob, 40)[0]
    size, count, strings = struct.unpack_from("<HHH", blob, 58)

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def sections(blob):
    offset = struct.unpack_from("<Q", blob, 40)[0]
    size, count, strings = struct.unpack_from("<HHH", blob, 58)
    result = [struct.unpack_from("<IIQQQQIIQQ", blob, offset+i*size) for i in range(count)]
    names = result[strings]
    names = blob[names[4]:names[4]+names[5]]
    named = {}
    for i, h in enumerate(result):
        name = names[h[0]:names.index(0, h[0])].decode()
        named[name] = (offset+i*size, h)
    return named, result


def file_offset(blob, address):
    phoff = struct.unpack_from("<Q", blob, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", blob, 54)
    for i in range(phnum):
        p = struct.unpack_from("<IIQQQQQQ", blob, phoff+i*phsize)
        if p[0] == 1 and p[3] <= address < p[3]+p[5]:
            return p[2]+address-p[3]
    raise AssertionError("RVA 越界")


def profile(apk, binary):
    result = subprocess.run([str(binary)

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def resolve(category):
        return adb('shell', 'cmd', 'package', 'query-activities', '--brief', '--user', '0',
            '-a', 'android.intent.action.MAIN', '-c', category, '-p', package).decode()

    def launcher():
        return resolve('android.intent.category.LAUNCHER')

    def module_settings():
        result = resolve('de.robv.android.xposed.category.MODULE_SETTINGS')
        assert package + '/.SettingsActivity' in result, ('模块设置入口被禁用', result)

    try:
        adb('shell', 'pm', 'default-state', '--user', '0', entry)
        start('.LauncherActivity')
        assert switch('显示桌面图标')['checked'] == 'true'
        assert launcher().count(entry) == 1, '应只有一个桌面入口且由独立 Activity 提供'
        pid = adb('shell', 'pidof', package).strip()
        tap('显示桌面图标')
        assert switch('显示桌面图标')['checked'] == 'false'
        assert entry not in launcher(), '关闭后仍有桌面入口'
        asse

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def section_data(self, section):
        offset, size = section[4:6]
        require(offset+size <= len(self.data), "节内容越界")
        return self.data[offset:offset+size]

    def at(self, address, size, executable=False):
        for p in self.loads:
            if (not executable or p[1] & 1) and p[3] <= address and address+size <= p[3]+p[5]:
                offset = p[2]+address-p[3]
                require(offset+size <= len(self.data), "段内容越界")
                return self.data[offset:offset+size]
        raise ValueError(f"地址 {address:#x} 不在预期文件段中")

    def symbols(self):
        out = []
        for h in self.sections:
            if h[1] not in (2, 11):
                continue
            require(h[9] == 24 and h[6] < len(self.sections), "符号表格式错误")
            names = self.section_data(self.sections[h[6]])
            for ni, info, _, sec, value, size in struct.iter_unpack("<

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def relocations(self):
        out = {}
        for h in self.sections:
            if h[1] == 4:  # SHT_RELA
                require(h[9] == 24, "不支持的重定位条目大小")
                for offset, info, addend in struct.iter_unpack("<QQq", self.section_data(h)):
                    if info & 0xffffffff == 1027:  # R_AARCH64_RELATIVE
                        require(offset not in out, "重复的相对重定位")
                        out[offset] = addend
        return out

    def imports(self):
        out = {}
        for h in self.sections:
            if h[1] != 4:
                continue
            require(h[6] < len(self.sections), "重定位符号表越界")
            symbols = self.sections[h[6]]
            require(symbols[9] == 24 and symbols[6] < len(self.sections), "导入符号表格式错误")
            entries = self.section_data(symbols)
            names = self.section_data(self.sections[symbols[6]])
            for

# --------------------------------------------------------------------
# KAYNAK: github.com/5ec1cff/myinjector (puan 489.0)
def imports(self):
        out = {}
        for h in self.sections:
            if h[1] != 4:
                continue
            require(h[6] < len(self.sections), "重定位符号表越界")
            symbols = self.sections[h[6]]
            require(symbols[9] == 24 and symbols[6] < len(self.sections), "导入符号表格式错误")
            entries = self.section_data(symbols)
            names = self.section_data(self.sections[symbols[6]])
            for offset, info, _ in struct.iter_unpack("<QQq", self.section_data(h)):
                if info & 0xffffffff == 1026:  # R_AARCH64_JUMP_SLOT
                    index = (info >> 32)*24
                    require(index+24 <= len(entries), "导入符号索引越界")
                    name = struct.unpack_from("<I", entries, index)[0]
                    out[offset] = self.string(names, name)
        return out


class Code:
    def __init__(self, elf):
        self.elf =

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
def _resolve_capability_closure(
    host: HostInventory,
    seeds: Iterable[str],
    policy: CapabilityPolicy,
    fact_verifier: FactEvidenceVerifier | None,
) -> _CapabilityClosure:
    """Resolve owner-independent member actions and reset domains to a fixed point."""

    seed_values = unique_sorted(seeds)
    initial_payload = set(seed_values[: policy.max_dependency_members])
    members = set(initial_payload)
    actions = {bdf: MemberAction.ASSIGN_TO_GUEST for bdf in initial_payload}
    reset_methods: dict[str, str] = {}
    edges: set[tuple[str, str, str, str]] = set()
    reasons: list[CapabilityReason] = []
    limit_exceeded = False

    def reject_limit(
        *,
        candidate: str,
        attempted_member_count: int,
        attempted_edge_count: int,
    ) -> None:
        nonlocal limit_exceeded
        limit_exceeded = True
        _append_reason_once(

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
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
    bars = tuple(bar for bdf in requested for bar in inventory.devices[bdf].bars)
    result = plan_mmio(
        bars,
        low_windows=args.mmio32,
        high_windows=args.mmio64,
        reserved=args.reserve,
        policy=_allocation_policy(arg

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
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
    native_isolation = _read_optional_bool(device_path / "acs_native_isolation")
    effective_isolation = _read_optional_bool(device_path / "acs_effective_isolation")
    override_source = _read_text(device_path / "acs_override_source", "unknown")
    if g

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
def scan_linux_sysfs(
    *,
    sysfs_root: Path = Path("/sys/bus/pci/devices"),
    proc_cmdline: Path = Path("/proc/cmdline"),
    interrupt_remapping: bool | None = None,
    selected_bdfs: Iterable[str] | None = None,
    vfio_root: Path = Path("/dev/vfio"),
    machine_id_path: Path = Path("/etc/machine-id"),
    boot_id_path: Path = Path("/proc/sys/kernel/random/boot_id"),
    inventory_epoch: int | None = None,
) -> HostInventory:
    """Build a read-only Linux PCI inventory from kernel-probed sysfs data."""

    cmdline = _read_text(proc_cmdline)
    acs_override_active = "pcie_acs_override=" in cmdline
    no_iommu_mode = _bool_file(
        Path("/sys/module/vfio/parameters/enable_unsafe_noiommu_mode")
    )
    requested = (
        None if selected_bdfs is None else {bdf.lower() for bdf in selected_bdfs}
    )
    paths = [
        path for path in sorted(sysfs_root.iterdir(

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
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
            EnvelopeState.COMMIT_INTENT_DURABLE,
            EnvelopeState.RECOVERY_REQUIRED,
            EnvelopeState.ATTACHED_CONFIRMED,
        }:
            raise EnvelopeStoreError(
                EnvelopeReason.INVALID_STATE_TRANSITIO

# --------------------------------------------------------------------
# KAYNAK: github.com/jojojoinme/pci-mmio-notes (puan 489.0)
def test_failed_multi_bar_plan_restores_reported_free_list(self):
        window = AddressRange(0x80000000, 0xD0000000)
        result = plan_mmio(
            [
                memory_bar(0, GIB, is_64=False),
                memory_bar(2, 512 << 20, is_64=False, bdf="0000:02:00.0"),
            ],
            low_windows=[window],
        )

        self.assertFalse(result.success)
        self.assertEqual(result.allocations, ())
        self.assertEqual(result.low_free, (window,))

    def test_reserved_range_is_removed_before_allocation(self):
        result = plan_mmio(
            [memory_bar(0, 512 << 20, is_64=False)],
            low_windows=[AddressRange(0x80000000, 0x100000000)],
            reserved=[AddressRange(0x80000000, 0xC0000000)],
        )

        self.assertTrue(result.success)
        self.assertEqual(result.allocations[0].address, 0xC0000000)

    def test_hi

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
def _resolve_csb(name: str) -> Path:
    path = (DATA_ROOT / name).resolve()
    if path.parent != DATA_ROOT.resolve() or path.suffix.lower() != ".csb" or not path.exists():
        raise FileNotFoundError(f"invalid csb file: {name}")
    return path


def _run_runtime_json(*args: str) -> Any:
    key = tuple(args)
    with _CACHE_LOCK:
        if key in _CACHE:
            return _CACHE[key]

    proc = subprocess.run(
        [str(RUNTIME_EXE), *args],
        cwd=REPO_ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    if proc.returncode != 0:
        detail = proc.stderr.strip() or proc.stdout.strip() or f"runtime exit code {proc.returncode}"
        raise RuntimeError(detail)

    payload = json.loads(proc.stdout)
    with _CACHE_LOCK:
        _CACHE[key] = payload
    return payload


def _run_runtime_text(*args: str) -> str:
    proc = subprocess.r

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
def rebuild_rendered_if_chain(
    branches: list[tuple[str, tuple[RenderedStmt, ...]]],
    else_block: tuple[RenderedStmt, ...] | None,
) -> RenderedIfStmt:
    current_else = else_block
    for condition, then_block in reversed(branches[1:]):
        current_else = (RenderedIfStmt(condition=condition, then_block=then_block, else_block=current_else),)
    first_condition, first_then = branches[0]
    return RenderedIfStmt(condition=first_condition, then_block=first_then, else_block=current_else)


def hoist_common_prefix_from_pure_if_chain(
    stmt: RenderedIfStmt,
) -> tuple[tuple[RenderedStmt, ...], RenderedIfStmt]:
    branches, else_block = collect_rendered_if_chain(stmt)
    if len(branches) < 2 or any(not is_side_effect_free_condition_text(condition) for condition, _ in branches):
        return (), stmt
    blocks = [then_block for _, then_block in branches]
    if else_block i

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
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
    decoded = blob.decode("gbk", errors="ignore").strip("\x00")
    if decoded:
        return decoded
    return text


def load_runtime_strings(csb_path: Path) -> list[str]:
    payload = run_runtime_json("probe", str(csb_pa

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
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
                snapshot_strings.append(item[4:])
            elif item.startswith("str_idx:"):
                parts = item.split(":", 2)
                if len(parts) == 3:
                    snapshot_strings.append(parts[2])

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
def has_unresolved_placeholder_args(rendered_args: list[str]) -> bool:
    return any(arg.startswith("/* ") and arg.endswith(" */") for arg in rendered_args)


def clone_symbolic_value(
    value: SymbolicValue,
    *,
    slot: int | None = None,
    kind: str | None = None,
    text: str | None = None,
    origin_offset: int | None = None,
) -> SymbolicValue:
    return SymbolicValue(
        kind=kind if kind is not None else value.kind,
        raw=value.raw,
        text=text if text is not None else value.text,
        slot=slot if slot is not None else value.slot,
        origin_offset=origin_offset if origin_offset is not None else value.origin_offset,
    )


def symbolic_source_expr(value: SymbolicValue) -> str:
    if value.kind in {"string_lit", "string_obj"} and value.text is not None:
        return markdown_quote(value.text)
    if value.text is not None:
        return va

# --------------------------------------------------------------------
# KAYNAK: github.com/betesla/pal4_script (puan 453.5)
def derive_immediate_block_entry_condition(
    block_offset: int,
    block_map: dict[int, BasicBlock],
    candidate_by_header: dict[int, ControlFlowCandidate],
) -> tuple[bool, str | None]:
    block = block_map.get(block_offset)
    if block is None:
        return False, None
    if not block.predecessor_offsets:
        return True, None

    terms: list[tuple[bool, str | None]] = []
    for pred_offset in block.predecessor_offsets:
        pred_block = block_map.get(pred_offset)
        if pred_block is None:
            continue

        pred_candidate = candidate_by_header.get(pred_offset)
        if pred_candidate is not None and pred_candidate.target_offset == block_offset:
            terms.append((True, pred_candidate.target_condition))
            continue
        if pred_candidate is not None and pred_candidate.fallthrough_offset == block_offset:
            terms.append((

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_patches_real_site_and_ignores_decoy(verbose=False):
    mem, real_va, decoy_va = build_image()
    result, files = run_mod(mem, files={
        'C:/fake/Arrowhead/Helldivers2/fov_unlock.cfg': cfg_text(120),
        'C:/fake/Arrowhead/Helldivers2/user_settings.config': settings_text(55),
    })
    assert get(result, 'patch_applied') is True, get(result, 'status')
    assert get(result, 'clamp_found') is True
    assert get(result, 'config_written') is True
    assert mem.read(real_va, 4) == CLAMP_PATCH, 'real site not patched'
    assert mem.read(decoy_va, 4) == MINSS_XMM1_XMM0, 'decoy must NOT be patched'
    settings = files['C:/fake/Arrowhead/Helldivers2/user_settings.config']
    assert 'vertical_fov = 120' in settings, settings
    assert 'vertical_fov = 55' not in settings, settings
    if verbose:
        print('   clamp_rva =', get(result, 'clamp_rva'), 'verified =', get

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_stage2_scanned_fallback_locates_object(verbose=False):
    """No usable known global, but the `mov rcx,[rip]; add rcx,imm32` shape is
    present: the shape scan must find the object."""
    mem, _, _ = build_image()
    add_stage2(mem, global_rva=0x1930000, scanned_site=True, live_fov=90.0)
    result, _ = run_mod(mem, files=stage2_files(90, 120))
    assert get(result, 'settings_written') is True, get(result, 'status')
    assert str(get(result, 'settings_how')).startswith('scanned'), get(result, 'settings_detail')
    return True


def test_recheck_reasserts_when_game_reverts_value(verbose=False):
    """The engine rewrites the settings object when settings are applied, so a
    one-shot write is not enough; the update hook must put it back."""
    mem, _, _ = build_image()
    _, settings = add_stage2(mem, live_fov=90.0)
    holder = {}
    result, _ = run_mod(mem, files=sta

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_scan_is_incremental_and_resumable(verbose=False):
    """A big .text must NOT be scanned in one call. Scanning 20MB on the main
    thread during startup is what made the window go 'not responding'; the
    first pass must stop at the CPU budget and later frames must finish it."""
    mem, _, _ = build_image(text_size=2 * 1024 * 1024)
    add_stage2(mem, live_fov=90.0)
    holder = {}
    result, _ = run_mod(mem, files=stage2_files(90, 120), with_update=True,
                        globals_out=holder)
    assert not get(result, 'settings_written'), \
        'the whole .text was scanned in a single call'
    phase = get(result, 'settings_phase')
    assert phase in ('scanning', 'field_scanning'), phase
    if verbose:
        print('   after first pass:', phase, '|', get(result, 'settings_detail'))

    drive_update(result, holder)
    assert get(result, 'settings_written') is

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_chain_dump_is_written_when_object_not_located(verbose=False):
    """A failed live run must hand back enough to fix the offsets offline."""
    mem, _, _ = build_image()          # no settings-object data at all
    result, files = run_mod(mem, files=stage2_files(90, 120))
    assert not get(result, 'settings_written')
    assert get(result, 'settings_phase') == 'not_located', get(result, 'settings_phase')
    dump = files.get('C:/fake/Local/CowboyBingus/Helldivers2/FOV_CHAIN_DUMP.txt')
    assert dump, 'chain dump missing'
    assert 'reason=' in dump, dump[:200]
    assert 'known_chain:' in dump, dump[:300]
    assert 'snapshot_fov=90' in dump, dump[:300]
    assert 'desired_fov=120' in dump, dump[:300]
    if verbose:
        print('   dump[3] =', dump.splitlines()[3])
    return True


def test_clamp_dump_has_content_when_constants_moved(verbose=False):
    """If a future bu

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_clamp_dump_has_content_when_constants_moved(verbose=False):
    """If a future build changed the clamp bounds, the constants are unknown.
    The dump must still carry raw minss bytes so the shape can be re-derived
    offline instead of costing another game launch."""
    mem, _, _ = build_image(real_site=False, decoy_first=False)
    at = TEXT_VA + 0x800
    mem.write(at, bytes([0xF3, 0x0F, 0x5D, 0xC8]))     # a bare minss, no constants
    # the clamp-signature dump only exists on the code-patch path
    result, files = run_mod(mem, files={
        'C:/fake/Arrowhead/Helldivers2/fov_unlock.cfg': cfg_text(120, code_clamp=True),
        'C:/fake/Arrowhead/Helldivers2/user_settings.config': settings_text(90),
    })
    assert not get(result, 'patch_applied')
    dump = files.get('C:/fake/Local/CowboyBingus/Helldivers2/FOV_SIGNATURE_DUMP.txt')
    assert dump, 'signature dump mi

# --------------------------------------------------------------------
# KAYNAK: github.com/bitterg/hd2-fov-unlock (puan 438.0)
def test_signature_dump_is_written_on_failure(verbose=False):
    """6.19/6.30: a failed run must leave the raw bytes behind, so the next
    round can be fixed offline instead of burning another game launch."""
    mem, _, _ = build_image(real_site=False, decoy_has_comiss=False, decoy_45=45.0)
    result, files = run_mod(mem, files={
        'C:/fake/Arrowhead/Helldivers2/fov_unlock.cfg': cfg_text(120),
        'C:/fake/Arrowhead/Helldivers2/user_settings.config': settings_text(55),
    })
    assert get(result, 'patch_applied') is False
    dump = files.get('C:/fake/Local/CowboyBingus/Helldivers2/FOV_SIGNATURE_DUMP.txt')
    assert dump, 'signature dump not written on failure'
    assert 'reason=' in dump
    assert 'ctx[-0x20..+0x10]:' in dump, dump[:400]
    return True


def test_float_self_check_blocks_broken_decoder(verbose=False):
    """6.36: if the pure-Lua float decoder is wro

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def resolve_type_aliases(app, env, node, contnode):
    """Resolve :class: references to our type aliases as :data: instead."""
    if (
        node["refdomain"] == "py"
        and node["reftype"] == "class"
        and node["reftarget"] in autodoc_type_aliases.keys()
    ):
        print("Resolving type alias", node["reftarget"])
        return app.env.get_domain("py").resolve_xref(
            env, node["refdoc"], app.builder, "data", node["reftarget"], node, contnode
        )


def setup(app):
    app.connect("missing-reference", resolve_type_aliases)

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def resolve_type_aliases(app, env, node, contnode):
    """Resolve :class: references to our type aliases as :data: instead."""
    if (
        node["refdomain"] == "py"
        and node["reftype"] == "class"
        and node["reftarget"] in autodoc_type_aliases.keys()
    ):
        print("Resolving type alias", node["reftarget"])
        return app.env.get_domain("py").resolve_xref(
            env, node["refdoc"], app.builder, "data", node["reftarget"], node, contnode
        )


def setup(app):
    app.connect("autodoc-process-signature", format_dtype_signature)
    app.connect("missing-reference", resolve_type_aliases)

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def _dump(phase: str, contents: object) -> None:
        logging_template = (
            "=" * 20 + " cuda.lang {header} dump: " + "=" * 20 + "\n" + "{body}" + "\n"
        )
        print(
            logging_template.format(header=str(phase), body=str(contents)),
            file=sys.stderr,
        )

    with timer.phase("ir.ast2hir"):
        func_hir = get_function_hir(function.pyfunc, mode=HirMode.ENTRY_POINT)

    if log_flags.log_hir:
        _dump("HIR", func_hir.body)

    [signature] = signatures
    if signature.symbol is None:
        signature = signature.with_mangled_symbol(function.pyfunc.__name__)

    ctx = ctx or ir.IRContext(log_ir_on_error=log_flags.log_hir or log_flags.log_ir)

    with timer.phase("ir.hir2ir"):
        func_ir = get_function_ir(
            func_hir, signature, ctx, function.parameter_annotations
        )

    if log_flags.log_ir:
        _d

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def _atomic_rmw_dispatch(
    kind: AtomicRMWKind,
    ptr: Var,
    val: Var,
    memory_order: Var,
    memory_scope: Var,
) -> Var:
    ptr_ty = require_pointer_type(ptr)
    val, result_ty = require_atomic_rmw_value(kind, ptr_ty, val)
    memory_order, memory_scope = require_atomic_memory_order_and_scope(
        AtomicRMW, memory_order, memory_scope
    )
    return add_operation(
        AtomicRMW,
        result_ty,
        kind=kind,
        pointer=ptr,
        value=val,
        memory_order=memory_order,
        memory_scope=memory_scope,
    )


@dataclass(eq=False)
class AtomicRMW(Operation, opcode="atomic_rmw", memory_effect=MemoryEffect.STORE):
    kind: AtomicRMWKind = attribute()
    pointer: Var = operand()
    value: Var = operand()
    memory_order: MemoryOrder = attribute()
    memory_scope: MemoryScope = attribute()

    VALID_MEMORY_ORDERS = ATOMIC_VALID_MEMORY_ORD

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def atomic_rmw_dispatch_impl(
    kind: AtomicRMWKind,
    ptr: Var,
    val: Var,
    memory_order: Var,
    memory_scope: Var,
) -> Var:
    return _atomic_rmw_dispatch(kind, ptr, val, memory_order, memory_scope)


@impl(core_api.atomic_xchg)
def atomic_xchg_impl(
    ptr: Var, val: Var, memory_order: Var, memory_scope: Var
) -> Var:
    ptr_ty = require_pointer_type(ptr)
    dtype = ptr_ty.pointee_dtype
    require_atomic_dtype("atomic_xchg", dtype, ATOMIC_XCHG_DTYPES)
    require_scalar_type(val)
    val = astype(val, dtype)
    result_ty = ScalarTy(dtype)
    memory_order, memory_scope = require_atomic_memory_order_and_scope(
        AtomicExchange, memory_order, memory_scope
    )
    return add_operation(
        AtomicExchange,
        result_ty,
        pointer=ptr,
        value=val,
        memory_order=memory_order,
        memory_scope=memory_scope,
    )


@impl(core_api.at

# --------------------------------------------------------------------
# KAYNAK: github.com/hibouwu/cuda-lang-nvvm-pipeline (puan 432.5)
def shfl_sync_xor_impl(value: Var, lane_mask: Var, width: Var, mask: Var) -> Var:
    return shfl_sync_impl("bfly", mask, value, lane_mask, width)


@impl(getattr, overload=(DTypeSpec, "bitwidth"))
def getattr_dtype_bitwidth(object: Var, name: Var):
    dtype = require_dtype_spec(object)
    return loosely_typed_const(dtype.bitwidth)


@impl(getattr, overload=(TensorMapTy, "as_opaque_ptr"))
@impl(getattr, overload=(TensorMapTy, "get_transaction_bytes"))
def getattr_tensor_map_method(object: Var, name: Var):
    name = require_constant_str(name)
    unbound_func = getattr(tensor_map.TensorMap, name)
    return bind_method(object, unbound_func)


@dataclass(eq=False)
class CreateTensorMap(Operation, opcode="create_tensor_map"):
    base_ptr: Var = operand()
    array_shape: tuple[Var, ...] = operand()
    array_strides: tuple[Var, ...] = operand()


@impl(tensor_map.tensor_map_tiled)
def t

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def unpack_565(i: int) -> tuple[int, int, int]:
    return ((i >> 11) & 0x1F) << 3, ((i >> 5) & 0x3F) << 2, (i & 0x1F) << 3


def decode_dxt1(
    data: bytes, alpha: bool = False
) -> tuple[bytearray, bytearray, bytearray, bytearray]:
    """
    input: one "row" of data (i.e. will produce 4*width pixels)
    """

    blocks = len(data) // 8  # number of blocks in row
    ret = (bytearray(), bytearray(), bytearray(), bytearray())

    for block_index in range(blocks):
        # Decode next 8-byte block.
        idx = block_index * 8
        color0, color1, bits = struct.unpack_from("<HHI", data, idx)

        r0, g0, b0 = unpack_565(color0)
        r1, g1, b1 = unpack_565(color1)

        # Decode this block into 4x4 pixels
        # Accumulate the results onto our 4 row accumulators
        for j in range(4):
            for i in range(4):
                # ge

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def _import_plugin_for_extension(ext: str | bytes) -> bool:
    """Import only the plugin needed for a specific file extension."""
    if not ext:
        return False

    if isinstance(ext, bytes):
        ext = ext.decode()
    ext = ext.lower()
    if ext in EXTENSION:
        return True

    plugin = _EXTENSION_PLUGIN.get(ext)
    if plugin is None:
        return False

    try:
        logger.debug("Importing %s", plugin)
        __import__(f"{__spec__.parent}.{plugin}", globals(), locals(), [])
        return True
    except ImportError as e:
        logger.debug("Image: failed to import %s: %s", plugin, e)
        return False


def preinit() -> None:
    """
    Explicitly loads BMP, GIF, JPEG, PPM and PNG file format drivers.

    It is called when opening or saving images.
    """

    global _initialized
    if _initialized >= 1:
        ret

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def _dump(
        self, file: str | None = None, format: str | None = None, **options: Any
    ) -> str:
        suffix = f".{format}" if format else ""

        if file:
            filename = file
            if not filename.endswith(suffix):
                filename += suffix
        else:
            f, filename = tempfile.mkstemp(suffix)
            os.close(f)

        self.save(filename, format or "PPM", **options)

        return filename

    def __eq__(self, other: object) -> bool:
        if self.__class__ is not other.__class__:
            return False
        assert isinstance(other, Image)
        return (
            self.mode == other.mode
            and self.size == other.size
            and self.info == other.info
            and self.getpalette() == other.getpalette()
            and self.tobytes() == other.tobytes()
        )

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def _attach_default_encoderinfo(self, im: Image) -> dict[str, Any]:
        encoderinfo = getattr(self, "encoderinfo", {})
        self.encoderinfo = {**im._default_encoderinfo, **encoderinfo}
        return encoderinfo

    def seek(self, frame: int) -> None:
        """
        Seeks to the given frame in this sequence file. If you seek
        beyond the end of the sequence, the method raises an
        ``EOFError`` exception. When a sequence file is opened, the
        library automatically seeks to frame 0.

        See :py:meth:`~PIL.Image.Image.tell`.

        If defined, :attr:`~PIL.Image.Image.n_frames` refers to the
        number of available frames.

        :param frame: Frame number, starting at 0.
        :exception EOFError: If the call attempts to seek beyond the end
            of the sequence.
        """

        # overridden by file handlers

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def _decompression_bomb_check(size: tuple[int, int]) -> None:
    if MAX_IMAGE_PIXELS is None:
        return

    pixels = max(1, size[0]) * max(1, size[1])

    if pixels > 2 * MAX_IMAGE_PIXELS:
        msg = (
            f"Image size ({pixels} pixels) exceeds limit of {2 * MAX_IMAGE_PIXELS} "
            "pixels, could be decompression bomb DOS attack."
        )
        raise DecompressionBombError(msg)

    if pixels > MAX_IMAGE_PIXELS:
        warnings.warn(
            f"Image size ({pixels} pixels) exceeds limit of {MAX_IMAGE_PIXELS} pixels, "
            "could be decompression bomb DOS attack.",
            DecompressionBombWarning,
        )


def open(
    fp: StrOrBytesPath | IO[bytes],
    mode: Literal["r"] = "r",
    formats: list[str] | tuple[str, ...] | None = None,
) -> ImageFile.ImageFile:
    """
    Opens and identifies the given image fi

# --------------------------------------------------------------------
# KAYNAK: github.com/koloyaaa/academic-translation-toolkit (puan 407.0)
def logical_xor(image1: Image.Image, image2: Image.Image) -> Image.Image:
    """Logical XOR between two images.

    Both of the images must have mode "1". ::

        out = ((bool(image1) != bool(image2)) % MAX)

    :rtype: :py:class:`~PIL.Image.Image`
    """

    image1.load()
    image2.load()
    return image1._new(image1.im.chop_xor(image2.im))


def blend(image1: Image.Image, image2: Image.Image, alpha: float) -> Image.Image:
    """Blend images using constant transparency weight. Alias for
    :py:func:`PIL.Image.blend`.

    :rtype: :py:class:`~PIL.Image.Image`
    """

    return Image.blend(image1, image2, alpha)


def composite(
    image1: Image.Image, image2: Image.Image, mask: Image.Image
) -> Image.Image:
    """Create composite using transparency mask. Alias for
    :py:func:`PIL.Image.composite`.

    :rtype: :py:class:`~PIL.Image.Image`

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def testPublicImports(self):
    # Test public imports as embedded message.
    all_type_proto = unittest_pb2.TestAllTypes()
    self.assertEqual(0, all_type_proto.optional_public_import_message.e)

    # PublicImportMessage is actually defined in unittest_import_public_pb2
    # module, and is public imported by unittest_import_pb2 module.
    public_import_proto = unittest_import_pb2.PublicImportMessage()
    self.assertEqual(0, public_import_proto.e)
    self.assertTrue(unittest_import_public_pb2.PublicImportMessage is
                    unittest_import_pb2.PublicImportMessage)

  def testBadIdentifiers(self):
    # We're just testing that the code was imported without problems.
    message = test_bad_identifiers_pb2.TestBadIdentifiers()
    self.assertEqual(message.Extensions[test_bad_identifiers_pb2.message],
                     "foo")
    self.assertEqual(message.Extensions[tes

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def _AttachFieldHelpers(cls, field_descriptor):
  is_repeated = (field_descriptor.label == _FieldDescriptor.LABEL_REPEATED)
  is_packed = (field_descriptor.has_options and
               field_descriptor.GetOptions().packed)

  if _IsMessageSetExtension(field_descriptor):
    field_encoder = encoder.MessageSetItemEncoder(field_descriptor.number)
    sizer = encoder.MessageSetItemSizer(field_descriptor.number)
  else:
    field_encoder = type_checkers.TYPE_TO_ENCODER[field_descriptor.type](
        field_descriptor.number, is_repeated, is_packed)
    sizer = type_checkers.TYPE_TO_SIZER[field_descriptor.type](
        field_descriptor.number, is_repeated, is_packed)

  field_descriptor._encoder = field_encoder
  field_descriptor._sizer = sizer
  field_descriptor._default_constructor = _DefaultValueConstructorForField(
      field_descriptor)

  def AddDecoder(wiretype, is_packed):
    tag_

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def testParsePackedFromUnpacked(self):
    unpacked = unittest_pb2.TestUnpackedTypes()
    test_util.SetAllUnpackedFields(unpacked)
    packed = unittest_pb2.TestPackedTypes()
    packed.MergeFromString(unpacked.SerializeToString())
    expected = unittest_pb2.TestPackedTypes()
    test_util.SetAllPackedFields(expected)
    self.assertEqual(expected, packed)

  def testParseUnpackedFromPacked(self):
    packed = unittest_pb2.TestPackedTypes()
    test_util.SetAllPackedFields(packed)
    unpacked = unittest_pb2.TestUnpackedTypes()
    unpacked.MergeFromString(packed.SerializeToString())
    expected = unittest_pb2.TestUnpackedTypes()
    test_util.SetAllUnpackedFields(expected)
    self.assertEqual(expected, unpacked)

  def testFieldNumbers(self):
    proto = unittest_pb2.TestAllTypes()
    self.assertEqual(unittest_pb2.TestAllTypes.NestedMessage.BB_FIELD_NUMBER, 1)
    self.assertEqua

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def testParseUnpackedFromPacked(self):
    packed = unittest_pb2.TestPackedTypes()
    test_util.SetAllPackedFields(packed)
    unpacked = unittest_pb2.TestUnpackedTypes()
    unpacked.MergeFromString(packed.SerializeToString())
    expected = unittest_pb2.TestUnpackedTypes()
    test_util.SetAllUnpackedFields(expected)
    self.assertEqual(expected, unpacked)

  def testFieldNumbers(self):
    proto = unittest_pb2.TestAllTypes()
    self.assertEqual(unittest_pb2.TestAllTypes.NestedMessage.BB_FIELD_NUMBER, 1)
    self.assertEqual(unittest_pb2.TestAllTypes.OPTIONAL_INT32_FIELD_NUMBER, 1)
    self.assertEqual(unittest_pb2.TestAllTypes.OPTIONALGROUP_FIELD_NUMBER, 16)
    self.assertEqual(
      unittest_pb2.TestAllTypes.OPTIONAL_NESTED_MESSAGE_FIELD_NUMBER, 18)
    self.assertEqual(
      unittest_pb2.TestAllTypes.OPTIONAL_NESTED_ENUM_FIELD_NUMBER, 21)
    self.assertEqual(unittest_pb2.Te

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def SetAllUnpackedFields(message):
  """Sets every field in the message to a unique value.

  Args:
    message: A unittest_pb2.TestUnpackedTypes instance.
  """
  message.unpacked_int32.extend([601, 701])
  message.unpacked_int64.extend([602, 702])
  message.unpacked_uint32.extend([603, 703])
  message.unpacked_uint64.extend([604, 704])
  message.unpacked_sint32.extend([605, 705])
  message.unpacked_sint64.extend([606, 706])
  message.unpacked_fixed32.extend([607, 707])
  message.unpacked_fixed64.extend([608, 708])
  message.unpacked_sfixed32.extend([609, 709])
  message.unpacked_sfixed64.extend([610, 710])
  message.unpacked_float.extend([611.0, 711.0])
  message.unpacked_double.extend([612.0, 712.0])
  message.unpacked_bool.extend([True, False])
  message.unpacked_enum.extend([unittest_pb2.FOREIGN_BAR,
                                unittest_pb2.FOREIGN_BAZ])

# --------------------------------------------------------------------
# KAYNAK: github.com/dongweipeng/xgameframework (puan 404.0)
def UnpackTag(tag):
  """The inverse of PackTag().  Given an unsigned 32-bit number,
  returns a (field_number, wire_type) tuple.
  """
  return (tag >> TAG_TYPE_BITS), (tag & TAG_TYPE_MASK)


def ZigZagEncode(value):
  """ZigZag Transform:  Encodes signed integers so that they can be
  effectively used with varint encoding.  See wire_format.h for
  more details.
  """
  if value >= 0:
    return value << 1
  return (value << 1) ^ (~0)


def ZigZagDecode(value):
  """Inverse of ZigZagEncode()."""
  if not value & 0x1:
    return value >> 1
  return (value >> 1) ^ (~0)



# The *ByteSize() functions below return the number of bytes required to
# serialize "field number + type" information and then serialize the value.


def Int32ByteSize(field_number, int32):
  return Int64ByteSize(field_number, int32)


def Int32ByteSizeNoTag(int32):
  return _VarUInt64ByteSizeNoTag(0xffffffffffffffff &

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def patch_runtime_source(name,text):
    if name=='bot':
        text=text.replace('import argparse\n','import argparse\nimport app_runtime_control as _desktop\n',1)
        text=text.replace('import app_runtime_control as _desktop\n','import app_runtime_control as _desktop\nimport app_lobby as _app_lobby\n',1)
        anchor='    lobby = LobbyDetector()'
        assert anchor in text
        text=text.replace(anchor,anchor+'\n    _controller_mode = _app_lobby.ControllerModeGate(**_desktop.menu_options())\n',1)
        anchor='    def return_to_lobby():'
        helper=('    def _wake_controller(now, evidence):\n'
                '        return _app_lobby.wake_controller(_controller_mode, evidence, now, pad, ensure_pad, lobby.observe, args.dry)\n\n')
        text=text.replace(anchor,helper+anchor,1)
        anchor=("            if ph == 'WAITING' and not phase.last_info.get('arena_like'

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def import_profile(self):
        path=filedialog.askopenfilename(title='导入配置',filetypes=[('配置文件','*.json')])
        if not path:return
        try:
            p=validate(read_json(path,{}));validate_overrides(p,self.catalog);self.profile=p;self._load_fields();self.filter_parameters();self.refresh_windows()
        except Exception as exc:messagebox.showerror('无法导入',str(exc),parent=self.root)
    def reset_all(self):
        if not messagebox.askyesno('恢复默认','将当前界面所有设置恢复为第355局默认值？',parent=self.root):return
        self.profile=defaults();self._load_fields();self.refresh_windows();self.filter_parameters()
    def refresh_windows(self):
        self.window_rows=windows();labels=['%s  [%s×%s]'%(r['title'],r['rect'][2],r['rect'][3])for r in self.window_rows]
        self.window_combo.configure(values=labels)
        expected=self.profile['capture']['target_title']
        index=next((i

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def test_catalog_specializes_functions_and_menu_hooks(self):
        p=defaults();p['controls']['release_seconds']=41.;p['controls']['turn_lead_ms']=195.
        values=alias_overrides(p,CATALOG)
        loader=TuneLoader('endgame_strategy',ENGINE/'endgame_strategy.py',p,values,_scratch)
        ns={};exec(loader.source_to_code(loader.path.read_bytes(),str(loader.path)),ns)
        self.assertEqual(ns['EndgameSchedule']().release_at,41.)
        loader=TuneLoader('latency_precision',ENGINE/'latency_precision.py',p,values,_scratch)
        ns={};exec(loader.source_to_code(loader.path.read_bytes(),str(loader.path)),ns)
        self.assertEqual(ns['PrecisionFollower']().lead_s,.195)
        for module in('bot','run_series'):
            item=next(x for x in CATALOG['parameters']if x['module']==module and x['kind']=='literal'and type(x['default'])is int)
            loader=TuneLoader(mod

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def test_all_runtime_modules_compile_with_hooks(self):
        for path in ENGINE.glob('*.py'):
            TuneLoader(path.stem,path,defaults(),{},_scratch).source_to_code(path.read_bytes(),str(path))
        import bot,run_series
        self.assertIn('loop_tick',bot.main.__code__.co_names)
        self.assertIn('match_completed',run_series.main.__code__.co_names)

    def test_unicode_images(self):
        from app_image_io import imread,imwrite
        folder=_scratch/'中文截图';folder.mkdir(exist_ok=True);path=folder/'棋盘.png'
        image=np.zeros((40,70,3),np.uint8);image[:,:,1]=180
        self.assertTrue(imwrite(path,image));self.assertTrue(np.array_equal(imread(path),image))
        from game_start import GameDetector
        self.assertIsNotNone(GameDetector().tpl)

    def test_resolution_transform_and_normalized_capture(self):
        from app_capture import BOARD,LOBBY,fit_

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def test_waiting_runtime_hook_never_dispatches_x_or_a(self):
        from app_engine_loader import patch_runtime_source
        import app_lobby,bot
        from unittest.mock import Mock
        source=patch_runtime_source('bot',(ENGINE/'bot.py').read_text(encoding='utf-8-sig'))
        tree=ast.parse(source)
        hook=next(node for node in ast.walk(tree)if isinstance(node,ast.If)
            and "ph == 'WAITING'"in ast.unparse(node.test)
            and "phase.last_info.get('arena_like')"in ast.unparse(node.test))
        snippet=compile(ast.Module(body=[hook],type_ignores=[]),'<waiting hook>','exec')
        for x_visible in(False,True):
            evidence=dict(waiting_visible=True,word_visible=True,x_visible=x_visible,score=1.)
            phase=SimpleNamespace(last_info={'arena_like':False,'menu_kind':'lobby'})
            wake=Mock();scope=dict(ph='WAITING',phase=phase,lob

# --------------------------------------------------------------------
# KAYNAK: github.com/deed-beep/zzz-snake-duel-bot (puan 402.0)
def IDispatch_GetTypeInfoCount(self):
        try:
            self.__typelib
        except AttributeError:
            return 0
        else:
            return 1

    def IDispatch_GetTypeInfo(self, this, itinfo, lcid, ptinfo):
        if itinfo != 0:
            return hresult.DISP_E_BADINDEX
        try:
            ptinfo[0] = self.__typeinfo
            return hresult.S_OK
        except AttributeError:
            return hresult.E_NOTIMPL

    def IDispatch_GetIDsOfNames(self, this, riid, rgszNames, cNames, lcid, rgDispId):
        # This call uses windll instead of oledll so that a failed
        # call to DispGetIDsOfNames will return a HRESULT instead of
        # raising an error.
        try:
            tinfo = self.__typeinfo
        except AttributeError:
            return hresult.E_NOTIMPL
        return _DispGetIDsOfNames(tinfo, rgszNames,

# --------------------------------------------------------------------
# KAYNAK: github.com/cyhwilliam/inner (puan 397.0)
def dump_class(cls):
    return json.dumps(cls, default=lambda obj: obj.__dict__)


def datetime_filter(t):
    if not t:
        t = 0
    delta = int(time.time() - t)
    if delta < 60:
        return u'1 minute ago'
    if delta < 3600:
        return u'%s minutes ago' % (delta // 60)
    if delta < 86400:
        return u'%s hours ago' % (delta // 3600)
    if delta < 604800:
        return u'%s days ago' % (delta // 86400)
    dt = datetime.fromtimestamp(t)
    return u'%s/%s/%s' % (dt.year, dt.month, dt.day)

# --------------------------------------------------------------------
# KAYNAK: github.com/cyhwilliam/inner (puan 397.0)
def _dump(self, file=None, format=None):
        import tempfile
        suffix = ''
        if format:
            suffix = '.'+format
        if not file:
            f, file = tempfile.mkstemp(suffix)
            os.close(f)

        self.load()
        if not format or format == "PPM":
            self.im.save_ppm(file)
        else:
            if not file.endswith(format):
                file = file + "." + format
            self.save(file, format)
        return file

    def __eq__(self, other):
        if self.__class__.__name__ != other.__class__.__name__:
            return False
        a = (self.mode == other.mode)
        b = (self.size == other.size)
        c = (self.getpalette() == other.getpalette())
        d = (self.info == other.info)
        e = (self.category == other.category)
        f = (self.readonly == other.readonly)
        g = (self.tobytes() == other

# --------------------------------------------------------------------
# KAYNAK: github.com/cyhwilliam/inner (puan 397.0)
def _decompression_bomb_check(size):
    if MAX_IMAGE_PIXELS is None:
        return

    pixels = size[0] * size[1]

    if pixels > MAX_IMAGE_PIXELS:
        warnings.warn(
            "Image size (%d pixels) exceeds limit of %d pixels, "
            "could be decompression bomb DOS attack." %
            (pixels, MAX_IMAGE_PIXELS),
            DecompressionBombWarning)


def open(fp, mode="r"):
    """
    Opens and identifies the given image file.

    This is a lazy operation; this function identifies the file, but
    the file remains open and the actual image data is not read from
    the file until you try to process the data (or call the
    :py:meth:`~PIL.Image.Image.load` method).  See
    :py:func:`~PIL.Image.new`.

    :param file: A filename (string) or a file object.  The file object
       must implement :py:meth:`~file.read`, :py:meth:`~file.seek`, and
       :py:meth:`~

# --------------------------------------------------------------------
# KAYNAK: github.com/cyhwilliam/inner (puan 397.0)
def logical_xor(image1, image2):
    """Logical XOR between two images.

    .. code-block:: python

        out = ((bool(image1) != bool(image2)) % MAX)

    :rtype: :py:class:`~PIL.Image.Image`
    """

    image1.load()
    image2.load()
    return image1._new(image1.im.chop_xor(image2.im))


def blend(image1, image2, alpha):
    """Blend images using constant transparency weight. Alias for
    :py:meth:`PIL.Image.Image.blend`.

    :rtype: :py:class:`~PIL.Image.Image`
    """

    return Image.blend(image1, image2, alpha)


def composite(image1, image2, mask):
    """Create composite using transparency mask. Alias for
    :py:meth:`PIL.Image.Image.composite`.

    :rtype: :py:class:`~PIL.Image.Image`
    """

    return Image.composite(image1, image2, mask)


def offset(image, xoffset, yoffset=None):
    """Returns a copy of the image where data has been offset by the given
    dista

# --------------------------------------------------------------------
# KAYNAK: github.com/cyhwilliam/inner (puan 397.0)
def __xor__(self, other):
        return self.apply("xor", self, other)

    def __rxor__(self, other):
        return self.apply("xor", other, self)

    def __lshift__(self, other):
        return self.apply("lshift", self, other)

    def __rshift__(self, other):
        return self.apply("rshift", self, other)

    # logical
    def __eq__(self, other):
        return self.apply("eq", self, other)

    def __ne__(self, other):
        return self.apply("ne", self, other)

    def __lt__(self, other):
        return self.apply("lt", self, other)

    def __le__(self, other):
        return self.apply("le", self, other)

    def __gt__(self, other):
        return self.apply("gt", self, other)

    def __ge__(self, other):
        return self.apply("ge", self, other)


# conversions
def imagemath_int(self):
    return _Operand(self.im.convert("I"))


def imagemath_float(self):

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def resolved_owners(path):
    if '/var/lib/dpkg/info/' in path and re.search(r'\.(?:preinst|postinst|prerm|postrm|config)$', path):
        return [Path(path).name.rsplit('.', 1)[0]]
    explicit = {'/usr/bin/dpkg':['resolute-dpkg-version'],
                '/usr/bin/dpkg-deb': ['dpkg (diversion; executable from Resolute)'],
                '/usr/lib/resolute/dpkg.distrib':['dpkg'],
                '/usr/lib/resolute/dpkg-deb.distrib':['dpkg']}
    if path in explicit:
        return explicit[path]
    return owner[path]

def package_data(package):
    record = status.get(package.split(':')[0].split(' ')[0], {})
    return record.get('Source', record.get('Package', '')), record.get('Version', '')

def language(path, classification, prefix, packages):
    if classification == '脚本':
        shebang = prefix.splitlines()[0].decode('ascii','backslashreplace')
        if re.search(r'(?:^|[ /

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def test_trace_requires_order(self):
        verify_trace(TRACE)
        lines = TRACE.splitlines()
        lines[2], lines[3] = lines[3], lines[2]
        with self.assertRaisesRegex(ValueError, "0xffff3200"):
            verify_trace("\n".join(lines))


if __name__ == "__main__":
    unittest.main()

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def dump_ram(qmp, address, size, path):
    qmp.execute("pmemsave", {"val": address, "size": size, "filename": str(path)})
    data = path.read_bytes()
    require(len(data) == size, f"truncated QEMU dump at {address:#x}: {len(data)}/{size}")
    return data


def register(registers, name):
    found = re.search(rf"\b{name}\s*=\s*([0-9a-f]+)\b", registers, re.I)
    if found is None:
        raise ValueError(f"QEMU register {name} missing")
    return int(found[1], 16)


def verify_registers(registers, long_size):
    cr0, cr3, cr4, efer, rip, rsp = (
        register(registers, name) for name in ("CR0", "CR3", "CR4", "EFER", "RIP", "RSP")
    )
    require(cr0 & 0x80010001 == 0x80010001, f"CR0 lacks PG, WP or PE: {cr0:#x}")
    require(cr4 & 0x1020 == 0x20, f"CR4 must enable PAE with five-level paging off: {cr4:#x}")
    require(cr3 == TABLE_BASE, f"CR3 points outside expected PML4: {cr

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def verify_trace(trace):
    begin = 0
    for address in (0xFFFFFFF0, 0xFFFF2000, 0xFFFF3000, 0xFFFF3200, 0xFFFF3F00, 0xFFFF4000):
        marker = re.compile(rf"(?im)^0x0*{address:x}:").search(trace, begin)
        if marker is None:
            raise ValueError(f"entry {address:#x} missing after previous boot stage")
        begin = marker.end()


def verify_cpu(output):
    trace = output / "reset.trace"
    with tempfile.TemporaryDirectory(prefix="resolute-m05-") as directory:
        temp = Path(directory)
        serial = [temp / "com1", temp / "com2"]
        command = [
            os.environ.get("QEMU", "qemu-system-x86_64"),
            "-machine", "q35", "-global", "apic.vapic=off", "-accel", "tcg", "-cpu", "max",
            "-smp", "1", "-m", "32", "-nodefaults", "-display", "none", "-vga", "none",
            "-nic", "none", "-no-reboot", "-bios", str(output / "bios.bin"),

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def wait_trace(child, path, address, serial):
    end = time.monotonic() + 5
    pattern = re.compile(rb"(?im)^0x0*" + f"{address:x}".encode() + rb":")
    buffered = b""
    with path.open("rb") as log:
        while time.monotonic() < end and child.poll() is None:
            buffered += log.read(65536)
            if pattern.search(buffered):
                return
            buffered = buffered[-64:]
            if serial.exists() and serial.read_bytes() == b"F":
                raise RuntimeError("Rust firmware reported a load failure")
            time.sleep(0.015)
    raise TimeoutError(f"QEMU trace did not reach {address:#x}")


def verify_acpi(qmp, temp, output, info):
    ebda = dump_ram(qmp, 0x40E, 2, temp / "ebda")
    require(struct.unpack("<H", ebda)[0] == 0x9FC0, "unexpected EBDA segment")
    rsdp = dump_ram(qmp, 0x9FC00, 20, temp / "rsdp")
    require(rsdp[:8] == b"RSD

# --------------------------------------------------------------------
# KAYNAK: github.com/559c6b224f60/resolute-rust-vm (puan 396.5)
def section_text(path,entry):
    b=Path(path).read_bytes()
    if b[:7]!=b"\x7fELF\x02\x01\x01" or struct.unpack_from("<HH",b,16)!=(1,183):
        raise ValueError("expected AArch64 ELF relocatable")
    off,=struct.unpack_from("<Q",b,40)
    step,n,k=struct.unpack_from("<HHH",b,58)
    if step!=64 or off+n*step>len(b): raise ValueError("bad ELF section table")
    ss=[struct.unpack_from("<IIQQQQIIQQ",b,off+step*i) for i in range(n)]
    def data(s):
        if s[4]+s[5]>len(b): raise ValueError("ELF section extends beyond file")
        return b[s[4]:s[4]+s[5]]
    names=data(ss[k])
    def name(s): return names[s[0]:].split(b"\0",1)[0]
    index,code=next((i,s) for i,s in enumerate(ss) if name(s)==b".text")
    for s in ss:
        if s[1] in (4,9) and s[7]==index and s[5]: raise ValueError("unresolved text relocation")
        if s[2]&2 and s[5] and s!=code and name(s)!=b".eh_frame"

# --------------------------------------------------------------------
# KAYNAK: github.com/acuteluo/remote (puan 390.5)
def _resolve_port(cli, env_key, cfg_key, default, lo=1024, hi=65535):
    """端口: 命令行 > 环境变量 > config.json > 默认值。值不合法就退回默认。"""
    for v in (cli, os.environ.get(env_key, "")):
        v = (v or "").strip()
        if v:
            try:
                n = int(v)
                if lo <= n <= hi:
                    return n
            except ValueError:
                pass
    try:
        n = int(load_config().get(cfg_key))
        if lo <= n <= hi:
            return n
    except (TypeError, ValueError):
        pass
    return default


# 命令行参数在 main() 里解析后回填, 所以这里读的是"运行时可覆盖的初值"
_CLI_ARGS = {}
PORT = _resolve_port(None, "MEOW_PORT", "port", DEFAULT_PORT)
VNC_PORT = _resolve_port(None, "MEOW_VNC_PORT", "vncPort", DEFAULT_VNC_PORT)
BIND = (os.environ.get("MEOW_BIND") or "").strip() or DEFAULT_BIND

SESSION_TTL = 90 * 86400          # 90 天滑动过期
COOKIE_NAME = "meow_session"
WS_GUID = "25

# --------------------------------------------------------------------
# KAYNAK: github.com/acuteluo/remote (puan 390.5)
def _restore_clip_job(generation=None):
    global _clip_restore_timer, _clip_original, _clip_session_active
    with _clip_rlock:
        if generation is not None and generation != _clip_generation:
            return True, "已跳过过期的剪贴板还原"
        orig, _clip_original, _clip_restore_timer = _clip_original, None, None
        _clip_session_active = False
    if orig is None:
        return True, "无需还原"
    return clip_set(orig)


def _cancel_clip_restore():
    global _clip_restore_timer, _clip_original, _clip_generation, _clip_session_active
    with _clip_rlock:
        _clip_generation += 1
        if _clip_restore_timer is not None:
            _clip_restore_timer.cancel()
        _clip_restore_timer, _clip_original, _clip_session_active = None, None, False


def _set_clip_persistent(text):
    _cancel_clip_restore()
    return clip_set(text)


def _paste_persistent(text, combo):

# --------------------------------------------------------------------
# KAYNAK: github.com/acuteluo/remote (puan 390.5)
def _cancel_clip_restore():
    global _clip_restore_timer, _clip_original, _clip_generation, _clip_session_active
    with _clip_rlock:
        _clip_generation += 1
        if _clip_restore_timer is not None:
            _clip_restore_timer.cancel()
        _clip_restore_timer, _clip_original, _clip_session_active = None, None, False


def _set_clip_persistent(text):
    _cancel_clip_restore()
    return clip_set(text)


def _paste_persistent(text, combo):
    _cancel_clip_restore()
    return _paste_job(text, combo)


def _combo_raw(combo):
    """按给定的组合键粘贴。combo 形如 "ctrl+v" / "ctrl+shift+v" / "shift+Insert"。"""
    try:
        p = subprocess.run(["xdotool", "key", "--clearmodifiers", combo],
                           env=x_env(), capture_output=True, timeout=20)
    except (OSError, subprocess.SubprocessError) as e:
        return False, str(e)
    return p.returncode == 0, (f"已发送

# --------------------------------------------------------------------
# KAYNAK: github.com/acuteluo/remote (puan 390.5)
def _resolve_mode(mode):
    """把 'auto' 解析成具体方式。

    优先级: 当前窗口手动选过的 > 全局设置 > 终端识别 > 默认粘贴。

    **按窗口的记忆必须排在全局设置前面**。曾经反过来了, 结果全局设成 term 之后
    modeByClass 永远轮不上 —— 所有窗口(含浏览器/编辑器)都被拿去按 Ctrl+Shift+V,
    而这些应用根本不认这个键。越具体的设置越该优先。
    """
    saved = (load_config().get("modeByClass") or {}).get(_focus_key())
    if saved in ("type", "paste", "term"):
        return saved
    if mode in ("type", "paste", "term"):
        return mode
    return "term" if _focus_is_terminal() else "paste"


def _paste_combo(mode):
    """按当前窗口选择粘贴键；老 xterm 使用 Shift+Insert。"""
    if mode != "term":
        return "ctrl+v"
    cls = _focus_key()
    return "shift+Insert" if "xterm" in cls and "gnome" not in cls \
        else "ctrl+shift+v"


def _remember_mode_for_class(mode):
    """把用户这次的选择记到当前窗口类名上, 下次自动用。"""
    key = _focus_key()
    if not key:
        return
    with _cfg_lock:
        cfg = load_confi

# --------------------------------------------------------------------
# KAYNAK: github.com/acuteluo/remote (puan 390.5)
def attach():
        _hub["idle_epoch"] += 1
        if _hub["first"]:
            subscriber.put_nowait(_hub["first"])
        _hub["subs"].append(subscriber)
        return _hub["proc"], _hub["stop"], ""

    with _hub_lock:
        if usable():
            return attach()
    with _audio_lock:
        with _hub_lock:
            if usable():
                return attach()
            _hub_stop_locked()
            proc, chunks, first, err = _audio_start(src, kind=kind)
            if proc is None:
                return None, None, err
            stop = threading.Event()
            _hub.update(key=key, proc=proc, chunks=chunks, stop=stop,
                        first=first, subs=[], bytes=0, t0=time.time(),
                        gen=_hub["gen"] + 1)     # 换了一路采集 -> 世代号 +1
            result = attach()
        threading.Thread(target=_hub_fan, args=(proc, chunks, stop),

# --------------------------------------------------------------------
# KAYNAK: github.com/boilboil1069/polyglotcompiler (puan 385.0)
def patch_main(source: str) -> str:
    if MODE_MAPPING in source and LANGUAGE_NAMES in source:
        return source
    if MODE_MAPPING in source or LANGUAGE_NAMES in source:
        raise InstallError("Typora main.js contains a partial Poly patch; run --uninstall first")

    list_start = source.find("var u=[")
    list_end = source.find("].sort(", list_start)
    if list_start < 0 or list_end < 0:
        raise InstallError("unsupported Typora main.js: language autocomplete list was not found")

    source = source[:list_end] + LANGUAGE_NAMES + source[list_end:]

    mode_function_start = source.find("function g(e,t,n){", list_end)
    mode_function_end = source.find("}var v=function", mode_function_start)
    if mode_function_start < 0 or mode_function_end < 0:
        raise InstallError("unsupported Typora main.js: code-mode mapper was not found")

    default_anchor = source.rfind

# --------------------------------------------------------------------
# KAYNAK: github.com/boilboil1069/polyglotcompiler (puan 385.0)
def patch_mode_bundle(source: str, mode_source: str) -> str:
    if MODE_START in source and MODE_END in source:
        return source
    if MODE_START in source or MODE_END in source:
        raise InstallError("Typora mode.min.js contains a partial Poly patch; run --uninstall first")

    return (
        source
        + "\n"
        + MODE_START
        + "\n"
        + mode_source.rstrip()
        + "\n"
        + MODE_END
        + "\n"
    )


def unpatch_main(source: str) -> str:
    return source.replace(LANGUAGE_NAMES, "", 1).replace(MODE_MAPPING, "", 1)


def unpatch_mode_bundle(source: str) -> str:
    pattern = re.compile(
        r"\n" + re.escape(MODE_START) + r"\n.*?\n" + re.escape(MODE_END) + r"\n",
        flags=re.DOTALL,
    )
    return pattern.sub("", source, count=1)


def installation_state(main_source: str, mode_source: str) -> tuple[bool, bool]:
    main_ready

# --------------------------------------------------------------------
# KAYNAK: github.com/boilboil1069/polyglotcompiler (puan 385.0)
def unpatch_main(source: str) -> str:
    return source.replace(LANGUAGE_NAMES, "", 1).replace(MODE_MAPPING, "", 1)


def unpatch_mode_bundle(source: str) -> str:
    pattern = re.compile(
        r"\n" + re.escape(MODE_START) + r"\n.*?\n" + re.escape(MODE_END) + r"\n",
        flags=re.DOTALL,
    )
    return pattern.sub("", source, count=1)


def installation_state(main_source: str, mode_source: str) -> tuple[bool, bool]:
    main_ready = MODE_MAPPING in main_source and LANGUAGE_NAMES in main_source
    mode_ready = MODE_START in mode_source and MODE_END in mode_source
    return main_ready, mode_ready


def print_state(root: Path, main_source: str, mode_source: str) -> None:
    main_ready, mode_ready = installation_state(main_source, mode_source)
    print(f"Typora resources: {root}")
    print(f"language aliases: {'installed' if main_ready else 'not installed'}")
    print(f"CodeMi

# --------------------------------------------------------------------
# KAYNAK: github.com/boilboil1069/polyglotcompiler (puan 385.0)
def unpatch_mode_bundle(source: str) -> str:
    pattern = re.compile(
        r"\n" + re.escape(MODE_START) + r"\n.*?\n" + re.escape(MODE_END) + r"\n",
        flags=re.DOTALL,
    )
    return pattern.sub("", source, count=1)


def installation_state(main_source: str, mode_source: str) -> tuple[bool, bool]:
    main_ready = MODE_MAPPING in main_source and LANGUAGE_NAMES in main_source
    mode_ready = MODE_START in mode_source and MODE_END in mode_source
    return main_ready, mode_ready


def print_state(root: Path, main_source: str, mode_source: str) -> None:
    main_ready, mode_ready = installation_state(main_source, mode_source)
    print(f"Typora resources: {root}")
    print(f"language aliases: {'installed' if main_ready else 'not installed'}")
    print(f"CodeMirror mode:  {'installed' if mode_ready else 'not installed'}")
    if main_ready != mode_ready:
        print("state:

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def _resolve(name: str) -> set[ipaddress.IPv4Address | ipaddress.IPv6Address]:
    found: set[ipaddress.IPv4Address | ipaddress.IPv6Address] = set()
    try:
        infos = socket.getaddrinfo(name, None, proto=socket.IPPROTO_TCP)
    except OSError:
        return found
    for info in infos:
        try:
            found.add(ipaddress.ip_address(str(info[4][0]).split("%", 1)[0]))
        except ValueError:
            continue
    return found


def _host_addresses(raw: str) -> frozenset[ipaddress.IPv4Address | ipaddress.IPv6Address]:
    now = time.monotonic()
    with _hosts_lock:
        cached = _hosts_cache.get(raw)
    if cached is not None and now - cached[0] < HOSTS_TTL_SECONDS:
        return cached[1]
    found: set[ipaddress.IPv4Address | ipaddress.IPv6Address] = set()
    for name in (part.strip() for part in raw.split(",")):
        if name:
            found |= _resolve(

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def resolve_open_elements(db: Session, assignment: dict) -> list[dict]:
    """Offene Elemente (siehe _resolve_open_elements). Mit «nach dem Zurückziehen nur über den
    persönlichen Link» (Migration 0182) fallen Elemente weg, deren Abgabe die verantwortliche Person
    zurückgezogen hat: neu abgeben geht dann nur über ihren Link im Haupt-Backend."""
    elements = _resolve_open_elements(db, assignment)
    if not assignment.get("owner_resubmit_only_personal") or not elements:
        return elements
    locked = repository.withdrawn_elements(db, assignment_id=assignment["id"])
    if not locked:
        return elements
    # Gleiche Regel wie element_box_state(personal_only=True): nur bisher offene Elemente fallen weg
    return [element for element in elements if repository.element_key(element) not in locked]


def _resolve_open_elements(db: Session, assignment: dict) -> list[dict]:

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def _resolve_open_elements(db: Session, assignment: dict) -> list[dict]:
    """Liefert alle Elemente, deren (optionales) Fenster/Frist aktuell laeuft UND die nicht
    manuell geschlossen wurden. Kumulatives Modell (seit 2026-08-17): ein Element mit Status
    'submitted' bleibt sichtbar/offen fuer weitere Uploads, nur 'closed' blendet es aus."""
    today = local_today()
    # Option «nach dem Enddatum offen halten» (Migration 0173): das Ende des Fensters bzw. der
    # Stichtag schliesst nichts mehr; es gelten nur auto_close und das Schliessen von Hand.
    keep_open = bool(assignment.get("keep_open_after_end"))
    latest_status = repository.latest_status_by_element(db, assignment_id=assignment["id"])
    file_counts = repository.count_files_by_element(db, assignment_id=assignment["id"])

    elements: list[dict] = []
    sort_dates: dict[str, date | None] = {}
    if assignment["sou

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def resolve_single_element(db: Session, assignment: dict, element_ref: str) -> dict | None:
    for element in resolve_open_elements(db, assignment):
        if element["element_ref"] == element_ref:
            return element
    return None

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def decrypt_credential(token: str | None, credentials_key: str) -> str | None:
    """Kein stiller Rückfall auf Klartext (anders als secret_crypto.decrypt_secret): ein nicht
    entschlüsselbarer Wert ist hier immer ein Konfigurationsfehler."""
    if token is None or token == "":
        return None
    from cryptography.fernet import InvalidToken

    try:
        return _fernet(credentials_key).decrypt(token.encode()).decode()
    except (InvalidToken, ValueError) as exc:
        raise StorageConfigError("Zugangsdaten des Speicherprofils konnten nicht entschlüsselt werden") from exc


# --- Backends ---------------------------------------------------------------------------------


class Backend(Protocol):
    config: ProfileConfig

    def put_stream(self, namespace: str, key: str, source: BinaryIO, *, size: int | None, sha256: str, content_type: str | None) -> ObjectInfo: ...
    de

# --------------------------------------------------------------------
# KAYNAK: github.com/frissbrot/hocx (puan 379.5)
def resolve_allowed_address(host: str, port: int) -> str:
    """Löst host bei jedem Verbindungsaufbau selbst auf und liefert eine geprüfte IP. Zeigt
    eine Auflösung auf ein gesperrtes Ziel, wird die Verbindung abgelehnt (S3-009: die Prüfung
    nur bei der Eingabe liess DNS-Rebinding zu)."""
    try:
        addresses = [ipaddress.ip_address(host)]
    except ValueError:
        infos = socket.getaddrinfo(host, port, type=socket.SOCK_STREAM)
        addresses = [ipaddress.ip_address(info[4][0].split("%", 1)[0]) for info in infos]
    if not addresses:
        raise OSError(f"{host} hat keine Adresse")
    if any(_blocked_address(address) for address in addresses):
        raise OSError(f"{host} zeigt auf eine nicht erlaubte Adresse")
    return str(addresses[0])


def _pin_resolved_connections(client: Any) -> None:
    """Ersetzt die Verbindungsklassen des boto3-Clients: jede neue Ve

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def _transport_security(allowed_hosts: Sequence[str]) -> Optional[TransportSecuritySettings]:
        """Build the DNS-rebinding protection settings for the streamable-http transport."""
        if not allowed_hosts:
            return None
        return TransportSecuritySettings(
            enable_dns_rebinding_protection=True,
            allowed_hosts=list(allowed_hosts),
            allowed_origins=[f"{scheme}://{host_}" for host_ in allowed_hosts for scheme in ("http", "https")],
        )

    def _build_server(self, host: str, port: int) -> MCPServer:
        """Build the MCPServer with all tools registered and the optional authentication settings applied."""
        settings: Dict[str, Any] = {
            "title": "Scrapling",
            "version": __version__,
            "website_url": "https://scrapling.readthedocs.io/en/latest/ai/mcp-server.html",
            "icons":

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def _unpack_signature(func, signature_name=None):
    """
    Unpack TypedDict from Unpack[TypedDict] annotations in **kwargs and reconstruct the signature.

    This allows the interactive shell to show individual parameters instead of just **kwargs, similar to how IDEs display them.
    """
    try:
        sig = signature(func)
        func_name = signature_name or getattr(func, "__name__", None)

        # Check if this function has known parameters
        if func_name not in Signatures_map:
            return sig

        new_params = []
        for param in sig.parameters.values():
            if param.kind == Parameter.VAR_KEYWORD:
                # Replace **kwargs with individual keyword-only parameters
                for field_name, field_type in Signatures_map[func_name].items():
                    new_params.append(
                        Parameter(field_name, Parameter.K

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def _attach(self, context: Any) -> None:
        """Save completed responses until the context is detached or closed."""
        if not self.enabled or context in self._contexts:
            return
        capture = self._capture_async if self._asynchronous else self._capture
        listeners: Dict[str, Callable[..., Any]] = {
            "requestfinished": lambda request: capture(request, self._generation, context, listeners),
            "close": lambda *args: self._detach(context),
        }
        self._contexts[context] = listeners
        try:
            for event, listener in listeners.items():
                context.on(event, listener)
        except Exception:
            self._detach(context)

    def _capture(self, request: Any, generation: int, context: Any, listeners: Dict) -> None:
        with suppress(Exception):
            response = ResponseFactory.from_playwri

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def relocate(
        self, element: Union[Dict, HtmlElement, "Selector"], percentage: int, selector_type: Literal[True]
    ) -> "Selectors": ...

    @overload
    def relocate(
        self, element: Union[Dict, HtmlElement, "Selector"], percentage: int, selector_type: Literal[False] = False
    ) -> List[HtmlElement]: ...

    def relocate(
        self,
        element: Union[Dict, HtmlElement, "Selector"],
        percentage: int = 40,
        selector_type: bool = False,
    ) -> Union[List[HtmlElement], "Selectors"]:
        """This function will search again for the element in the page tree, used automatically on page structure change

        :param element: The element from the old page to find in this page.
        :param percentage: The minimum percentage to accept and not going lower than that. Be aware that the percentage
         calculation depends solely on the page

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def relocate(
        self, element: Union[Dict, HtmlElement, "Selector"], percentage: int, selector_type: Literal[False] = False
    ) -> List[HtmlElement]: ...

    def relocate(
        self,
        element: Union[Dict, HtmlElement, "Selector"],
        percentage: int = 40,
        selector_type: bool = False,
    ) -> Union[List[HtmlElement], "Selectors"]:
        """This function will search again for the element in the page tree, used automatically on page structure change

        :param element: The element from the old page to find in this page.
        :param percentage: The minimum percentage to accept and not going lower than that. Be aware that the percentage
         calculation depends solely on the page structure, so don't play with this number unless you must know
         what you are doing!
        :param selector_type: If True, the return result will be converte

# --------------------------------------------------------------------
# KAYNAK: github.com/d4vinci/scrapling (puan 374.0)
def relocate(
        self,
        element: Union[Dict, HtmlElement, "Selector"],
        percentage: int = 40,
        selector_type: bool = False,
    ) -> Union[List[HtmlElement], "Selectors"]:
        """This function will search again for the element in the page tree, used automatically on page structure change

        :param element: The element from the old page to find in this page.
        :param percentage: The minimum percentage to accept and not going lower than that. Be aware that the percentage
         calculation depends solely on the page structure, so don't play with this number unless you must know
         what you are doing!
        :param selector_type: If True, the return result will be converted to `Selectors` object
        :return: List of pure HTML elements that got the highest matching score or 'Selectors' object
        """
        score_table: Dict[flo

# --------------------------------------------------------------------
# KAYNAK: github.com/dt-dt001/aether01-ac101s- (puan 368.0)
def patch_source(source: str) -> tuple[str, int]:
    blocks = list(DUMMY.finditer(source))
    if len(blocks) != 1:
        raise ValueError("Expected exactly one S31 external-RAM dummy section")
    body = blocks[0].group("body")
    assignments, alignments = list(ASSIGN.finditer(body)), list(FOLLOWING_ALIGN.finditer(body))
    if len(assignments) != 1 or len(alignments) != 1:
        raise ValueError("Expected one original dummy assignment and one following page alignment")
    assignment, alignment = assignments[0], alignments[0]
    if assignment.end() > alignment.start() or body[assignment.end():alignment.start()].strip():
        raise ValueError("The SDK dummy alignment must immediately follow its assignment")
    page_text = alignment.group("page")
    page = int(page_text, 0)
    if page <= 0 or page & (page - 1):
        raise ValueError("MMU page alignment must be a positive

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def _rebuild_resource_map(data, pool_start, strings, original_rm=None):
    """
    重建 ResourceMap：按「属性名的字符串池索引」建立 资源ID 映射。

    真机实测定位的根因（关键修正）：
      Android `ResXMLTree::getAttributeNameResource(i)` 返回
      `mResIds[attr->name.index]`，即 ResourceMap 按「属性名在字符串池中的索引」
      寻址，而非按文档属性顺序。aapt 编译的清单正是这种布局
      （见 _ref/ref.apk：RM=[0x01010003,0x01010001,0x01010024]，
       分别落在 name/label/value 三个字符串索引 0/1/2 处）。

      **铁律：必须保留原包 RM，仅对新增属性名补条目。**
      原包的 RM 由 aapt 编出、权威正确（含 grantUriPermissions=0x0101001B 等
      手填字典无法覆盖的取值）。若用本地不完整字典从零重建，所有未收录的属性
      （grantUriPermissions / readPermission / 各种自定义/框架属性）会被置 0，
      严格安装器按资源 ID 匹配时认不出 → 默认 false/缺失 → 运行期崩溃。
      因此：遍历最终文档时，name 索引若在原 RM 中有非零值，直接沿用原值；
      仅当原 RM 未覆盖（真正新增的属性名）才查本地字典兜底。

      meta-data 的 android:name/value 在字符串池中本就存在，其索引在原 RM 中
      已是正确值（0x01010003 / 0x01010024），保留原 RM 即天然正确解析。
    """
    # 1. 收集 name 字符串索引 -> 资源 ID（

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def patch_manifest(manifest_data, orig_app_class, shell_app_class=config.SHELL_APP,
                   ssl_pins=None, strengthen=None, antidump=None, antifrida=None,
                   meta_orig=config.META_ORIG, meta_ssl=config.META_SSL_PINS,
                   meta_strengthen=config.META_STRENGTHEN, meta_antidump=config.META_ANTIDUMP,
                   meta_antifrida=config.META_ANTIFRIDA):
    """
    修改二进制 AndroidManifest.xml：

    1. 将 <application android:name="原始类名"> 改为 shell_app_class
    2. 在 <application> 内注入 <meta-data android:name="JG_ORIG_APP"
       android:value="原始类名"/>
    3. 删除 <application> 的 android:appComponentFactory 属性（而非设为空串）。
       华为等定制 ROM 的 PackageParser 对空串 appComponentFactory 报 "Empty class name"
       → INSTALL_PARSE_FAILED_MANIFORMED 硬失败；直接删除该属性后，框架读到
       ai.appComponentFactory == null 即用默认 AppComponentFactory，运行时行为与之前的
       "回退 DEFAULT" 完全一致（零回归），

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def _resolve_ndk():
    for env_key in ("ANDROID_NDK_HOME", "ANDROID_NDK"):
        env = os.environ.get(env_key)
        if env and os.path.isdir(env):
            return env
    return "D:/Android/AndoridSDK/ndk/25.1.8937393"

NDK = _resolve_ndk()

# OLLVM 混淆 NDK（可选，opt-in）：
# 设为“带 OLLVM 的 clang 所在 bin 目录”（如 D:/Android/AndoridSDK/ndk/27.2.../.../bin），
# 原生壳编译即改用该 clang 并附加 -fla/-sub/-bcf/-sobf 混淆 pass。
# 未设置时退回普通 NDK（25.1），行为完全不变。用途：对抗熟悉 mocika-shield 的逆向者，
# 把壳 native（解密/反调/反篡改逻辑）做控制流扁平化 + 指令替换 + 字符串加密，抬高逆向成本。
def _resolve_ollvm():
    env = os.environ.get("JGSHIELD_OLLVM_NDK_BIN")
    if not env:
        return None
    # 兼容 Git-Bash 的 /d/... 形式（原生 Python 的 os.path 不认这种 POSIX 风格），
    # 统一转成 Windows 盘符路径 D:/...，避免「目录存在却 isdir 判定为 None」而退回普通 NDK。
    if env.startswith("/") and len(env) >= 3 and env[2] == "/":
        env = env[1].upper() + ":" + env[2:]
    if os.path.isdir(env):

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def _resolve_ollvm():
    env = os.environ.get("JGSHIELD_OLLVM_NDK_BIN")
    if not env:
        return None
    # 兼容 Git-Bash 的 /d/... 形式（原生 Python 的 os.path 不认这种 POSIX 风格），
    # 统一转成 Windows 盘符路径 D:/...，避免「目录存在却 isdir 判定为 None」而退回普通 NDK。
    if env.startswith("/") and len(env) >= 3 and env[2] == "/":
        env = env[1].upper() + ":" + env[2:]
    if os.path.isdir(env):
        return env
    return None

# OLLVM pass 组合：指令替换(-sub) + 字符串加密(-sobf)。
# 实测该 OLLVM 构建(clang18)对真实壳 native 代码只有 -sub/-sobf 可用：
#   - -fla(控制流扁平化) 与 -bcf(虚假控制流) 均会令 clang 段错误(0xC0000005)，
#     崩溃点在 @jg_aes256gcm_decrypt 的 "Canonicalize natural loops"；-fla 仅 -O0 不崩但
#     生成未优化膨胀代码，不可用于生产。属 OLLVM 在该 clang 版本上的已知不稳定。
#   - 如需 -fla/-bcf，可经 JGSHIELD_OLLVM_PASSES 自行开启（在此 NDK 上大概率崩溃），或换用
#     基于更老 clang(如 14/15)的 OLLVM 构建。
# 仅启用 OLLVM 时生效。
def _resolve_ollvm_passes():
    # 默认直接返回 flag 形式（与下方解析分支一致），否则会被当成 clang 的输入

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def _resolve_ollvm_passes():
    # 默认直接返回 flag 形式（与下方解析分支一致），否则会被当成 clang 的输入文件名而编译失败
    default = ["-mllvm", "-sub", "-mllvm", "-sobf"]
    raw = os.environ.get("JGSHIELD_OLLVM_PASSES")
    if not raw:
        return default
    # 同时支持空格与逗号分隔（"sub sobf" / "sub,sobf"），避免逗号写法被当成单个无效 pass 名而静默失效
    names = [x for x in raw.replace(",", " ").split() if x]
    flags = []
    for n in names:
        flags += ["-mllvm", "-%s" % n]
    return flags

# 模块级默认（main() 每次调用会重新解析，使 GUI 重复加固 / 环境变量变更即时生效）
OLLVM_NDK_BIN = _resolve_ollvm()
OLLVM_PASS_NAMES = _resolve_ollvm_passes()

# ── 远端 OLLVM（路线 B：SSH 中转）──────────────────────────────────────────────
# 背景：Windows 当前 OLLVM NDK(clang18) 只能跑 -sub/-sobf；-fla/-bcf 在壳 native 上
# 触发 clang ICE（Canonicalize natural loops）。用户在 Ubuntu 原生编出 OLLVM14 clang
# （四件套全可用），并把该 clang 注入 NDK r25c 的 bin（覆盖 NDK 自带 clang，使 NDK 的
# aarch64-linux-android21-clang 等包装脚本改用 OLLV

# --------------------------------------------------------------------
# KAYNAK: github.com/jiangshanz/jgshield (puan 367.5)
def _resolve_ollvm_remote():
    return bool(os.environ.get("JGSHIELD_OLLVM_REMOTE"))

def _resolve_ollvm_remote_host():
    return os.environ.get("JGSHIELD_OLLVM_REMOTE_HOST", "").strip()

def _resolve_ollvm_remote_port():
    return os.environ.get("JGSHIELD_OLLVM_REMOTE_PORT", "22").strip()

def _resolve_ollvm_remote_ndk_bin():
    # 远端“已注入 OLLVM 的 NDK bin”绝对路径（Linux，无 .cmd）
    return os.environ.get("JGSHIELD_OLLVM_REMOTE_NDK_BIN", "").strip()

def _resolve_ollvm_remote_sysroot():
    """远端 NDK 的 sysroot。

    必须显式传 --sysroot：NDK 自带的 clang 有个私有补丁（按 binary 位置 bin/../sysroot
    自动定位），我们自编的 stock LLVM 没有该补丁，不给就会找不到 <android/log.h>、
    链接时找不到 -llog/-lz。默认按 <远端 NDK bin>/../sysroot 推导，可用环境变量覆盖。
    """
    return os.environ.get("JGSHIELD_OLLVM_REMOTE_SYSROOT", "").strip()


def _resolve_ollvm_remote_passes():
    # OLLVM14 四件套全可用，默认开满；可用 JGSHIELD_OLLVM_REMOTE_PASSES 覆盖
    raw = os.enviro

# --------------------------------------------------------------------
# KAYNAK: github.com/crb12546/gogoguard_dog_go2_real_code (puan 365.5)
def load_control_trace(path):
    records = []
    malformed = 0
    clean_stop = False
    try:
        handle = open(path, "r")
    except OSError:
        return records, malformed, clean_stop
    with handle:
        for line in handle:
            try:
                record = json.loads(line)
            except (TypeError, ValueError):
                malformed += 1
                continue
            if record.get("kind") == "trace_stop":
                clean_stop = True
            if record.get("kind") != "control":
                continue
            try:
                record["wall_time"] = float(record["wall_time"])
            except (KeyError, TypeError, ValueError):
                malformed += 1
                continue
            records.append(record)
    records.sort(key=lambda item: item["wall_time"])
    return records, malformed, clean_stop


def control_trace_

# --------------------------------------------------------------------
# KAYNAK: github.com/crb12546/gogoguard_dog_go2_real_code (puan 365.5)
def control_trace_audit(path, telemetry_records):
    records, malformed, clean_stop = load_control_trace(path)
    if not records:
        return {
            "available": False,
            "reason": "follower control trace is unavailable",
            "malformed_lines": malformed,
            "clean_stop": clean_stop,
        }
    all_record_count = len(records)
    startup_interlock_records = [
        record
        for record in records
        if record.get("control", {}).get(
            "motion_enabled",
            True,
        )
        is False
    ]
    motion_records = [
        record
        for record in records
        if record.get("control", {}).get(
            "motion_enabled",
            True,
        )
        is not False
    ]
    if motion_records:
        records = motion_records
    odom_to_control = []
    odom_stamp_age = []
    compute_to_trace = []

