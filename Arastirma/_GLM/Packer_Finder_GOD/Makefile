# =============================================================================
# PackerFinderGOD v1.1.1 — Makefile (C++17, sıfır bağımlılık; Linux + Windows-cross)
# [v1.1.1/6.10] GERÇEK object-file tabanlı paralel derleme: her .cpp ayrı birim
# olarak build/obj/*.o üretir → `make -j4` artık dört bağımsız derleme işidir
# (v1.1.0 tüm kaynakları TEK derleyici çağrısına sokuyordu; -j etkisizdi).
# Bağımlılık takibi: -MMD -MP ile başlık değişince ilgili .o'ler yeniden kurulur.
# Hedefler: all (pfgod) | asan | ubsan | selftest | clean | win (cross, varsa)
# =============================================================================
CXX      ?= g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Isrc
LDFLAGS  :=

SRC := \
    src/pedetect/PeFile.cpp \
    src/pedetect/hash.cpp \
    src/detect/PackerDetect.cpp \
    src/detect/CompilerDetect.cpp \
    src/tls/TlsEngine.cpp \
    src/tls/TlsAlgoStatic.cpp \
    src/tls/TlsAlgoCompiler.cpp \
    src/tls/TlsAlgoPacker.cpp \
    src/sig/sigengine.cpp \
    src/engines/vmp.cpp \
    src/engines/nrv.cpp \
    src/engines/aplib.cpp \
    src/engines/crypt_pe.cpp \
    src/engines/pyinstaller.cpp \
    src/engines/upx_pe.cpp \
    src/engines/android.cpp \
    src/engines/scanner.cpp \
    src/engines/unpacker.cpp \
    src/engines/parr_run.cpp \
    src/fusion/fusion.cpp \
    src/parr/parse.cpp \
    src/parr/rich.cpp \
    src/parr/imphash.cpp \
    src/parr/malfam.cpp \
    src/parr/dosx.cpp \
    src/parr/heur.cpp \
    src/parr/auth.cpp \
    src/parr/floss.cpp \
    src/parr/forensics.cpp \
    src/parr/sss.cpp \
    src/parr/sssf.cpp \
    src/parr/plan.cpp \
    src/parr/up_algo.cpp \
    src/parr/upx_elf.cpp \
    src/parr/upx_pe.cpp \
    src/parr/formats.cpp \
    src/cli/main.cpp \
    src/tests/selftest_parr.cpp \
    src/tests/selftest.cpp

BUILD := build
OBJ   := $(addprefix $(BUILD)/obj/,$(SRC:.cpp=.o))
AOBJ  := $(addprefix $(BUILD)/obj_asan/,$(SRC:.cpp=.o))
UOBJ  := $(addprefix $(BUILD)/obj_ubsan/,$(SRC:.cpp=.o))
DEP   := $(OBJ:.o=.d) $(AOBJ:.o=.d) $(UOBJ:.o=.d)

.PHONY: all asan ubsan selftest clean win

all: $(BUILD)/pfgod

# ---- Release (paralel: make -j N) -------------------------------------------
$(BUILD)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/pfgod: $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $@ $(LDFLAGS)

# ---- ASAN+UBSAN (ayrı obje dizini — release'i kirletmez) ---------------------
$(BUILD)/obj_asan/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1 -MMD -MP -c $< -o $@

$(BUILD)/pfgod_asan: $(AOBJ)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined $(AOBJ) -o $@ $(LDFLAGS)

asan: $(BUILD)/pfgod_asan

# ---- UBSAN (ayrı obje dizini) ------------------------------------------------
$(BUILD)/obj_ubsan/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fsanitize=undefined -fno-sanitize-recover=all -g -O1 -MMD -MP -c $< -o $@

$(BUILD)/pfgod_ubsan: $(UOBJ)
	$(CXX) $(CXXFLAGS) -fsanitize=undefined -fno-sanitize-recover=all $(UOBJ) -o $@ $(LDFLAGS)

ubsan: $(BUILD)/pfgod_ubsan

# ---- selftest ---------------------------------------------------------------
selftest: $(BUILD)/pfgod
	./build/pfgod selftest

# ---- MinGW cross (araç zinciri varsa; yoksa dürüstçe hata verir) -------------
MINGW := $(shell command -v x86_64-w64-mingw32-g++ 2>/dev/null)
win:
ifndef MINGW
	@echo "HATA: x86_64-w64-mingw32-g++ bulunamadi (sudo apt install mingw-w64)"
	@exit 1
else
	@mkdir -p $(BUILD)/win
	$(CXX) $(CXXFLAGS) -static $(SRC) -o $(BUILD)/win/pfgod.exe \
	    $(shell x86_64-w64-mingw32-g++ -print-file-name=libwinpthread.a) -lshlwapi
endif

clean:
	rm -rf $(BUILD)

-include $(DEP)
