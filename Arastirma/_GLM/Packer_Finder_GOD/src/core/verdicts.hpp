// ============================================================================
// PackerFinderGOD — core/verdicts.hpp
// KARAR MODELİ — tespit/olumsuz/hata/bilinmeyen AYRIMI (Bug G'nin kök düzeltmesi).
// Rasyonel: vmpdet5'te "dosya açılamadı" → NEGATİF KARAR (VMProtect yok!)
// olarak raporlanıyordu. Bu model 7 durumu birbirinden kesin ayırır:
//   DETECTED     : kanıtla aile tespit edildi
//   PROBABLE     : güçlü kanıt var, kesin imza yok
//   SUSPICIOUS   : yalnız yapısal/sezgisel bulgu var
//   NOT_DETECTED : analiz TAMAMLANDI, bilinen kanıt bulunamadı
//   UNKNOWN      : analiz tamamlandı ama karar verilemedi (belirsiz yapı)
//   ERROR        : dosya okunamadı / parser başarısız — asla tespitsizlik sayılmaz
//   UNSUPPORTED  : biçim desteklenmiyor
// ============================================================================
#pragma once
#include <string>

namespace pfg {

enum class Verdict {
    DETECTED,
    PROBABLE,
    SUSPICIOUS,
    NOT_DETECTED,
    UNKNOWN,
    ERROR,
    UNSUPPORTED
};

inline const char* verdictStr(Verdict v) {
    switch (v) {
        case Verdict::DETECTED:     return "DETECTED";
        case Verdict::PROBABLE:     return "PROBABLE";
        case Verdict::SUSPICIOUS:   return "SUSPICIOUS";
        case Verdict::NOT_DETECTED: return "NOT_DETECTED";
        case Verdict::UNKNOWN:      return "UNKNOWN";
        case Verdict::ERROR:        return "ERROR";
        case Verdict::UNSUPPORTED:  return "UNSUPPORTED";
    }
    return "?";
}

inline const char* verdictTr(Verdict v) {
    switch (v) {
        case Verdict::DETECTED:     return "TESPIT EDILDI";
        case Verdict::PROBABLE:     return "YUKSEK OLASILIK";
        case Verdict::SUSPICIOUS:   return "SUPHELI";
        case Verdict::NOT_DETECTED: return "BULUNAMADI (analiz tamam)";
        case Verdict::UNKNOWN:      return "BELIRSIZ";
        case Verdict::ERROR:        return "HATA (tespitsizlik degil)";
        case Verdict::UNSUPPORTED:  return "DESTEKLENMEYEN BICIM";
    }
    return "?";
}

// Kanıt kategorileri — birbirine KARIŞTIRILMAZ (fusion gereksinimi):
// packer    : UPX, ASPack... (sarmalayıcı)
// protector : VMProtect, Themida... (sanallaştırma/koruma)
// compiler  : MSVC, Go, Rust... (YANLIŞ pozitif olmaması için packer'dan ayrı)
// installer : NSIS, Inno... (kurulum kabı)
// obfuscator: ConfuserEx, .NET Reactor... (dönüştürücü)
// crypter   : XOR/ADD şifreli katman
// tls       : TLS callback bulgusu (kendi başına packer kanıtı DEĞİL)
// format    : biçim/yapısal bulgu
enum class Cat {
    PACKER,
    PROTECTOR,
    COMPILER,
    INSTALLER,
    OBFUSCATOR,
    CRYPTER,
    TLS,
    FORMAT,
    GENERIC
};

inline const char* catStr(Cat c) {
    switch (c) {
        case Cat::PACKER:     return "packer";
        case Cat::PROTECTOR:  return "protector";
        case Cat::COMPILER:   return "compiler";
        case Cat::INSTALLER:  return "installer";
        case Cat::OBFUSCATOR: return "obfuscator";
        case Cat::CRYPTER:    return "crypter";
        case Cat::TLS:        return "tls";
        case Cat::FORMAT:     return "format";
        case Cat::GENERIC:     return "generic";
    }
    return "?";
}

} // namespace pfg
