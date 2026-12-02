#include "core/sensor_source.hpp"

#include <algorithm>
#include <cmath>

namespace linzer::qt_monitor {

double SimulatedSensorSource::sample(const SensorSpec& spec, std::uint64_t tick_index) const {
    const double t = static_cast<double>(tick_index) * spec.frequency_scale + spec.phase_rad;
    const double primary = std::sin(t);
    const double harmonic = 0.35 * std::sin(2.3 * t + 0.7);
    const double ripple = 0.15 * std::cos(5.1 * t);

    const double raw = spec.base_value + spec.amplitude * (primary + harmonic + ripple) * 0.68;
    return std::clamp(raw, spec.min_value, spec.max_value);
}

std::vector<SensorSpec> default_sensor_specs() {
    return {
        SensorSpec{
            .id = "cpu_temp",
            .name = "CPU Core Temp",
            .unit = "C",
            .min_value = 20.0,
            .max_value = 105.0,
            .warning_threshold = 72.0,
            .critical_threshold = 86.0,
            .base_value = 58.0,
            .amplitude = 18.0,
            .phase_rad = 0.2,
            .frequency_scale = 0.22,
        },
        SensorSpec{
            .id = "mem_load",
            .name = "Memory Load",
            .unit = "%",
            .min_value = 0.0,
            .max_value = 100.0,
            .warning_threshold = 78.0,
            .critical_threshold = 90.0,
            .base_value = 62.0,
            .amplitude = 20.0,
            .phase_rad = 1.4,
            .frequency_scale = 0.16,
        },
        SensorSpec{
            .id = "bus_voltage",
            .name = "Rail Voltage",
            .unit = "V",
            .min_value = 10.5,
            .max_value = 14.0,
            .warning_threshold = 12.8,
            .critical_threshold = 13.3,
            .base_value = 12.15,
            .amplitude = 0.65,
            .phase_rad = 2.6,
            .frequency_scale = 0.30,
        },
        SensorSpec{
            .id = "loop_latency",
            .name = "Control Loop Latency",
            .unit = "ms",
            .min_value = 0.0,
            .max_value = 40.0,
            .warning_threshold = 18.0,
            .critical_threshold = 28.0,
            .base_value = 11.5,
            .amplitude = 9.0,
            .phase_rad = 3.9,
            .frequency_scale = 0.27,
        },
    };
}

} // namespace linzer::qt_monitor
