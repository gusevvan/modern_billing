#!/usr/bin/env bash
# Пушит текущую ветку в origin и открывает PR в develop через gh CLI.
# Требует: gh CLI на хосте, переменная окружения GH_TOKEN (Personal Access Token
# с правами на этот репозиторий) — gh подхватывает её автоматически, без gh auth login.
# GH_TOKEN можно задать в шелле или в некоммитящемся .env в корне репозитория
# (см. .env.example) — файл .env подхватывается автоматически, если существует.
# Base всегда develop — см. CLAUDE.md, "Git-флоу" (задачные ветки мержатся только в develop).
# Использование: scripts/open-pr.sh <title> <body-file>
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"

if [[ -f .env ]]; then
    set -a
    # shellcheck disable=SC1091
    source .env
    set +a
fi

# Обычный `git push` не понимает GH_TOKEN сам по себе — это переменная только для gh.
# Настраиваем gh как credential helper для github.com (локально, только этот репозиторий),
# чтобы git при пуше по HTTPS брал токен через gh, который сам читает GH_TOKEN.
git config --unset-all credential.https://github.com.helper 2>/dev/null || true
git config --add credential.https://github.com.helper ""
git config --add credential.https://github.com.helper "!gh auth git-credential"

branch="$(git rev-parse --abbrev-ref HEAD)"

if [[ "$branch" == "develop" || "$branch" == "main" || "$branch" == "master" ]]; then
    echo "Отказ: нельзя открывать PR из '$branch' — переключись на задачную ветку." >&2
    exit 1
fi

if ! command -v gh >/dev/null 2>&1; then
    echo "gh CLI не найден в PATH." >&2
    exit 1
fi

if [[ -z "${GH_TOKEN:-}" ]]; then
    echo "GH_TOKEN не установлен в окружении — gh не сможет аутентифицироваться." >&2
    exit 1
fi

if [[ $# -lt 2 ]]; then
    echo "Использование: $0 <title> <body-file>" >&2
    exit 1
fi

title="$1"
body_file="$2"

if [[ ! -f "$body_file" ]]; then
    echo "Файл с телом PR не найден: $body_file" >&2
    exit 1
fi

git push -u origin "$branch"

gh pr create \
    --base develop \
    --head "$branch" \
    --title "$title" \
    --body-file "$body_file"
