#include "ui/main_window.hpp"

#include <QPushButton>
#include <QtTest/QtTest>

class MainWindowTest : public QObject {
    Q_OBJECT

private slots:
    void counterButtonsUpdateState() {
        linzer::qt_example::MainWindow window;
        QCOMPARE(window.currentCount(), 0);

        QTest::mouseClick(window.incrementButton(), Qt::LeftButton);
        QCOMPARE(window.currentCount(), 1);

        QTest::mouseClick(window.incrementButton(), Qt::LeftButton);
        QCOMPARE(window.currentCount(), 2);

        QTest::mouseClick(window.decrementButton(), Qt::LeftButton);
        QCOMPARE(window.currentCount(), 1);

        QTest::mouseClick(window.resetButton(), Qt::LeftButton);
        QCOMPARE(window.currentCount(), 0);
    }
};

QTEST_MAIN(MainWindowTest)
#include "main_window_test.moc"
