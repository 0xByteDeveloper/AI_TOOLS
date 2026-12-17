// ============================================================================
// up_gm_rnc.cpp — GOD MOD — RNC (Rob Northen Compression) v1 motoru
// Kaynak: aybe/RNCUnpacker (rnc.cpp — Simon Tatham 1997, MIT) — P03 el denetimi
// Biçim (18 bayt BE başlık):
//   +0  "RNC\x01" / "RNC\x02" imza
//   +4  açılmış boyut (BE u32)   +8  paketli boyut (BE u32)
//   +12 açılmış CRC16 (BE)       +14 paketli CRC16 (BE)
//   +16 leeway                    +17 chunk sayısı
// v1: 3 Huffman tablosu (raw/dist/len) + LZ77 geri-kopya; v2: bayt-hizalı LZ.
// ============================================================================
#include "up_gm_formats.hpp"
#include <cstring>
#include <cstdio>

namespace thanos { namespace up { namespace gm {

static const uint32_t kRncSig1 = 0x524E4301u; // "RNC\001"
static const uint32_t kRncSig2 = 0x524E4302u; // "RNC\002"

// RNC CRC-16 (reflected, polinom 0xA001 — tablo Simon Tatham rnc.cpp)
static const uint16_t kRncCrcTable[256] = {
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
    0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
    0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
    0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
    0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
    0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
    0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
    0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
    0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
    0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
    0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
    0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
    0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
    0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
    0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
    0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
    0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040,
};

static uint16_t rnc_crc(const uint8_t* data, size_t len) {
    uint16_t val = 0;
    while (len--) {
        val = (uint16_t)(val ^ *data++);
        val = (uint16_t)((val >> 8) ^ kRncCrcTable[val & 0xFF]);
    }
    return val;
}

static uint32_t rnc_blong(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static uint32_t rnc_bword(const uint8_t* p) {
    return ((uint32_t)p[0] << 8) | p[1];
}
static uint32_t rnc_lword(const uint8_t* p) {
    return ((uint32_t)p[1] << 8) | p[0];
}

struct RncBitStream {
    uint32_t bitbuf;
    int bitcount;
    const uint8_t* endpos;
    const uint8_t* p;
};

struct RncHufTable {
    int num;
    struct { uint32_t code; int codelen; int value; } table[32];
};

static uint32_t rnc_mirror(uint32_t x, int n) {
    uint32_t top = 1u << (n - 1), bottom = 1;
    while (top > bottom) {
        uint32_t mask = top | bottom;
        uint32_t masked = x & mask;
        if (masked != 0 && masked != mask) x ^= mask;
        top >>= 1; bottom <<= 1;
    }
    return x;
}

static void rnc_bitread_init(RncBitStream* bs, const uint8_t* p, const uint8_t* endpos) {
    bs->bitbuf = rnc_lword(p);
    bs->bitcount = 16;
    bs->p = p;
    bs->endpos = endpos;
}

static void rnc_bitread_fix(RncBitStream* bs) {
    bs->bitcount -= 16;
    bs->bitbuf &= (1u << bs->bitcount) - 1;
    if (bs->p < bs->endpos) {
        bs->bitbuf |= (rnc_lword(bs->p) << bs->bitcount);
        bs->bitcount += 16;
    } else if (bs->p == bs->endpos) {
        bs->bitbuf |= ((uint32_t)*(bs->p) << bs->bitcount);
        bs->bitcount += 8;
    }
}

static uint32_t rnc_bit_peek(RncBitStream* bs, uint32_t mask) { return bs->bitbuf & mask; }

static void rnc_bit_advance(RncBitStream* bs, int n) {
    bs->bitbuf >>= n;
    bs->bitcount -= n;
    if (bs->bitcount < 16) {
        bs->p += 2;
        if (bs->p < bs->endpos) {
            bs->bitbuf |= (rnc_lword(bs->p) << bs->bitcount);
            bs->bitcount += 16;
        } else if (bs->p == bs->endpos) {
            bs->bitbuf |= ((uint32_t)*(bs->p) << bs->bitcount);
            bs->bitcount += 8;
        }
    }
}

static uint32_t rnc_bit_read(RncBitStream* bs, uint32_t mask, int n) {
    uint32_t result = rnc_bit_peek(bs, mask);
    rnc_bit_advance(bs, n);
    return result;
}

static void rnc_read_huftable(RncHufTable* h, RncBitStream* bs) {
    int leaflen[32];
    h->num = 0;
    int num = (int)rnc_bit_read(bs, 0x1F, 5);
    if (num == 0) return;
    int leafmax = 1;
    for (int i = 0; i < num; i++) {
        leaflen[i] = (int)rnc_bit_read(bs, 0x0F, 4);
        if (leafmax < leaflen[i]) leafmax = leaflen[i];
    }
    uint32_t codeb = 0;
    int k = 0;
    for (int i = 1; i <= leafmax; i++) {
        for (int j = 0; j < num; j++) {
            if (leaflen[j] == i) {
                h->table[k].code = rnc_mirror(codeb, i);
                h->table[k].codelen = i;
                h->table[k].value = j;
                codeb++;
                k++;
            }
        }
        codeb <<= 1;
    }
    h->num = k;
}

static int32_t rnc_huf_read(RncHufTable* h, RncBitStream* bs) {
    int i;
    for (i = 0; i < h->num; i++) {
        uint32_t mask = (1u << h->table[i].codelen) - 1;
        if (rnc_bit_peek(bs, mask) == h->table[i].code) break;
    }
    if (i == h->num) return -1;
    rnc_bit_advance(bs, h->table[i].codelen);
    uint32_t val = (uint32_t)h->table[i].value;
    if (val >= 2) {
        val = 1u << (val - 1);
        val |= rnc_bit_read(bs, val - 1, h->table[i].value - 1);
    }
    return (int32_t)val;
}

// ---- tespit: imza + başlık sağlaması + CRC doğrulaması --------------------
bool rnc_detect(const uint8_t* d, size_t n, RncResult* r) {
    RncResult dummy; RncResult& res = r ? *r : dummy;
    res = RncResult{};
    if (n < 18) return false;
    uint32_t sig = rnc_blong(d);
    if (sig != kRncSig1 && sig != kRncSig2) return false;
    res.version = (sig == kRncSig1) ? 1 : 2;
    res.rawSize = rnc_blong(d + 4);
    res.packedSize = rnc_blong(d + 8);
    res.rawCrc = (uint16_t)rnc_bword(d + 12);
    res.packedCrc = (uint16_t)rnc_bword(d + 14);
    res.leeway = d[16];
    res.chunks = d[17];
    if (res.rawSize == 0 || res.rawSize > (256u << 20)) return false;
    if (18 + res.packedSize > n) { res.truncated = true; }
    res.packedCrcValid = (!res.truncated) &&
        (rnc_crc(d + 18, res.packedSize) == res.packedCrc);
    char buf[160];
    snprintf(buf, sizeof buf, "RNC v%u — açılır %u bayt, paketli %u bayt, %u chunk, "
             "paketli-CRC %s", res.version, res.rawSize, res.packedSize, res.chunks,
             res.packedCrcValid ? "geçerli" : (res.truncated ? "kesik" : "HATALI"));
    res.detail = buf;
    res.ok = true;
    return true;
}

// ---- v1 açma (Simon Tatham algoritması — birebir port) --------------------
bool rnc1_unpack(const uint8_t* input, size_t n, Bytes& out, std::string* err) {
    if (n < 18) { if (err) *err = "başlık kesik"; return false; }
    if (rnc_blong(input) != kRncSig1) { if (err) *err = "RNC v1 imzası yok"; return false; }
    uint32_t ret_len = rnc_blong(input + 4);
    uint32_t packed_len = rnc_blong(input + 8);
    if (18 + (size_t)packed_len > n) { if (err) *err = "paketli veri kesik"; return false; }
    const uint8_t* p = input + 18;
    const uint8_t* inputend = p + packed_len;
    if (rnc_crc(p, inputend - p) != (uint16_t)rnc_bword(input + 14)) {
        if (err) *err = "paketli CRC hatası"; return false;
    }
    out.clear();
    out.reserve(ret_len);
    RncBitStream bs;
    rnc_bitread_init(&bs, p, inputend);
    rnc_bit_advance(&bs, 2); // ilk 2 bit bilinmeyen/atla
    RncHufTable raw{}, dist{}, len{};
    while (out.size() < ret_len) {
        rnc_read_huftable(&raw, &bs);
        rnc_read_huftable(&dist, &bs);
        rnc_read_huftable(&len, &bs);
        uint32_t ch_count = rnc_bit_read(&bs, 0xFFFF, 16);
        while (true) {
            int32_t length = rnc_huf_read(&raw, &bs);
            if (length < 0) { if (err) *err = "Huffman çözüm hatası (raw)"; return false; }
            if (length) {
                for (int32_t i = 0; i < length; i++) {
                    if (bs.p >= inputend) { if (err) *err = "girdi bitti"; return false; }
                    out.push_back(*(bs.p++));
                }
                rnc_bitread_fix(&bs);
            }
            if (out.size() > ret_len) { if (err) *err = "çıktı taşması"; return false; }
            if (--ch_count == 0 || ch_count > 0xFFFF) break;
            if (out.size() >= ret_len) break;
            int32_t posn = rnc_huf_read(&dist, &bs);
            if (posn < 0) { if (err) *err = "Huffman çözüm hatası (dist)"; return false; }
            posn += 1;
            int32_t length2 = rnc_huf_read(&len, &bs);
            if (length2 < 0) { if (err) *err = "Huffman çözüm hatası (len)"; return false; }
            length2 += 2;
            if ((size_t)posn > out.size()) { if (err) *err = "geri-kopya konumu sınıf dışı"; return false; }
            for (int32_t i = 0; i < length2; i++) {
                out.push_back(out[out.size() - posn]);
                if (out.size() >= ret_len) break;
            }
        }
    }
    if (out.size() != ret_len) { if (err) *err = "boyut uyuşmazlığı"; return false; }
    if (rnc_crc(out.data(), out.size()) != (uint16_t)rnc_bword(input + 12)) {
        if (err) *err = "açılmış CRC hatası"; return false;
    }
    return true;
}

}}} // namespace
