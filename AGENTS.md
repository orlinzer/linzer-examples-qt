# AGENTS.md

Operating instructions for AI coding agents working in `linzer-examples-qt` (C++20 + CMake + Qt 6 Widgets example).

## Commands

- `./run.sh help` — list available commands
- `./run.sh git-hooks-init` — enable local `.githooks/` (`pre-commit` + `pre-push`)
- `./run.sh validate-sh` — validate shell scripts
- `cmake -S . -B build -DBUILD_QT_APP=OFF && cmake --build build && ctest --test-dir build --output-on-failure` — build headless core and run tests

## Rules

- Branch from `dev` and open a PR targeting `main`.
- Never commit secrets or local environment files.
