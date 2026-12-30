#pragma once
#include <QAction>
#include <QLabel>
#include <QWidget>
#include <QMainWindow>
#include <QNetworkAccessManager>

#include "PluginManager.hpp"
#include "RLMMHomeTab.hpp"
#include "RLMMLogWindow.hpp"
#include "RLMMPluginManagerTab.hpp"
#include "RLMMWidgets.hpp"

class OutputLog;

class RLMMMainWindow : public QMainWindow {
Q_OBJECT
public:
    RLMMMainWindow(QNetworkAccessManager& networkManager, const OutputLog& log, QWidget* parent = nullptr);
    ~RLMMMainWindow();

    // Whether it was closed to open the toolkit again, which is up to main()
    bool isReopening() const { return mReopening; }

private:
    void createMenus();
    void onTabChanged();
    void onViewLogTriggered();
    void onReopenTriggered();

    bool mReopening = false;

    const OutputLog& mLog;
    RLMMLogWindow* mLogWindow = nullptr;    // Created when it is opened for the first time

    QAction* mReadmeAction = nullptr;
    QLabel* mStatusLabel = nullptr;    // Bottom right: what the current tab belongs to

    const QWidget* mCurrentTab = nullptr;    // Only to compare

    RLMMTabWidget mTabs;
    PluginManager mPluginManager;
    RLMMHomeTab mHomeTab;
    RLMMPluginManagerTab mPluginManagerTab;
};
