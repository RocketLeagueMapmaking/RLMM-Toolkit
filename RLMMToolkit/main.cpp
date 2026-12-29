#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QSplashScreen>

#include <chrono>
#include <thread>

#include "RLMMMainWindow.h"
#include "RLMMSplash.h"
#include "Updater.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QNetworkAccessManager nam;

    Updater updater(nam);
    RLMMSplash splash(app, updater);
    RLMMMainWindow window(nullptr);

    splash.show();
    splash.run();
    window.show();
    splash.finish(&window);
    return app.exec();
}