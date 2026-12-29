#pragma once
#include <QWidget>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QTabWidget>

#include "PluginManager.hpp"
#include "RLMMHomeTab.hpp"
#include "RLMMPluginManagerTab.hpp"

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
