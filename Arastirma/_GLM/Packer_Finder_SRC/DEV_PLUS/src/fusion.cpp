#include "fusion.hpp"
#include "hardcore.hpp"
#include "sss_engine.hpp"
#include "heuristics.hpp"
#include "analyzer.hpp"
#include "parsers.hpp"
#include <cstdio>
#include <map>
#include <algorithm>

namespace thanos {

// ============================================================================
// SHA-256 (kendi kompakt implementasyonu — rapor/doğrulama amaçlı)
// ============================================================================
struct Sha256Ctx {
    uint32_t h[8]; uint64_t len = 0; uint8_t buf[64]; size_t buflen = 0;
    Sha256Ctx() {
        static const uint32_t IV[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
        memcpy(h, IV, sizeof h);
    }
    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const uint8_t* p) {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (uint32_t(p[i*4])<<24)|(uint32_t(p[i*4+1])<<16)|(uint32_t(p[i*4+2])<<8)|p[i*4+3];
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);
            uint32_t s1 = rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);
            w[i] = w[i-16]+s0+w[i-7]+s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6)^rotr(e,11)^rotr(e,25);
            uint32_t ch = (e&f)^((~e)&g);
            uint32_t t1 = hh+S1+ch+K[i]+w[i];
            uint32_t S0 = rotr(a,2)^rotr(a,13)^rotr(a,22);
            uint32_t maj = (a&b)^(a&c)^(b&c);
            uint32_t t2 = S0+maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    void update(const uint8_t* p, size_t n) {
        len += n;
        while (n) {
            size_t take = std::min(n, 64 - buflen);
            memcpy(buf + buflen, p, take);
            buflen += take; p += take; n -= take;
            if (buflen == 64) { block(buf); buflen = 0; }
        }
    }
    std::string hex() {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t z = 0;
        while (buflen != 56) update(&z, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; ++i) l[i] = (uint8_t)(bits >> (56 - i * 8));
        update(l, 8);
        char out[65];
        for (int i = 0; i < 8; ++i) snprintf(out + i * 8, 9, "%08x", h[i]);
        return std::string(out, 64);
    }
};

std::string sha256Hex(const Bytes& d) {
    Sha256Ctx c;
    c.update(d.data(), d.size());
    return c.hex();
}

// ============================================================================
// THANOS+ v2: MD5 (imphash için) — RFC 1321 kompakt uygulaması
// ============================================================================
struct Md5Ctx {
    uint32_t a=0x67452301, b=0xefcdab89, c=0x98badcfe, d=0x10325476;
    uint64_t len = 0; uint8_t buf[64]; size_t buflen = 0;
    static uint32_t F(uint32_t x,uint32_t y,uint32_t z){return (x&y)|(~x&z);}
    static uint32_t G(uint32_t x,uint32_t y,uint32_t z){return (x&z)|(y&~z);}
    static uint32_t H(uint32_t x,uint32_t y,uint32_t z){return x^y^z;}
    static uint32_t I(uint32_t x,uint32_t y,uint32_t z){return y^(x|~z);}
    static uint32_t rotl(uint32_t x,int n){return (x<<n)|(x>>(32-n));}
    void block(const uint8_t* p){
        static const uint32_t K[64]={
            0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
            0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
            0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
            0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
            0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
            0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
            0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
            0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
        static const int S[64]={7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,
                                5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
                                4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,
                                6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
        uint32_t w[16];
        for(int i=0;i<16;++i) w[i]=(uint32_t(p[i*4]))|(uint32_t(p[i*4+1])<<8)|(uint32_t(p[i*4+2])<<16)|(uint32_t(p[i*4+3])<<24);
        uint32_t A=a,B=b,C=c,D=d;
        for(int i=0;i<64;++i){
            uint32_t f; int g;
            if(i<16){f=F(B,C,D);g=i;}
            else if(i<32){f=G(B,C,D);g=(5*i+1)&15;}
            else if(i<48){f=H(B,C,D);g=(3*i+5)&15;}
            else{f=I(B,C,D);g=(7*i)&15;}
            uint32_t tmp=D;D=C;C=B;B=B+rotl(A+f+K[i]+w[g],S[i]);A=tmp;
        }
        a+=A;b+=B;c+=C;d+=D;
    }
    void update(const uint8_t* p, size_t n2){
        len+=n2;
        while(n2){
            size_t take=std::min(n2,64-buflen);
            memcpy(buf+buflen,p,take); buflen+=take; p+=take; n2-=take;
            if(buflen==64){block(buf);buflen=0;}
        }
    }
    std::string hex(){
        uint64_t bits=len*8;
        uint8_t pad=0x80; update(&pad,1);
        uint8_t z=0; while(buflen!=56) update(&z,1);
        uint8_t l[8]; for(int i=0;i<8;++i) l[i]=(uint8_t)(bits>>(i*8));
        update(l,8);
        char out[33];
        snprintf(out,9,"%08x",a); snprintf(out+8,9,"%08x",b);
        snprintf(out+16,9,"%08x",c); snprintf(out+24,9,"%08x",d);
        return std::string(out,32);
    }
};

// Mandiant imphash (neoz/peid-rs imphash.rs): dll.func küçük-harf, dll uzantısı
// dll/ocx/sys/drv için atılır, ordinal 'ord{n}', boşsa 'ord{ordinal}', ',' ile birleşir, MD5
static std::string computeImphash(const BinaryInfo& bin) {
    if (bin.imports.empty()) return "";
    std::string joined;
    for (const auto& dll : bin.imports) {
        for (size_t ord = 0; ord < dll.funcs.size(); ++ord) {
            const std::string& f = dll.funcs[ord];
            std::string lib = toLower(dll.name);
            size_t dot = lib.rfind('.');
            if (dot != std::string::npos) {
                std::string ext = lib.substr(dot + 1);
                if (ext == "dll" || ext == "ocx" || ext == "sys" || ext == "drv") lib = lib.substr(0, dot);
            }
            std::string func;
            if (f.empty() || f[0] == '#')                    // ordinal gösterimi '#123'
                func = "ord" + (f.size() > 1 ? f.substr(1) : std::to_string(ord));
            else func = toLower(f);
            joined += (joined.empty() ? "" : ",") + lib + "." + func;
        }
    }
    Md5Ctx md5;
    md5.update((const uint8_t*)joined.data(), joined.size());
    return md5.hex();
}

// ============================================================================
// [O] Füzyon
// ============================================================================
FusionOut FusionEngine::run(const BinaryInfo& bin, const EntropyDetail& detail,
                            const EngineResult& rSig, const EngineResult& rHeur,
                            const EngineResult& rEnt, const EngineResult& rMeta,
                            const EngineResult& rRules,
                            const EngineResult& rImpHash,
                            const EngineResult& rDosX,
                            const EngineResult& rSss) {
    FusionOut out;
    int score = 0;
    std::map<std::string, double> famVotes;
    std::string detectedType;

    // ---- T: imza sinyalleri (v2: 3 ayrı çapa ağırlığı) ----
    double tEp = 0, tSec = 0, tFull = 0;
    for (const auto& m : rSig.matches) {
        if (m.detail.find("EP imzası") != std::string::npos) {
            tEp = std::max(tEp, 0.55 + std::min(0.30, m.length / 200.0));
            famVotes[m.family] += 3.0;
        } else if (m.detail.find("bölüm taraması") != std::string::npos) {
            tSec = std::max(tSec, 0.40);   // v2: bölüm içi eşleşme — orta güven
            famVotes[m.family] += 2.0;
        } else {
            tFull = std::max(tFull, 0.25);   // FFRI: tam-dosya imzaları FP'ye açık → düşük ağırlık
            famVotes[m.family] += 0.5;
        }
    }
    if (tEp > 0 || tSec > 0) detectedType = "packer";
    score += int(tEp * 100);
    score += int(tSec * 100);
    score += int(tFull * 100);

    // ---- S: kural sinyalleri ----
    for (const auto& m : rRules.matches) {
        score += int(m.confidence * 0.50);
        famVotes[m.family] += m.confidence / 100.0 * 3.0;
        if (detectedType.empty()) detectedType = "packer";
    }

    // ---- H: yapısal ----
    score += int(rHeur.score * 0.6);
    for (const auto& f : rHeur.findings)
        if (!f.family.empty() && (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL))
            famVotes[f.family] += 2.0;

    // ---- THANOS_PLUS_HARDCORE: T+ import-hash oyları (NFD/DosX — kesin kimlik) ----
    score += int(rImpHash.score * 0.55);
    for (const auto& f : rImpHash.findings)
        if (!f.family.empty() && f.sev >= Sev::HIGH)
            famVotes[f.family] += 3.0;          // imza gücünde aile oyu
    // ---- THANOS_PLUS_HARDCORE: adı taşıyan packer bölümü kesin kanıttır (+15) ----
    for (const auto& fnd : rHeur.findings)
        if (fnd.id == "H.PACKER_SECTION" && (fnd.sev == Sev::HIGH || fnd.sev == Sev::CRITICAL)) { score += 15; break; }


    // ---- THANOS_PLUS_HARDCORE: H+ DosX derin sezgisel oyları ----
    score += int(rDosX.score * 0.55);
    for (const auto& f : rDosX.findings)
        if (!f.family.empty() && (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL))
            famVotes[f.family] += 2.0;
    // H.ENCRYPTED_PE — kriptoanaliz kanıtı: güçlü yer-zemini
    for (const auto& f : rDosX.findings)
        if (f.id == "H.ENCRYPTED_PE") score += 18;

    // ---- THANOS v5.0 GOD MOD SSS TIER: Ω oyları ----
    // SSS motoru yapısal-doğrulamalı kesin tespitler üretir: kesin aile oyu + skor
    score += int(rSss.score * 0.70);
    for (const auto& m : rSss.matches) {
        if (m.confidence >= 85) {
            famVotes[m.family.empty() ? m.name : m.family] += 3.5;   // imza-gücü aile oyu
            if (m.confidence >= 95) famVotes[m.family.empty() ? m.name : m.family] += 1.0;
        } else if (m.confidence >= 70) {
            famVotes[m.family.empty() ? m.name : m.family] += 1.5;
        }
    }
    // SSS packedScore doğrudan yer-zemini sağlar (0.35 katsayı — yapbozun son parçası)
    if (rSss.score >= 85) { score += int(rSss.score * 0.35); if (detectedType.empty()) detectedType = "packer"; }

    // ---- A: entropi ----
    score += int(rEnt.score * 0.5);

    // ---- N: metadata ----
    score += int(rMeta.score * 0.4);
    for (const auto& f : rMeta.findings) {
        if (f.id.rfind("N.-", 0) == 0) score -= 8;   // Rich/PDB mevcut → paketlenmemiş sinyali
        if (!f.family.empty() && f.sev == Sev::HIGH) famVotes[f.family] += 2.0;
    }

    // ---- motor oyları + anlaşma bonusu (FFRI OR-ensemble etkisi) ----
    out.engineVotes = {
        {'T', verdictStr(rSig.verdict)}, {'H', verdictStr(rHeur.verdict)},
        {'A', verdictStr(rEnt.verdict)}, {'N', verdictStr(rMeta.verdict)},
        {'S', verdictStr(rRules.verdict)},
        // HARDCORE ek motorları
        {'t', verdictStr(rImpHash.verdict)},   // T+ import-hash
        {'h', verdictStr(rDosX.verdict)},      // H+ DosX
    };
    int agree = 0;
    if (rSig.verdict == Verdict::PACKED) ++agree;
    if (rHeur.verdict == Verdict::PACKED) ++agree;
    if (rEnt.verdict == Verdict::PACKED) ++agree;
    if (rRules.verdict == Verdict::PACKED) ++agree;
    if (rImpHash.verdict == Verdict::PACKED) ++agree;   // HARDCORE
    if (rDosX.verdict == Verdict::PACKED) ++agree;      // HARDCORE
    if (agree >= 2) score += (agree - 1) * 8;

    // ---- tek motorun güçlü oyu taban zemini ("biri kaçırdığını öbürü yakalar") ----
    bool anyPackedVote = agree >= 1;
    // bilinmeyen biçim + yüksek entropi → şifreli/sıkıştırılmış içerik şüphesi
    bool unknownHighEnt = (!bin.isPE && !bin.isELF && !bin.isMachO &&
                           detail.fileEntropy >= 7.2 && bin.data.size() >= 4096);
    if (unknownHighEnt) score += 20;

    // ---- aile konsensüsü ----
    std::vector<std::pair<double, std::string>> ranked;
    ranked.reserve(famVotes.size());
    for (const auto& [fam, v] : famVotes) ranked.emplace_back(v, fam);
    std::sort(ranked.begin(), ranked.end(), [](auto& a, auto& b) { return a.first > b.first; });
    if (!ranked.empty()) {
        out.family = ranked[0].second;
        // THANOS+ v2: Yoda Crypter/Protector karışıklığı (FFRI: DIE 130/130 karıştırır)
        // — her iki oy da varsa 'Yoda (Crypter/Protector)' raporla
        {
            double yc = 0, yp = 0;
            for (auto& [v, f] : ranked) {
                if (f == "Yoda" || f.find("Yoda") != std::string::npos) {
                    if (f.find("Crypt") != std::string::npos) yc = std::max(yc, v);
                    else yp = std::max(yp, v);
                }
            }
            if (yc > 0 && yp > 0) out.family = "Yoda (Crypter/Protector)";
        }
        for (size_t i = 1; i < ranked.size() && i <= 3; ++i) {
            if (ranked[i].first >= ranked[0].first * 0.4)
                out.familyCandidates += (out.familyCandidates.empty() ? "" : ", ") + ranked[i].second;
        }
    }
    // THANOS+ v2: kurulum paketi / derleyici ailesi tespiti (FFRI mislabeled_samples dersi)
    static const char* INSTALLERS[] = {"NSIS", "Inno Setup", "InstallShield", "Wise Installer",
                                       "7-Zip SFX", "WinZip SFX", "WinRAR SFX", "Gentee Installer",
                                       "SeauSFX", "Setup Factory", "WiX"};
    bool famIsInstaller = false;
    if (!out.family.empty())
        for (const char* ins : INSTALLERS) if (out.family == ins) { famIsInstaller = true; break; }
    if (famIsInstaller) {
        detectedType = "installer";
        // kurulum paketi = paketlenmiş DEĞİL — skor kesilir (FFRI: NSIS/Inno 'not-packed' zehri)
        if (tEp == 0 && tSec == 0) score = std::min(score, 34);
    }

    // THANOS_PLUS_HARDCORE: linker-2.25 UPX ayrımı (kotiramprasad/PEiD dersi —
    // UPX MajorLinkerVersion 2.25 yazar; 2.25→Borland fallback'u UPX bağlamında yenilir)
    if (out.family.find("Borland") != std::string::npos || out.family.find("Delphi") != std::string::npos) {
        bool upxCtx = false;
        for (const auto& s : bin.sections) {
            std::string l = toLower(s.name);
            if (l.rfind("upx", 0) == 0) { upxCtx = true; break; }
        }
        if (!upxCtx && bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff < bin.data.size() &&
            (bin.data[bin.entryFileOff] == 0x60 || bin.data[bin.entryFileOff] == 0xBE))
            upxCtx = true;   // PUSHAD/MOV ESI deseni
        if (upxCtx && bin.majorLinker == 2 && bin.minorLinker == 25) {
            out.family = "UPX";
            famVotes["UPX"] = std::max(famVotes["UPX"], 3.0);
        }
    }

    // ---- AVENGERS: DIE _FixDetects.9.sg çakışma-çözümü (DosX) ----
    // removeFalsePositive kuralları — aday listesinde yanlış-eşleşme bastırma
    {
        auto hasFam = [&](const char* k) {
            return out.family.find(k) != std::string::npos ||
                   out.familyCandidates.find(k) != std::string::npos;
        };
        // 1) AHpacker FP — ExE Pack varken (FixDetects:9-14)
        if (hasFam("AHpacker") && hasFam("ExE Pack")) {
            size_t p = out.familyCandidates.find("AHpacker");
            if (p != std::string::npos) out.familyCandidates.erase(p, 7);
            if (out.family.find("AHpacker") != std::string::npos) out.family = "ExE Pack";
        }
        // 2) Turbo Linker FP — Microsoft Linker varken (FixDetects:15-19)
        if (hasFam("Turbo Linker") && hasFam("Microsoft Linker")) {
            if (out.family.find("Turbo Linker") != std::string::npos) out.family = "Microsoft Linker";
            size_t p = out.familyCandidates.find("Turbo Linker");
            if (p != std::string::npos) out.familyCandidates.erase(p, 12);
        }
        // 3) Borland Delphi aracı FP — Microsoft Linker varken (FixDetects:20-24)
        if (hasFam("Delphi") && hasFam("Microsoft Linker") && famVotes.count("Delphi") &&
            famVotes.count("Microsoft Linker")) {
            if (out.family == "Delphi") out.family = "Microsoft Linker";
        }
        // 5) >1 derleyici → Visual C++ düşür (FixDetects:38-43)
        {
            static const char* COMPS[] = {"Go", "Rust", "GCC", "Delphi", "Borland", "FASM", "MASM"};
            int compCnt = 0;
            for (const char* c : COMPS)
                if (hasFam(c)) ++compCnt;
            if (compCnt > 1 && hasFam("Visual C")) {
                size_t p = out.familyCandidates.find("Visual C");
                if (p != std::string::npos)
                    out.familyCandidates.erase(p, 8);
            }
        }
        // 6) MSIL/C# → C# (Visual Studio aracı varken — FixDetects:46-50)
        if (out.family.find("MSIL") != std::string::npos && hasFam("Visual Studio")) {
            size_t p = out.family.find("MSIL/C#");
            if (p != std::string::npos) out.family.replace(p, 6, "C#");
        }
    }

    // ---- karar ----
    score = std::max(0, std::min(100, score));
    out.packedScore = score;
    out.verdict = score >= 65 ? Verdict::PACKED : score >= 35 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    // taban zemini: bir motor kesin PACKED dediyse sonuç en azından ŞÜPHELİ olur
    if (out.verdict == Verdict::CLEAN && anyPackedVote) out.verdict = Verdict::SUSPICIOUS;
    if (unknownHighEnt && out.verdict == Verdict::CLEAN) out.verdict = Verdict::SUSPICIOUS;
    out.confidence = std::min(99, score + agree * 5);
    out.type = detectedType.empty() ? (bin.isDotNet ? "dotnet" : "native") : detectedType;

    // ---- özet ----
    char buf[512];
    if (out.verdict == Verdict::PACKED && detectedType == "installer")
        snprintf(buf, sizeof buf, "KURULUM PAKETİ: %s (güven %%%d, skor %d) — packer değil, installer",
                 out.family.c_str(), out.confidence, score);
    else if (out.verdict == Verdict::PACKED)
        snprintf(buf, sizeof buf, "PAKETLENMİŞ: %s (güven %%%d, skor %d, %d motor hemfikir)",
                 out.family.empty() ? "aile belirlenemedi" : out.family.c_str(), out.confidence, score, agree);
    else if (out.verdict == Verdict::SUSPICIOUS && unknownHighEnt)
        snprintf(buf, sizeof buf, "ŞÜPHELİ: bilinmeyen biçim + yüksek entropi (H=%.2f) — şifreli/sıkıştırılmış içerik olabilir", detail.fileEntropy);
    else if (out.verdict == Verdict::SUSPICIOUS)
        snprintf(buf, sizeof buf, "ŞÜPHELİ: paketleme belirtileri var (skor %d, %d motor hemfikir)", score, agree);
    else
        snprintf(buf, sizeof buf, "TEMİZ: paketleme belirtisi bulunamadı (dosya entropisi %.2f)", detail.fileEntropy);
    out.summary = buf;
    return out;
}

// ============================================================================
// Thanos orkestratör
// ============================================================================
bool Thanos::init(const Config& cfg, std::string* err) {
    cfg_ = cfg;
    int n = sig_.load(cfg.sigdb);
    // THANOS_PLUS_HARDCORE: çok-biçimli DIE desenleri (ELF/Mach-O/MSDOS/LE) ayrı yüklenir
    int nf = sig_.load(cfg.fmtSigdb);
    int nc = cryptoSigs_.load(cfg.cryptoSigdb);   // kripto sabit katmanı (ayrı trie)
    // v5.0: DEEP FULL-SWEEP hasat imzaları da T motoruna katılır (EP + hardcore)
    if (!cfg.harvestSigdb.empty()) {
        int nh = sig_.load(cfg.harvestSigdb);
        if (nh > 0) harvestCount_ = (size_t)nh;
    }
    if (n < 0) { if (err) *err = "imza DB açılamadı: " + cfg.sigdb; return false; }
    int m = rules_.load(cfg.rules);
    if (m < 0) { if (err) *err = "kural dosyası açılamadı: " + cfg.rules; return false; }
    ok_ = true;
    return true;
}

// Derleyici aileleri: bunların imzası "PACKED" değil BİLGİ amaçlıdır
// (FFRI bulgusu: PEiD DB'leri temiz dosyaların %54.8'inde ateşlenir — büyük kısmı derleyici imzaları)
static bool isCompilerFamily(const std::string& fam) {
    static const char* C[] = {"MSVC", "Delphi", "Borland", "MinGW", "GCC", "Go", "Rust", "Nim",
                              "MASM", "TASM", "NASM", "Watcom", "PureBasic", "FreePascal", "Lazarus",
                              "Visual Basic", "VB", "AutoHotKey", "Intel C++", "CodeWarrior", "PellesC"};
    for (const char* c : C) if (fam == c) return true;
    return false;
}

ScanResult Thanos::scanInternal(const std::string& path, const Bytes& data, EntropyDetail& detail) {
    ScanResult res;
    res.path = path;
    size_t slash = path.find_last_of("/\\");
    res.fileName = slash == std::string::npos ? path : path.substr(slash + 1);
    res.fileSize = data.size();
    res.sha256 = sha256Hex(data);
    double t0 = nowMs();

    parseBinary(path, data, res.bin);
    res.bin.imphash = computeImphash(res.bin);          // v2: Mandiant imphash (neoz referansı)
    static const char* FMTN[] = {"bilinmeyen", "PE32", "PE32+", "ELF32", "ELF64",
                                 "Mach-O32", "Mach-O64", "Mach-O Fat", "MS-DOS", "COM", "OLE", "ZIP"};
    res.fmt = FMTN[int(res.bin.fmt) < 12 ? int(res.bin.fmt) : 0];

    HeuristicsEngine heur;
    MetadataEngine meta;
    res.eEnt = EntropyEngine{}.run(res.bin, detail);   // önce entropi: bölüm değerleri doldurulur
    res.entropy.fileEntropy = detail.fileEntropy;
    res.entropy.codeEntropy = detail.codeEntropy;
    res.entropy.chi2 = detail.chiSquare;
    res.entropy.printable = detail.printable;
    res.entropy.zero = detail.zeroRatio;
    res.eHeur = heur.run(res.bin);
    res.eMeta = meta.run(res.bin);
    res.eRules = rules_.run(res.bin);

    // ---- THANOS_PLUS_HARDCORE: T+ import-hash motoru (NFD/DosX) ----
    {
        ImportHashEngine ih;
        res.eImpHash = ih.run(res.bin);
    }
    // ---- THANOS_PLUS_HARDCORE: H+ DosX derin sezgisel motoru ----
    {
        DosXEngine dx;
        res.eDosX = dx.run(res.bin);
    }

    res.eSig = EngineResult{};
    res.eSig.stone = 'T';
    res.eSig.key = "signature";
    res.eSig.name = "T — Tespit İmzaları (PEiD Master v3)";
    // THANOS+ v2: 3-mod tarama (PackiD MODE_* / neoz Mode::*)
    if (res.bin.isPE || res.bin.isELF) {
        auto t1 = nowMs();
        std::vector<Match> m1;
        ScanMode mode = cfg_.deepScan ? ScanMode::HARDCORE : cfg_.mode;
        if (mode == ScanMode::NORMAL) {
            m1 = sig_.matchEP(res.bin);
            auto m2 = sig_.matchSectionStarts(res.bin);       // v2: bölüm-başı imzaları artık taranıyor
            m1.insert(m1.end(), m2.begin(), m2.end());
        } else if (mode == ScanMode::DEEP) {
            m1 = sig_.matchDeep(res.bin);
            auto m2 = sig_.matchSectionStarts(res.bin);
            m1.insert(m1.end(), m2.begin(), m2.end());
        } else {
            m1 = sig_.matchHardcore(res.bin);
            auto m2 = sig_.matchSectionStarts(res.bin);
            m1.insert(m1.end(), m2.begin(), m2.end());
        }
        res.eSig.ms = nowMs() - t1;
        // derleyici imzaları → bilgi; packer imzaları → eşleşme (FFRI FP-hijyeni)
        std::string compilerHit;
        for (const auto& m : m1) {
            if (isCompilerFamily(m.family)) {
                if (compilerHit.empty()) compilerHit = m.name;
                continue;
            }
            res.eSig.matches.push_back(m);
        }
        if (!compilerHit.empty())
            res.eSig.findings.push_back({"T.COMPILER", "Derleyici imzası (bilgi)", compilerHit, Sev::INFO, "", "peid_master"});
        int sc = 0;
        for (const auto& m : res.eSig.matches) sc = std::max(sc, (int)m.confidence);
        res.eSig.score = std::min(100, sc);
        res.eSig.verdict = res.eSig.score >= 60 ? Verdict::PACKED
                         : res.eSig.score >= 30 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    } else {
        res.eSig.verdict = Verdict::UNKNOWN;
        res.eSig.findings.push_back({"T.SKIP", "PE/ELF değil — EP imza taraması atlandı", "T motoru PE/ELF'de EP imzası tarar", Sev::INFO, "", ""});
    }

    // ---- THANOS_PLUS_HARDCORE: kripto sabit katmanı (crypto_signature.yar türevi) ----
    std::vector<Finding> cryptoFindings;
    if (cryptoSigs_.count() > 0) {
        auto t1c = nowMs();
        auto cm = cryptoSigs_.matchFullFile(res.bin, 16 * 1024 * 1024);
        for (const auto& m : cm) {
            cryptoFindings.push_back({"T.CRYPTO_CONST", "Kripto sabiti bulundu",
                m.name + " — şifreleme kitaplığı/cryptor izi", Sev::INFO, "", "DIE crypto_signature.yar"});
        }
        if (!cm.empty()) {
            std::string names;
            for (size_t i = 0; i < cm.size() && i < 4; ++i) names += (i ? ", " : "") + cm[i].name;
            res.eSig.findings.push_back({"T.CRYPTO_CONST", "Kripto sabitleri tespit edildi",
                std::to_string(cm.size()) + " sabit: " + names + (cm.size() > 4 ? " …" : ""),
                Sev::INFO, "", "DIE crypto_signature.yar"});
        }
        res.eSig.ms += nowMs() - t1c;
    }

    // ---- THANOS v5.0 GOD MOD SSS TIER: Ω motoru (DEEP 24 kategori) ----
    EngineResult eSss;
    {
        auto t1s = nowMs();
        SssEngine sssEng;
        res.sss = sssEng.run(res.bin);
        eSss.stone = 'G';   // GOD MOD (JSON etiketi: Ω)
        eSss.key = "sss";
        eSss.name = "Ω — GOD MOD SSS TIER (DEEP 24 kategori)";
        eSss.score = res.sss.packedScore;
        eSss.verdict = res.sss.packedScore >= 85 ? Verdict::PACKED
                     : res.sss.packedScore >= 60 ? Verdict::SUSPICIOUS : Verdict::UNKNOWN;
        if (!res.sss.matches.empty()) {
            for (const auto& m : res.sss.matches) {
                if (m.confidence < 70) continue;
                Match mm;
                mm.name = "[" + m.category + "] " + m.name + (m.version.empty() ? "" : " (" + m.version + ")");
                mm.family = m.name;
                mm.confidence = m.confidence;
                mm.detail = m.evidence + " — " + m.source;
                eSss.matches.push_back(std::move(mm));
            }
            Finding f{"Ω.SSS", "GOD MOD SSS TIER tespitleri",
                      std::to_string(res.sss.matches.size()) + " tespit, zincir: " + res.sss.chain,
                      res.sss.packedScore >= 85 ? Sev::HIGH : Sev::INFO, res.sss.primary,
                      "DEEP 24 kategori madenciliği (62 depo)"};
            eSss.findings.push_back(std::move(f));
        }
        eSss.ms = nowMs() - t1s;
        res.eSssView = eSss;   // rapor görünümü (printReport 8. motor)
    }

    FusionEngine fusion;
    FusionOut fo = fusion.run(res.bin, detail, res.eSig, res.eHeur, res.eEnt, res.eMeta, res.eRules,
                              res.eImpHash, res.eDosX, eSss);
    res.verdict = fo.verdict;
    res.family = fo.family;
    // SSS kesin kimliği (yapısal doğrulama) boş aileye yazar — Ω son söz
    if (res.family.empty() && !res.sss.primary.empty() && res.sss.packedScore >= 85)
        res.family = res.sss.primary;
    res.familyCandidates = fo.familyCandidates;
    res.confidence = fo.confidence;
    res.packedScore = fo.packedScore;
    res.summary = fo.summary;

    // ---- THANOS_PLUS_HARDCORE: O+ binscope risk modeli + IOC + anti-analiz ----
    {
        std::vector<EngineResult> engs = {res.eSig, res.eHeur, res.eEnt, res.eMeta, res.eRules,
                                          res.eImpHash, res.eDosX};
        RiskReport rr = computeRisk(res.bin, engs, cryptoFindings);
        res.riskScore = rr.score;
        res.riskBreakdown = rr.breakdown;
        res.iocFindings = std::move(rr.iocFindings);
        res.antiFindings = std::move(rr.antiFindings);
    }

    // tüm bulgular + motor oyları
    for (auto* er : {&res.eSig, &res.eHeur, &res.eEnt, &res.eMeta, &res.eRules,
                     &res.eImpHash, &res.eDosX})
        res.allFindings.insert(res.allFindings.end(), er->findings.begin(), er->findings.end());
    res.ms = nowMs() - t0;
    return res;
}

ScanResult Thanos::scanFile(const std::string& path, EntropyDetail* outDetail) {
    Bytes data;
    ScanResult res;
    if (!loadFile(path, data)) {
        res.error = "Dosya okunamadı: " + path;
        return res;
    }
    EntropyDetail detail;
    res = scanInternal(path, data, detail);
    if (outDetail) *outDetail = std::move(detail);
    return res;
}

ScanResult Thanos::scanBuffer(const std::string& name, const Bytes& data, EntropyDetail* outDetail) {
    EntropyDetail detail;
    ScanResult res = scanInternal(name, data, detail);
    if (outDetail) *outDetail = std::move(detail);
    return res;
}

} // namespace thanos
