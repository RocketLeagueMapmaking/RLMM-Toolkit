#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QUrl>

#include "consts.hpp"
#include "filepaths.hpp"
#include "icons.hpp"
#include "OutputLog.hpp"
#include "RLMMLogLine.hpp"
#include "RLMMMainWindow.hpp"
#include "RLMMStyle.hpp"
#include "version.hpp"

RLMMMainWindow::RLMMMainWindow(QNetworkAccessManager& networkManager, const OutputLog& log, QWidget* parent) :
    QMainWindow(parent),
    mLog(log),
    mTabs(this),
    mPluginManager(mTabs, this),
    mHomeTab(this),
    mPluginManagerTab(mPluginManager, networkManager, this)
{
    resize(1200, 700);
    setCentralWidget(&mTabs);
    createMenus();

    statusBar()->addWidget(new RLMMLogLine(mLog, this), 1);
    mStatusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(mStatusLabel);

    // These have an icon instead of a name
    mTabs.addTab(&mHomeTab, QIcon(PATH_LOGO_LINES), {});
    mTabs.setTabToolTip(0, mHomeTab.name());
    mTabs.addTab(&mPluginManagerTab, tintedIcon(themeIcon(Icons::PLUGINS), LOGO_GREEN), {});
    mTabs.setTabToolTip(1, mPluginManagerTab.name());
    mTabs.setFixedTabs(mTabs.count());

    const QString directory = QCoreApplication::applicationDirPath() + "/plugins";
    if (QDir(directory).exists()) {
        const QString error = mPluginManager.loadPlugins(directory);
        if (!error.isEmpty()) {
            qCWarning(toolkitLog).noquote() << "No plugin was loaded from the plugins folder next to the toolkit:" << error;
        }
    }
    mPluginManagerTab.loadInstalledPlugins();

    connect(&mTabs, &QTabWidget::currentChanged, this, &RLMMMainWindow::onTabChanged);
    onTabChanged();
}

// Closing the tabs one by one would call onTabChanged() while members are already gone.
RLMMMainWindow::~RLMMMainWindow() {
    mTabs.disconnect(this);
}

void RLMMMainWindow::createMenus() {
    QMenu* file = menuBar()->addMenu("&File");
    connect(file->addAction(themeIcon(Icons::LOG), "View &Log"), &QAction::triggered, this, &RLMMMainWindow::onViewLogTriggered);
    file->addSeparator();
    connect(file->addAction(themeIcon(Icons::REOPEN), "&Reopen"), &QAction::triggered, this, &RLMMMainWindow::onReopenTriggered);
    connect(file->addAction(themeIcon(Icons::EXIT), "E&xit"), &QAction::triggered, this, &QWidget::close);

    QMenu* preferences = menuBar()->addMenu("&Preferences");
    QAction* light = preferences->addAction("&Light theme");
    light->setCheckable(true);
    light->setChecked(RLMMStyle::isLight());
    connect(light, &QAction::toggled, this, &RLMMStyle::setLight);

    QMenu* about = menuBar()->addMenu("&About");
    connect(about->addAction(themeIcon(Icons::GITHUB), "&GitHub"), &QAction::triggered, this, []() {
        QDesktopServices::openUrl(QUrl(URL_GITHUB));
        });
    mReadmeAction = about->addAction(themeIcon(Icons::README), "View &Readme");
    connect(mReadmeAction, &QAction::triggered, this, [this]() {
        QDesktopServices::openUrl(mPluginManager.plugin(mTabs.currentWidget()).readme);
        });
}

void RLMMMainWindow::onViewLogTriggered() {
    if (!mLogWindow) {
        mLogWindow = new RLMMLogWindow(mLog, this);
    }
    mLogWindow->setWindowState(mLogWindow->windowState() & ~Qt::WindowMinimized);
    mLogWindow->show();
    mLogWindow->raise();
    mLogWindow->activateWindow();
}

void RLMMMainWindow::onReopenTriggered() {
    qCInfo(toolkitLog) << "Reopening";
    mReopening = close();
}

void RLMMMainWindow::onTabChanged() {
    // Qt also reports this when the current tab is dragged to another place
    if (mTabs.currentWidget() == mCurrentTab) {
        return;
    }
    mCurrentTab = mTabs.currentWidget();

    const PluginInfo plugin = mPluginManager.plugin(mTabs.currentWidget());
    const bool isPlugin = !plugin.id.isEmpty();
    const QString name = isPlugin ? plugin.title : APP_NAME;
    const QString version = isPlugin ? plugin.version : QString(VERSION_APP);

    mStatusLabel->setText(QString("%1 %2").arg(name, version).trimmed());
    mReadmeAction->setEnabled(!plugin.readme.isEmpty());
    mPluginManager.tabOpened(mTabs.currentWidget());
    mHomeTab.updateConnections();
}
