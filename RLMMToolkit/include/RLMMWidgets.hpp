#pragma once

#include <QTabWidget>

// Tabs that can be dragged to another place, except for the first ones
class RLMMTabWidget : public QTabWidget {
    Q_OBJECT
public:
    explicit RLMMTabWidget(QWidget* parent = nullptr);

    // How many of the first tabs stay where they are. Other tabs cannot be dragged in front of them.
    void setFixedTabs(int count);
};
