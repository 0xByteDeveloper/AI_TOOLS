// identity.cpp — tutarli, gercekci tarayici kimligi ureteci (C++ portu, ayrik ikilik)
// Python identity.py: --browser/--os/--locale/--count/--seed/--format json|headers|curl|python
#include "identity_core.hpp"
#include "common/args.hpp"
#include <cstdio>

using namespace jt;

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("identity",
                 "Tutarlı, gerçekçi tarayıcı kimliği üreteci (sıfır bağımlılık).");
    ap.add("--browser", "choice", "auto", true, "tarayıcı (varsayılan: ağırlıklı rastgele)",
           {"auto", "chrome", "edge", "safari", "firefox"});
    ap.add("--os", "choice", "auto", true, "işletim sistemi (varsayılan: rastgele)",
           {"auto", "windows", "macos", "linux", "android", "ios"});
    ap.add("--locale", "str", "", false, "yerel ayar, ör. tr-TR (varsayılan: rastgele)");
    ap.add("--count", "int", "1", true, "kaç kimlik üret");
    ap.add("--seed", "int", "0", false, "belirlenimci üretim (test için)");
    ap.add("--format", "choice", "json", true, "çıktı biçimi", {"json", "headers", "curl", "python"});
    ap.add("--list", "flag", "", false, "tarayıcı ağırlık tablosunu göster");
    ap.add("--no-live", "flag", "", false, "sürüm sorgulamasını atla (yerleşik değerler)");
    ap.parse(argc, argv, "1.0.0");

    if (ap.hasFlag("list")) {
        printf("%-10s %-8s desteklenen OS\n", "tarayıcı", "ağırlık");
        printf("%s\n", std::string(46, '-').c_str());
        for (auto& [b, m] : browsers()) {
            std::string oses;
            for (auto& o : m.oses) { if (!oses.empty()) oses += ", "; oses += o; }
            printf("%-10s %-8.2f %s\n", b.c_str(), m.weight, oses.c_str());
        }
        return 0;
    }
    std::map<std::string, std::string> versions;
    if (!ap.hasFlag("no-live")) versions = fetchLatestVersions();
    long count = (long)std::max(1LL, ap.getInt("count"));
    for (long i = 0; i < count; i++) {
        long long seed = ap.has("seed") ? ap.getInt("seed") + i : 0;
        std::string bArg = ap.get("browser");
        std::string osArg = ap.get("os");
        std::string localeArg = ap.get("locale");
        std::string* bp = bArg != "auto" ? &bArg : nullptr;
        std::string* op = osArg != "auto" ? &osArg : nullptr;
        std::string* lp = !localeArg.empty() ? &localeArg : nullptr;
        auto ident = generateIdentity(bp, op, lp, seed, ap.has("seed"), versions);
        std::string fmt = ap.get("format");
        if (fmt == "json") {
            printf("%s\n", Json::dumpsPretty(*ident, 2).c_str());
        } else if (fmt == "headers") {
            std::string out = "# " + ident->get("browser")->asStr() + " / " + ident->get("os")->asStr()
                            + " — " + ident->get("locale")->asStr() + "\n";
            for (auto& kv : ident->get("nav_headers")->obj) out += kv.first + ": " + kv.second->asStr() + "\n";
            printf("%s\n", out.c_str());
        } else if (fmt == "curl") {
            std::string out = "curl -sSL \"https://ornek.com/\" \\\n  --compressed \\\n";
            for (auto& kv : ident->get("nav_headers")->obj)
                out += "  -H '" + kv.first + ": " + kv.second->asStr() + "' \\\n";
            out = trim(out);
            if (endsWith(out, "\\")) out = trim(out.substr(0, out.size() - 1));
            printf("%s\n\n", out.c_str());
        } else {  // python
            printf("%s\n", (std::string("import urllib.request\n")
                + "req = urllib.request.Request('https://ornek.com/', headers="
                + Json::dumpsPretty(*ident->get("nav_headers"), 4).substr(1) + "\n"
                + "with urllib.request.urlopen(req, timeout=20) as r:\n"
                + "    body = r.read().decode('utf-8', 'replace')\n").c_str());
        }
        if (count > 1 && fmt == "json") printf("\n");
    }
    return 0;
}
