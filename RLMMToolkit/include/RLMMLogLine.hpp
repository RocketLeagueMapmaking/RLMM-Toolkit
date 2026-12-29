#pragma once

#include <QString>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

class OutputLog;

// Bottom left: the latest entry of the log, which fades away if nothing else is logged
class RLMMLogLine : public QWidget {
public:
    explicit RLMMLogLine(const OutputLog& log, QWidget* parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void showEntry(const QString& entry);

    QString mEntry;
    QTimer mTimer;
    QVariantAnimation mOpacity;
};
