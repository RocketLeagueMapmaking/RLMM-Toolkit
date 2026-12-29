#include <QVBoxLayout>
#include <QLabel>
#include <QCoreApplication>

#include "RLMMMainWindow.h"

RLMMMainWindow::RLMMMainWindow(QWidget* parent) :
    QMainWindow(parent),
    mHomeTab(this),
    mTabs(this),
    mPluginManager(mTabs, this)
{   
    setCentralWidget(&mTabs);
    mTabs.addTab(&mHomeTab, mHomeTab.name());
    mPluginManager.loadPlugins(
        QCoreApplication::applicationDirPath() + "/plugins"
    );

    connect(&mTabs, &QTabWidget::currentChanged, this, &RLMMMainWindow::onTabChanged);
}

void RLMMMainWindow::onTabChanged(int index)
{
    //m_stack->setCurrentIndex(index);
}