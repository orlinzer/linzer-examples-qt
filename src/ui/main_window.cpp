#include "ui/main_window.hpp"

#include "ui/channel_table_model.hpp"
#include "ui/waveform_widget.hpp"

#include <QAction>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

namespace linzer::qt_monitor {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("linzer-examples-qt — Real-Time Sensor & Metric Monitor");
    resize(1040, 680);

    setupMenusAndToolbar();
    setupCentralLayout();

    sample_timer_ = new QTimer(this);
    sample_timer_->setInterval(250);
    connect(sample_timer_, &QTimer::timeout, this, &MainWindow::onTimerTick);

    // Pre-populate a short initial history so the waveform is live on launch
    const auto now_ms = static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch());
    for (std::uint64_t i = 0; i < 20; ++i) {
        engine_.tick(now_ms - (20 - i) * 250);
    }

    syncThresholdEditors();
    refreshViews();
    sample_timer_->start();
}

void MainWindow::setupMenusAndToolbar() {
    auto* file_menu = menuBar()->addMenu("&File");
    auto* export_action = file_menu->addAction("Export CSV Snapshot...");
    auto* clear_action = file_menu->addAction("Clear Buffers");
    file_menu->addSeparator();
    auto* quit_action = file_menu->addAction("Quit");

    connect(export_action, &QAction::triggered, this, &MainWindow::onExportCsv);
    connect(clear_action, &QAction::triggered, this, &MainWindow::onClearBuffers);
    connect(quit_action, &QAction::triggered, this, &QWidget::close);

    auto* toolbar = addToolBar("Controls");
    toolbar->setMovable(false);

    pause_resume_button_ = new QPushButton("Pause", this);
    connect(pause_resume_button_, &QPushButton::clicked, this, &MainWindow::onTogglePause);
    toolbar->addWidget(pause_resume_button_);

    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(" Sample Rate: ", this));

    rate_combo_ = new QComboBox(this);
    rate_combo_->addItem("100 ms (10 Hz)", 100);
    rate_combo_->addItem("250 ms (4 Hz)", 250);
    rate_combo_->addItem("500 ms (2 Hz)", 500);
    rate_combo_->addItem("1000 ms (1 Hz)", 1000);
    rate_combo_->setCurrentIndex(1);
    connect(rate_combo_,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::onIntervalChanged);
    toolbar->addWidget(rate_combo_);

    toolbar->addSeparator();

    inject_spike_button_ = new QPushButton("Inject Fault Spike", this);
    connect(inject_spike_button_, &QPushButton::clicked, this, &MainWindow::onInjectSpike);
    toolbar->addWidget(inject_spike_button_);

    clear_button_ = new QPushButton("Clear", this);
    connect(clear_button_, &QPushButton::clicked, this, &MainWindow::onClearBuffers);
    toolbar->addWidget(clear_button_);

    auto* export_button = new QPushButton("Export CSV", this);
    connect(export_button, &QPushButton::clicked, this, &MainWindow::onExportCsv);
    toolbar->addWidget(export_button);
}

void MainWindow::setupCentralLayout() {
    auto* central = new QWidget(this);
    auto* root_layout = new QVBoxLayout(central);
    root_layout->setContentsMargins(12, 12, 12, 12);
    root_layout->setSpacing(10);

    auto* main_splitter = new QSplitter(Qt::Vertical, central);
    auto* top_splitter = new QSplitter(Qt::Horizontal, main_splitter);

    // Left: Channel summary table (QAbstractTableModel + QTableView)
    table_model_ = new ChannelTableModel(engine_, this);
    table_view_ = new QTableView(top_splitter);
    table_view_->setModel(table_model_);
    table_view_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_view_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_view_->setAlternatingRowColors(true);
    table_view_->verticalHeader()->setVisible(false);
    table_view_->horizontalHeader()->setStretchLastSection(true);
    table_view_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table_view_->selectRow(0);

    connect(table_view_->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this,
            &MainWindow::onChannelSelectionChanged);

    // Right: Custom QPainter waveform + threshold editor
    auto* right_panel = new QWidget(top_splitter);
    auto* right_layout = new QVBoxLayout(right_panel);
    right_layout->setContentsMargins(0, 0, 0, 0);
    right_layout->setSpacing(8);

    waveform_widget_ = new WaveformWidget(right_panel);
    right_layout->addWidget(waveform_widget_, 1);

    auto* threshold_group = new QGroupBox("Selected Channel Alert Thresholds", right_panel);
    auto* threshold_layout = new QHBoxLayout(threshold_group);

    warning_spin_ = new QDoubleSpinBox(threshold_group);
    warning_spin_->setDecimals(2);
    critical_spin_ = new QDoubleSpinBox(threshold_group);
    critical_spin_->setDecimals(2);

    connect(warning_spin_,
            qOverload<double>(&QDoubleSpinBox::valueChanged),
            this,
            &MainWindow::onThresholdsEdited);
    connect(critical_spin_,
            qOverload<double>(&QDoubleSpinBox::valueChanged),
            this,
            &MainWindow::onThresholdsEdited);

    threshold_layout->addWidget(new QLabel("Warning:", threshold_group));
    threshold_layout->addWidget(warning_spin_);
    threshold_layout->addSpacing(12);
    threshold_layout->addWidget(new QLabel("Critical:", threshold_group));
    threshold_layout->addWidget(critical_spin_);
    threshold_layout->addStretch();

    right_layout->addWidget(threshold_group);

    top_splitter->addWidget(table_view_);
    top_splitter->addWidget(right_panel);
    top_splitter->setStretchFactor(0, 5);
    top_splitter->setStretchFactor(1, 6);

    // Bottom: Alert Event Log
    auto* alert_group = new QGroupBox("Threshold Alert Log", main_splitter);
    auto* alert_layout = new QVBoxLayout(alert_group);
    alert_list_ = new QListWidget(alert_group);
    alert_layout->addWidget(alert_list_);

    main_splitter->addWidget(top_splitter);
    main_splitter->addWidget(alert_group);
    main_splitter->setStretchFactor(0, 4);
    main_splitter->setStretchFactor(1, 1);

    root_layout->addWidget(main_splitter);
    setCentralWidget(central);
}

const MonitorEngine& MainWindow::engine() const noexcept {
    return engine_;
}

bool MainWindow::isSamplingRunning() const noexcept {
    return sample_timer_ != nullptr && sample_timer_->isActive();
}

std::size_t MainWindow::selectedChannel() const noexcept {
    return selected_channel_;
}

QPushButton* MainWindow::pauseResumeButton() const noexcept {
    return pause_resume_button_;
}

QPushButton* MainWindow::injectSpikeButton() const noexcept {
    return inject_spike_button_;
}

QPushButton* MainWindow::clearButton() const noexcept {
    return clear_button_;
}

QListWidget* MainWindow::alertListWidget() const noexcept {
    return alert_list_;
}

void MainWindow::triggerSampleTick() {
    onTimerTick();
}

void MainWindow::onTimerTick() {
    const auto now_ms = static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch());
    engine_.tick(now_ms);
    refreshViews();
}

void MainWindow::onTogglePause() {
    if (sample_timer_->isActive()) {
        sample_timer_->stop();
        pause_resume_button_->setText("Resume");
    } else {
        sample_timer_->start();
        pause_resume_button_->setText("Pause");
    }
    refreshViews();
}

void MainWindow::onIntervalChanged(int combo_index) {
    const int interval_ms = rate_combo_->itemData(combo_index).toInt();
    if (interval_ms > 0) {
        sample_timer_->setInterval(interval_ms);
    }
}

void MainWindow::onInjectSpike() {
    const auto now_ms = static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch());
    engine_.inject_spike(selected_channel_, now_ms);
    refreshViews();
}

void MainWindow::onClearBuffers() {
    engine_.clear_history();
    refreshViews();
}

void MainWindow::onExportCsv() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Sensor Snapshot", "sensor-snapshot.csv", "CSV Files (*.csv)");
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed", "Unable to write to the selected CSV file.");
        return;
    }

    QTextStream out(&file);
    out << QString::fromStdString(engine_.export_csv());
    file.close();
    statusBar()->showMessage(QString("Exported CSV snapshot to %1").arg(path), 4000);
}

void MainWindow::onChannelSelectionChanged() {
    const auto rows = table_view_->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return;
    }
    const auto next_channel = static_cast<std::size_t>(rows.first().row());
    if (next_channel < engine_.channel_count()) {
        selected_channel_ = next_channel;
        syncThresholdEditors();
        refreshViews();
    }
}

void MainWindow::onThresholdsEdited() {
    if (updating_spinboxes_) {
        return;
    }
    const double warn = warning_spin_->value();
    const double crit = critical_spin_->value();
    if (engine_.set_thresholds(selected_channel_, warn, crit)) {
        refreshViews();
    }
}

void MainWindow::syncThresholdEditors() {
    if (selected_channel_ >= engine_.channel_count()) {
        return;
    }
    updating_spinboxes_ = true;
    const auto& spec = engine_.spec(selected_channel_);
    const double step = (spec.max_value - spec.min_value) / 40.0;

    warning_spin_->setRange(spec.min_value, spec.max_value);
    warning_spin_->setSingleStep(step);
    warning_spin_->setValue(spec.warning_threshold);

    critical_spin_->setRange(spec.min_value, spec.max_value);
    critical_spin_->setSingleStep(step);
    critical_spin_->setValue(spec.critical_threshold);
    updating_spinboxes_ = false;
}

void MainWindow::refreshViews() {
    table_model_->refreshAll();

    if (selected_channel_ < engine_.channel_count()) {
        waveform_widget_->setChannelData(engine_.spec(selected_channel_),
                                         engine_.samples(selected_channel_));
    }

    const auto alerts = engine_.alerts();
    alert_list_->clear();
    for (auto it = alerts.rbegin(); it != alerts.rend(); ++it) {
        const QString time_str =
            QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(it->timestamp_ms))
                .toString("HH:mm:ss.zzz");
        const QString line = QString("[%1] [%2] %3 reached %4 %5")
                                 .arg(time_str)
                                 .arg(QString::fromLatin1(alert_state_label(it->state)).toUpper())
                                 .arg(QString::fromStdString(it->channel_name))
                                 .arg(it->value, 0, 'f', 2)
                                 .arg(QString::fromStdString(it->unit));
        alert_list_->addItem(line);
    }

    const QString status_text = QString("%1 | Ticks: %2 | Active Channel Alerts: %3 | Interval: %4 ms")
                                    .arg(isSamplingRunning() ? "Running" : "Paused")
                                    .arg(engine_.tick_count())
                                    .arg(engine_.active_alert_count())
                                    .arg(sample_timer_ ? sample_timer_->interval() : 250);
    statusBar()->showMessage(status_text);
}

} // namespace linzer::qt_monitor
