#!/bin/bash
# PackerFinderGOD — Linux derleme (C++17, sıfır bağımlılık)
set -e
cd "$(dirname "$0")"
make -j4
echo "OK: build/pfgod — deneme: ./build/pfgod selftest"
