#pragma once
#include <QAction>
#include <QLabel>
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
    ~RLMMMainWindow();

private:
    void createMenus();
    void onTabChanged();

    QAction* mReadmeAction = nullptr;
    QLabel* mStatusLabel = nullptr;    // Bottom right: what the current tab belongs to

    QTabWidget mTabs;
    PluginManager mPluginManager;
    RLMMHomeTab mHomeTab;
    RLMMPluginManagerTab mPluginManagerTab;
};
