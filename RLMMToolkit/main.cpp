#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QSplashScreen>

#include <chrono>
#include <thread>

#include "RLMMMainWindow.hpp"
#include "RLMMSplash.hpp"
#include "RLMMStyle.hpp"
#include "Updater.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setStyle(new RLMMStyle());
    app.setPalette(app.style()->standardPalette());

    QNetworkAccessManager nam;

    Updater updater(nam);
    RLMMSplash splash(app, updater);
    RLMMMainWindow window(nam);

    splash.show();
    splash.run();
    window.show();
    splash.finish(&window);
    return app.exec();
}