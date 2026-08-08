#!/usr/bin/env bash
# Настраивает git-идентичность ИИ-агента локально (только для этого репозитория, без
# --global) — коммиты ИИ не должны идти от лица личного git-пользователя хоста.
# См. CLAUDE.md, "Git-идентичность ИИ".
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
git config user.name "Claude Code"
git config user.email "noreply@anthropic.com"

echo "Local git identity set to: $(git config user.name) <$(git config user.email)>"
