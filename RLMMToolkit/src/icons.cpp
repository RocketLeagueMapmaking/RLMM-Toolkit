#include "icons.hpp"
#include "OutputLog.hpp"

#include <QFile>
#include <QIconEngine>
#include <QPainter>
#include <QPixmap>

namespace {

class TintedIconEngine : public QIconEngine {
public:
    TintedIconEngine(const QIcon& icon, const QColor& color) :
        mIcon(icon),
        mColor(color)
    {
    }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override {
        const qreal scale = painter->device()->devicePixelRatioF();
        const QPixmap icon = pixmap(rect.size() * scale, mode, state);

        // Not all icons are square
        QRectF target(QPointF(), QSizeF(icon.size()) / scale);
        target.moveCenter(QRectF(rect).center());
        painter->drawPixmap(target, icon, icon.rect());
    }

    // The color already depends on whether the icon is enabled, so the mode does not matter
    QPixmap pixmap(const QSize& size, QIcon::Mode, QIcon::State state) override {
        QPixmap pixmap = mIcon.pixmap(size, 1.0, QIcon::Normal, state);
        if (pixmap.isNull()) {
            return pixmap;    // There is no such icon
        }
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(pixmap.rect(), mColor);
        return pixmap;
    }

    QIconEngine* clone() const override {
        return new TintedIconEngine(mIcon, mColor);
    }

private:
    QIcon mIcon;
    QColor mColor;
};

}

QIcon themeIcon(Icons16 id) {
    QIcon icon(iconPath(id));
    icon.setIsMask(true);
    return icon;
}

QIcon themeIcon(const QString& name) {
    const QString path = ":/qlementine/icons/16/" + name + ".svg";
    if (name.isEmpty() || !QFile::exists(path)) {
        if (!name.isEmpty()) {
            qCWarning(toolkitLog).noquote() << "There is no icon" << name;
        }
        return {};
    }
    QIcon icon(path);
    icon.setIsMask(true);
    return icon;
}

QIcon tintedIcon(const QIcon& icon, const QColor& color) {
    if (icon.isNull() || !icon.isMask()) {
        return icon;
    }
    return QIcon(new TintedIconEngine(icon, color));
}

IconLabel::IconLabel(Icons16 id, QWidget* parent) :
    QWidget(parent),
    mIcon(themeIcon(id))
{
    setFixedSize(16, 16);
}

void IconLabel::setIcon(Icons16 id, const QColor& color) {
    mIcon = themeIcon(id);
    mColor = color;
    update();
}

void IconLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    tintedIcon(mIcon, mColor.isValid() ? mColor : palette().color(QPalette::WindowText)).paint(&painter, rect());
}
