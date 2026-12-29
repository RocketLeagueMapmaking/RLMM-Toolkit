#pragma once
#include <QAction>
#include <QLabel>
#include <QWidget>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QTabWidget>

#include "PluginManager.hpp"
#include "RLMMHomeTab.hpp"
#include "RLMMLogWindow.hpp"
#include "RLMMPluginManagerTab.hpp"

class OutputLog;

class RLMMMainWindow : public QMainWindow {
Q_OBJECT
public:
    RLMMMainWindow(QNetworkAccessManager& networkManager, const OutputLog& log, QWidget* parent = nullptr);
    ~RLMMMainWindow();

private:
    void createMenus();
    void onTabChanged();
    void onViewLogTriggered();

    const OutputLog& mLog;
    RLMMLogWindow* mLogWindow = nullptr;    // Created when it is opened for the first time

    QAction* mReadmeAction = nullptr;
    QLabel* mStatusLabel = nullptr;    // Bottom right: what the current tab belongs to

    QTabWidget mTabs;
    PluginManager mPluginManager;
    RLMMHomeTab mHomeTab;
    RLMMPluginManagerTab mPluginManagerTab;
};
