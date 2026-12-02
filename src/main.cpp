#include "ui/main_window.hpp"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("linzer-examples-qt");
    app.setApplicationVersion("0.1.0");

    linzer::qt_example::MainWindow window;
    window.show();

    return app.exec();
}
