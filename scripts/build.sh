#!/usr/bin/env bash
# Конфигурирует и собирает один из именованных вариантов сборки внутри Docker-контейнера.
# Использование (снаружи контейнера): docker compose run --rm dev scripts/build.sh <config>
# config: asan_ubsan | tsan | release
set -euo pipefail

CONFIG="${1:?usage: build.sh <asan_ubsan|tsan|release>}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

case "$CONFIG" in
  asan_ubsan)
    PROFILE=conan/profiles/clang
    BUILD_TYPE=Debug
    CC_BIN=/usr/bin/clang-18
    CXX_BIN=/usr/bin/clang++-18
    CMAKE_EXTRA=(-DENABLE_ASAN=ON -DENABLE_UBSAN=ON)
    ;;
  tsan)
    PROFILE=conan/profiles/clang
    BUILD_TYPE=Debug
    CC_BIN=/usr/bin/clang-18
    CXX_BIN=/usr/bin/clang++-18
    CMAKE_EXTRA=(-DENABLE_TSAN=ON)
    ;;
  release)
    PROFILE=conan/profiles/gcc
    BUILD_TYPE=Release
    CC_BIN=/usr/bin/gcc-13
    CXX_BIN=/usr/bin/g++-13
    CMAKE_EXTRA=()
    ;;
  *)
    echo "unknown config: $CONFIG (expected asan_ubsan|tsan|release)" >&2
    exit 1
    ;;
esac

OUT_DIR="build/$CONFIG"
GEN_DIR="$OUT_DIR/build/$BUILD_TYPE/generators"

conan install . -pr:h="$PROFILE" -pr:b="$PROFILE" -s build_type="$BUILD_TYPE" --build=missing -of "$OUT_DIR"

cmake -S . -B "$OUT_DIR/build/$BUILD_TYPE" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$GEN_DIR/conan_toolchain.cmake" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCMAKE_C_COMPILER="$CC_BIN" \
  -DCMAKE_CXX_COMPILER="$CXX_BIN" \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache \
  -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
  "${CMAKE_EXTRA[@]}"

cmake --build "$OUT_DIR/build/$BUILD_TYPE" -j"$(nproc)"

echo "Built '$CONFIG' -> $OUT_DIR/build/$BUILD_TYPE"
