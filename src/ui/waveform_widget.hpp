#pragma once

#include "core/sensor_types.hpp"

#include <QWidget>
#include <vector>

namespace linzer::qt_monitor {

class WaveformWidget final : public QWidget {
    Q_OBJECT

public:
    explicit WaveformWidget(QWidget* parent = nullptr);

    void setChannelData(const SensorSpec& spec, const std::vector<SensorSample>& samples);

    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    SensorSpec spec_{};
    std::vector<SensorSample> samples_;
    bool has_channel_{false};
};

} // namespace linzer::qt_monitor
