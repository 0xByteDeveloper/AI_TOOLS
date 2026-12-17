# THANOS_PLUS_HARDCORE_FULL_C++ — Makefile (AVENGERS_PLUS_HARDCORE — v5.0 bulucu + DEV_PLUS v2.0 unpack)
# %100 C++: çözümleyici (thanos) + veri hattı (thanos_pipe) — HİÇ Python yok.
# Linux (g++) ve Windows çapraz derleme (llvm-mingw: x86_64-w64-mingw32).
CXX      ?= g++
CXXWIN   ?= x86_64-w64-mingw32-g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -I.
LDFLAGS  := -pthread
SRC      := src/parsers.cpp src/entropy.cpp src/sigengine.cpp src/heuristics.cpp \
		src/analyzer.cpp src/pe_meta.cpp src/rules.cpp src/fusion.cpp \
		src/hardcore.cpp src/tools.cpp src/sss_engine.cpp src/sss_selftest.cpp \
		src/httpserver.cpp src/web_assets.cpp src/main.cpp
# GOD MOD SSS TIER (796-depo denetimi): kripto çekirdeği + biçim motorları + tespit
GM_SRC := src/gm_crypto.cpp src/up_gm_formats.cpp src/up_gm_formats2.cpp src/up_gm_rnc.cpp src/up_gm_js.cpp src/up_gm_detect.cpp src/up_gm_sweep.cpp
# AVENGERS_PLUS_HARDCORE: 95-depo denetimi modülleri (bulucu da kullanır:
# analyzer→up_carve, hardcore→aph_forensics/aph_authenticode/aph_floss)
APH_SRC := src/up_carve.cpp src/aph_forensics.cpp src/aph_authenticode.cpp src/aph_floss.cpp
PIPE_SRC := tools/pipe/die_ep.cpp tools/pipe/merge_userdb.cpp tools/pipe/extract.cpp \
            tools/pipe/gen_inc.cpp tools/pipe/harvest_build.cpp tools/pipe/embed_web.cpp \
            tools/pipe/make_tests.cpp tools/pipe/pipe_main.cpp

all: thanos thanos_pipe thanos.exe thanos_pipe.exe

INC_ASSETS := signatures/harvest_names.inc signatures/importhash_tables.inc \
		signatures/dosx_tables.inc signatures/rust_versions.inc src/compid_table.inc

thanos: $(SRC) src/*.hpp src/*.inc $(INC_ASSETS) $(APH_SRC) $(GM_SRC)
	$(CXX) $(CXXFLAGS) $(SRC) $(APH_SRC) $(GM_SRC) -o thanos $(LDFLAGS)

thanos.exe: $(SRC) src/*.hpp $(INC_ASSETS) $(APH_SRC) $(GM_SRC)
	$(CXXWIN) $(CXXFLAGS) $(SRC) $(APH_SRC) $(GM_SRC) -o thanos.exe -lws2_32 -static

# Veri hattı: 95 depo → imza DB'leri + .inc tabloları + test varlıkları (saf C++)
thanos_pipe: $(PIPE_SRC) tools/pipe/*.hpp
	$(CXX) $(CXXFLAGS) $(PIPE_SRC) tools/pipe/malware_yara.cpp -o thanos_pipe $(LDFLAGS)

thanos_pipe.exe: $(PIPE_SRC) tools/pipe/*.hpp
	$(CXXWIN) $(CXXFLAGS) $(PIPE_SRC) tools/pipe/malware_yara.cpp -o thanos_pipe.exe -static

# WebGUI varlıklarını yeniden göm (web/ → src/web_assets.cpp) — thanos_pipe ile
web:
	./thanos_pipe embed-web --root .

# Tüm imza DB'lerini saf C++ hattıyla yeniden üret (95 depo erişimi gerekli)
# THANOS_DEV=<depo kökü> THANOS_DIE=<taze DIE klonu> THANOS_SPEC=<SpecAbstract>
pipeline:
	./thanos_pipe all --root .

clean:
	rm -f thanos thanos.exe thanos_pipe thanos_pipe.exe

.PHONY: all web pipeline clean

# ---------------- DEV_PLUS (AVENGERS_PLUS_HARDCORE) ----------------
UP_SRC := src/up_algo.cpp src/up_upx_pe.cpp src/up_upx_elf.cpp src/up_formats.cpp \
		src/up_engine.cpp src/up_main.cpp src/*.hpp knowledge/*.inc tools/pipe/ziparc.hpp
# GOD MOD SSS TIER (796-depo denetimi): kripto çekirdeği + biçim motorları + tespit
GM_SRC := src/gm_crypto.cpp src/up_gm_formats.cpp src/up_gm_formats2.cpp src/up_gm_rnc.cpp src/up_gm_js.cpp src/up_gm_detect.cpp src/up_gm_sweep.cpp
# (APH_SRC yukarıda tanımlı — analyzer/hardcore bu modülleri çağırır)
APH_UP_SRC := src/up_crypt.cpp

thanos_up: $(SRC) src/*.hpp src/*.inc $(UP_SRC) $(GM_SRC) $(INC_ASSETS)
	$(CXX) $(CXXFLAGS) $(filter-out src/main.cpp,$(SRC)) $(APH_SRC) $(APH_UP_SRC) $(GM_SRC) \
		src/up_algo.cpp src/up_upx_pe.cpp src/up_upx_elf.cpp \
		src/up_formats.cpp src/up_engine.cpp src/up_main.cpp -o thanos_up $(LDFLAGS)

thanos_up.exe: $(SRC) src/*.hpp src/*.inc $(UP_SRC) $(GM_SRC) $(INC_ASSETS)
	$(CXXWIN) $(CXXFLAGS) $(filter-out src/main.cpp,$(SRC)) $(APH_SRC) $(APH_UP_SRC) $(GM_SRC) \
		src/up_algo.cpp src/up_upx_pe.cpp src/up_upx_elf.cpp \
		src/up_formats.cpp src/up_engine.cpp src/up_main.cpp -o thanos_up.exe -lws2_32 -static

devplus: thanos thanos_up
