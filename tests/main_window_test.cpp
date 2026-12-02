#include "ui/main_window.hpp"

#include <QListWidget>
#include <QPushButton>
#include <QtTest/QtTest>

class MainWindowTest : public QObject {
    Q_OBJECT

private slots:
    void initialChannelsAndControlsWork() {
        linzer::qt_monitor::MainWindow window;

        QCOMPARE(window.engine().channel_count(), std::size_t{4});
        QVERIFY(window.engine().stats(0).sample_count > 0);
        QVERIFY(window.isSamplingRunning());

        // Toggle Pause / Resume
        QTest::mouseClick(window.pauseResumeButton(), Qt::LeftButton);
        QVERIFY(!window.isSamplingRunning());
        QCOMPARE(window.pauseResumeButton()->text(), QString("Resume"));

        // Inject fault spike on selected channel -> Critical alert + alert log entry
        QTest::mouseClick(window.injectSpikeButton(), Qt::LeftButton);
        QCOMPARE(window.engine().stats(window.selectedChannel()).state,
                 linzer::qt_monitor::AlertState::Critical);
        QVERIFY(window.alertListWidget()->count() >= 1);

        // Clear buffers resets history and alert list
        QTest::mouseClick(window.clearButton(), Qt::LeftButton);
        QCOMPARE(window.engine().stats(0).sample_count, std::size_t{0});
        QCOMPARE(window.alertListWidget()->count(), 0);

        // Manual tick records new samples cleanly
        window.triggerSampleTick();
        QCOMPARE(window.engine().stats(0).sample_count, std::size_t{1});
    }
};

QTEST_MAIN(MainWindowTest)
#include "main_window_test.moc"
