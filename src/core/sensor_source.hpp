#pragma once

#include "core/sensor_types.hpp"

#include <cstdint>
#include <vector>

namespace linzer::qt_monitor {

class SensorSource {
public:
    virtual ~SensorSource() = default;

    [[nodiscard]] virtual double sample(const SensorSpec& spec, std::uint64_t tick_index) const = 0;
};

class SimulatedSensorSource final : public SensorSource {
public:
    [[nodiscard]] double sample(const SensorSpec& spec, std::uint64_t tick_index) const override;
};

[[nodiscard]] std::vector<SensorSpec> default_sensor_specs();

} // namespace linzer::qt_monitor
