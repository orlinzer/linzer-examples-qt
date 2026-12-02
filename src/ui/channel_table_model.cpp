#include "ui/channel_table_model.hpp"

#include <QBrush>
#include <QColor>
#include <QString>

namespace linzer::qt_monitor {

namespace {

constexpr int kColumnCount = 6;

QColor stateColor(AlertState state) {
    switch (state) {
        case AlertState::Normal:
            return QColor("#4ade80");
        case AlertState::Warning:
            return QColor("#fbbf24");
        case AlertState::Critical:
            return QColor("#fb7185");
    }
    return QColor("#e2e8f0");
}

QString formatValue(double value, const std::string& unit) {
    return QString("%1 %2").arg(value, 0, 'f', 2).arg(QString::fromStdString(unit));
}

} // namespace

ChannelTableModel::ChannelTableModel(const MonitorEngine& engine, QObject* parent)
    : QAbstractTableModel(parent), engine_(engine) {}

int ChannelTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(engine_.channel_count());
}

int ChannelTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return kColumnCount;
}

QVariant ChannelTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) {
        return {};
    }

    const auto row = static_cast<std::size_t>(index.row());
    if (row >= engine_.channel_count()) {
        return {};
    }

    const auto& spec = engine_.spec(row);
    const auto stats = engine_.stats(row);

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case 0:
                return QString::fromStdString(spec.name);
            case 1:
                return stats.sample_count > 0 ? formatValue(stats.latest, spec.unit) : QString("--");
            case 2:
                return stats.sample_count > 0 ? formatValue(stats.min, spec.unit) : QString("--");
            case 3:
                return stats.sample_count > 0 ? formatValue(stats.average, spec.unit) : QString("--");
            case 4:
                return stats.sample_count > 0 ? formatValue(stats.max, spec.unit) : QString("--");
            case 5:
                return stats.sample_count > 0 ? QString::fromLatin1(alert_state_label(stats.state))
                                              : QString("Idle");
            default:
                return {};
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() >= 1 && index.column() <= 4) {
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        }
        return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role == Qt::ForegroundRole) {
        if (index.column() == 5 && stats.sample_count > 0) {
            return QBrush(stateColor(stats.state));
        }
        if (index.column() == 1 && stats.state != AlertState::Normal) {
            return QBrush(stateColor(stats.state));
        }
    }

    return {};
}

QVariant ChannelTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }

    switch (section) {
        case 0:
            return QString("Channel");
        case 1:
            return QString("Latest");
        case 2:
            return QString("Min");
        case 3:
            return QString("Avg");
        case 4:
            return QString("Max");
        case 5:
            return QString("Status");
        default:
            return {};
    }
}

void ChannelTableModel::refreshAll() {
    if (engine_.channel_count() == 0) {
        return;
    }
    emit dataChanged(index(0, 0),
                     index(static_cast<int>(engine_.channel_count()) - 1, kColumnCount - 1),
                     {Qt::DisplayRole, Qt::ForegroundRole});
}

} // namespace linzer::qt_monitor
