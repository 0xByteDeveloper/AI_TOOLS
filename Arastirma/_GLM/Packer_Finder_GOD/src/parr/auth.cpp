// ============================================================================
// PackerFinderGOD v1.1.0 — parr/auth.cpp  [PARITY RESTORATION — motor 8/13]
// DEV_PLUS aph_authenticode.cpp portu: neoz authenticode.rs sıfır-bağımlılık
// DER gezgini. YAPISAL analizdir; imza GEÇERLİLİĞİ doğrulaması yapılmaz
// (kriptografik doğrulama iddiası yok — dürüst raporlama).
// ============================================================================
#include "engines.hpp"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

namespace parr {

// ---- DER TLV ----
struct DerTlv {
    uint8_t tag = 0;
    const uint8_t* val = nullptr;
    size_t valLen = 0;
    const uint8_t* next = nullptr;   // içerik sonrası
    bool ok = false;
};
static DerTlv derRead(const uint8_t* p, size_t n) {
    DerTlv t;
    if (!p || n < 2) return t;
    t.tag = p[0];
    size_t len = p[1], hdr = 2;
    if (len & 0x80) {
        size_t nlen = len & 0x7F;
        if (nlen == 0 || nlen > 4 || nlen + 2 > n) return t;
        len = 0;
        for (size_t i = 0; i < nlen; ++i) len = (len << 8) | p[2 + i];
        hdr = 2 + nlen;
    }
    if (hdr + len > n) return t;
    t.val = p + hdr;
    t.valLen = len;
    t.next = p + hdr + len;
    t.ok = true;
    return t;
}
static std::string derText(const DerTlv& t) {
    return std::string((const char*)t.val, t.valLen);
}
// OID içerik karşılaştırması (ham bayt — önceden kodlanmış OID ile)
static bool oidIs(const DerTlv& t, const uint8_t* raw, size_t n) {
    return t.valLen == n && !memcmp(t.val, raw, n);
}
static const uint8_t OID_CN[]  = {0x55, 0x04, 0x03};            // 2.5.4.3
static const uint8_t OID_O[]   = {0x55, 0x04, 0x0A};            // 2.5.4.10

// X.509 Name (RDNSequence) içinden ilk istenen OID değerini bul.
// Girdi ya doğrudan RDNSequence içeriğidir (SET OF RDN — parseTbs'ten böyle gelir)
// ya da sarmalanmış Name SEQUENCE'idir.
static std::string rdnFind(const uint8_t* p, size_t n, const uint8_t* oid, size_t oidLen) {
    if (!p || n < 2) return "";
    const uint8_t* q = p;
    size_t rem = n;
    DerTlv wrap = derRead(p, n);
    if (wrap.ok && wrap.tag == 0x30) { q = wrap.val; rem = wrap.valLen; }   // Name sarmalayıcı
    // RDN'ler: SET(0x31) OF ATV(SEQUENCE{OID, value})
    while (rem >= 2) {
        DerTlv rdn = derRead(q, rem);
        if (!rdn.ok) break;
        if (rdn.tag == 0x31) {   // SET
            const uint8_t* q2 = rdn.val;
            size_t rem2 = rdn.valLen;
            while (rem2 >= 2) {
                DerTlv atv = derRead(q2, rem2);
                if (!atv.ok) break;
                if (atv.tag == 0x30) {   // SEQUENCE
                    DerTlv tOid = derRead(atv.val, atv.valLen);
                    if (tOid.ok && tOid.tag == 0x06 && oidIs(tOid, oid, oidLen)) {
                        DerTlv tVal = derRead(tOid.next, (size_t)(atv.val + atv.valLen - tOid.next));
                        if (tVal.ok && (tVal.tag == 0x13 || tVal.tag == 0x0C))
                            return derText(tVal);
                    }
                }
                q2 = atv.next; rem2 = (size_t)(rdn.val + rdn.valLen - q2);
            }
        }
        q = rdn.next; rem = (size_t)(p + n - rdn.next);
    }
    return "";
}

// TBS Certificate içinden subject/issuer/validity/serial çıkar
struct TbsInfo {
    std::string subjectCN, subjectO, issuerCN, notBefore, notAfter, serialHex;
};
static TbsInfo parseTbs(const uint8_t* p, size_t n) {
    TbsInfo out;
    // p = sertifika İÇERİĞİ (TBS SEQ + sigAlg + sigValue) — ilk TLV TBS Certificate'tir
    DerTlv tbsSeq = derRead(p, n);
    if (!tbsSeq.ok || tbsSeq.tag != 0x30) return out;
    // TBS içeriği: [0] version (optional), serialNumber, sigAlg, issuer, validity, subject...
    const uint8_t* q = tbsSeq.val;
    size_t rem = tbsSeq.valLen;
    int idx = 0;
    while (rem >= 2) {
        DerTlv t = derRead(q, rem);
        if (!t.ok) break;
        uint8_t effectiveTag = t.tag;
        bool ctx = (t.tag & 0xC0) == 0x80;
        if (idx == 0 && ctx) { q = t.next; rem = (size_t)(tbsSeq.val + tbsSeq.valLen - q); continue; }
        if (effectiveTag == 0x02 && out.serialHex.empty()) {     // serialNumber
            static const char* hx = "0123456789abcdef";
            for (size_t i = 0; i < t.valLen; ++i) {
                out.serialHex.push_back(hx[t.val[i] >> 4]);
                out.serialHex.push_back(hx[t.val[i] & 0xF]);
            }
        } else if (effectiveTag == 0x30 && out.issuerCN.empty()) {
            out.issuerCN = rdnFind(t.val, t.valLen, OID_CN, sizeof OID_CN);
        } else if (effectiveTag == 0x30 && out.notBefore.empty() && !out.issuerCN.empty()) {
            // validity: SEQUENCE { UTCTime, UTCTime }
            DerTlv nb = derRead(t.val, t.valLen);
            if (nb.ok && (nb.tag == 0x17 || nb.tag == 0x18)) {
                out.notBefore = derText(nb);
                if (nb.next) {
                    DerTlv na = derRead(nb.next, (size_t)(t.val + t.valLen - nb.next));
                    if (na.ok && (na.tag == 0x17 || na.tag == 0x18)) out.notAfter = derText(na);
                }
            }
        } else if (effectiveTag == 0x30 && !out.notBefore.empty() && out.subjectCN.empty()) {
            out.subjectCN = rdnFind(t.val, t.valLen, OID_CN, sizeof OID_CN);
            out.subjectO = rdnFind(t.val, t.valLen, OID_O, sizeof OID_O);
        }
        q = t.next; rem = (size_t)(tbsSeq.val + tbsSeq.valLen - q);
        ++idx;
    }
    return out;
}

AuthenticodeInfo authAnalyze(const BinaryInfo& bin) {
    AuthenticodeInfo info;
    if (!bin.securityDirPresent || !bin.securityDirSize || bin.securityDirSize < 8) return info;
    info.present = true;
    info.rawSize = bin.securityDirSize;
    // Security directory: virtual_address = DOSYA OFSETİ (RVA değil)
    size_t start = (size_t)bin.securityDirOff;
    if (start + 8 > bin.data.size() || bin.securityDirSize > bin.data.size() - start) {
        info.parseError = "güvenlik dizini dosya sınırının dışında";
        return info;
    }
    const uint8_t* blob = bin.data.data() + start;
    uint32_t dwLength; memcpy(&dwLength, blob, 4);
    uint16_t certType; memcpy(&certType, blob + 6, 2);
    if (certType != 0x0002) {   // WIN_CERT_TYPE_PKCS_SIGNED_DATA
        info.parseError = "PKCS#7 olmayan wCertificateType";
        return info;
    }
    size_t end = dwLength < (size_t)bin.securityDirSize ? dwLength : (size_t)bin.securityDirSize;
    if (end <= 8) { info.parseError = "dwLength çok küçük"; return info; }
    const uint8_t* pkcs7 = blob + 8;
    size_t pkcs7Len = end - 8;
    // DER toplam uzunluğu kes (padding'i atla — neoz der_seq_total_len)
    {
        DerTlv seq = derRead(pkcs7, pkcs7Len);
        if (seq.ok && seq.next - pkcs7 <= (int64_t)pkcs7Len) pkcs7Len = (size_t)(seq.next - pkcs7);
    }
    // ContentInfo: SEQUENCE { OID 1.2.840.113549.1.7.2 (signedData), [0] SignedData }
    static const uint8_t OID_SIGNED_DATA[] = {0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x07, 0x02};
    DerTlv ci = derRead(pkcs7, pkcs7Len);
    if (!ci.ok || ci.tag != 0x30) { info.parseError = "ContentInfo ayrıştırılamadı"; return info; }
    DerTlv oid = derRead(ci.val, ci.valLen);
    if (!oid.ok || oid.tag != 0x06 || !oidIs(oid, OID_SIGNED_DATA, sizeof OID_SIGNED_DATA)) {
        info.parseError = "signedData OID değil"; return info;
    }
    DerTlv wrap = derRead(oid.next, (size_t)(ci.val + ci.valLen - oid.next));
    if (!wrap.ok || wrap.tag != 0xA0) { info.parseError = "[0] sarmalayıcı yok"; return info; }
    // SignedData: SEQUENCE { INTEGER version, SET digestAlgorithms,
    //   SEQUENCE encapContentInfo, [0] IMPLICIT certificates, SET signerInfos }
    DerTlv sd = derRead(wrap.val, wrap.valLen);
    if (!sd.ok || sd.tag != 0x30) { info.parseError = "SignedData ayrıştırılamadı"; return info; }
    const uint8_t* q = sd.val;
    size_t rem = sd.valLen;
    const uint8_t* certsStart = nullptr; size_t certsLen = 0;
    const uint8_t* signerStart = nullptr; size_t signerLen = 0;
    int field = 0;
    while (rem >= 2) {
        DerTlv t = derRead(q, rem);
        if (!t.ok) break;
        if (field == 3 && t.tag == 0xA0) { certsStart = t.val; certsLen = t.valLen; }
        else if (field >= 3 && t.tag == 0x31 && !signerStart) { signerStart = t.val; signerLen = t.valLen; }
        else if (field == 3 && t.tag == 0x31 && !certsStart) { /* erken SET: certs [0] yok */ }
        q = t.next; rem = (size_t)(sd.val + sd.valLen - q);
        ++field;
    }
#ifdef APH_TRACE
    fprintf(stderr, "TRACE ci.ok=%d oid? sd.ok=%d certsStart=%p certsLen=%zu signerStart=%p signerLen=%zu\n",
            ci.ok, sd.ok, (void*)certsStart, certsLen, (void*)signerStart, signerLen);
#endif
    if (!certsStart) { info.parseError = "sertifika kümesi yok"; return info; }
    // sertifikalar: Certificate ::= SEQUENCE { TBS, sigAlg, sigValue }
    // SignerInfo sid: IssuerAndSerialNumber (SEQUENCE { Name, INTEGER })
    std::string wantIssuer, wantSerial;
    if (signerStart) {
        DerTlv si = derRead(signerStart, signerLen);        // SET → ilk SignerInfo
        if (si.ok && si.tag == 0x30) {
            // SignerInfo: { version, sid, digestAlg, [0] attrs, sigAlg, sig, [1] rs }
            DerTlv v = derRead(si.val, si.valLen);
            if (v.ok && v.tag == 0x02) {
                DerTlv sid = derRead(v.next, (size_t)(si.val + si.valLen - v.next));
                if (sid.ok && sid.tag == 0x30) {            // IssuerAndSerialNumber
                    wantIssuer = rdnFind(sid.val, sid.valLen, OID_CN, sizeof OID_CN);
                    DerTlv sn = derRead(sid.val, sid.valLen); // Name
                    if (sn.ok && sn.tag == 0x30 && sn.next) {
                        DerTlv serial = derRead(sn.next, (size_t)(sid.val + sid.valLen - sn.next));
                        if (serial.ok && serial.tag == 0x02) {
                            static const char* hx = "0123456789abcdef";
                            for (size_t i = 0; i < serial.valLen; ++i) {
                                wantSerial.push_back(hx[serial.val[i] >> 4]);
                                wantSerial.push_back(hx[serial.val[i] & 0xF]);
                            }
                        }
                    }
                }
            }
        }
    }
    // ilk eşleşen sertifikayı seç (issuer CN + serial); yoksa ilk sertifika (neoz fallback)
    const uint8_t* q2 = certsStart;
    size_t rem2 = certsLen;
    TbsInfo chosen; bool have = false;
    while (rem2 >= 2) {
        DerTlv cert = derRead(q2, rem2);
        if (!cert.ok) break;
        if (cert.tag == 0x30) {
            TbsInfo ti = parseTbs(cert.val, cert.valLen);
#ifdef APH_TRACE
            fprintf(stderr, "TRACE cert tag=%02X ti.cn='%s' ti.serial='%s' wantSerial='%s' wantIssuer='%s'\n",
                    cert.tag, ti.subjectCN.c_str(), ti.serialHex.c_str(), wantSerial.c_str(), wantIssuer.c_str());
#endif
            if (!ti.subjectCN.empty() && !ti.serialHex.empty()) {
                bool match = !wantSerial.empty() && ti.serialHex == wantSerial &&
                             (wantIssuer.empty() || ti.issuerCN == wantIssuer);
                if (!have || match) { chosen = ti; have = true; }
                if (match) break;
            }
        }
        q2 = cert.next; rem2 = (size_t)(certsStart + certsLen - q2);
    }
    if (have) {
        info.parsed = true;
        info.signerCN = chosen.subjectCN;
        info.signerO = chosen.subjectO;
        info.issuerCN = chosen.issuerCN;
        info.notBefore = chosen.notBefore;
        info.notAfter = chosen.notAfter;
        info.serialHex = chosen.serialHex;
    } else {
        info.parseError = "sertifika çözümlenemedi";
    }
    return info;
}

} // namespace
