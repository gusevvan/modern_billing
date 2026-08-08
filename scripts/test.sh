#!/usr/bin/env bash
# Запускает тесты для уже собранного варианта. См. scripts/build.sh.
set -euo pipefail

CONFIG="${1:?usage: test.sh <asan_ubsan|tsan|release>}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

case "$CONFIG" in
  asan_ubsan|tsan) BUILD_TYPE=Debug ;;
  release)  BUILD_TYPE=Release ;;
  *) echo "unknown config: $CONFIG (expected asan_ubsan|tsan|release)" >&2; exit 1 ;;
esac

ctest --test-dir "build/$CONFIG/build/$BUILD_TYPE" --output-on-failure
