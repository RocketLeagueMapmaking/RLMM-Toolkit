#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#include <QApplication>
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

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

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
    return app.exec();
}