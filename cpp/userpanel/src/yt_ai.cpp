// yt_ai.cpp — v1.8.0 🤖 AI ANALİZ istemcisi (kullanıcı isteği:
// "aisiz algoritma analizi yerine ai ile analiz eden skill yaptırsak…
// ai ya özel skill kodla" — kripto botları gibi: ALGORİTMA ölçer,
// AI yorumlar, insan karar verir).
//
// MİMARİ (dürüst rol ayrımı):
//   · motor (C++, sıfır AI)     → ÖLÇÜM: eğriler, z, P, etiket skorları
//   · bu katman (AI, isteğe bağlı) → YORUM: ölçülmüş veriyi alışıla
//     API'ye gönderir, stratejik yorumu geri getirir
//   · AI KAPALIYSA panelin hiçbir ölçümü bozulmaz — bu katman tamamen
//     opsiyoneldir ve veri toplayamaz (yalnızca verilen metni gönderir).
//
// UYUMLULUK: OpenAI 'chat/completions' sözleşmesi (Z.ai GLM, OpenAI,
// Ollama, LM Studio, DeepSeek, OpenRouter… hepsi bu sözleşmeyi konuşur).
//   POST {url}  Gövde: {model, messages:[{role,content}…], temperature,
//                max_tokens, stream:false}
//   Başlık: Authorization: Bearer <anahtar>   (Ollama gibi anahtarsız
//           yerel uçlar için anahtar boş bırakılır)
//   Yanıt:  choices[0].message.content
#include "panel_core.hpp"

#include <chrono>

namespace ytp {

jt::JsonPtr aiChat(const std::string& url, const std::string& key,
                   const std::string& model, const std::string& system,
                   const std::string& user, const std::string& proxy,
                   const std::string& questionHint) {
    auto out = jt::Json::mkObj();
    auto t0 = std::chrono::steady_clock::now();
    if (url.empty()) {
        out->set("ok", false);
        out->set("error", "AI ucu boş — 🤖 AI sekmesinde uç adresi gir (ör. Z.ai GLM / OpenAI / Ollama)");
        return out;
    }
    if (model.empty()) {
        out->set("ok", false);
        out->set("error", "AI model adı boş — ör. glm-4.6, gpt-4o-mini, llama3.1");
        return out;
    }

    // URL → (temel, yol): "https://api.z.ai/api/paas/v4/chat/completions"
    jt::UrlParts u = jt::parseUrl(
        url.find("://") != std::string::npos ? url : "https://" + url);
    std::string host = u.scheme + "://" + u.host +
        (((u.scheme == "https" && u.port == 443) ||
          (u.scheme == "http" && u.port == 80)) ? "" : ":" + std::to_string(u.port));
    std::string path = u.rest.empty() ? "/" : u.rest;

    jt::JsonPtr r;
    std::string err;
    try {
        // AI modelleri UZUN düşünebilir (kullanıcı dersi: "glm uzun çalışıyo")
        // → zaman aşımı 180 sn; 429 (meşgul) için 1 yeniden dene
        jt::HttpClient cli(host, nullptr, nullptr,
                           "AI_TOOLS-Panel/1.8", 180000, proxy);
        if (!key.empty()) cli.extraHeaders.push_back({"Authorization", "Bearer " + key});
        jt::JsonPtr body = jt::Json::mkObj();
        body->set("model", model);
        jt::JsonPtr msgs = jt::Json::mkArr();
        if (!system.empty()) {
            jt::JsonPtr m = jt::Json::mkObj();
            m->set("role", "system");
            m->set("content", system);
            msgs->push(std::move(m));
        }
        {
            jt::JsonPtr m = jt::Json::mkObj();
            m->set("role", "user");
            m->set("content", user);
            msgs->push(std::move(m));
        }
        body->set("messages", std::move(msgs));
        body->set("temperature", 0.4);
        body->set("max_tokens", 2400LL);
        body->set("stream", false);
        r = cli.post(path, *body, 1);
    } catch (const jt::HttpError& e) {
        err = std::string("HTTP ") + std::to_string(e.code) + ": " + e.what();
    } catch (const std::exception& e) {
        err = e.what();
    }
    if (!err.empty()) {
        out->set("ok", false);
        out->set("error", err.substr(0, 400));
        return out;
    }
    if (!r) {
        out->set("ok", false);
        out->set("error", "boş yanıt");
        return out;
    }
    const jt::Json* ch = r->get("choices");
    std::string content;
    if (ch && ch->isArr() && !ch->arr.empty()) {
        const jt::Json* msg = ch->arr[0] ? ch->arr[0]->get("message") : nullptr;
        if (msg) {
            const jt::Json* c = msg->get("content");
            if (c) content = c->isStr() ? c->s : c->dumps();
        }
    }
    if (content.empty()) {
        // sağlayıcı hatası gövdesi: {error:{message:…}} ya da {message:…}
        const jt::Json* e = r->get("error");
        std::string m;
        if (e) {
            const jt::Json* em = e->get("message");
            m = em ? em->asStr() : e->dumps();
        }
        out->set("ok", false);
        out->set("error", m.empty()
            ? "yanıtta içerik yok (model adı/uç adresini kontrol et)"
            : m.substr(0, 400));
        return out;
    }
    double ms = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t0).count() * 1000.0;
    out->set("ok", true);
    out->set("content", content);
    out->set("model", model);
    out->set("ms", std::round(ms));
    if (!questionHint.empty()) out->set("hint", questionHint);
    return out;
}

}  // namespace ytp
