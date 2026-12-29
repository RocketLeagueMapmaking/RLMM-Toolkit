#pragma once
#include <QWidget>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QTabWidget>

#include "PluginManager.h"
#include "RLMMHomeTab.h"
#include "RLMMPluginManagerTab.h"

class RLMMMainWindow : public QMainWindow {
Q_OBJECT
public:
    RLMMMainWindow(QNetworkAccessManager& networkManager, QWidget* parent = nullptr);

private:
    void onTabChanged(int index);

    QTabWidget mTabs;
    PluginManager mPluginManager;
    RLMMHomeTab mHomeTab;
    RLMMPluginManagerTab mPluginManagerTab;
};
