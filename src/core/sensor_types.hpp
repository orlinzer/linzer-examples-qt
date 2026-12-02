#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace linzer::qt_monitor {

enum class AlertState {
    Normal,
    Warning,
    Critical,
};

[[nodiscard]] inline const char* alert_state_label(AlertState state) noexcept {
    switch (state) {
        case AlertState::Normal:
            return "Normal";
        case AlertState::Warning:
            return "Warning";
        case AlertState::Critical:
            return "Critical";
    }
    return "Normal";
}

struct SensorSpec {
    std::string id;
    std::string name;
    std::string unit;
    double min_value{0.0};
    double max_value{100.0};
    double warning_threshold{75.0};
    double critical_threshold{90.0};
    double base_value{50.0};
    double amplitude{15.0};
    double phase_rad{0.0};
    double frequency_scale{0.25};
};

struct SensorSample {
    std::uint64_t timestamp_ms{0};
    double value{0.0};
    AlertState state{AlertState::Normal};
};

struct ChannelStats {
    double latest{0.0};
    double min{0.0};
    double max{0.0};
    double average{0.0};
    std::size_t sample_count{0};
    AlertState state{AlertState::Normal};
};

struct AlertEvent {
    std::uint64_t timestamp_ms{0};
    std::string channel_name;
    std::string unit;
    double value{0.0};
    AlertState state{AlertState::Normal};
};

} // namespace linzer::qt_monitor
