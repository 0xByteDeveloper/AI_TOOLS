// ============================================================================
// PackerFinderGOD — core/jsonw.hpp
// Sıfır bağımlılık JSON yazıcı (sürüm sabit "schema": "pfgod-report-1").
// Makine-tarafı işlenebilirlik: tüm sayılar/bool'lar gerçek JSON tipleri,
// dizgiler doğru kaçışlı (UTF-8 geçirgen).
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstdio>

namespace pfg {

class JsonWriter {
public:
    void beginObject() { valSep(); out_ += '{'; stack_.push_back(false); }
    void endObject()   { out_ += '}'; stack_.pop_back(); }
    void beginArray()  { valSep(); out_ += '['; stack_.push_back(false); }
    void endArray()    { out_ += ']'; stack_.pop_back(); }

    // anahtar: varsa önceki elemandan sonra ',', sonra "key": ; bir SONRAKI
    // değer virgül ALMAZ (expectValue_)
    void key(const char* k)        { keySep(); out_ += '"'; esc(k); out_ += "\":"; expectValue_ = true; }
    void key(const std::string& k) { keySep(); out_ += '"'; esc(k); out_ += "\":"; expectValue_ = true; }

    // [v1.1.0] önceden-oluşturulmuş JSON gövdesini değer olarak ekle
    // (unpackReportToJson çıktısı gibi — güvenilir üreticiden geldiği varsayılır)
    void raw(const std::string& json) { valSep(); out_ += json; }

    void val(const char* v)     { valSep(); out_ += '"'; esc(v); out_ += '"'; }
    void val(const std::string& v) { valSep(); out_ += '"'; esc(v); out_ += '"'; }
    void val(bool v)            { valSep(); out_ += v ? "true" : "false"; }
    void val(int v)             { valSep(); out_ += std::to_string(v); }
    void val(long v)            { valSep(); out_ += std::to_string(v); }
    void val(long long v)       { valSep(); out_ += std::to_string(v); }
    void val(unsigned v)        { valSep(); out_ += std::to_string(v); }
    void val(uint64_t v)        { valSep(); out_ += std::to_string(v); }
    void val(double v) {
        valSep();
        char b[64];
        snprintf(b, sizeof b, "%.2f", v);
        out_ += b;
    }

    const std::string& str() const { return out_; }

private:
    void keySep() {
        if (!stack_.empty() && stack_.back()) out_ += ',';
        if (!stack_.empty()) stack_.back() = true;
    }
    void valSep() {
        if (expectValue_) { expectValue_ = false; return; }   // key'in değeri: virgül yok
        if (!stack_.empty() && stack_.back()) out_ += ',';
        if (!stack_.empty()) stack_.back() = true;
    }
    void esc(const std::string& s) {
        for (unsigned char c : s) {
            switch (c) {
                case '"':  out_ += "\\\""; break;
                case '\\': out_ += "\\\\"; break;
                case '\b': out_ += "\\b";  break;
                case '\f': out_ += "\\f";  break;
                case '\n': out_ += "\\n";  break;
                case '\r': out_ += "\\r";  break;
                case '\t': out_ += "\\t";  break;
                default:
                    if (c < 0x20) {
                        char b[8];
                        snprintf(b, sizeof b, "\\u%04x", c);
                        out_ += b;
                    } else {
                        out_ += (char)c;
                    }
            }
        }
    }
    std::string out_;
    std::vector<bool> stack_;
    bool expectValue_ = false;
};

} // namespace pfg
