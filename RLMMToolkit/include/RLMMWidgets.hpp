#pragma once

#include <QWidget>
#include <QFrame>
#include <QTabWidget>

class RLMMTabWidget : public QTabWidget {
Q_OBJECT

public:
    RLMMTabWidget(QWidget* parent = nullptr);

private slots:
private:
    std::vector<QFrame> mTabs;
};