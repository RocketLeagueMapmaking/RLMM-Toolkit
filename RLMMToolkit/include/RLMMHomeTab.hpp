#pragma once

#include <QWidget>
#include <QString>
#include <QLabel>

class RLMMHomeTab : public QWidget
{
Q_OBJECT
public:
    explicit RLMMHomeTab(QWidget* parent = nullptr);

    QString name() const;

private:
    QLabel mLabel;
};
