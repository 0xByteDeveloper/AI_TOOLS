// ============================================================================
// AVENGERS_PLUS_HARDCORE — up_crypt.hpp
// Şifreli-PE anahtar kurtarma + DEŞİFRE (unpack yolu).
// Kaynak: horsicq/Detect-It-Easy db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg
//         scanBufferForEncryptedPe (15761) + verifyEncryptedPeSignature (15652)
// Bulucu tarafı (hardcore.cpp scanForEncryptedPe) tespit yapar; bu modül
// aynı KPA (known-plaintext) mantığını GERÇEK AÇMAYA çevirir:
//   anahtar = şifreli baytlar @40..40+klen (düz metin orada sıfırdır)
//   faz(p)  = (p - 40) mod klen   →   plain[p] = op(cipher[p], key[faz])
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace thanos { namespace up {

struct CryptResult {
    bool ok = false;
    std::string algo;        // "XOR-XNOR" | "ADD-SUB" | "SUB-REV"
    int keyLen = 0;          // 1..20
    size_t hitOffset = 0;    // şifreli MZ'nin dosya içi ofseti
    std::vector<uint8_t> key;
    std::vector<uint8_t> out;   // deşifre edilmiş görüntü
    std::string detail;
    std::string error;
};

// Dosyanın herhangi bir konumunda şifrelenmiş PE arar; bulunursa anahtarı
// kurtarır ve [off, dosya-sonu] aralığını deşifre edip döndürür.
// Doğrulama: deşifre sonrası MZ + PE\0\0 + makine sözlüğü (KPA kanıtı).
bool cryptpe_decrypt(const uint8_t* d, size_t n, CryptResult* r);

// Tek konum doğrulaması (bulucu taramasında bulunan ofset için):
// anahtarı üretir, deşifre eder, PE yapısını kanıtlar.
bool cryptpe_decrypt_at(const uint8_t* d, size_t n, size_t mzOff,
                        int klen, int mode, CryptResult* r);

}} // namespace
