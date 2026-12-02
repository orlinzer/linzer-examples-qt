#pragma once

#include "core/ring_buffer.hpp"
#include "core/sensor_source.hpp"
#include "core/sensor_types.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace linzer::qt_monitor {

class MonitorEngine {
public:
    explicit MonitorEngine(std::vector<SensorSpec> specs = default_sensor_specs(),
                           std::unique_ptr<SensorSource> source = std::make_unique<SimulatedSensorSource>(),
                           std::size_t history_capacity = 120,
                           std::size_t max_alerts = 64);

    void tick(std::uint64_t timestamp_ms);
    void inject_spike(std::size_t channel_index, std::uint64_t timestamp_ms);
    bool set_thresholds(std::size_t channel_index, double warning_threshold, double critical_threshold);
    void clear_history();

    [[nodiscard]] std::size_t channel_count() const noexcept;
    [[nodiscard]] const SensorSpec& spec(std::size_t channel_index) const;
    [[nodiscard]] std::vector<SensorSample> samples(std::size_t channel_index) const;
    [[nodiscard]] ChannelStats stats(std::size_t channel_index) const;
    [[nodiscard]] std::vector<AlertEvent> alerts() const;
    [[nodiscard]] std::size_t active_alert_count() const noexcept;
    [[nodiscard]] std::uint64_t tick_count() const noexcept;

    [[nodiscard]] std::string export_csv() const;

    [[nodiscard]] static AlertState classify(const SensorSpec& spec, double value) noexcept;

private:
    struct ChannelState {
        SensorSpec spec;
        RingBuffer<SensorSample> history;
        AlertState last_state{AlertState::Normal};
    };

    void record_sample(std::size_t channel_index, std::uint64_t timestamp_ms, double value);

    std::vector<ChannelState> channels_;
    std::unique_ptr<SensorSource> source_;
    RingBuffer<AlertEvent> alerts_;
    std::uint64_t tick_count_{0};
};

} // namespace linzer::qt_monitor
