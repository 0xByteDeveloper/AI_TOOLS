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
    src/fusion/fusion.cpp \
    src/cli/main.cpp \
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
