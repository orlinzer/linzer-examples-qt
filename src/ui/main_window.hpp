#pragma once

#include "core/monitor_engine.hpp"

#include <QMainWindow>
#include <cstddef>

class QComboBox;
class QDoubleSpinBox;
class QListWidget;
class QPushButton;
class QTableView;
class QTimer;

namespace linzer::qt_monitor {

class ChannelTableModel;
class WaveformWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    [[nodiscard]] const MonitorEngine& engine() const noexcept;
    [[nodiscard]] bool isSamplingRunning() const noexcept;
    [[nodiscard]] std::size_t selectedChannel() const noexcept;

    [[nodiscard]] QPushButton* pauseResumeButton() const noexcept;
    [[nodiscard]] QPushButton* injectSpikeButton() const noexcept;
    [[nodiscard]] QPushButton* clearButton() const noexcept;
    [[nodiscard]] QListWidget* alertListWidget() const noexcept;

    void triggerSampleTick();

private slots:
    void onTimerTick();
    void onTogglePause();
    void onIntervalChanged(int combo_index);
    void onInjectSpike();
    void onClearBuffers();
    void onExportCsv();
    void onChannelSelectionChanged();
    void onThresholdsEdited();

private:
    void setupMenusAndToolbar();
    void setupCentralLayout();
    void syncThresholdEditors();
    void refreshViews();

    MonitorEngine engine_;
    std::size_t selected_channel_{0};
    bool updating_spinboxes_{false};

    QTimer* sample_timer_{nullptr};
    ChannelTableModel* table_model_{nullptr};
    QTableView* table_view_{nullptr};
    WaveformWidget* waveform_widget_{nullptr};
    QListWidget* alert_list_{nullptr};

    QPushButton* pause_resume_button_{nullptr};
    QPushButton* inject_spike_button_{nullptr};
    QPushButton* clear_button_{nullptr};
    QComboBox* rate_combo_{nullptr};
    QDoubleSpinBox* warning_spin_{nullptr};
    QDoubleSpinBox* critical_spin_{nullptr};
};

} // namespace linzer::qt_monitor
