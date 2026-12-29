#include <QCoreApplication>
#include <QDesktopServices>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QUrl>

#include "consts.hpp"
#include "icons.hpp"
#include "RLMMMainWindow.hpp"
#include "RLMMStyle.hpp"
#include "version.hpp"

RLMMMainWindow::RLMMMainWindow(QNetworkAccessManager& networkManager, QWidget* parent) :
    QMainWindow(parent),
    mTabs(this),
    mPluginManager(mTabs, this),
    mHomeTab(this),
    mPluginManagerTab(mPluginManager, networkManager, this)
{
    resize(900, 600);
    setCentralWidget(&mTabs);
    createMenus();

    mStatusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(mStatusLabel);

    mTabs.addTab(&mHomeTab, themeIcon(Icons::HOME), mHomeTab.name());
    mTabs.addTab(&mPluginManagerTab, themeIcon(Icons::PLUGINS), mPluginManagerTab.name());
    mPluginManager.loadPlugins(
        QCoreApplication::applicationDirPath() + "/plugins"
    );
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

void RLMMMainWindow::onTabChanged() {
    const PluginInfo plugin = mPluginManager.plugin(mTabs.currentWidget());
    const bool isPlugin = !plugin.name.isEmpty();
    const QString name = isPlugin ? plugin.name : APP_NAME;
    const QString version = isPlugin ? plugin.version : QString(VERSION_APP);

    mStatusLabel->setText(QString("%1 %2").arg(name, version).trimmed());
    mReadmeAction->setEnabled(!plugin.readme.isEmpty());
}
