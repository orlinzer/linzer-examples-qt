#include "ui/main_window.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

namespace linzer::qt_example {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("linzer-examples-qt");
    resize(520, 320);

    auto* central = new QWidget(this);
    auto* root_layout = new QVBoxLayout(central);
    root_layout->setContentsMargins(24, 24, 24, 24);
    root_layout->setSpacing(16);

    auto* title_label = new QLabel("linzer-examples-qt", central);
    title_label->setStyleSheet("font-size: 22px; font-weight: 700;");

    auto* subtitle_label =
        new QLabel("C++20 + Qt 6 Widgets desktop UI starter with decoupled core logic.", central);
    subtitle_label->setWordWrap(true);

    count_label_ = new QLabel(central);
    count_label_->setAlignment(Qt::AlignCenter);
    count_label_->setStyleSheet("font-size: 36px; font-weight: 700; padding: 12px;");

    auto* actions_layout = new QHBoxLayout();
    actions_layout->setSpacing(12);

    decrement_button_ = new QPushButton("-1", central);
    increment_button_ = new QPushButton("+1", central);
    reset_button_ = new QPushButton("Reset", central);

    actions_layout->addWidget(decrement_button_);
    actions_layout->addWidget(increment_button_);
    actions_layout->addWidget(reset_button_);

    root_layout->addWidget(title_label);
    root_layout->addWidget(subtitle_label);
    root_layout->addStretch();
    root_layout->addWidget(count_label_);
    root_layout->addLayout(actions_layout);
    root_layout->addStretch();

    setCentralWidget(central);

    connect(increment_button_, &QPushButton::clicked, this, &MainWindow::handleIncrement);
    connect(decrement_button_, &QPushButton::clicked, this, &MainWindow::handleDecrement);
    connect(reset_button_, &QPushButton::clicked, this, &MainWindow::handleReset);

    updateDisplay();
}

int MainWindow::currentCount() const noexcept {
    return model_.value();
}

QPushButton* MainWindow::incrementButton() const noexcept {
    return increment_button_;
}

QPushButton* MainWindow::decrementButton() const noexcept {
    return decrement_button_;
}

QPushButton* MainWindow::resetButton() const noexcept {
    return reset_button_;
}

void MainWindow::handleIncrement() {
    model_.increment();
    updateDisplay();
}

void MainWindow::handleDecrement() {
    model_.decrement();
    updateDisplay();
}

void MainWindow::handleReset() {
    model_.reset();
    updateDisplay();
}

void MainWindow::updateDisplay() {
    count_label_->setText(QString::number(model_.value()));
    statusBar()->showMessage(QString::fromStdString(model_.formatted_summary()));
}

} // namespace linzer::qt_example
