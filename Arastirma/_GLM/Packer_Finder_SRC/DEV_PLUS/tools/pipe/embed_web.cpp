// ============================================================================
// embed_web.cpp — tools/pipe — "thanos_pipe embed-web"
// Python tools/embed_web.py'nin birebir C++ portu.
// web/ dosyalarını src/web_assets.cpp içine gömer (tek dosyalık .exe için).
// Kaçış kuralları: " \\ \n \r \t, diğerleri oktal (\NNN) — hex kaçışın sonraki
// hex karakterini yutmasını önler (Python'daki davranışın birebir aynı nedeni).
// ============================================================================
#include "pipe_util.hpp"

using namespace pu;

namespace embed_web {

int run(const std::string& root) {
    std::string web = pathJoin(root, "web");
    std::string outPath = pathJoin(root, "src/web_assets.cpp");
    static const std::pair<const char*, const char*> FILES[] = {
        {"INDEX_HTML", "index.html"}, {"APP_JS", "app.js"},
        {"STYLE_CSS", "style.css"}, {"FAVICON_SVG", "favicon.svg"},
    };
    auto cesc = [](const std::vector<uint8_t>& data) {
        std::string o;
        o.reserve(data.size() + 16);
        for (uint8_t b : data) {
            char c = (char)b;
            if (c == '"') o += "\\\"";
            else if (c == '\\') o += "\\\\";
            else if (c == '\n') o += "\\n";
            else if (c == '\r') o += "\\r";
            else if (c == '\t') o += "\\t";
            else if (b >= 32 && b < 127) o += c;
            else { char buf[8]; snprintf(buf, sizeof buf, "\\%03o", b); o += buf; }
        }
        return o;
    };
    std::string out;
    out += "// Otomatik üretildi: tools/pipe/embed_web.cpp (thanos_pipe embed-web) — elle düzenlemeyin\n";
    out += "// THANOS WebGUI varlıkları (web/ klasöründen)\n";
    out += "#include <cstddef>\n\nnamespace thanos {\nnamespace webassets {\n\n";
    for (const auto& pr : FILES) {
        std::vector<uint8_t> data;
        if (!readFileBytesRaw(pathJoin(web, pr.second), data)) {
            fprintf(stderr, "okunamadi: %s\n", pathJoin(web, pr.second).c_str());
            return 1;
        }
        out += std::string("extern const char* ") + pr.first + " = \"" + cesc(data) + "\";\n";
        out += fmt("extern const size_t %s_LEN = %zu;\n\n", pr.first, data.size());
    }
    out += "} // namespace webassets\n} // namespace thanos\n";
    if (!writeFileStr(outPath, out)) return 1;
    struct stat st; stat(outPath.c_str(), &st);
    printf("web_assets.cpp yazildi: %s (%ld KB)\n", outPath.c_str(), (long)(st.st_size / 1024));
    return 0;
}

} // namespace embed_web
