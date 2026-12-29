#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QWidget>

class RLMMHomeTab : public QWidget
{
Q_OBJECT
public:
    explicit RLMMHomeTab(QWidget* parent = nullptr);

    QString name() const;

private:
    QGroupBox* createIntroduction();
    QGroupBox* createLinks();
    QGroupBox* createConnections();

    void setRocketLeaguePath(const QString& path);
    void onBrowseClicked();

    QLineEdit mPathEdit;
    QPushButton mBrowseButton;
    QLabel mPathProblem;    // Hidden if there is none
};
