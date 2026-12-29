#pragma once
#include <QSplashScreen>

#include <QApplication>
#include <QNetworkAccessManager>
#include <QWidget>
#include <QPixmap>
#include <QQueue>
#include <QString>

#include <functional>

#include "Updater.hpp"

class RLMMInitTask : public QObject {
    Q_OBJECT
public:
    RLMMInitTask(const QString& message, std::function<void(RLMMInitTask&)> func, QObject* parent = nullptr);
    
    void execute() { mFunc(*this); }
    void complete(bool success) { emit finished(success); };
    
    QString message;

signals:
    void finished(bool success);

private:
    std::function<void(RLMMInitTask&)> mFunc;
};


class RLMMSplash : public QSplashScreen {
Q_OBJECT
public:
    RLMMSplash(QApplication& app, Updater& updater);
    ~RLMMSplash();

    bool run();
    void enqueueTask(const QString& message, std::function<void(RLMMInitTask&)> func);

protected:
    void drawContents(QPainter* painter) override;

private:
    void initialize(RLMMInitTask& task);
    void checkForUpdates(RLMMInitTask& task);

    void onUpdateAvailable(RLMMInitTask& task, const QString& ver, const QUrl& url, const QByteArray& sha);
    void onUpToDate(RLMMInitTask& task);
    void onUpdateFailed(RLMMInitTask& task, const QString& err);

    QApplication& mApp;
    Updater& mUpdater;

    QPixmap mLogo;
    QFont mConfigFont;

    QQueue<RLMMInitTask*> mInitTasks;
};


