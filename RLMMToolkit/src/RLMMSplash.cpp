#include "RLMMSplash.hpp"

#include <thread>

#include <QWidget>
#include <QPainter>
#include <QFontDatabase>
#include <QVersionNumber>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>

#include "filepaths.hpp"
#include "OutputLog.hpp"
#include "version.hpp"


RLMMSplash::RLMMSplash(QApplication& app, Updater& updater) :
    mApp(app),
    mUpdater(updater),
    QSplashScreen(QPixmap(PATH_SPLASH))
{
    mLogo = QPixmap(PATH_LOGO).scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    int fontId = QFontDatabase::addApplicationFont(PATH_FONT_CONFIG);
    QString family = QFontDatabase::applicationFontFamilies(fontId).first();
    mConfigFont = QFont(family, 24);

    enqueueTask("Initializing...", [this](RLMMInitTask& t) {return initialize(t);});
    enqueueTask("Checking for updates...", [this](RLMMInitTask& t) {return checkForUpdates(t);});

    showMessage(VERSION_APP, Qt::AlignTop | Qt::AlignLeft, Qt::white);
}

RLMMSplash::~RLMMSplash() {}

void RLMMSplash::enqueueTask(const QString& message, std::function<void(RLMMInitTask&)> func) {
    mInitTasks.enqueue(new RLMMInitTask(message, std::move(func), this));
}

void RLMMSplash::drawContents(QPainter* painter) {
    QSplashScreen::drawContents(painter);

    // Logo
    painter->drawPixmap(8, 8, mLogo);

    // Custom font text
    painter->setFont(mConfigFont);
    painter->setPen(Qt::white);
    painter->drawText(rect().adjusted(8, 8, -8, -8), Qt::AlignBottom | Qt::AlignLeft, "RLMM Toolkit");

    painter->setFont(QFont());
    painter->drawText(rect().adjusted(8, 8, -8, -8), Qt::AlignBottom | Qt::AlignCenter, VERSION_APP);
}

bool RLMMSplash::run() {
    qDebug() << "RUN: entered, queue size:" << mInitTasks.size();
    while (!mInitTasks.isEmpty()) {
        RLMMInitTask* currentTask = mInitTasks.dequeue();
        showMessage(currentTask->message, Qt::AlignBottom | Qt::AlignRight, Qt::white);
        mApp.processEvents();

        bool done = false;
        bool success = false;
        connect(currentTask, &RLMMInitTask::finished, this, [&](bool ok) {
            qDebug() << "RUN: finished signal received:" << ok;
            success = ok;
            done = true;
            });
        qDebug() << "RUN: calling execute()";
        currentTask->execute();
        qDebug() << "RUN: execute() returned, entering wait loop";

        while (!done) {
            mApp.processEvents(QEventLoop::WaitForMoreEvents);
        }
        qDebug() << "RUN: wait loop exited";

        showMessage(success ? "Complete" : "Failed", Qt::AlignBottom | Qt::AlignRight, Qt::white);
        currentTask->deleteLater();
    }
    qDebug() << "RUN: returning";
    return true;
}

RLMMInitTask::RLMMInitTask(const QString& message, std::function<void(RLMMInitTask&)> func, QObject* parent) :
    QObject(parent), message(message), mFunc(std::move(func)) {

}

void RLMMSplash::initialize(RLMMInitTask& task) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    task.complete(true);
}

void RLMMSplash::checkForUpdates(RLMMInitTask& task) {
    connect(&mUpdater, &Updater::updateAvailable, &task,
        [this, &task](const QString& v, const QUrl& u, const QByteArray& s) {
            onUpdateAvailable(task, v, u, s);
        });
    connect(&mUpdater, &Updater::upToDate, &task,
        [this, &task]() { onUpToDate(task); });
    connect(&mUpdater, &Updater::failed, &task,
        [this, &task](const QString& err) { onUpdateFailed(task, err); });

    mUpdater.checkForUpdate(QUrl(VERSION_URL));
}

void RLMMSplash::onUpdateAvailable(RLMMInitTask& task, const QString& ver, const QUrl& url, const QByteArray& sha) {
    qCInfo(toolkitLog).noquote() << "Version" << ver << "of the toolkit is available";

    QMessageBox msgBox(this);
    msgBox.setIcon(QMessageBox::NoIcon);
    msgBox.setWindowTitle("Update Available");
    msgBox.setText(QString("Version %1 is available.").arg(ver));

    QPushButton* updateBtn = msgBox.addButton(tr("Update"), QMessageBox::AcceptRole);
    msgBox.addButton(tr("Skip"), QMessageBox::RejectRole);
    msgBox.exec();

    if (msgBox.clickedButton() == updateBtn) {
        qCInfo(toolkitLog).noquote() << "Updating to version" << ver;
        mUpdater.startUpdate(url, sha);
    }
    task.complete(true);
}

void RLMMSplash::onUpToDate(RLMMInitTask& task) {
    showMessage("Up to date", Qt::AlignBottom | Qt::AlignRight, Qt::white);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    task.complete(true);
}

void RLMMSplash::onUpdateFailed(RLMMInitTask& task, const QString& err) {
    qCWarning(toolkitLog).noquote() << "Checking for updates of the toolkit failed:" << err;
    showMessage("Update failed, see log", Qt::AlignBottom | Qt::AlignRight, Qt::white);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    task.complete(false);
}