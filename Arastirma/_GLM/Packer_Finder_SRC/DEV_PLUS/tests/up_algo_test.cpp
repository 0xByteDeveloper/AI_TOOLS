// up_algo birim testleri — LZMA1 (xz'a karşı) + adler32 + DEFLATE
// Derleme: g++ -std=c++17 -I. tests/up_algo_test.cpp src/up_algo.cpp -o /tmp/ua_test
#include "../src/up_algo.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <random>
using namespace thanos::up;

static int fails = 0, total = 0;
#define CHECK(cond, msg) do { ++total; if (!(cond)) { ++fails; \
    printf("FAIL: %s\n", msg); } else printf("ok  : %s\n", msg); } while (0)

int main() {
    // ---- adler32 (zlib bilinen değerler)
    CHECK(adler32(nullptr, 0) == 1, "adler32(boş) == 1");
    {
        const uint8_t d[] = "Wikipedia";
        CHECK(adler32(d, 9) == 0x11E60398u, "adler32('Wikipedia') zlib değeri");
    }

    // ---- DEFLATE (ziparc kendisi zaten test edildi; hızlı duman)
    {
        std::vector<uint8_t> out;
        // tek stored-blok deflate: 17 03 00 'abc'
        const uint8_t raw[] = {0x03, 0x00};
        CHECK(!deflate_inflate(raw, sizeof raw, out) || out.empty(), "deflate bozuk blok");
    }

    // ---- LZMA1 vs xz
    std::mt19937_64 rng(12345);
    std::vector<std::vector<uint8_t>> payloads;
    {   // rastgele
        std::vector<uint8_t> p(200000);
        for (auto& b : p) b = uint8_t(rng());
        payloads.push_back(std::move(p));
    }
    {   // sıkıştırılabilir (metin + tekrar)
        std::vector<uint8_t> p;
        const char* txt = "The quick brown fox jumps over the lazy dog. ";
        for (int i = 0; i < 2000; ++i) for (const char* q = txt; *q; ++q) p.push_back(uint8_t(*q));
        for (int i = 0; i < 30000; ++i) p.push_back(uint8_t(i & 0xff));
        payloads.push_back(std::move(p));
    }
    {   // küçük
        std::vector<uint8_t> p{0x11, 0x22, 0x33, 0x44, 0x55};
        payloads.push_back(std::move(p));
    }
    const char* names[] = {"lzma:rastgele", "lzma:metin+tekrar", "lzma:küçük"};
    for (size_t t = 0; t < payloads.size(); ++t) {
        char fn[64], on[64];
        snprintf(fn, sizeof fn, "/tmp/lzmatest%zu.in", t);
        snprintf(on, sizeof on, "/tmp/lzmatest%zu.lzma", t);
        FILE* f = fopen(fn, "wb"); fwrite(payloads[t].data(), 1, payloads[t].size(), f); fclose(f);
        char cmd[160];
        // -9: lc=3 lp=0 pb=2 (varsayılan); bilinen boyut yazılır
        snprintf(cmd, sizeof cmd, "xz --format=lzma -9 -c %s > %s 2>/dev/null", fn, on);
        if (system(cmd) != 0) { CHECK(false, names[t]); continue; }
        std::vector<uint8_t> comp;
        { FILE* g = fopen(on, "rb"); if (g) { fseek(g, 0, SEEK_END); long n = ftell(g);
          fseek(g, 0, SEEK_SET); comp.resize(n); fread(comp.data(), 1, n, g); fclose(g); } }
        REQUIRE_LEN:;
        // .lzma başlığı: 5 bayt özellik + 8 bayt boyut
        LzmaProps props;
        {
            unsigned pb = (comp[0] / 45) % 5, lp = (comp[0] / 9) % 5, lc = comp[0] % 9;
            props.pb = pb; props.lp = lp; props.lc = lc;
        }
        uint64_t declared = 0;
        memcpy(&declared, comp.data() + 5, 8);
        size_t outLen = (declared == 0xFFFFFFFFFFFFFFFFull) ? 0 : size_t(declared);
        std::vector<uint8_t> out(std::max<size_t>(outLen ? outLen : payloads[t].size(), 1));
        size_t outGot = outLen ? outLen : out.size();
        bool okk = lzma1_decode(comp.data() + 13, comp.size() - 13, out.data(), &outGot,
                                props, outLen == 0);
        bool match = okk && outGot == payloads[t].size() &&
                     memcmp(out.data(), payloads[t].data(), outGot) == 0;
        char msg[128];
        snprintf(msg, sizeof msg, "%s (%zu bayt, ok=%d, got=%zu)", names[t],
                 payloads[t].size(), (int)okk, outGot);
        CHECK(match, msg);
        remove(fn); remove(on);
    }
    // ---- LZMA1 bitiş-işaretli akış (xz -e üretir mi? --uncompressed-size yok;
    //      bilinmeyen boyutlu akışlar üretmek için: cat | xz --format=lzma stdin'den)
    {
        const char* in = "/tmp/lzma_stream.in";
        const char* lz = "/tmp/lzma_stream.lzma";
        FILE* f = fopen(in, "wb");
        for (int i = 0; i < 100000; ++i) fputc(int('a' + (i % 26)), f);
        fclose(f);
        if (system("cat /tmp/lzma_stream.in | xz --format=lzma -c > /tmp/lzma_stream.lzma") == 0) {
            std::vector<uint8_t> comp;
            FILE* g = fopen(lz, "rb");
            fseek(g, 0, SEEK_END); long n = ftell(g); fseek(g, 0, SEEK_SET);
            comp.resize(n); fread(comp.data(), 1, n, g); fclose(g);
            uint64_t declared = 0; memcpy(&declared, comp.data() + 5, 8);
            LzmaProps props;
            props.pb = (comp[0] / 45) % 5; props.lp = (comp[0] / 9) % 5; props.lc = comp[0] % 9;
            std::vector<uint8_t> out(100000);
            size_t outGot = 0; // bilinmeyen boyut → kapasite ver, end-mark modu
            // out.size() kapasite: bayt sayısını decoder belirleyecek
            outGot = out.size();
            bool okk = lzma1_decode(comp.data() + 13, comp.size() - 13, out.data(), &outGot,
                                    props, true);
            FILE* orig = fopen(in, "rb");
            std::vector<uint8_t> want(100000); fread(want.data(), 1, 100000, orig); fclose(orig);
            bool match = okk && outGot == 100000 && memcmp(out.data(), want.data(), 100000) == 0;
            (void)declared;
            CHECK(match, "lzma:stdin-akışı(bitiş işaretli)");
        }
        remove(in); remove(lz);
    }
    printf("\n=== up_algo testleri: %d/%d ===\n", total - fails, total);
    return fails ? 1 : 0;
}
