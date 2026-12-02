# linzer-examples-qt

Native cross-platform desktop UI example built with **C++20**, **Qt 6 Widgets**, and **CMake**.

## Stack

- **Language:** C++20 (`-Wall -Wextra -Wpedantic`)
- **UI Toolkit:** Qt 6 Widgets (`QMainWindow`, Signals & Slots, `Qt6::Test`)
- **Build & Test:** CMake + CTest (with decoupled `qt_example_core` static library)
- **CI:** GitHub Actions (Ubuntu + `qt6-base-dev` + headless `QT_QPA_PLATFORM=offscreen` UI tests)

## Prerequisites (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y cmake g++ qt6-base-dev
```

## Quickstart

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/linzer_qt_app
```

> If `qt6-base-dev` is not yet installed locally, `cmake` still builds and runs `core_tests` for the UI-independent C++20 core library. Pass `-DREQUIRE_QT6=ON` to require Qt 6 strictly (used in CI).

## License

This project is licensed under the [MIT License](./LICENSE).
