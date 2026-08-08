# Changelog

Все заметные изменения проекта фиксируются в этом файле.
Формат основан на [Keep a Changelog](https://keepachangelog.com/ru/1.1.0/).

## [Unreleased]

### Added
- Изолированное Docker-окружение для сборки: Clang 18, GCC 13, Conan 2, clang-tidy,
  clang-format — ничего не устанавливается на хост.
- Три сборочные конфигурации: `asan_ubsan` (Clang, ASan+UBSan), `tsan` (Clang,
  ThreadSanitizer), `release` (GCC, без санитайзеров).
- Скрипты `scripts/build.sh`, `scripts/test.sh`, `scripts/test-all.sh`, `scripts/lint.sh`,
  `scripts/git-identity.sh`.
- Смок-тест на GoogleTest, проверяющий сборку и корректность самодельного C++20-корутинного
  типа (по пути пойман и исправлен реальный use-after-free в тестовом коде).
- `.clang-format` и `.clang-tidy` с курированным набором проверок.
- `CLAUDE.md` — правила разработки: изоляция окружения, тестирование, git-флоу (ветка
  `develop`, задачные ветки, два обязательных одобрения перед мержем), обязательный
  Changelog, git-идентичность ИИ, архитектурная дисциплина, правила по деньгам.
- Независимый ревью-субагент `task-reviewer` (`.claude/agents/task-reviewer.md`),
  обязательный перед тем, как задача считается завершённой.
- `docs/domain-requirements.md` — бизнес-требования и уроки из предыдущего проекта.
- `docs/architecture-proposal-v0.1.md` — согласованная архитектура (ядро как
  domain-agnostic агрегатор плагинов, dlopen-граница, Boost.Asio) и открытые follow-up
  вопросы (ABI протокола, эргономичная async-обёртка для плагинов).
- ADR-0001 (изоляция dev-окружения), ADR-0002 (независимый ревью-субагент).
- Раздел CLAUDE.md "Гигиена сборки" — правила, чтобы многие итерации build/test не копили
  мусор (контейнеры всегда `--rm`, ccache включён, политика очистки Docker build cache).

### Fixed
- ccache фактически не работал (том `ccache-data` создавался с владельцем `root`, запись
  падала с Permission denied, а `scripts/build.sh` даже не подключал ccache как compiler
  launcher) — теперь `docker/Dockerfile` гарантирует владельца `dev` при инициализации тома,
  `scripts/build.sh` использует `CMAKE_C/CXX_COMPILER_LAUNCHER=ccache`. Проверено: холодная
  сборка → кэш-мисс, повторная → кэш-хит.
- По итогам независимого ревью: `CCACHE_MAXSIZE=5G` теперь задан явно в `docker-compose.yml`
  (раньше 5 GiB были недокументированным дефолтом самого ccache, не настройкой репозитория).
  CLAUDE.md уточнён: правка Dockerfile не чинит задним числом уже существующий root-owned
  том — для тех, кто ловил баг раньше коммита `1e1b3ff`, нужен разовый `docker volume rm
  billing_ccache-data`.
- `docs/core-implementation-plan.md` — исследование внутренней декомпозиции ядра (7 модулей),
  разбивка на задачи T0–T7 для реализации ядра. Реализация ещё не начата, ждёт согласования.

### Changed
- `docs/core-implementation-plan.md` (v0.2): пересмотрен ABI (тонкий C-слой + общая C++ SDK
  с корутинами на общем `io_context`, fingerprint-gate тулчейна вместо чистого C-callback'а —
  устраняет разрыв между event loop ядра и кодом плагина), добавлен контракт фронтенд↔бэкенд
  (JSON Schema + UI-хинты для описания вызываемых действий плагина), добавлен явный список
  ABI-рисков. Модель доверия плагинов решена: все плагины, включая от внешних вендоров,
  собираются через наш пайплайн.
