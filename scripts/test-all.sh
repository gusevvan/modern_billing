#!/usr/bin/env bash
# Собирает и тестирует ВСЕ конфигурации (asan_ubsan/tsan/release) и печатает сводный отчёт.
# Обязателен по завершении любой задачи, перед оформлением PR — см. CLAUDE.md.
# Использование: docker compose run --rm dev scripts/test-all.sh
set -uo pipefail  # без -e: нужно собрать отчёт, даже если какой-то конфиг упал

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

REPORT_DIR="$ROOT_DIR/build/test-report"
mkdir -p "$REPORT_DIR"
SUMMARY="$REPORT_DIR/summary.md"
{
  echo "# Отчёт по юнит-тестам"
  echo "_сгенерировано: $(date -u +%Y-%m-%dT%H:%M:%SZ)_"
  echo
} > "$SUMMARY"

OVERALL_STATUS=0

for CONFIG in asan_ubsan tsan release; do
  case "$CONFIG" in
    asan_ubsan|tsan) BUILD_TYPE=Debug ;;
    release)  BUILD_TYPE=Release ;;
  esac

  LOG="$REPORT_DIR/$CONFIG.log"
  JUNIT="$REPORT_DIR/$CONFIG-junit.xml"
  : > "$LOG"

  if scripts/build.sh "$CONFIG" >>"$LOG" 2>&1 \
      && ctest --test-dir "build/$CONFIG/build/$BUILD_TYPE" --output-on-failure \
               --output-junit "$JUNIT" >>"$LOG" 2>&1; then
    STATUS="OK"
  else
    STATUS="FAILED"
    OVERALL_STATUS=1
  fi

  PASSED_LINE="$(grep -oE '[0-9]+% tests passed, [0-9]+ tests failed out of [0-9]+' "$LOG" | tail -1 || true)"
  echo "- **$CONFIG** (${BUILD_TYPE}): ${STATUS}${PASSED_LINE:+ — ${PASSED_LINE}}" >> "$SUMMARY"
done

{
  echo
  if [[ "$OVERALL_STATUS" -eq 0 ]]; then
    echo "**Итог: все конфигурации (asan_ubsan/tsan/release) прошли.**"
  else
    echo "**Итог: есть провалы — см. build/test-report/<config>.log**"
  fi
} >> "$SUMMARY"

cat "$SUMMARY"
exit "$OVERALL_STATUS"
