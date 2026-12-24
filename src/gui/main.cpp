#include "Logging.h"
#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    const QApplication app(argc, argv);

    const ttt::FileLogger logger(ttt::defaultLogPath("logs"));
    if (!logger.isOpen()) {
        // Without a file, Qt prints the log messages in the terminal instead.
        qWarning("Cannot write the log file: %s", qPrintable(logger.errorString()));
    }
    ttt::MainWindow window;
    window.show();

    // Runs the event loop: waits for clicks and other events until the window is closed.
    return QApplication::exec();
}