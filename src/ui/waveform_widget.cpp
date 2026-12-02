#include "ui/waveform_widget.hpp"

#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <algorithm>

namespace linzer::qt_monitor {

namespace {

QColor lineColorForState(AlertState state) {
    switch (state) {
        case AlertState::Normal:
            return QColor("#38bdf8");
        case AlertState::Warning:
            return QColor("#fbbf24");
        case AlertState::Critical:
            return QColor("#fb7185");
    }
    return QColor("#38bdf8");
}

} // namespace

WaveformWidget::WaveformWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(220);
}

void WaveformWidget::setChannelData(const SensorSpec& spec, const std::vector<SensorSample>& samples) {
    spec_ = spec;
    samples_ = samples;
    has_channel_ = true;
    update();
}

QSize WaveformWidget::minimumSizeHint() const {
    return {380, 220};
}

void WaveformWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds(rect());
    painter.fillRect(bounds, QColor("#0b1120"));

    // Outer frame border
    painter.setPen(QPen(QColor("#1e293b"), 1.0));
    painter.drawRoundedRect(bounds.adjusted(1.0, 1.0, -1.0, -1.0), 8.0, 8.0);

    if (!has_channel_) {
        painter.setPen(QColor("#64748b"));
        painter.drawText(bounds, Qt::AlignCenter, "Select a channel to inspect live waveform");
        return;
    }

    constexpr double kLeftPad = 56.0;
    constexpr double kRightPad = 18.0;
    constexpr double kTopPad = 38.0;
    constexpr double kBottomPad = 24.0;

    const QRectF plot(bounds.left() + kLeftPad,
                      bounds.top() + kTopPad,
                      std::max(10.0, bounds.width() - kLeftPad - kRightPad),
                      std::max(10.0, bounds.height() - kTopPad - kBottomPad));

    const double span = std::max(0.001, spec_.max_value - spec_.min_value);
    auto mapY = [&](double val) -> double {
        const double ratio = std::clamp((val - spec_.min_value) / span, 0.0, 1.0);
        return plot.bottom() - ratio * plot.height();
    };

    // Header title + latest readout
    QFont headerFont = painter.font();
    headerFont.setBold(true);
    headerFont.setPointSize(10);
    painter.setFont(headerFont);
    painter.setPen(QColor("#f8fafc"));
    painter.drawText(QRectF(plot.left(), 10.0, plot.width() * 0.6, 22.0),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QString::fromStdString(spec_.name));

    if (!samples_.empty()) {
        const auto& latest = samples_.back();
        painter.setPen(lineColorForState(latest.state));
        const QString readout = QString("%1 %2 (%3)")
                                    .arg(latest.value, 0, 'f', 2)
                                    .arg(QString::fromStdString(spec_.unit))
                                    .arg(QString::fromLatin1(alert_state_label(latest.state)));
        painter.drawText(QRectF(plot.left(), 10.0, plot.width(), 22.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         readout);
    }

    // Subtle horizontal grid + Y labels
    QFont axisFont = painter.font();
    axisFont.setBold(false);
    axisFont.setPointSize(8);
    painter.setFont(axisFont);

    constexpr int kGridSteps = 4;
    for (int i = 0; i <= kGridSteps; ++i) {
        const double frac = static_cast<double>(i) / static_cast<double>(kGridSteps);
        const double val = spec_.min_value + frac * span;
        const double y = mapY(val);

        painter.setPen(QPen(QColor("#1e293b"), 1.0));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        painter.setPen(QColor("#64748b"));
        painter.drawText(QRectF(4.0, y - 8.0, kLeftPad - 10.0, 16.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(val, 'f', 1));
    }

    // Warning and Critical dashed threshold guides
    auto drawThreshold = [&](double value, const QColor& color) {
        const double y = mapY(value);
        QPen pen(color, 1.0, Qt::DashLine);
        painter.setPen(pen);
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    };
    drawThreshold(spec_.warning_threshold, QColor(251, 191, 36, 140));
    drawThreshold(spec_.critical_threshold, QColor(251, 113, 133, 165));

    if (samples_.empty()) {
        painter.setPen(QColor("#64748b"));
        painter.drawText(plot, Qt::AlignCenter, "Waiting for sensor samples...");
        return;
    }

    const QColor strokeColor = lineColorForState(samples_.back().state);
    const std::size_t count = samples_.size();

    QPainterPath linePath;
    QPainterPath fillPath;

    for (std::size_t i = 0; i < count; ++i) {
        const double xRatio =
            count > 1 ? static_cast<double>(i) / static_cast<double>(count - 1) : 1.0;
        const double x = plot.left() + xRatio * plot.width();
        const double y = mapY(samples_[i].value);

        if (i == 0) {
            linePath.moveTo(x, y);
            fillPath.moveTo(x, plot.bottom());
            fillPath.lineTo(x, y);
        } else {
            linePath.lineTo(x, y);
            fillPath.lineTo(x, y);
        }

        if (i + 1 == count) {
            fillPath.lineTo(x, plot.bottom());
            fillPath.closeSubpath();
        }
    }

    QLinearGradient fillGradient(plot.topLeft(), plot.bottomLeft());
    QColor topFill = strokeColor;
    topFill.setAlpha(75);
    QColor bottomFill = strokeColor;
    bottomFill.setAlpha(4);
    fillGradient.setColorAt(0.0, topFill);
    fillGradient.setColorAt(1.0, bottomFill);
    painter.fillPath(fillPath, fillGradient);

    painter.setPen(QPen(strokeColor, 2.0));
    painter.drawPath(linePath);

    // Highlight latest sample point
    const double lastX = plot.right();
    const double lastY = mapY(samples_.back().value);
    painter.setBrush(strokeColor);
    painter.setPen(QPen(QColor("#020617"), 1.5));
    painter.drawEllipse(QPointF(lastX, lastY), 4.0, 4.0);
}

} // namespace linzer::qt_monitor
