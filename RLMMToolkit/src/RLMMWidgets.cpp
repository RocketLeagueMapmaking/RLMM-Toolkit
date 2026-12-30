#include "RLMMWidgets.hpp"

#include <QMouseEvent>
#include <QTabBar>

namespace {

// Qt can only make all tabs movable, or none
class TabBar : public QTabBar {
public:
    using QTabBar::QTabBar;

    int fixedTabs = 0;

protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            const int tab = tabAt(event->position().toPoint());
            setMovable(tab >= fixedTabs);
            mGrabbedAt = event->position().x() - tabRect(tab).left();
        }
        QTabBar::mousePressEvent(event);
    }

    // Holds a dragged tab at the last of the fixed ones, as if the mouse went no further
    void mouseMoveEvent(QMouseEvent* event) override {
        const qreal minimum = tabRect(fixedTabs).left() + mGrabbedAt;
        if (!isMovable() || event->position().x() >= minimum) {
            QTabBar::mouseMoveEvent(event);
            return;
        }
        QMouseEvent limited(event->type(), QPointF(minimum, event->position().y()), event->scenePosition(), event->globalPosition(),
            event->button(), event->buttons(), event->modifiers(), event->pointingDevice());
        QTabBar::mouseMoveEvent(&limited);
    }

private:
    qreal mGrabbedAt = 0;    // From the left edge of the tab
};

}

RLMMTabWidget::RLMMTabWidget(QWidget* parent) :
    QTabWidget(parent)
{
    setTabBar(new TabBar(this));
}

void RLMMTabWidget::setFixedTabs(int count) {
    static_cast<TabBar*>(tabBar())->fixedTabs = count;
}
