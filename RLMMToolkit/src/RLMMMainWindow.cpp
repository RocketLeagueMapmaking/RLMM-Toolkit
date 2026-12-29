#include <QVBoxLayout>
#include <QLabel>
#include <QCoreApplication>

#include "RLMMMainWindow.hpp"

RLMMMainWindow::RLMMMainWindow(QNetworkAccessManager& networkManager, QWidget* parent) :
    QMainWindow(parent),
    mHomeTab(this),
    mTabs(this),
    mPluginManager(mTabs, this),
    mPluginManagerTab(mPluginManager, networkManager, this)
{   
    resize(900, 600);
    setCentralWidget(&mTabs);
    mTabs.addTab(&mHomeTab, mHomeTab.name());
    mTabs.addTab(&mPluginManagerTab, mPluginManagerTab.name());
    mPluginManager.loadPlugins(
        QCoreApplication::applicationDirPath() + "/plugins"
    );
    mPluginManagerTab.loadInstalledPlugins();

    connect(&mTabs, &QTabWidget::currentChanged, this, &RLMMMainWindow::onTabChanged);
}

void RLMMMainWindow::onTabChanged(int index)
{
    //m_stack->setCurrentIndex(index);
}