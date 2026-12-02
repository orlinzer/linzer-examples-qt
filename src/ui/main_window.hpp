#pragma once

#include "core/counter_model.hpp"

#include <QMainWindow>

class QLabel;
class QPushButton;

namespace linzer::qt_example {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    [[nodiscard]] int currentCount() const noexcept;
    [[nodiscard]] QPushButton* incrementButton() const noexcept;
    [[nodiscard]] QPushButton* decrementButton() const noexcept;
    [[nodiscard]] QPushButton* resetButton() const noexcept;

private slots:
    void handleIncrement();
    void handleDecrement();
    void handleReset();

private:
    void updateDisplay();

    CounterModel model_;
    QLabel* count_label_{nullptr};
    QPushButton* increment_button_{nullptr};
    QPushButton* decrement_button_{nullptr};
    QPushButton* reset_button_{nullptr};
};

} // namespace linzer::qt_example
