#pragma once

#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QWidget>

#include "icons.hpp"

class RLMMHomeTab : public QWidget
{
Q_OBJECT
public:
    explicit RLMMHomeTab(QWidget* parent = nullptr);

    QString name() const;

    // Plugins can change the paths as well
    void updateConnections();

private:
    QGroupBox* createIntroduction();
    QGroupBox* createLinks();
    QGroupBox* createConnections();

    // The folder of a program that plugins work with
    struct Connection {
        QString program;
        QString setting;
        QString content;    // A file or folder that is always in the program's folder
        QString saved{};    // The setting when it was last read or written

        bool isFound = false;

        IconLabel status{ Icons::NOT_FOUND };
        QLineEdit edit{};
        QPushButton browseButton{};
        QLabel problem{};   // Hidden if there is none
    };

    void addConnection(Connection& connection, QGridLayout& layout);
    void readConnection(Connection& connection);
    void setFound(Connection& connection, bool isFound);
    void setPath(Connection& connection, const QString& path);
    void onBrowseClicked(Connection& connection);

    Connection mRocketLeague;
    Connection mUdk;
    Connection mBlender;
};
