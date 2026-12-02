#include "ui/main_window.hpp"

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleFactory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("linzer-examples-qt");
    app.setApplicationVersion("0.1.0");
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette dark;
    dark.setColor(QPalette::Window, QColor("#020617"));
    dark.setColor(QPalette::WindowText, QColor("#f8fafc"));
    dark.setColor(QPalette::Base, QColor("#0b1120"));
    dark.setColor(QPalette::AlternateBase, QColor("#0f172a"));
    dark.setColor(QPalette::Text, QColor("#f8fafc"));
    dark.setColor(QPalette::Button, QColor("#0f172a"));
    dark.setColor(QPalette::ButtonText, QColor("#f8fafc"));
    dark.setColor(QPalette::Highlight, QColor("#0284c7"));
    dark.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    app.setPalette(dark);

    linzer::qt_monitor::MainWindow window;
    window.show();

    return app.exec();
}
