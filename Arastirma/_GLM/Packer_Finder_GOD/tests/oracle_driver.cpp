// ============================================================================
// PackerFinderGOD — tests/oracle_driver.cpp
// Oracle sürücüsü: gerçek 'upx' ile paketlenmiş örnekleri parr motorlarıyla
// açar; çıktıyı dosyaya yazar. Karşılaştırmayı (cmp) pf_upx_oracle.py yapar.
//   oracle_driver upx-pe  <in> <out>
//   oracle_driver upx-elf <in> <out>
// Çıkış: 0=OK (detay stdout'ta), 1=başarısız (hata stdout'ta)
// ============================================================================
#include "../src/parr/engines.hpp"
#include <cstdio>
#include <vector>
#include <string>

static bool readFile(const char* p, std::vector<uint8_t>& b) {
    FILE* f = fopen(p, "rb");
    if (!f) { printf("ERR: dosya acilamadi: %s\n", p); return false; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); printf("ERR: boyut okunamadi\n"); return false; }
    b.resize((size_t)n);
    size_t got = fread(b.data(), 1, b.size(), f);
    fclose(f);
    if (got != b.size()) { printf("ERR: eksik okuma\n"); return false; }
    return true;
}

static bool writeFile(const char* p, const std::vector<uint8_t>& b) {
    FILE* f = fopen(p, "wb");
    if (!f) { printf("ERR: cikti acilamadi: %s\n", p); return false; }
    if (!b.empty()) fwrite(b.data(), 1, b.size(), f);
    fclose(f);
    return true;
}

int main(int argc, char** argv) {
    if (argc != 4) { printf("kullanim: oracle_driver <upx-pe|upx-elf> <in> <out>\n"); return 1; }
    std::string mode = argv[1];
    std::vector<uint8_t> d;
    if (!readFile(argv[2], d)) return 1;

    if (mode == "upx-pe") {
        parr::UpxPeOut r = parr::upxPeUnpack(d.data(), d.size());
        if (!r.ok) { printf("FAIL: %s\n", r.error.c_str()); return 1; }
        if (!writeFile(argv[3], r.unpacked)) return 1;
        printf("OK: %s [%s]\n", r.info.c_str(), r.method.c_str());
        return 0;
    }
    if (mode == "upx-elf") {
        parr::UpxElfOut r = parr::upxElfUnpack(d.data(), d.size());
        if (!r.ok) { printf("FAIL: %s\n", r.error.c_str()); return 1; }
        if (!writeFile(argv[3], r.unpacked)) return 1;
        printf("OK: %s [%s]\n", r.info.c_str(), r.method.c_str());
        return 0;
    }
    printf("ERR: bilinmeyen mod %s\n", mode.c_str());
    return 1;
}
