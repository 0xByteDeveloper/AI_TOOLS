// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ — ziparc.hpp
// Bağımlılıksız ZIP okuyucu + ham DEFLATE (RFC 1951) açıcı.
// K-atc__PEiD/data/rules.zip içinden YARA kurallarını okumak için
// (Python zipfile.ZipFile().read() yerine geçer — sıfır bağımlılık).
//   * Merkez-dizin (central directory) tarama
//   * Yöntem 0 (stored) ve 8 (deflate) desteği
//   * Huffman: sabit + dinamik tablolar
// ============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace ziparc {

// ---------------------------------------------------------------------------
// Ham inflate (RFC 1951) — zlib bağımlılığı yok
// ---------------------------------------------------------------------------
class Inflator {
public:
    // returns: >0 -> produced bytes appended to out; 0 -> ok end; -1 -> error
    static bool inflateRaw(const uint8_t* src, size_t srcLen, std::vector<uint8_t>& out,
                           size_t maxOut = 512u * 1024 * 1024) {
        BitReader br{src, srcLen};
        out.reserve(out.size() + srcLen * 3 + 64);
        while (true) {
            uint32_t finalBit;
            if (!br.bits(1, finalBit)) return false;
            bool finalBlock = finalBit != 0;
            uint32_t type;
            if (!br.bits(2, type)) return false;
            if (type == 0) { if (!stored(br, out, maxOut)) return false; }
            else if (type == 1) {
                if (!block(br, out, fixedLit(), fixedDist(), maxOut)) return false;
            } else if (type == 2) {
                Huff lit, dist;
                if (!dynamicTables(br, lit, dist)) return false;
                if (!block(br, out, lit, dist, maxOut)) return false;
            } else return false;
            if (finalBlock) return true;
        }
    }

private:
    struct BitReader {
        const uint8_t* p; size_t n; size_t bitPos = 0;
        bool bit(uint32_t& out) {
            size_t byteIdx = bitPos >> 3;
            if (byteIdx >= n) return false;
            out = (p[byteIdx] >> (bitPos & 7)) & 1;
            ++bitPos;
            return true;
        }
        bool bits(uint32_t k, uint32_t& out) {   // LSB-first
            out = 0;
            for (uint32_t i = 0; i < k; ++i) {
                uint32_t b;
                if (!bit(b)) return false;
                out |= b << i;
            }
            return true;
        }
        bool align() { bitPos = (bitPos + 7) & ~(size_t)7; return true; }
        size_t byteOffset() const { return bitPos >> 3; }
        bool skipToByte() { bitPos = (bitPos + 7) & ~(size_t)7; return true; }
    };

    struct Huff {
        // canonical Huffman: sembol -> kod uzunluğu
        std::vector<uint8_t> lengths;      // index = sembol
        std::vector<int32_t> count, symbol; // DEFLATE "puff" düzeni
        bool build(const std::vector<uint8_t>& lens) {
            lengths = lens;
            count.assign(16, 0);
            for (uint8_t l : lens) count[l]++;
            count[0] = 0;
            int32_t offs[16];
            offs[0] = offs[1] = 0;
            for (int l = 1; l < 15; ++l) offs[l + 1] = offs[l] + count[l];
            symbol.assign(lens.size() ? lens.size() : 1, 0);
            for (size_t s = 0; s < lens.size(); ++s)
                if (lens[s]) symbol[offs[lens[s]]++] = (int32_t)s;
            return true;
        }
        int decode(BitReader& br) const {   // -1 = hata
            int code = 0, first = 0, index = 0;
            for (int len = 1; len <= 15; ++len) {
                uint32_t b;
                if (!br.bit(b)) return -1;
                code |= (int)b;
                int cnt = count[len];
                if (code - first < cnt) return symbol[index + (code - first)];
                index += cnt; first += cnt; first <<= 1; code <<= 1;
            }
            return -1;
        }
    };

    static bool stored(BitReader& br, std::vector<uint8_t>& out, size_t maxOut) {
        br.skipToByte();
        size_t boff = br.byteOffset();
        if (boff + 4 > br.n) return false;
        uint32_t len = br.p[boff] | (br.p[boff + 1] << 8);
        uint32_t nlen = br.p[boff + 2] | (br.p[boff + 3] << 8);
        if ((len ^ 0xFFFFu) != nlen) return false;
        if (boff + 4 + len > br.n) return false;
        if (out.size() + len > maxOut) return false;
        out.insert(out.end(), br.p + boff + 4, br.p + boff + 4 + len);
        br.bitPos = (boff + 4 + len) << 3;
        return true;
    }

    static const Huff& fixedLit() {
        static Huff h = [] {
            std::vector<uint8_t> l(288);
            for (int i = 0; i < 144; ++i) l[i] = 8;
            for (int i = 144; i < 256; ++i) l[i] = 9;
            for (int i = 256; i < 280; ++i) l[i] = 7;
            for (int i = 280; i < 288; ++i) l[i] = 8;
            Huff x; x.build(l); return x;
        }();
        return h;
    }
    static const Huff& fixedDist() {
        static Huff h = [] {
            std::vector<uint8_t> l(30, 5);
            Huff x; x.build(l); return x;
        }();
        return h;
    }

    static bool dynamicTables(BitReader& br, Huff& lit, Huff& dist) {
        static const int ORDER[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
        uint32_t hlit, hdist, hclen;
        if (!br.bits(5, hlit) || !br.bits(5, hdist) || !br.bits(4, hclen)) return false;
        hlit += 257; hdist += 1; hclen += 4;
        std::vector<uint8_t> clens(19, 0);
        for (uint32_t i = 0; i < hclen; ++i) {
            uint32_t v;
            if (!br.bits(3, v)) return false;
            clens[ORDER[i]] = (uint8_t)v;
        }
        Huff clh;
        clh.build(clens);
        std::vector<uint8_t> lens(hlit + hdist, 0);
        size_t i = 0;
        while (i < lens.size()) {
            int s = clh.decode(br);
            if (s < 0) return false;
            if (s < 16) lens[i++] = (uint8_t)s;
            else if (s == 16) {
                if (i == 0) return false;
                uint32_t r;
                if (!br.bits(2, r)) return false;
                uint8_t prev = lens[i - 1];
                for (uint32_t k = 0; k < r + 3 && i < lens.size(); ++k) lens[i++] = prev;
            } else if (s == 17) {
                uint32_t r;
                if (!br.bits(3, r)) return false;
                i += r + 3;
            } else { // 18
                uint32_t r;
                if (!br.bits(7, r)) return false;
                i += r + 11;
            }
        }
        if (i > lens.size()) return false;
        std::vector<uint8_t> ll(lens.begin(), lens.begin() + hlit);
        std::vector<uint8_t> dl(lens.begin() + hlit, lens.end());
        lit.build(ll); dist.build(dl);
        return true;
    }

    static bool block(BitReader& br, std::vector<uint8_t>& out, const Huff& lit, const Huff& dist, size_t maxOut) {
        static const uint16_t LBASE[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
        static const uint16_t LEXT[29]  = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
        static const uint16_t DBASE[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
        static const uint16_t DEXT[30]  = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
        while (true) {
            int s = lit.decode(br);
            if (s < 0) return false;
            if (s < 256) {
                if (out.size() + 1 > maxOut) return false;
                out.push_back((uint8_t)s);
            } else if (s == 256) return true;
            else {
                s -= 257;
                if (s >= 29) return false;
                uint32_t extra;
                if (!br.bits(LEXT[s], extra)) return false;
                uint32_t length = LBASE[s] + extra;
                int ds = dist.decode(br);
                if (ds < 0 || ds >= 30) return false;
                if (!br.bits(DEXT[ds], extra)) return false;
                uint32_t distance = DBASE[ds] + extra;
                if (distance > out.size()) return false;
                if (out.size() + length > maxOut) return false;
                size_t src = out.size() - distance;
                for (uint32_t k = 0; k < length; ++k) out.push_back(out[src + k]);
            }
        }
    }
};

// ---------------------------------------------------------------------------
// ZIP arşiv okuyucu — merkez dizin üzerinden
// ---------------------------------------------------------------------------
struct Entry {
    std::string name;
    uint16_t method = 0;
    uint32_t crc32 = 0, csize = 0, usize = 0;
    size_t localOffset = 0;
};

inline uint32_t rd32(const uint8_t* p) { return p[0] | (p[1]<<8) | (p[2]<<16) | ((uint32_t)p[3]<<24); }
inline uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1]<<8)); }

class Archive {
public:
    std::vector<uint8_t> data;
    std::vector<Entry> entries;

    bool open(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        if (n < 0) { fclose(f); return false; }
        data.resize((size_t)n);
        size_t rd = n ? fread(data.data(), 1, (size_t)n, f) : 0;
        fclose(f);
        if (rd != (size_t)n) return false;
        return parse();
    }

    const Entry* find(const std::string& name) const {
        for (const auto& e : entries) if (e.name == name) return &e;
        return nullptr;
    }

    bool extract(const Entry& e, std::vector<uint8_t>& out) const {
        if (e.localOffset + 30 > data.size()) return false;
        const uint8_t* lh = data.data() + e.localOffset;
        if (rd32(lh) != 0x04034b50u) return false;
        uint16_t nlen = rd16(lh + 26), elen = rd16(lh + 28);
        size_t dataOff = e.localOffset + 30 + nlen + elen;
        if (dataOff + e.csize > data.size()) return false;
        out.clear();
        if (e.method == 0) {
            out.assign(data.begin() + (long)dataOff, data.begin() + (long)(dataOff + e.csize));
            return out.size() == e.usize || e.usize == 0;
        }
        if (e.method == 8) {
            if (!Inflator::inflateRaw(data.data() + dataOff, e.csize, out)) return false;
            return out.size() == e.usize;
        }
        return false;   // desteklenmeyen yöntem (bzip2/aes...)
    }

private:
    bool parse() {
        // EOCD'yi sondan tara (yorum alanı ≤ 64 KiB)
        if (data.size() < 22) return false;
        size_t scanBegin = data.size() >= 22 + 65536 ? data.size() - 22 - 65536 : 0;
        size_t eocd = (size_t)-1;
        for (size_t i = data.size() - 22 + 1; i-- > scanBegin; ) {
            if (rd32(&data[i]) == 0x06054b50u) { eocd = i; break; }
        }
        if (eocd == (size_t)-1) return false;
        uint16_t count = rd16(&data[eocd + 10]);
        uint32_t cdOff = rd32(&data[eocd + 16]);
        size_t p = cdOff;
        entries.clear();
        for (uint16_t i = 0; i < count; ++i) {
            if (p + 46 > data.size()) return false;
            if (rd32(&data[p]) != 0x02014b50u) return false;
            Entry e;
            e.method = rd16(&data[p + 10]);
            e.crc32  = rd32(&data[p + 16]);
            e.csize  = rd32(&data[p + 20]);
            e.usize  = rd32(&data[p + 24]);
            uint16_t nlen = rd16(&data[p + 28]), elen = rd16(&data[p + 30]), clen = rd16(&data[p + 32]);
            e.localOffset = rd32(&data[p + 42]);
            if (p + 46 + nlen > data.size()) return false;
            e.name.assign((const char*)&data[p + 46], nlen);
            entries.push_back(std::move(e));
            p += 46 + nlen + elen + clen;
        }
        return true;
    }
};

} // namespace ziparc
