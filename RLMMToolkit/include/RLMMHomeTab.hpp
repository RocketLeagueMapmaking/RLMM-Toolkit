#pragma once

#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QStringList>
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

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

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
        QStringList (*installedFolders)() = nullptr;    // To find it without that. Null if it is not known how
        QString (*warning)(const QString& folder) = nullptr;    // What to look at, or an empty string. Null if there is no such check
        QString saved{};    // The setting when it was last read or written

        bool isFound = false;

        IconLabel status{ Icons::NOT_FOUND };
        QLineEdit edit{};
        QComboBox installations{};     // Instead of edit, if the program is installed in several folders
        QPushButton findButton{};      // Only there while the program is not found
        QPushButton browseButton{};
        QLabel problem{};   // Hidden if there is none

        QTimer waitTimer{};            // Active while waiting for the program to be started
    };

    void addConnection(Connection& connection, QGridLayout& layout);
    void readConnection(Connection& connection);
    static bool hasChoice(const Connection& connection) { return connection.installations.count() > 1; }
    static QString shownPath(const Connection& connection);
    void showPath(Connection& connection, const QString& path);
    void findInstalled(Connection& connection);
    void setFound(Connection& connection, bool isFound);
    void showStatus(Connection& connection);
    void setPath(Connection& connection, const QString& path);
    void setWaiting(Connection& connection, bool isWaiting);
    void findRunning(Connection& connection);
    void onFindClicked(Connection& connection);
    void onBrowseClicked(Connection& connection);

    Connection mRocketLeague;
    Connection mUdk;
    Connection mBlender;
};
