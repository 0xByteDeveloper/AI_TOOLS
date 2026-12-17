// ============================================================================
// AVENGERS_PLUS_HARDCORE — aph_floss.cpp
// FLOSS statik çekirdeği — bayt-deseni tarayıcı (disassembler yok; desenler
// kaynakta birebir var, fonksiyon sınırı yerine 4KiB pencere kullanılır).
// ============================================================================
#include "aph_floss.hpp"
#include <cstring>
#include <algorithm>

namespace thanos {

// FLOSS ağırlıkları (features/features.py:18-22)
static const double W_LOW = 0.25, W_MEDIUM = 0.50, W_HIGH = 0.75, W_SEVERE = 1.00;

std::vector<DecoderCandidate> scanDecoderCandidates(const BinaryInfo& bin) {
    std::vector<DecoderCandidate> out;
    const size_t WIN = 4096;
    for (const auto& s : bin.sections) {
        if (!s.peExec || !s.rawsize) continue;
        size_t off = (size_t)s.rawoff;
        if (off >= bin.data.size()) continue;
        size_t lim = s.rawsize;
        if (off + lim > bin.data.size()) lim = bin.data.size() - off;
        const uint8_t* d = bin.data.data() + off;
        for (size_t base = 0; base + 64 < lim; base += WIN) {
            size_t wl = std::min(WIN, lim - base);
            if (wl < 64) break;
            const uint8_t* w = d + base;
            DecoderCandidate c;
            c.offset = off + base;
            for (size_t i = 0; i + 2 < wl; ++i) {
                uint8_t op = w[i];
                // ---- nzxor (extract.py:50-77): 30-33 + modrm; operands farkı +
                //      security-cookie (oper2 stack-reg: rm=4 SIB | rm=5 ebp/rbp) filtresi
                if (op >= 0x30 && op <= 0x33) {
                    uint8_t modrm = w[i + 1];
                    uint8_t mod = modrm >> 6, reg = (modrm >> 3) & 7, rm = modrm & 7;
                    if (mod == 3 && reg == rm) { /* xor reg,reg — sıfırlama */ }
                    else if (mod != 3 && (rm == 4 || rm == 5)) { /* security cookie */ }
                    else ++c.nzxor;
                }
                // ---- shift/rotate (extract.py:99-100): C0/C1/D0-D3 (+REX)
                else if ((op >= 0xD0 && op <= 0xD3) || op == 0xC0 || op == 0xC1) {
                    ++c.shifts;
                }
                // ---- mov [reg], reg kaydı (extract.py:102-135): 88/89, mod=0,
                //      disp=0 (mod=00), rm!=101 (rip/disp32 yok)
                else if ((op == 0x88 || op == 0x89)) {
                    uint8_t modrm = w[i + 1];
                    uint8_t mod = modrm >> 6, rm = modrm & 7;
                    if (mod == 0 && rm != 5 && rm != 4) ++c.movs;
                }
                // ---- tight loop (extract.py:140+: kısa geri-döngü)
                //      EB xx (geri) veya 74/75 xx (geri, kısa)
                else if (op == 0xEB || op == 0x74 || op == 0x75) {
                    int8_t disp = (int8_t)w[i + 1];
                    if (disp < 0 && (size_t)(-disp) <= 32) ++c.tightLoops;
                }
            }
            if (c.nzxor + c.shifts + c.movs + c.tightLoops < 3) continue;
            // ağırlıklı skor (identify.py get_function_score_weighted analogu)
            double sc_nz = std::min(1.0, c.nzxor / 10.0);
            double sc_sh = std::min(1.0, c.shifts / 10.0);
            double sc_mv = std::min(1.0, c.movs / 16.0);
            double sc_tl = c.tightLoops ? 1.0 : 0.0;
            double num = W_HIGH * sc_nz + W_MEDIUM * sc_sh + W_LOW * sc_mv + W_SEVERE * sc_tl;
            double den = W_HIGH + W_MEDIUM + W_LOW + W_SEVERE;
            c.score = num / den;
            out.push_back(c);
        }
    }
    std::sort(out.begin(), out.end(), [](const DecoderCandidate& a, const DecoderCandidate& b) {
        return a.score > b.score;
    });
    if (out.size() > 20) out.resize(20);   // FLOSS get_top_functions(count=20)
    return out;
}

// ---------------------------------------------------------------- Go stack-strings
static void pushStr(std::vector<ExtractedString>& out, const uint8_t* s, size_t len,
                    size_t fileOff, const char* origin) {
    if (len < 4) return;    // FLOSS MIN_STR_LEN = 4
    for (size_t i = 0; i < len; ++i)
        if (s[i] < 0x09 || (s[i] < 0x20 && s[i] != 0) || s[i] > 0x7E) {
            if (s[i] != 0) return;   // yazdırılabilir olmalı (sondaki \0 atlanır)
        }
    size_t n = len;
    while (n && s[n - 1] == 0) --n;
    if (n < 4) return;
    ExtractedString es;
    es.value.assign((const char*)s, n);
    es.offset = fileOff;
    es.origin = origin;
    out.push_back(std::move(es));
}

std::vector<ExtractedString> goStackStrings(const BinaryInfo& bin) {
    std::vector<ExtractedString> out;
    for (const auto& s : bin.sections) {
        if (!s.peExec || !s.rawsize) continue;
        size_t off = (size_t)s.rawoff;
        if (off >= bin.data.size()) continue;
        size_t lim = s.rawsize;
        if (off + lim > bin.data.size()) lim = bin.data.size() - off;
        const uint8_t* d = bin.data.data() + off;
        for (size_t i = 0; i < lim; ++i) {
            // ---- amd64 (extract.py:78-83) ----
            if (i + 10 <= lim && d[i] == 0x48 && (d[i+1] == 0xBA || d[i+1] == 0xB8)) {
                pushStr(out, d + i + 2, 8, off + i + 2, "go-amd64");
                i += 9;
                continue;
            }
            if (i + 8 <= lim && d[i] == 0x81 && (d[i+1] == 0x78 || d[i+1] == 0x79) && d[i+2] == 0x08) {
                pushStr(out, d + i + 3, 4, off + i + 3, "go-amd64");
                i += 6;
                continue;
            }
            if (i + 7 <= lim && d[i] == 0x66 && d[i+1] == 0x81 &&
                (d[i+2] == 0x78 || d[i+2] == 0x79) && d[i+3] == 0x0C) {
                pushStr(out, d + i + 4, 2, off + i + 4, "go-amd64");
                i += 5;
                continue;
            }
            if (i + 5 <= lim && d[i] == 0x80 && (d[i+1] == 0x78 || d[i+1] == 0x79) && d[i+2] == 0x0E) {
                pushStr(out, d + i + 3, 1, off + i + 3, "go-amd64");
                i += 3;
                continue;
            }
            // ---- i386 (extract.py:104-109) ----
            if (i + 6 <= lim && d[i] == 0x81 &&
                (d[i+1] == 0xF9 || d[i+1] == 0x38 || (d[i+1] == 0x7D && d[i+2] == 0x00) || d[i+1] == 0x3B)) {
                size_t imm = (d[i+1] == 0x7D) ? 3 : 2;
                if (i + imm + 4 <= lim) { pushStr(out, d + i + imm, 4, off + i + imm, "go-i386"); i += imm + 3; }
                continue;
            }
            if (i + 7 <= lim && d[i] == 0x66 && d[i+1] == 0x81 &&
                (d[i+2] == 0xF9 || d[i+2] == 0x7B || d[i+2] == 0x78 || d[i+2] == 0x7D)) {
                size_t imm = (d[i+2] == 0xF9) ? 3 : 4;
                if (i + imm + 2 <= lim) { pushStr(out, d + i + imm, 2, off + i + imm, "go-i386"); i += imm + 1; }
                continue;
            }
            if (i + 4 <= lim && d[i] == 0x80 &&
                ((d[i+1] == 0x7B && d[i+2] == 0x06) || (d[i+1] == 0x7D && d[i+2] == 0x06) ||
                 d[i+1] == 0xF8 || (d[i+1] == 0x78 && d[i+2] == 0x06))) {
                pushStr(out, d + i + 3, 1, off + i + 3, "go-i386");
                i += 3;
                continue;
            }
        }
        if (out.size() > 4096) break;
    }
    return out;
}

} // namespace
