# linzer-examples-qt — Real-Time Sensor & Metric Monitor

[![CI](https://github.com/orlinzer/linzer-examples-qt/actions/workflows/ci.yml/badge.svg)](https://github.com/orlinzer/linzer-examples-qt/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](./LICENSE)

A native cross-platform **Real-Time Sensor & Metric Monitor** built with **C++20**, **Qt 6 Widgets**, and **CMake**. Demonstrates clean separation between a zero-dependency C++20 monitoring core (`RingBuffer<T>`, pluggable `SensorSource`, alert engine) and an idiomatic Qt 6 Widgets interface featuring `QAbstractTableModel`, a custom antialiased `QPainter` waveform chart, live threshold controls, and headless `Qt6::Test` UI testing.

## Architecture

```mermaid
flowchart LR
    Timer["QTimer\n(100ms - 1000ms)"] -->|tick| Window["MainWindow (QMainWindow)"]
    Window --> Engine["MonitorEngine (Pure C++20)"]
    Engine --> SourcePort["SensorSource Interface"]
    SourcePort --> SimSource["v1: SimulatedSensorSource\n(deterministic multi-harmonic)"]
    SourcePort -.->|v2+ swap| HwSource["v2+: /proc, Serial/CAN, or MQTT Source"]
    Engine --> Buffers["Fixed-Capacity RingBuffer&lt;T&gt;\n(O(1) push, zero-alloc steady state)"]
    Window --> TableModel["ChannelTableModel\n(QAbstractTableModel -> QTableView)"]
    Window --> Chart["WaveformWidget\n(Custom QPainter 2D Chart)"]
    Window --> Alerts["Alert Event Log + CSV Snapshot Export"]
```

## Key Features

- **Live Multi-Channel Instrument Table (`QAbstractTableModel` + `QTableView`):** Tracks 4 realistic engineering channels (*CPU Core Temp*, *Memory Load*, *Rail Voltage*, *Control Loop Latency*) with live *Latest / Min / Avg / Max / Status* columns and color-coded alert states (*Normal*, *Warning*, *Critical*).
- **Custom `QPainter` Waveform Chart (`WaveformWidget`):** Antialiased 2D live line chart with gradient area fill, Y-axis scale gridlines, dashed Warning/Critical threshold guides, and latest-sample readout badge — built directly on `Qt6::Widgets` with zero extra chart-module bloat.
- **Interactive Controls & Fault Injection:** Pause/Resume sampling, adjust sample rate (`100 ms` – `1000 ms`), tune Warning/Critical alert thresholds live per channel, trigger **Inject Fault Spike** to test Critical transitions, and export recorded samples via `QFileDialog` CSV snapshot.
- **Decoupled C++20 Core (`qt_example_core`):** Fixed-capacity `RingBuffer<T>` and `MonitorEngine` compile with `-Wall -Wextra -Wpedantic` and zero Qt dependency.
- **Automated Headless Testing:** Runs both pure C++20 unit tests (`core_tests`) and headless `Qt6::Test` widget interaction tests (`ui_tests` with `QT_QPA_PLATFORM=offscreen`) via CTest and GitHub Actions CI.

## Prerequisites (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y cmake g++ qt6-base-dev
```

## Quickstart

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREQUIRE_QT6=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/linzer_qt_app
```

> Without `qt6-base-dev` installed locally, running CMake without `-DREQUIRE_QT6=ON` still builds and runs `core_tests` for the UI-independent C++20 core library.

## Design Decisions & Trade-offs

| Decision | Why | Alternative Rejected | When to Revisit |
| --- | --- | --- | --- |
| **Pure C++20 `qt_example_core` library** | Keeps ring buffers, statistics, alerting, and CSV formatting framework-independent and instantaneously testable. | Embedding sensor math directly inside `QWidget` slots | Distributed ingestion pipelines |
| **Custom `QPainter` waveform widget** | Showcases real Qt 2D custom widget drawing with zero extra Qt module dependencies (`qt6-charts-dev` not required). | Pulling in `Qt6::Charts` or Qwt | Multi-axis scientific zooming/panning plots (`v2+`) |
| **Fixed-capacity `RingBuffer<T>`** | Guarantees bounded memory usage and O(1) sample ingestion during long-running monitoring sessions. | Unbounded `std::vector` append | Persistent time-series disk storage (`v2+` SQLite/WAL) |
| **Pluggable `SensorSource` interface** | Runs deterministically anywhere in `v1` while allowing drop-in Linux `/proc`, serial/CAN, or gRPC sources in `v2+`. | Hard-coding OS-specific `/proc` reads into the UI | Target hardware integration |

## Verification

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREQUIRE_QT6=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

- **`core_tests`:** Verifies `RingBuffer<T>` wraparound, `MonitorEngine` stats, alert transitions, threshold validation, spike injection, and CSV export.
- **`ui_tests`:** Verifies `MainWindow` channel initialization, Pause/Resume toggle, fault spike injection → Critical alert log update, Clear buffers, and live ticks headlessly via `Qt6::Test`.

## Roadmap (`v2+` Pluggable Extensions)

| `v1` Default | Planned `v2+` Extension |
| --- | --- |
| `SimulatedSensorSource` | Linux `/proc` system sampler, Serial/CAN bus, or MQTT subscriber |
| In-memory `RingBuffer<T>` | Persistent SQLite / ring-file session recording & replay |
| `Qt6::Widgets` desktop UI | Optional QML / Qt Quick frontend sharing `qt_example_core` |
| Single-thread `QTimer` sampling | Dedicated `QThread` acquisition worker with lock-free SPSC queue |

## License

This project is licensed under the [MIT License](./LICENSE).
