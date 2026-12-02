#include "core/monitor_engine.hpp"
#include "core/ring_buffer.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

class FixedSequenceSource final : public linzer::qt_monitor::SensorSource {
public:
    explicit FixedSequenceSource(std::vector<double> values) : values_(std::move(values)) {}

    double sample(const linzer::qt_monitor::SensorSpec& /*spec*/,
                  std::uint64_t tick_index) const override {
        if (values_.empty()) {
            return 0.0;
        }
        return values_[(tick_index - 1) % values_.size()];
    }

private:
    std::vector<double> values_;
};

bool expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

bool test_ring_buffer_wraparound() {
    linzer::qt_monitor::RingBuffer<int> ring(3);
    ring.push(10);
    ring.push(20);
    ring.push(30);
    ring.push(40); // evicts 10
    ring.push(50); // evicts 20

    const auto values = ring.to_vector();
    bool ok = true;
    ok &= expect(ring.size() == 3, "RingBuffer size must stay capped at capacity");
    ok &= expect(values == std::vector<int>({30, 40, 50}), "RingBuffer must preserve chronological order");
    ok &= expect(ring.back() == 50, "RingBuffer back() must return newest item");

    ring.clear();
    ok &= expect(ring.empty(), "RingBuffer clear() must reset size to 0");
    return ok;
}

bool test_monitor_engine_stats_alerts_and_csv() {
    using namespace linzer::qt_monitor;

    std::vector<SensorSpec> specs{
        SensorSpec{
            .id = "temp",
            .name = "Core Temp",
            .unit = "C",
            .min_value = 0.0,
            .max_value = 100.0,
            .warning_threshold = 70.0,
            .critical_threshold = 85.0,
            .base_value = 50.0,
            .amplitude = 10.0,
        },
    };

    auto source = std::make_unique<FixedSequenceSource>(std::vector<double>{50.0, 75.0, 90.0});
    MonitorEngine engine(specs, std::move(source), 10, 10);

    engine.tick(1000);
    engine.tick(2000);
    engine.tick(3000);

    const auto s = engine.stats(0);
    bool ok = true;
    ok &= expect(s.sample_count == 3, "Expected 3 samples");
    ok &= expect(std::abs(s.min - 50.0) < 1e-6, "Expected min 50.0");
    ok &= expect(std::abs(s.max - 90.0) < 1e-6, "Expected max 90.0");
    ok &= expect(std::abs(s.latest - 90.0) < 1e-6, "Expected latest 90.0");
    ok &= expect(std::abs(s.average - (215.0 / 3.0)) < 1e-4, "Expected accurate average");
    ok &= expect(s.state == AlertState::Critical, "Expected Critical state at 90.0");
    ok &= expect(engine.active_alert_count() == 1, "Expected 1 active alert channel");
    ok &= expect(engine.alerts().size() == 2, "Expected Warning + Critical transition alert events");

    ok &= expect(!engine.set_thresholds(0, 90.0, 80.0), "Invalid threshold order must be rejected");
    ok &= expect(engine.set_thresholds(0, 60.0, 95.0), "Valid threshold update must succeed");
    ok &= expect(engine.stats(0).state == AlertState::Warning,
                 "Updated thresholds must immediately reclassify latest value");

    engine.inject_spike(0, 4000);
    ok &= expect(engine.stats(0).state == AlertState::Critical,
                 "Spike injection must push channel into Critical state");

    const std::string csv = engine.export_csv();
    ok &= expect(csv.find("timestamp_ms,channel_id,channel_name,value,unit,status") == 0,
                 "CSV must start with header");
    ok &= expect(csv.find("4000,temp,Core Temp") != std::string::npos,
                 "CSV must include injected spike sample");

    engine.clear_history();
    ok &= expect(engine.stats(0).sample_count == 0, "clear_history must empty channel buffers");
    ok &= expect(engine.alerts().empty(), "clear_history must empty alert events");
    return ok;
}

} // namespace

int main() {
    bool ok = true;
    ok &= test_ring_buffer_wraparound();
    ok &= test_monitor_engine_stats_alerts_and_csv();
    return ok ? 0 : 1;
}
