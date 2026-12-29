#pragma once
#include <QWidget>
#include <QMainWindow>
#include <QTabWidget>

#include "PluginManager.h"
#include "RLMMHomeTab.h"

class RLMMMainWindow : public QMainWindow {
Q_OBJECT
public:
    RLMMMainWindow(QWidget* parent = nullptr);

private:
    void onTabChanged(int index);

    QTabWidget mTabs;
    PluginManager mPluginManager;
    RLMMHomeTab mHomeTab;
};
