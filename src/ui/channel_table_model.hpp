#pragma once

#include "core/monitor_engine.hpp"

#include <QAbstractTableModel>

namespace linzer::qt_monitor {

class ChannelTableModel final : public QAbstractTableModel {
    Q_OBJECT

public:
    explicit ChannelTableModel(const MonitorEngine& engine, QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section,
                                      Qt::Orientation orientation,
                                      int role = Qt::DisplayRole) const override;

    void refreshAll();

private:
    const MonitorEngine& engine_;
};

} // namespace linzer::qt_monitor
