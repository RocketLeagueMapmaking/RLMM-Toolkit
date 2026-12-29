#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QSplashScreen>
#include <QStandardPaths>
#include <QSysInfo>

#include <chrono>
#include <thread>

#include "consts.hpp"
#include "OutputLog.hpp"
#include "RLMMMainWindow.hpp"
#include "RLMMSplash.hpp"
#include "RLMMStyle.hpp"
#include "Updater.hpp"

namespace {

struct Result {
    int exitCode;
    bool reopen;
};

Result run(QApplication& app) {
    const OutputLog outputLog(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    qCInfo(toolkitLog).noquote() << APP_NAME << VERSION_APP << "on" << QSysInfo::prettyProductName() << "with Qt" << qVersion();

    RLMMStyle::apply();

    QNetworkAccessManager nam;

    Updater updater(nam);
    RLMMSplash splash(app, updater);
    RLMMMainWindow window(nam, outputLog);

    splash.show();
    splash.run();
    window.show();
    splash.finish(&window);

    const int exitCode = app.exec();
    return { exitCode, window.isReopening() };
}

}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Only start the next one when this one has closed the log and the plugins
    const Result result = run(app);
    if (result.reopen && !QProcess::startDetached(app.applicationFilePath(), app.arguments().mid(1), QDir::currentPath())) {
        QMessageBox::warning(nullptr, APP_NAME, "The toolkit could not be opened again.");
    }
    return result.exitCode;
}
