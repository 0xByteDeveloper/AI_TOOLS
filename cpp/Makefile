# AI_TOOLS C++ portlari — tum araclar tek komutla derlenir.
# Kullanim:
#   make            -> tum araclar bin/ altina derlenir
#   make youtube    -> yalniz YouTube araclari
#   make clean      -> binaryleri sil
# Gereksinimler: g++ >= 11, libcurl-dev, libssl-dev (openssl), zlib1g-dev, make
#
# HTTP cekirdegi (common/httpx.hpp v2): https istekleri HAM OpenSSL uzerinden
# gider — Python (http.client + ssl.create_default_context) ile AYNI TLS
# parmak izi: ayni OpenSSL, ayni varsayilan sifre listeleri, SNI, sertifika
# dogrulama ACIK, ALPN YOK. Bunun nedeni: Debian/Ubuntu'da -lcurl cogu zaman
# GnuTLS flavor'ina isaret eder ve YouTube GnuTLS parmak izini aralikli
# ~0,5sn/istek gecikmeyle cezalandirir (olcum: 2026-12, TEST_RESULTS §20-21).
# GnuTLS ruletini kokten kaldirmak icin libcurl, https yolunda hic kullanilmaz
# (yalnizca http:// URL'ler ve AI_TOOLS_HTTP=curl kacis kapisinda).
# Bagimlilik notu: -lssl -lcrypto (OpenSSL) + -lz (gzip) tum araclar icin.
CURL_LIB := $(shell test -e /usr/lib/x86_64-linux-gnu/libcurl.so.4 && echo -l:libcurl.so.4 || echo -lcurl)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -I.
LDFLAGS  ?= $(CURL_LIB) -pthread -lssl -lcrypto -lz
BIN      := bin

# YouTube_Video
YT_TOOLS := youtube_comments youtube_comments_fast youtube_search youtube_search_fast \
	    youtube_channel_videos_fast youtube_data youtube_likes_probe youtube_download
# YouTube_Transcript
YT_TOOLS += youtube_transcript
# Net_Stealth
ST_TOOLS := stealth_get identity
# Cloud_Yandex
YX_TOOLS := yandex_tool get_token
# Cloud_Google
GG_TOOLS := gdrive_tool
# Net_VPN (OpenSSL httpx ile)
VPN_TOOLS := opera_vpn hola_vpn warp_vpn vpngate proxy_test ip_check
# text_to_voice (TEXT_TO_VOICE)
TTV_TOOLS := text_to_voice
# text_translate (TEXT_TRANSLATE)
TTR_TOOLS := text_translate
# youtube_godmod (GODMOD ENGINE)
GM_TOOLS := youtube_godmod

ALL_TOOLS := $(YT_TOOLS) $(ST_TOOLS) $(YX_TOOLS) $(GG_TOOLS) $(VPN_TOOLS) $(TTV_TOOLS) $(TTR_TOOLS) $(GM_TOOLS)

$(shell mkdir -p $(BIN))

.PHONY: all youtube stealth yandex google vpn tts translate godmod clean
all: $(addprefix $(BIN)/,$(ALL_TOOLS))
youtube: $(addprefix $(BIN)/,$(YT_TOOLS))
stealth: $(addprefix $(BIN)/,$(ST_TOOLS))
yandex: $(addprefix $(BIN)/,$(YX_TOOLS))
google: $(addprefix $(BIN)/,$(GG_TOOLS))
vpn: $(addprefix $(BIN)/,$(VPN_TOOLS))
tts: $(addprefix $(BIN)/,$(TTV_TOOLS))
translate: $(addprefix $(BIN)/,$(TTR_TOOLS))
godmod: $(addprefix $(BIN)/,$(GM_TOOLS))

# --- YouTube_Video ---
$(BIN)/youtube_comments: YouTube_Video/youtube_comments.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BIN)/youtube_comments_fast: YouTube_Video/youtube_comments_fast.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BIN)/youtube_search: YouTube_Video/youtube_search.cpp YouTube_Video/search_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ YouTube_Video/youtube_search.cpp $(LDFLAGS)
$(BIN)/youtube_search_fast: YouTube_Video/youtube_search_fast.cpp YouTube_Video/search_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ YouTube_Video/youtube_search_fast.cpp $(LDFLAGS)
$(BIN)/youtube_channel_videos_fast: YouTube_Video/youtube_channel_videos_fast.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BIN)/youtube_data: YouTube_Video/youtube_data.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BIN)/youtube_likes_probe: YouTube_Video/youtube_likes_probe.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BIN)/youtube_download: YouTube_Video/youtube_download.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
# --- YouTube_Transcript ---
$(BIN)/youtube_transcript: YouTube_Transcript/youtube_transcript.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
# --- Net_Stealth ---
$(BIN)/stealth_get: Net_Stealth/stealth_get.cpp Net_Stealth/identity_core.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_Stealth/stealth_get.cpp $(LDFLAGS)
$(BIN)/identity: Net_Stealth/identity.cpp Net_Stealth/identity_core.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_Stealth/identity.cpp $(LDFLAGS)
# --- Cloud_Yandex ---
$(BIN)/yandex_tool: Cloud_Yandex/yandex_tool.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Cloud_Yandex/yandex_tool.cpp $(LDFLAGS)
$(BIN)/get_token: Cloud_Yandex/get_token.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Cloud_Yandex/get_token.cpp $(LDFLAGS)
# --- Cloud_Google ---
$(BIN)/gdrive_tool: Cloud_Google/gdrive_tool.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Cloud_Google/gdrive_tool.cpp $(LDFLAGS)
# --- Net_VPN (OpenSSL httpx ile) ---
$(BIN)/opera_vpn: Net_VPN/opera_vpn.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/opera_vpn.cpp $(LDFLAGS)
$(BIN)/hola_vpn: Net_VPN/hola_vpn.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/hola_vpn.cpp $(LDFLAGS)
$(BIN)/warp_vpn: Net_VPN/warp_vpn.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/warp_vpn.cpp $(LDFLAGS)
$(BIN)/vpngate: Net_VPN/vpngate.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/vpngate.cpp $(LDFLAGS)
$(BIN)/proxy_test: Net_VPN/proxy_test.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/proxy_test.cpp $(LDFLAGS)
$(BIN)/ip_check: Net_VPN/ip_check.cpp Net_VPN/vpn_common.hpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -o $@ Net_VPN/ip_check.cpp $(LDFLAGS)

# --- text_to_voice (TEXT_TO_VOICE) ---
$(BIN)/text_to_voice: text_to_voice/text_to_voice.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -Itext_to_voice/src -o $@ text_to_voice/text_to_voice.cpp $(LDFLAGS)

clean:
	rm -rf $(BIN)

# --- text_translate (TEXT_TRANSLATE) ---
$(BIN)/text_translate: text_translate/text_translate.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -Itext_translate/src -o $@ text_translate/text_translate.cpp $(LDFLAGS)

# --- youtube_godmod (GODMOD ENGINE) ---
$(BIN)/youtube_godmod: youtube_godmod/youtube_godmod.cpp $(wildcard common/*.hpp)
	$(CXX) $(CXXFLAGS) -Iyoutube_godmod -o $@ $< $(LDFLAGS)
