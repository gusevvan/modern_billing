#!/usr/bin/env bash
# Статический анализ и проверка форматирования. Требует, чтобы конфигурация "asan_ubsan"
# уже была собрана (scripts/build.sh asan_ubsan) — используется её compile_commands.json.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

COMPILE_DB="build/asan_ubsan/build/Debug/compile_commands.json"
if [[ ! -f "$COMPILE_DB" ]]; then
  echo "compile_commands.json not found at $COMPILE_DB — run scripts/build.sh asan_ubsan first" >&2
  exit 1
fi

mapfile -t SOURCES < <(git ls-files '*.cpp' '*.hpp' '*.h' '*.cc')

echo "== clang-format --dry-run =="
if ((${#SOURCES[@]} > 0)); then
  clang-format --dry-run --Werror "${SOURCES[@]}"
fi

echo "== clang-tidy =="
if ((${#SOURCES[@]} > 0)); then
  clang-tidy -p "$(dirname "$COMPILE_DB")" "${SOURCES[@]}"
fi

echo "lint OK"
