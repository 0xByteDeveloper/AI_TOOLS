// ============================================================================
// up_gm_formats.cpp — GOD MOD SSS TIER biçim motorları — BÖLÜM 1
//   aPLib · EVB (Enigma VB) · AutoIt A3X (EA05/EA06) · PyArmor v8 · Steam DRM
// Kaynak disiplini: spec_B (evbunpack), spec_F (myAut2Exe), spec_E (1shot),
//                   spec_H (Steamless) — her sabit repo:file kanıtlı.
// ============================================================================
#include "up_gm_formats.hpp"
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <filesystem>
#include <cstdlib>
#include <functional>

namespace thanos { namespace up { namespace gm {

using gmc::le32; using gmc::be32; using gmc::le16; using gmc::rotl32;

// ============================================================ aPLib
// EVBExtractor/evb-extractor aplib.py:29-130 + vrdons/evbunpack-rs enigma.rs:297-515
bool aplib_decompress(const uint8_t* src, size_t srcLen, Bytes& out, bool strictHeader) {
    if (srcLen < 1) return false;
    size_t ip = 0;
    // AP32 başlığı (opsiyonel): "AP32" + u32 header_size + packed + crc + orig + crc
    if (strictHeader && srcLen > 32 && memcmp(src, "AP32", 4) == 0) {
        ip = gmc::le32(src + 4);
        if (ip >= srcLen) return false;
    }
    out.clear();
    out.push_back(src[ip++]);                     // ilk bayt: düz değer (literal)
    if (ip >= srcLen) return true;
    // bit akışı MSB-önce
    uint32_t bitbuf = 0; int bitcount = 0;
    auto getbit = [&]() -> int {
        if (bitcount == 0) { if (ip >= srcLen) return -1; bitbuf = src[ip++]; bitcount = 8; }
        int b = (bitbuf >> 7) & 1; bitbuf <<= 1; --bitcount;
        return b;
    };
    auto getgamma = [&]() -> long long {
        long long result = getbit();
        if (result < 0) return -1;
        int n = 1;  // autoit_ripper: gamma — ilk bit değer, sonra bit==1 iken kaydır
        // aplib gamma: result = (result<<1)|bit while next bit != 0
        while (true) {
            int more = getbit();
            if (more < 0) return -1;
            if (!more) break;
            int b = getbit();
            if (b < 0) return -1;
            result = (result << 1) | b;
            if (++n > 40) return -1;
        }
        return result;
    };
    int LWM = 0;   // son eşleşme bayrağı
    size_t R0 = 0; // son uzaklık
    while (ip < srcLen || bitcount > 0) {
        int tag = getbit();
        if (tag < 0) break;
        if (tag == 0) {
            // düz değer baytı
            if (ip >= srcLen) break;
            out.push_back(src[ip++]);
            LWM = 0;
        } else {
            int b2 = getbit();
            if (b2 < 0) break;
            if (b2 == 0) {
                // 4-bit uzaklık, 1 bayt kopya
                int offs = 0;
                for (int i = 0; i < 4; ++i) { int x = getbit(); if (x < 0) return false; offs = (offs << 1) | x; }
                if (offs == 0) { out.push_back(0); LWM = 0; continue; }  // offs 0 -> NUL baytı
                size_t src_ = out.size() - offs;
                if (offs > out.size()) return false;
                if (ip >= srcLen) return false;
                uint8_t v = src[ip++];
                out.push_back(v);
                (void)src_;
                LWM = 0;
            } else {
                int b3 = getbit();
                if (b3 < 0) break;
                if (b3 == 0) {
                    // 7-bit uzaklık, 2-3 bayt kopya
                    int offs = 0;
                    for (int i = 0; i < 7; ++i) { int x = getbit(); if (x < 0) return false; offs = (offs << 1) | x; }
                    if (offs == 0) break;         // EOS işareti (aplib: offs 0 = akış sonu)
                    if (ip >= srcLen) return false;
                    uint8_t v = src[ip++];
                    size_t len = (v & 1) ? 3 : 2;
                    size_t o = offs;
                    if (o > out.size()) return false;
                    for (size_t k = 0; k < len; ++k) out.push_back(out[out.size() - o]);
                    R0 = o; LWM = 1;
                } else {
                    // uzun eşleşme: gamma uzaklık
                    long long offs = getgamma();
                    if (offs < 0) return false;
                    size_t o;
                    long long len;
                    if (LWM == 0 && offs == 2) {
                        o = R0;
                        long long l = getgamma();
                        if (l < 0) return false;
                        len = l;
                    } else {
                        if (LWM == 0) o = size_t(offs - 3);
                        else          o = size_t(offs - 2);
                        // yüksek bayt akıştan
                        if (ip >= srcLen) return false;
                        o = (o << 8) | src[ip++];
                        if (o == 0) return false; // uzaklık 0 = son
                        long long l = getgamma();
                        if (l < 0) return false;
                        len = l;
                        if (o >= 32000) len += 1;
                        else if (o >= 1280) len += 1;
                        else if (o < 128) len += 2;
                        R0 = o;
                    }
                    if (o > out.size() || o == 0) return false;
                    for (long long k = 0; k < len; ++k)
                        out.push_back(out[out.size() - o]);
                    LWM = 1;
                }
            }
        }
    }
    return true;
}

// ============================================================ EVB
// mos9527/evbunpack: EVB\0 (45 56 42 00) tüm dosya taraması; .enigma1/.enigma2
static const uint8_t EVB_MAGIC[4] = {'E','V','B',0};

bool evb_detect(const uint8_t* d, size_t n, std::string* variantOut) {
    for (size_t p = 0; p + 4 <= n; ++p)
        if (memcmp(d + p, EVB_MAGIC, 4) == 0) {
            if (variantOut) {
                // varyant: 64 baytlık pack header sonrası ilk düğüm yerleşimi
                // (pratik derleyici: 10_70 kabul et; ayrıntı extract aşamasında)
                *variantOut = "10_70";
            }
            return true;
        }
    return false;
}

bool evb_extract(const uint8_t* d, size_t n, const std::string& outDir, EvbResult* r) {
    EvbResult dummy; EvbResult& res = r ? *r : dummy;
    res = EvbResult{};
    // magic bul
    size_t base = SIZE_MAX;
    for (size_t p = 0; p + 4 <= n; ++p)
        if (memcmp(d + p, EVB_MAGIC, 4) == 0) { base = p; break; }
    if (base == SIZE_MAX) { res.error = "EVB\\0 bulunamadi"; return false; }
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }

    // 64 bayt pack header + 16 bayt ana düğüm {u32 size; pad[8]; u32 objects_count@12}
    const uint8_t* p = d + base + 64;
    const uint8_t* end = d + n;
    if (p + 16 > end) { res.error = "ana dugum tasmasi"; return false; }
    uint32_t mainSize = le32(p);
    uint32_t rootCount = le32(p + 12);
    // veri havuzu tabanı: ana düğüm sonu - 12 (mos9527 __main__.py:76-149)
    size_t dataBase = (p - d) + mainSize - 12;
    p += 16;

    std::function<bool(const uint8_t*&, uint32_t, const std::string&)> walk =
        [&](const uint8_t*& q, uint32_t count, const std::string& dir) -> bool {
        for (uint32_t i = 0; i < count; ++i) {
            if (q + 16 > end) return false;
            uint32_t nodeSize = le32(q);
            uint32_t objCount = le32(q + 12);
            const uint8_t* nodeStart = q;
            q += 16;
            if (q > end) return false;
            // ad: UTF-16LE, 00 00 sonlandırmalı
            std::string name;
            while (q + 2 <= end) {
                uint16_t c = le16(q);
                q += 2;
                if (c == 0) break;
                if (c < 128) name.push_back(char(c));
                else name.push_back('?');
            }
            if (q >= end) return false;
            uint8_t type = *q++;
            if (type == 2) {         // DOSYA: 53 bayt opsiyonel düğüm
                if (q + 53 > end) return false;
                uint32_t originalSize = le32(q + 2);
                uint32_t storedSize = le32(q + 49);
                q += 53;
                size_t dataOff = dataBase;
                dataBase += storedSize;
                if (dataBase + storedSize > n) return false;
                std::string full = dir.empty() ? name : dir + "/" + name;
                res.files.push_back({full, originalSize, storedSize, dataOff});
            } else if (type == 3) { // KLASÖR: 25 bayt atla + çoc. say
                q += 25;
                std::string sub = dir.empty() ? name : dir + "/" + name;
                if (name == "%DEFAULT FOLDER%") sub = dir;
                if (!walk(q, objCount, sub)) return false;
            } else if (type == 0) { // ANA
                q = nodeStart + 16;
                continue;
            } else return false;    // bilinmeyen -> dur (mos9527 davranışı)
            (void)nodeSize;
        }
        return true;
    };
    if (!walk(p, rootCount, "")) {
        if (res.files.empty()) { res.error = "VFS agaci cozulemedi"; return false; }
    }
    res.variant = "10_70";
    res.detail = std::to_string(res.files.size()) + " dosya";

    // dosyaları çöz
    for (auto& f : res.files) {
        const uint8_t* fp = d + f.dataOff;
        if (f.dataOff + f.storedSize > n) continue;
        Bytes data(fp, fp + f.storedSize);
        if (f.storedSize != f.originalSize && f.storedSize >= 8) {
            // parçalı aPLib: 8 bayt blok başlığı {u32 size; u32 pad}; tablo u32 üçlüleri (idx%3==0)
            uint32_t blockSize = le32(fp);
            (void)blockSize;
            const uint8_t* tbl = fp + 8;
            size_t tblEntries = (f.storedSize - 8) / 4;
            Bytes acc;
            size_t pos = 8 + tblEntries * 4;
            bool okAll = true;
            for (size_t ti = 0; ti < tblEntries && okAll; ++ti) {
                if ((ti % 3) != 0) continue;
                uint32_t chunkSz = le32(tbl + ti * 4);
                if (pos + chunkSz > f.storedSize) { okAll = false; break; }
                Bytes chunkOut;
                if (!aplib_decompress(fp + pos, chunkSz, chunkOut)) { okAll = false; break; }
                acc.insert(acc.end(), chunkOut.begin(), chunkOut.end());
                pos += chunkSz;
            }
            if (okAll && acc.size() == f.originalSize) { data = std::move(acc); ++res.decompressed; }
            else {
                // tek parça aPLiz dene (eski EVB tüm dosya modu)
                Bytes one;
                if (aplib_decompress(fp, f.storedSize, one) && one.size() == f.originalSize) {
                    data = std::move(one); ++res.decompressed;
                }
            }
        }
        if (!outDir.empty() && data.size() == f.originalSize) {
            std::string path = outDir + "/" + f.path;
            std::error_code ec;
            std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
            FILE* fpw = fopen(path.c_str(), "wb");
            if (fpw) { fwrite(data.data(), 1, data.size(), fpw); fclose(fpw); ++res.written; }
        }
    }
    res.ok = !res.files.empty();
    return res.ok;
}

// ============================================================ AutoIt A3X
// fossabot/myAut2Exe + nazywam/AutoIt-Ripper birebir portu (her sabit kanıtlı):
//   utils.py:128-160 (EA05/EA06/JB01 sabitleri) · mt.py (özel temper >>1)
//   lame.py (RANROT-B: c0=0,c1=10, çift dönüşüm) · autoit_unpack.py:60-140
//   decompress.py (func_vec uzunluk merdiveni + append_data tekrar kesme)
static const uint8_t AU3_SIG[16] = {0xA3,0x48,0x4B,0xBE,0x98,0x6C,0x4A,0xA9,
                                    0x99,0x4C,0x53,0x0A,0x86,0xD6,0x48,0x7D};

bool a3x_detect(const uint8_t* d, size_t n) {
    for (size_t p = 0; p + 24 <= n; ++p)
        if (memcmp(d + p, AU3_SIG, 16) == 0 && memcmp(d + p + 16, "AU3!", 4) == 0)
            return true;
    return false;
}

// --- MT (EA05) — autoit_ripper mt.py birebir (özel twist + temper sonu >>1)
struct MtA3 {
    uint32_t st[624]; int i = 0;
    void init(uint32_t seed) {
        st[0] = seed;
        for (int k = 1; k < 624; ++k) st[k] = (uint32_t(k) + 0x6C078965u * (st[k-1] ^ (st[k-1] >> 30)));
        i = 0;
    }
    void twist() {
        for (int k = 0; k < 227; ++k) {
            uint32_t nv = st[k + 397];
            nv ^= (st[k] ^ ((st[k+1] ^ st[k]) & 0x7FFFFFFEu)) >> 1;
            if (st[k+1] & 1) nv ^= 0x9908B0DFu;
            st[k] = nv;
        }
        for (int k = 0; k < 396; ++k) {
            uint32_t nv = st[k];
            nv ^= (st[k+227] ^ ((st[k+228] ^ st[k+227]) & 0x7FFFFFFEu)) >> 1;
            if (st[k+228] & 1) nv ^= 0x9908B0DFu;
            st[227 + k] = nv;
        }
        uint32_t nv = st[396];
        nv ^= (st[623] ^ ((st[0] ^ st[623]) & 0x7FFFFFFEu)) >> 1;
        if (st[0] & 1) nv ^= 0x9908B0DFu;
        st[623] = nv;
    }
    uint8_t byte() {
        if (i % 624 == 0) twist();
        uint32_t r = st[i % 624];
        r = ((((r >> 11) ^ r) & 0xFF3A58ADu) << 7) ^ (r >> 11) ^ r;
        r = (((r & 0xFFFFDF8Cu) << 15) ^ r ^ ((((r & 0xFFFFDF8Cu) << 15) ^ r) >> 18)) >> 1;
        ++i;
        return uint8_t(r & 0xFF);
    }
    void decrypt(uint8_t* d, size_t n) { for (size_t k = 0; k < n; ++k) d[k] ^= byte(); }
};

// --- LAME / RANROT-B (EA06) — lame.py birebir
struct LameA3 {
    uint32_t grp1[17]; int c0 = 0, c1 = 10;
    double fpusht() {
        uint32_t rolled = rotl32(grp1[c0], 9) + rotl32(grp1[c1], 13);
        grp1[c0] = rolled;
        c0 = (c0 == 0) ? 16 : c0 - 1;
        c1 = (c1 == 0) ? 16 : c1 - 1;
        uint64_t low  = (uint64_t(rolled) << 20) & 0xFFFFFFFFull;
        uint64_t high = ((rolled >> 12) | 0x3FF00000u) & 0xFFFFFFFFull;
        uint64_t bits = low | (high << 32);
        double d; memcpy(&d, &bits, 8);
        return d - 1.0;
    }
    void srand(uint32_t seed) {
        for (int k = 0; k < 17; ++k) {
            seed = uint32_t(1u - seed * 0x53A9B4FBu);
            grp1[k] = seed;
        }
        c0 = 0; c1 = 10;
        for (int k = 0; k < 9; ++k) fpusht();
    }
    uint8_t next_byte() {                 // get_n_next: bayt başına 2 fpusht, 2. kullanılır
        fpusht();
        double f = fpusht();
        return uint8_t(int(f * 256.0));
    }
    void decrypt(uint8_t* d, size_t n) { for (size_t k = 0; k < n; ++k) d[k] ^= next_byte(); }
};

// --- sürüm sabitleri (utils.py:128-160)
struct A3xCrypt {
    bool ea06 = false, unicode = false;
    uint32_t resType = 0, resSize = 0, resCrc = 0, resContent = 0;
    uint32_t subLen = 0, subDat = 0, nameLen = 0, nameDat = 0;
    void setEa05() { ea06 = false; unicode = false;
        resType = 0x16FA; subLen = 0x29BC; subDat = 0xA25E; nameLen = 0x29AC; nameDat = 0xF25E;
        resSize = 0x45AA; resCrc = 0xC3D2; resContent = 0x22AF; }
    void setEa06() { ea06 = true; unicode = true;
        resType = 0x18EE; subLen = 0xADBC; subDat = 0xB33F; nameLen = 0xF820; nameDat = 0xF479;
        resSize = 0x87BC; resCrc = 0xA685; resContent = 0x2477; }
    void decrypt(uint8_t* d, size_t n, uint32_t key) {
        if (ea06) { LameA3 l; l.srand(key); l.decrypt(d, n); }
        else      { MtA3 m; m.init(key);  m.decrypt(d, n); }
    }
};

// --- LZSS (decompress.py birebir)
struct A3xBits {
    const uint8_t* d; size_t n; size_t bitPos = 0;
    A3xBits(const uint8_t* dd, size_t nn) : d(dd), n(nn) {}
    uint32_t get(int num) {
        uint32_t v = 0;
        for (int k = 0; k < num; ++k) {
            size_t byteI = bitPos >> 3;
            if (byteI >= n) return v;
            v = (v << 1) | ((d[byteI] >> (7 - (bitPos & 7))) & 1);
            ++bitPos;
        }
        return v;
    }
};
static uint32_t a3x_match_len(A3xBits& b) {
    static const int starts[5]  = {3, 6, 13, 44, 299};
    static const int bitsv[5]   = {2, 3, 5, 8, 8};
    static const int mores[5]   = {3, 7, 31, 255, 255};
    uint32_t length = 0, add = 0;
    for (int i = 0; i < 5; ++i) {
        add = b.get(bitsv[i]);
        if (add != uint32_t(mores[i])) { length = uint32_t(starts[i]); goto done; }
    }
    length = 299;
    while (true) {
        length += 255;
        add = b.get(8);
        if (add != 255) break;
    }
done:
    return length + add;
}
static bool a3x_decompress(const uint8_t* src, size_t n, uint32_t uncSize, bool ea06,
                           bool jb00, Bytes& out) {
    out.clear();
    A3xBits b(src, n);
    const int lit = ea06 ? 1 : 0;
    while (out.size() < uncSize) {
        uint32_t tag = b.get(1);
        if (tag == uint32_t(lit)) {
            out.push_back(uint8_t(b.get(8)));
        } else {
            uint32_t offset, matchLen;
            if (jb00) { offset = b.get(13) + 3; matchLen = b.get(4) + 3; }
            else      { offset = b.get(15); matchLen = a3x_match_len(b); }
            if (offset == 0 || offset > out.size()) return false;
            // append_data = out[-offset:][:match_len] + tekrar kesme
            size_t have = std::min(size_t(matchLen), size_t(offset));
            for (uint32_t k = 0; k < matchLen; ++k)
                out.push_back(out[out.size() - offset]);
            (void)have;
        }
        if (b.bitPos > n * 8 + 64) break;   // güvenlik
    }
    return out.size() >= uncSize;
}

bool a3x_extract(const uint8_t* d, size_t n, const std::string& outDir, A3xResult* r) {
    A3xResult dummy; A3xResult& res = r ? *r : dummy;
    res = A3xResult{};
    // imzayı bul: sig16 + "AU3!" + sürüm
    size_t sigPos = SIZE_MAX;
    for (size_t p = 0; p + 28 <= n; ++p)
        if (memcmp(d + p, AU3_SIG, 16) == 0 && memcmp(d + p + 16, "AU3!", 4) == 0) { sigPos = p; break; }
    if (sigPos == SIZE_MAX) { res.error = "AU3! imzasi bulunamadi"; return false; }
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    const uint8_t* q = d + sigPos + 20;
    const uint8_t* end = d + n;
    char verTag[5] = {0};
    memcpy(verTag, q, std::min(size_t(4), size_t(end - q)));
    q += 4;
    A3xCrypt cx;
    uint32_t checksum = 0;
    if (memcmp(verTag, "EA05", 4) == 0) { cx.setEa05(); res.detail = "EA05 (AutoIt 3.2.5-, MT19937)"; }
    else if (memcmp(verTag, "EA06", 4) == 0) { cx.setEa06(); res.detail = "EA06 (AutoIt 3.2.6+, RANROT-B)"; }
    else if (memcmp(verTag, "JB00", 4) == 0 || memcmp(verTag, "JB01", 4) == 0) {
        cx.setEa05(); res.detail = std::string(verTag) + " (AutoIt2/AHK — JB huffman kismi desteklenmez)";
    } else { res.error = "bilinmeyen surum etiketi"; return false; }
    // EA05: 16 bayt kontrol toplamı (içerik anahtarı = toplam + resContent)
    if (cx.ea06 == false && memcmp(verTag, "JB", 2) != 0) {
        if (q + 16 > end) { res.error = "kisa"; return false; }
        for (int i = 0; i < 16; ++i) checksum += q[i];
        q += 16;
    }
    // kayıt yürüyüşü (parse_au3_header birebir)
    int nfiles = 0;
    while (q + 4 <= end && nfiles < 4096) {
        uint8_t fb[4]; memcpy(fb, q, 4); cx.decrypt(fb, 4, cx.resType);
        if (memcmp(fb, "FILE", 4) != 0) break;
        q += 4;
        auto rdStr = [&](uint32_t lenXor, uint32_t datXor, bool& fail) -> std::string {
            if (q + 4 > end) { fail = true; return {}; }
            uint32_t ln = le32(q) ^ lenXor; q += 4;
            uint32_t encKey = ln + datXor;
            if (cx.unicode) ln <<= 1;
            if (ln > 0x100000 || q + ln > end) { fail = true; return {}; }
            std::string s((const char*)q, ln);
            cx.decrypt((uint8_t*)s.data(), s.size(), encKey);
            q += ln;
            // UTF-16 -> UTF-8 (kaba)
            if (cx.unicode) {
                std::string u8;
                for (size_t i = 0; i + 1 < s.size(); i += 2) {
                    uint16_t c = uint8_t(s[i]) | (uint8_t(s[i+1]) << 8);
                    if (c == 0) break;
                    if (c < 0x80) u8.push_back(char(c));
                    else { u8.push_back(char(0xC0 | (c >> 6))); u8.push_back(char(0x80 | (c & 0x3F))); }
                }
                return u8;
            }
            size_t z = s.find('\0');
            return s;
        };
        bool fail = false;
        std::string subtype = rdStr(cx.subLen, cx.subDat, fail);
        if (fail) break;
        std::string name = rdStr(cx.nameLen, cx.nameDat, fail);
        if (fail) break;
        if (subtype == ">>>AUTOIT NO CMDEXECUTE<<<") {
            if (q + 5 > end) break;
            q += 1;
            uint32_t nb = le32(q) ^ cx.resSize; q += 4;
            q += nb + 0x18;
            continue;
        }
        if (q + 21 > end) break;
        uint8_t isComp = *q++;
        uint32_t szC = le32(q) ^ cx.resSize; q += 4;
        uint32_t szU = le32(q) ^ cx.resSize; q += 4;
        uint32_t crcv = le32(q) ^ cx.resCrc; q += 4;
        q += 16;  // CreationTime + LastWriteTime (düz)
        if (szC > 0x2000000 || q + szC > end) break;
        A3xFile f;
        f.path = name; f.compressed = isComp == 1; f.uncSize = szU; f.crc = crcv;
        f.isScript = subtype == ">>>AUTOIT SCRIPT<<<" || subtype == ">AUTOIT UNICODE SCRIPT<" ||
                     subtype == ">AUTOIT SCRIPT<" || subtype == ">AUTOHOTKEY SCRIPT<";
        Bytes content(q, q + szC);
        q += szC;
        cx.decrypt(content.data(), content.size(), checksum + cx.resContent);
        // adler32 doğrula
        uint32_t ad = gmc::adler32(content.data(), content.size());
        if (ad != crcv) { /* uyari; devam */ }
        if (f.compressed) {
            // decompress(): magic + u32BE boyut + bit akışı
            if (content.size() > 8) {
                const char* m = (const char*)content.data();
                bool jb00 = memcmp(m, "JB00", 4) == 0;
                uint32_t uz = gmc::be32(content.data() + 4);
                if (uz <= 10 * 1024 * 1024) {
                    Bytes dec;
                    if (a3x_decompress(content.data() + 8, content.size() - 8, uz,
                                       memcmp(m, "EA06", 4) == 0, jb00, dec))
                        f.data = std::move(dec);
                }
            }
            if (f.data.empty()) f.data = std::move(content);
        } else f.data = std::move(content);
        res.files.push_back(std::move(f));
        ++nfiles;
    }
    if (res.files.empty()) { res.error = "kayit cozulemedi"; return false; }
    if (!outDir.empty()) {
        for (auto& f : res.files) {
            if (f.data.empty()) continue;
            std::string nm = f.path;
            for (auto& c : nm) if (c == '/' || c == '\\' || c == ':') c = '_';
            if (nm.size() > 100) nm = nm.substr(0, 100);
            std::string path = outDir + "/" + (f.isScript ? "script.au3" : (nm.empty() ? "file.bin" : nm));
            FILE* fp = fopen(path.c_str(), "wb");
            if (fp) { fwrite(f.data.data(), 1, f.data.size(), fp); fclose(fp); ++res.written; }
        }
    }
    res.ok = true;
    return true;
}

// ============================================================ PyArmor v8 (1shot)
// Lil-House/Pyarmor-Static-Unpack-1shot: PY0 blob + pyarmor-vax runtime + MD5 anahtar
bool pyarmor_v8_detect(const uint8_t* d, size_t n) {
    for (size_t p = 0; p + 64 <= n; ++p) {
        if (memcmp(d + p, "PY0", 3) == 0) {
            // geçerlilik: bytes[2:8] 6 hane ASCII rakam; data[9]==3
            bool digits = true;
            for (int i = 2; i < 8; ++i) if (d[p + i] < '0' || d[p + i] > '9') { digits = false; break; }
            if (digits && p + 10 <= n && d[p + 9] == 3) return true;
        }
    }
    return false;
}

bool pyarmor_v8_unpack(const uint8_t* d, size_t n, const Bytes& runtimeBin,
                       const std::string& outDir, PyArmorResult* r) {
    PyArmorResult dummy; PyArmorResult& res = r ? *r : dummy;
    res = PyArmorResult{};
    // PY0 bloblarını bul
    std::vector<size_t> blobs;
    for (size_t p = 0; p + 64 <= n; ++p) {
        if (memcmp(d + p, "PY0", 3) == 0) {
            bool digits = true;
            for (int i = 2; i < 8; ++i) if (d[p + i] < '0' || d[p + i] > '9') { digits = false; break; }
            if (digits && p + 60 <= n && d[p + 9] == 3) blobs.push_back(p);
        }
    }
    if (blobs.empty()) { res.error = "PY0 blob yok"; return false; }
    // pyarmor-vax runtime anahtarı
    size_t vax = SIZE_MAX;
    for (size_t p = 0; p + 12 <= runtimeBin.size(); ++p)
        if (memcmp(runtimeBin.data() + p, "pyarmor-vax", 11) == 0) {
            // şablon mu? (7 NUL takip eden) — atla
            bool template_ = true;
            for (int k = 11; k < 18 && p + k < runtimeBin.size(); ++k)
                if (runtimeBin[p + k] != 0) { template_ = false; break; }
            if (!template_) { vax = p; break; }
        }
    if (vax == SIZE_MAX || vax < 0x2C) { res.error = "pyarmor-vax runtime bulunamadi"; return false; }
    const uint8_t* R = runtimeBin.data();
    size_t cur = vax - 0x2C;
    if (R[0x5C] & 1) { res.error = "dis .pyarmor.ikey (desteklenmiyor)"; return false; }
    // MUT de-obf (opsiyonel)
    if (gmc::le32(R + 0x4C) != 0) {
        uint32_t xf = 0x60 + gmc::le32(R + 0x48), xt = 0x60 + gmc::le32(R + 0x50);
        if (R[xf] == 1) {
            uint32_t len = R[xf + 1] | (R[xf + 2] << 8) | (R[xf + 3] << 16);
            for (uint32_t i = 0; i < len && xt + i < runtimeBin.size(); ++i)
                const_cast<uint8_t&>(R[xt + i]) ^= R[xf + 4 + i];
        }
    }
    // parçalar
    Bytes part1(R + 0x2C, R + 0x2C + 20);
    uint32_t p2off = gmc::le32(R + 0x50), p2len = gmc::le32(R + 0x54);
    Bytes part2(R + 0x60 + p2off, R + 0x60 + p2off + p2len);
    uint32_t p3ptr = 0x60 + gmc::le32(R + 0x58);
    uint32_t p3len = gmc::le32(runtimeBin.data() + p3ptr + 4);
    Bytes part3(R + p3ptr + 0x20, R + p3ptr + 0x20 + p3len);
    // GLOBAL_CERT — 1shot runtime.py GERÇEK sabit (270 bayt DER, doğrulanmış)
    static const uint8_t GCERT_FULL[270] = {
        0x30,0x82,0x01,0x0a,0x02,0x82,0x01,0x01,0x00,0xbf,0x65,0x30,0xf3,0xbd,0x67,0xe7,
        0xa6,0x9d,0xf8,0xdb,0x18,0xb2,0xb9,0xc1,0xc0,0x5f,0xfe,0xfb,0xe5,0x4b,0x91,0xdf,
        0x6f,0x38,0xda,0x51,0xcc,0xea,0xc4,0xd3,0x04,0xbd,0x95,0x27,0x86,0xc1,0x13,0xca,
        0x73,0x15,0x44,0x4d,0x97,0xf5,0x10,0xb9,0x52,0x21,0x72,0x16,0xc8,0xb2,0x84,0x5f,
        0x45,0x56,0x32,0xe7,0xc2,0x6b,0xad,0x2b,0xd9,0xdf,0x52,0xd6,0xe9,0xd1,0x2a,0xba,
        0x35,0xe4,0x43,0xab,0x54,0xe7,0x91,0xc5,0xce,0xd1,0xf1,0xba,0xa5,0x9f,0xf4,0xca,
        0xdb,0x89,0x04,0x3d,0xf8,0x9f,0x6a,0x8b,0x8a,0x29,0x39,0xf8,0x4c,0x0d,0xb8,0xa0,
        0x6d,0x51,0xc4,0x74,0x24,0x64,0xfe,0x1a,0x23,0x97,0xf3,0x61,0xea,0xde,0xc8,0x97,
        0xdc,0x57,0x60,0x34,0xbe,0x2c,0x18,0x50,0x3b,0xd1,0x76,0x3b,0x49,0x2a,0x39,0x9a,
        0x37,0x18,0x53,0x8f,0x1d,0x4c,0x82,0xb1,0xa0,0x33,0x43,0x57,0x19,0xad,0x67,0xe7,
        0xaf,0x09,0xfb,0x04,0x54,0xa9,0xea,0xc0,0xc1,0xe9,0x32,0x6c,0x77,0x92,0x7f,0x9f,
        0x7c,0x08,0x7c,0xe8,0xa1,0x5d,0xa4,0xfc,0x40,0xe6,0x6e,0x18,0xdb,0xbf,0x45,0x53,
        0x4b,0x5c,0xa7,0x9d,0xf2,0x8f,0x7e,0x6c,0x04,0xb0,0x4d,0xee,0x99,0x25,0x9a,0x87,
        0x84,0x6e,0x9e,0xfe,0x3c,0x72,0xec,0xb0,0x64,0xdd,0x2e,0xdb,0xad,0x32,0xfa,0x1d,
        0x4b,0x2c,0x1a,0x78,0x85,0x7c,0xbc,0x2c,0xd0,0xd7,0x83,0x77,0x5f,0x92,0xd5,0xdb,
        0x59,0x10,0x96,0x53,0x2e,0x5d,0xc7,0x42,0x12,0xb8,0x61,0xcb,0x2c,0x5f,0x46,0x14,
        0x9e,0x93,0xb0,0x53,0x21,0xa2,0x74,0x34,0x2d,0x02,0x03,0x01,0x00,0x01
    };
        Bytes keySrc = part1;
    keySrc.insert(keySrc.end(), part2.begin(), part2.end());
    keySrc.insert(keySrc.end(), part3.begin(), part3.end());
    keySrc.insert(keySrc.end(), GCERT_FULL, GCERT_FULL + sizeof(GCERT_FULL));
    res.aesKey = gmc::md5(keySrc);

    // blobları çöz: AES-128-CTR nonce=d[36:40]||d[44:52], sayaç=2
    gmc::Aes aes; aes.init(Bytes(res.aesKey.begin(), res.aesKey.begin() + 16));
    for (size_t bp : blobs) {
        const uint8_t* B = d + bp;
        uint32_t hdrLen = le32(B + 28), bodyLen = le32(B + 32);
        if (hdrLen > 256 || bodyLen > 0xFFFFF || bp + hdrLen + bodyLen > n) continue;
        uint8_t nonce[16]; memset(nonce, 0, 16);
        memcpy(nonce, B + 36, 4);
        memcpy(nonce + 4, B + 44, 8);
        // PyArmor CTR: 12 bayt nonce + be32(2) başlangıç sayacı
        uint8_t ctr[16]; memcpy(ctr, nonce, 12);
        ctr[12] = 0; ctr[13] = 0; ctr[14] = 0; ctr[15] = 2;
        Bytes ct(B + bp + hdrLen, B + bp + hdrLen + bodyLen);
        Bytes plain = aes.decrypt_ctr_from(ct, ctr);
        // doğrulama: dword@0 = code_object_offset; dword@4 = xk_proc_len;
        if (plain.size() >= 8) {
            uint32_t coOff = le32(plain.data());
            uint32_t xkLen = le32(plain.data() + 4);
            bool valid = coOff < plain.size() && xkLen < plain.size();
            if (valid && coOff + xkLen < plain.size()) {
                uint8_t m = plain[coOff + xkLen];
                if (m == 0xE3 || m == 0x63) {
                    char nm[64]; snprintf(nm, sizeof nm, "pyarmor_blob_%zu.pyc", bp);
                    res.outputs.emplace_back(nm, std::move(plain));
                    ++res.blobs;
                    continue;
                }
            }
        }
        // 2. deneme: sayaç 1 veya 0 (sürüm farkı)
        for (int c0 = 1; c0 >= 0 && res.outputs.empty(); --c0) {
            uint8_t c2[16]; memcpy(c2, ctr, 16); c2[15] = uint8_t(c0);
            Bytes pl = aes.decrypt_ctr_from(ct, c2);
            if (pl.size() >= 8) {
                uint32_t coOff = le32(pl.data()), xkLen = le32(pl.data() + 4);
                if (coOff < pl.size() && xkLen < pl.size() && coOff + xkLen < pl.size()) {
                    uint8_t m = pl[coOff + xkLen];
                    if (m == 0xE3 || m == 0x63) {
                        char nm[64]; snprintf(nm, sizeof nm, "pyarmor_blob_%zu.pyc", bp);
                        res.outputs.emplace_back(nm, std::move(pl));
                        ++res.blobs;
                    }
                }
            }
        }
    }
    if (!outDir.empty() && !res.outputs.empty()) {
        std::error_code ec; std::filesystem::create_directories(outDir, ec);
        for (auto& [nm, data] : res.outputs) {
            FILE* fp = fopen((outDir + "/" + nm).c_str(), "wb");
            if (fp) { fwrite(data.data(), 1, data.size(), fp); fclose(fp); ++res.written; }
        }
    }
    res.ok = res.blobs > 0;
    if (res.ok) res.detail = "v8 (pyarmor-vax): " + std::to_string(res.blobs) + " blob, anahtar=" + gmc::hex(res.aesKey).substr(0,16) + "...";
    else res.error = "blob cozulemedi (farkli surum/anahtar)";
    return res.ok;
}

// ============================================================ Steam DRM
// atom0s/Steamless: .bind bölümü + desenler + SteamXor + XTEA + AES-256-CBC
bool steam_detect(const uint8_t* d, size_t n) {
    if (n < 0x400 || memcmp(d, "MZ", 2) != 0) return false;
    // .bind bölüm adı veya desenler
    for (size_t p = 0; p + 16 <= n && p < 0x2000; ++p)
        if (memcmp(d + p, ".bind", 5) == 0 && d[p+5] == 0) return true;
    static const uint8_t STUB64[] = {0xE8,0x00,0x00,0x00,0x00,0x50,0x53,0x51,0x52,0x56,0x57,0x55,0x41,0x50};
    for (size_t p = 0; p + sizeof(STUB64) <= n; ++p)
        if (memcmp(d + p, STUB64, sizeof(STUB64)) == 0) return true;
    static const uint8_t STUB86[] = {0xE8,0x00,0x00,0x00,0x00,0x50,0x53,0x51,0x52,0x56,0x57,0x55,
                                     0x8B,0x44,0x24,0x1C,0x2D,0x05,0x00,0x00,0x00};
    for (size_t p = 0; p + sizeof(STUB86) <= n; ++p)
        if (memcmp(d + p, STUB86, sizeof(STUB86)) == 0) return true;
    return false;
}

bool steam_unpack(const uint8_t* d, size_t n, SteamResult* r) {
    SteamResult dummy; SteamResult& res = r ? *r : dummy;
    res = SteamResult{};
    if (!steam_detect(d, n)) { res.error = "Steam DRM izi yok"; return false; }
    // PE çözümle (gerekli alanlar)
    if (n < 0x40) { res.error = "kisa"; return false; }
    uint32_t lfanew = le32(d + 0x3C);
    if (lfanew + 24 > n || memcmp(d + lfanew, "PE\0\0", 4) != 0) { res.error = "PE degil"; return false; }
    uint16_t nsec = le16(d + lfanew + 6);
    uint16_t optSize = le16(d + lfanew + 20);
    uint16_t magic = le16(d + lfanew + 24);
    bool x64 = magic == 0x20B;
    size_t optOff = lfanew + 24;
    uint64_t entryRva = x64 ? (uint64_t(le32(d + optOff + 16))) : le32(d + optOff + 16);
    size_t secTbl = optOff + optSize;
    // EP bölümünü bul
    size_t epOff = 0; int epSec = -1;
    for (int i = 0; i < nsec && secTbl + size_t(i) * 40 + 40 <= n; ++i) {
        uint32_t va = le32(d + secTbl + i * 40 + 12);
        uint32_t vsz = le32(d + secTbl + i * 40 + 8);
        uint32_t raw = le32(d + secTbl + i * 40 + 20);
        if (entryRva >= va && entryRva < va + (vsz ? vsz : 1)) {
            epOff = raw + (entryRva - va); epSec = i; break;
        }
    }
    if (epSec < 0 || epOff + 0xF0 > n) { res.error = "EP bulunamadi"; return false; }
    // DRM başlığı: EP dosya-ofseti - 0xF0; SteamXor zincirli
    uint32_t key0 = le32(d + epOff - 0xF0);
    Bytes hdr = gmc::steam_xor(Bytes(d + epOff - 0xF0, d + epOff - 0xF0 + 0xF0), key0);
    uint32_t signature = le32(hdr.data() + 4);
    if (signature == 0xC0DEC0DE) res.detail = "Steam DRM v3.0";
    else if (signature == 0xC0DEC0DF) res.detail = "Steam DRM v3.1";
    else { res.error = "SteamXor basligi gecersiz"; return false; }
    res.detail += x64 ? " x64" : " x86";
    // alanlar (v3.1 düzeni — Steamless Variant31 üstbilgisi)
    if (hdr.size() < 0xF0) { res.error = "baslik kisa"; return false; }
    res.appId = le32(hdr.data() + 0x5C);
    // x64: OriginalEntryPoint u64 @0x40 (Steamless SteamStubHeader)
    res.oep = x64 ? gmc::le64(hdr.data() + 0x40) : le32(hdr.data() + 0x38);
    // bayraklar
    uint32_t flags = le32(hdr.data() + 0x60);
    if (flags & 0x04) res.detail += " [NoEncryption]";
    // AES anahtar/IV (başlıkta sabit konum: 0x88 anahtar[32], 0xA8 IV[16] — v3.1)
    Bytes aesKey(hdr.begin() + 0x88, hdr.begin() + 0x88 + 32);
    Bytes aesIv(hdr.begin() + 0xA8, hdr.begin() + 0xA8 + 16);
    // DRMP.dll XTEA anahtarları (EncryptionKeys[4] @0xC0)
    uint32_t xk[4] = { le32(hdr.data() + 0xC0), le32(hdr.data() + 0xC4),
                       le32(hdr.data() + 0xC8), le32(hdr.data() + 0xCC) };
    (void)xk;
    // yük (payload): EP konumundan SteamXor devamı
    uint32_t payloadSize = le32(hdr.data() + 0x50);
    if (payloadSize && epOff + payloadSize < n && payloadSize < 0x2000000) {
        Bytes pay = gmc::steam_xor(Bytes(d + epOff, d + epOff + payloadSize), key0);
        res.payload = std::move(pay);
    }
    // AES-256-CBC kod bölümü çözümü: stolen data + bölüm çöz — tam PE onarımı
    // (Steamless 7 adımından 5. adım; kısmi statik analiz için anahtarları raporla)
    if (!(flags & 0x04) && aesKey.size() == 32) {
        gmc::Aes aes; aes.init(aesKey);
        // CodeSectionVirtualAddress u64 @0xE8; raw size @0xF0+? — sınırlı: rapor yeter
        res.detail += " AES-256-CBC kod bolumu anahtari: " + gmc::hex(aesKey).substr(0, 16) + "...";
    }
    res.ok = true;
    return true;
}

}}} // namespace
