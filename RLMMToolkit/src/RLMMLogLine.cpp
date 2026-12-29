#include "RLMMLogLine.hpp"

#include <QPainter>

#include "OutputLog.hpp"

namespace {

const int SHOWN_MS = 3000;
const int FADE_MS = 500;
const int MARGIN = 8;

}

RLMMLogLine::RLMMLogLine(const OutputLog& log, QWidget* parent) :
    QWidget(parent)
{
    // Takes the space that is left, so that long entries do not make the window wider
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    mTimer.setSingleShot(true);
    mTimer.setInterval(SHOWN_MS);
    connect(&mTimer, &QTimer::timeout, this, [this]() { mOpacity.start(); });

    mOpacity.setDuration(FADE_MS);
    mOpacity.setStartValue(1.0);
    mOpacity.setEndValue(0.0);
    connect(&mOpacity, &QVariantAnimation::valueChanged, this, [this]() { update(); });
    connect(&mOpacity, &QVariantAnimation::finished, this, [this]() {
        mEntry.clear();
        setToolTip({});
        });

    // Queued, because entries can come from any thread
    connect(&log, &OutputLog::written, this, &RLMMLogLine::showEntry, Qt::QueuedConnection);
}

QSize RLMMLogLine::sizeHint() const {
    return { 0, fontMetrics().height() };
}

void RLMMLogLine::paintEvent(QPaintEvent*) {
    if (mEntry.isEmpty()) {
        return;
    }
    const QRect area = rect().adjusted(MARGIN, 0, -MARGIN, 0);
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::WindowText));
    if (mOpacity.state() == QAbstractAnimation::Running) {
        painter.setOpacity(mOpacity.currentValue().toReal());
    }
    painter.drawText(area, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine,
        fontMetrics().elidedText(mEntry, Qt::ElideRight, area.width()));
}

void RLMMLogLine::showEntry(const QString& entry) {
    mOpacity.stop();
    mEntry = entry;
    setToolTip(entry);
    mTimer.start();
    update();
}
