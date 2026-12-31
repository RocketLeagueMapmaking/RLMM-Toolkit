#pragma once

#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QTimer>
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
        QString content;    // A file or folder that is in the program's folder, and not in the ones inside of it
        QString executable; // To find the folder while the program is running. Empty if there is no button for that.
        QString saved{};    // The setting when it was last read or written

        bool isFound = false;

        IconLabel status{ Icons::NOT_FOUND };
        QLineEdit edit{};
        QPushButton findButton{};      // Only there while the program is not found
        QPushButton browseButton{};
        QLabel problem{};   // Hidden if there is none

        QTimer waitTimer{};            // Active while waiting for the program to be started
    };

    void addConnection(Connection& connection, QGridLayout& layout);
    void readConnection(Connection& connection);
    void setFound(Connection& connection, bool isFound);
    void setPath(Connection& connection, const QString& path);
    void setWaiting(Connection& connection, bool isWaiting);
    void findRunning(Connection& connection);
    void onFindClicked(Connection& connection);
    void onBrowseClicked(Connection& connection);

    Connection mRocketLeague;
    Connection mUdk;
    Connection mBlender;
};
