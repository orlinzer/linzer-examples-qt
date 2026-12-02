#include "core/monitor_engine.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace linzer::qt_monitor {

MonitorEngine::MonitorEngine(std::vector<SensorSpec> specs,
                             std::unique_ptr<SensorSource> source,
                             std::size_t history_capacity,
                             std::size_t max_alerts)
    : source_(std::move(source)), alerts_(max_alerts) {
    if (!source_) {
        throw std::invalid_argument("SensorSource must not be null");
    }
    channels_.reserve(specs.size());
    for (auto& s : specs) {
        channels_.push_back(ChannelState{
            .spec = std::move(s),
            .history = RingBuffer<SensorSample>(history_capacity),
            .last_state = AlertState::Normal,
        });
    }
}

AlertState MonitorEngine::classify(const SensorSpec& spec, double value) noexcept {
    if (value >= spec.critical_threshold) {
        return AlertState::Critical;
    }
    if (value >= spec.warning_threshold) {
        return AlertState::Warning;
    }
    return AlertState::Normal;
}

void MonitorEngine::record_sample(std::size_t channel_index,
                                  std::uint64_t timestamp_ms,
                                  double value) {
    auto& channel = channels_.at(channel_index);
    const double clamped = std::clamp(value, channel.spec.min_value, channel.spec.max_value);
    const AlertState state = classify(channel.spec, clamped);

    channel.history.push(SensorSample{
        .timestamp_ms = timestamp_ms,
        .value = clamped,
        .state = state,
    });

    if (state != AlertState::Normal && state != channel.last_state) {
        alerts_.push(AlertEvent{
            .timestamp_ms = timestamp_ms,
            .channel_name = channel.spec.name,
            .unit = channel.spec.unit,
            .value = clamped,
            .state = state,
        });
    }
    channel.last_state = state;
}

void MonitorEngine::tick(std::uint64_t timestamp_ms) {
    ++tick_count_;
    for (std::size_t i = 0; i < channels_.size(); ++i) {
        const double value = source_->sample(channels_[i].spec, tick_count_);
        record_sample(i, timestamp_ms, value);
    }
}

void MonitorEngine::inject_spike(std::size_t channel_index, std::uint64_t timestamp_ms) {
    if (channel_index >= channels_.size()) {
        return;
    }
    const auto& channel_spec = channels_[channel_index].spec;
    const double span = channel_spec.max_value - channel_spec.critical_threshold;
    const double spike_value =
        std::min(channel_spec.max_value, channel_spec.critical_threshold + std::max(0.5, span * 0.45));
    record_sample(channel_index, timestamp_ms, spike_value);
}

bool MonitorEngine::set_thresholds(std::size_t channel_index,
                                   double warning_threshold,
                                   double critical_threshold) {
    if (channel_index >= channels_.size()) {
        return false;
    }
    auto& channel = channels_[channel_index];
    if (warning_threshold < channel.spec.min_value ||
        critical_threshold > channel.spec.max_value ||
        warning_threshold >= critical_threshold) {
        return false;
    }
    channel.spec.warning_threshold = warning_threshold;
    channel.spec.critical_threshold = critical_threshold;
    return true;
}

void MonitorEngine::clear_history() {
    for (auto& channel : channels_) {
        channel.history.clear();
        channel.last_state = AlertState::Normal;
    }
    alerts_.clear();
    tick_count_ = 0;
}

std::size_t MonitorEngine::channel_count() const noexcept {
    return channels_.size();
}

const SensorSpec& MonitorEngine::spec(std::size_t channel_index) const {
    return channels_.at(channel_index).spec;
}

std::vector<SensorSample> MonitorEngine::samples(std::size_t channel_index) const {
    return channels_.at(channel_index).history.to_vector();
}

ChannelStats MonitorEngine::stats(std::size_t channel_index) const {
    const auto& channel = channels_.at(channel_index);
    const std::size_t count = channel.history.size();
    if (count == 0) {
        return ChannelStats{};
    }

    double min_val = channel.history.at(0).value;
    double max_val = min_val;
    double sum = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const double v = channel.history.at(i).value;
        min_val = std::min(min_val, v);
        max_val = std::max(max_val, v);
        sum += v;
    }

    const auto& latest_sample = channel.history.back();
    return ChannelStats{
        .latest = latest_sample.value,
        .min = min_val,
        .max = max_val,
        .average = sum / static_cast<double>(count),
        .sample_count = count,
        .state = classify(channel.spec, latest_sample.value),
    };
}

std::vector<AlertEvent> MonitorEngine::alerts() const {
    return alerts_.to_vector();
}

std::size_t MonitorEngine::active_alert_count() const noexcept {
    std::size_t active = 0;
    for (std::size_t i = 0; i < channels_.size(); ++i) {
        if (!channels_[i].history.empty()) {
            if (classify(channels_[i].spec, channels_[i].history.back().value) != AlertState::Normal) {
                ++active;
            }
        }
    }
    return active;
}

std::uint64_t MonitorEngine::tick_count() const noexcept {
    return tick_count_;
}

std::string MonitorEngine::export_csv() const {
    std::ostringstream out;
    out << "timestamp_ms,channel_id,channel_name,value,unit,status\r\n";
    out << std::fixed << std::setprecision(2);

    for (const auto& channel : channels_) {
        const auto history = channel.history.to_vector();
        for (const auto& sample : history) {
            out << sample.timestamp_ms << ',' << channel.spec.id << ',' << channel.spec.name << ','
                << sample.value << ',' << channel.spec.unit << ','
                << alert_state_label(sample.state) << "\r\n";
        }
    }
    return out.str();
}

} // namespace linzer::qt_monitor
