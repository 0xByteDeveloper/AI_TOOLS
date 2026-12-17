// ============================================================================
// THANOS — httpserver.hpp / httpserver.cpp
// Çok kanallı HTTP sunucusu: 8780'den başlar, port doluysa otomatik artırır.
// REST API + gömülü WebGUI. (DEEP Controller projesinin olgunlaştırılmış hali)
// ============================================================================
#pragma once
#include "fusion.hpp"
#include <string>
#include <atomic>
#include <functional>

namespace thanos {

class HttpServer {
public:
    using ScanPathFn = std::function<ScanResult(const std::string&)>;
    using ScanBufFn = std::function<ScanResult(const std::string&, const Bytes&)>;

    HttpServer(Thanos* core) : core_(core) {}
    // basePort'tan başlar, doluysa +1... en fazla 50 dener. Dönen: bağlanan port (-1 hata)
    int start(int basePort = 8780, const std::string& bindAddr = "127.0.0.1");

private:
    Thanos* core_;
    int listenFd_ = -1;
    std::atomic<long> connCount_{0};
    void handleClient(int fd);
    std::string route(const std::string& method, const std::string& path,
                      const std::string& body, const std::string& query, int& status);
};

} // namespace thanos
