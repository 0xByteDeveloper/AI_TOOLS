# =============================================================================
# PackerFinderGOD — Makefile (C++17, sıfır bağımlılık; Linux + Windows-cross)
# Hedefler: all (pfgod) | asan | ubsan | clean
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

OBJ := $(SRC:.cpp=.o)
BUILD := build

all: $(BUILD)/pfgod

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/pfgod: $(SRC) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@ $(LDFLAGS)

$(BUILD)/pfgod_asan: $(SRC) | $(BUILD)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer \
	    -g -O1 $(SRC) -o $@ $(LDFLAGS)

asan: $(BUILD)/pfgod_asan

ubsan: $(SRC) | $(BUILD)
	$(CXX) $(CXXFLAGS) -fsanitize=undefined -fno-sanitize-recover=all -g -O1 $(SRC) -o $(BUILD)/pfgod_ubsan $(LDFLAGS)

selftest: $(BUILD)/pfgod
	./build/pfgod selftest

clean:
	rm -rf $(BUILD) src/**/*.o

.PHONY: all asan ubsan selftest clean
