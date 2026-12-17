// ============================================================================
// AVENGERS_PLUS_HARDCORE — aph_authenticode.hpp
// Authenticode imza bilgisi (zero-dependency DER gezgini).
// Kaynak: neoz/peid-rs crates/peid-rs/src/authenticode.rs:38-193
//   WIN_CERTIFICATE (dwLength/wRevision/wCertificateType=0x0002) → DER uzunluk
//   → ContentInfo → SignedData → sertifikalar → SignerInfo eşleşmesi
//   → signer CN/O, issuer CN, notBefore/notAfter, serial (hex).
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>

namespace thanos {

struct AuthenticodeInfo {
    bool present = false;
    uint64_t rawSize = 0;
    bool parsed = false;
    std::string signerCN, signerO, issuerCN;
    std::string notBefore, notAfter;    // UTCTime/GeneralizedTime ham dizgi
    std::string serialHex;              // küçük-harf hex
    std::string parseError;
};

AuthenticodeInfo parseAuthenticode(const BinaryInfo& bin);

} // namespace
