// ============================================================================
// PackerFinderGOD — core/byteview.hpp
// SINIR KONTROLLÜ ikili görünüm (SAFE ByteView).
// Rasyonel (Bug A/C/D): üç kaynak projenin parser'larında da tespit edilen
// "önce oku, sonra kontrol et" desenini kökten kaldırır: bu görünüm üzerinden
// yapılan HER okuma, okumadan ÖNCE sınır + taşma kontrolü yapar.
// Hiçbir parser bu katmanı atlayarak ham belleğe erişmez.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace pfg {

// Taşma-güvenli aritmetik: a + b, MAX'i aşarsa false.
inline bool addOv(size_t a, size_t b, size_t& out) {
    if (a > SIZE_MAX - b) return false;
    out = a + b;
    return true;
}

class ByteView {
public:
    ByteView() : p_(nullptr), n_(0) {}
    ByteView(const uint8_t* p, size_t n) : p_(p), n_(n) {}
    explicit ByteView(const std::vector<uint8_t>& v) : p_(v.data()), n_(v.size()) {}

    size_t size()  const { return n_; }
    bool   empty() const { return n_ == 0; }
    const uint8_t* data() const { return p_; }

    // [off, off+len) aralığı tamamen görünüm içinde mi? (taşma-güvenli)
    bool inBounds(size_t off, size_t len) const {
        size_t end;
        if (!addOv(off, len, end)) return false;
        return off < n_ && end <= n_;
    }

    // Uzaklık erişimi: okunabilir değilse false; değer her zaman doldurulur.
    bool u8 (size_t off, uint8_t&  out) const { if (!inBounds(off, 1)) return false; out = p_[off];            return true; }
    bool u16(size_t off, uint16_t& out) const {
        if (!inBounds(off, 2)) return false;
        out = (uint16_t)(p_[off] | (p_[off + 1] << 8));
        return true;
    }
    bool i16(size_t off, int16_t& out) const { uint16_t t; if (!u16(off, t)) return false; out = (int16_t)t; return true; }
    bool u24(size_t off, uint32_t& out) const {
        if (!inBounds(off, 3)) return false;
        out = (uint32_t)(p_[off] | (p_[off + 1] << 8) | (p_[off + 2] << 16));
        return true;
    }
    bool u32(size_t off, uint32_t& out) const {
        if (!inBounds(off, 4)) return false;
        out = (uint32_t)(p_[off] | (p_[off + 1] << 8) | (p_[off + 2] << 16) | ((uint32_t)p_[off + 3] << 24));
        return true;
    }
    bool i32(size_t off, int32_t& out) const { uint32_t t; if (!u32(off, t)) return false; out = (int32_t)t; return true; }
    bool u64(size_t off, uint64_t& out) const {
        uint32_t lo, hi;
        // [DZ-BV] alt-okumaların dönüş değeri KONTROL EDİLİR: UBSAN/Wmaybe-uninit
        // "kullanılmadan önce başlatılmamış" uyarısını kökten kapatır.
        if (!u32(off, lo))     return false;
        if (!u32(off + 4, hi)) return false;
        out = ((uint64_t)hi << 32) | lo;
        return true;
    }
    bool i64(size_t off, int64_t& out) const { uint64_t t; if (!u64(off, t)) return false; out = (int64_t)t; return true; }

    // Değer döndüren varyantlar (sınır dışı → def döner; kullanımı önerilmez,
    // yalnızca zaten kontrol edilmiş yerlerde kısaltma için).
    uint8_t  at8 (size_t off, uint8_t  def = 0) const { uint8_t  v; return u8 (off, v) ? v : def; }
    uint16_t at16(size_t off, uint16_t def = 0) const { uint16_t v; return u16(off, v) ? v : def; }
    uint32_t at32(size_t off, uint32_t def = 0) const { uint32_t v; return u32(off, v) ? v : def; }
    uint64_t at64(size_t off, uint64_t def = 0) const { uint64_t v; return u64(off, v) ? v : def; }

    // Sınırlı alt-görünüm (geçersizse boş döner)
    ByteView sub(size_t off, size_t len) const {
        if (!inBounds(off, len)) return ByteView();
        return ByteView(p_ + off, len);
    }

    // Ham işaretçi (yalnız inBounds doğrulandıktan sonra kullanın)
    const uint8_t* ptr(size_t off) const { return p_ + off; }

    // NUL-sonlu, SINIRLI C dizgisi oku: [off, off+maxLen) içinde NUL'a kadar.
    // NUL yoksa dizgi maxLen'de kesilir (dosya sonunu asla okumaz).
    bool cstr(size_t off, size_t maxLen, std::string& out) const {
        if (off >= n_) return false;
        size_t end = (size_t)-1;
        if (!addOv(off, maxLen, end) || end > n_) end = n_;
        out.clear();
        for (size_t i = off; i < end; i++) {
            if (p_[i] == 0) { return true; }
            out.push_back((char)p_[i]);
        }
        return true;  // maxLen dolunca kesildi (NUL yok) — çağıran isterse kesinti işaretler
    }

    bool bytesEqual(size_t off, const void* sig, size_t len) const {
        if (!inBounds(off, len)) return false;
        return memcmp(p_ + off, sig, len) == 0;
    }

private:
    const uint8_t* p_;
    size_t n_;
};

} // namespace pfg
