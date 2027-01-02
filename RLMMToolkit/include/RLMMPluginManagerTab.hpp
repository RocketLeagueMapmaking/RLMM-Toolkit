#pragma once

#include <QColor>
#include <QIcon>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <QVariantAnimation>
#include <QWidget>

#include "PluginInstaller.hpp"
#include "icons.hpp"

class PluginManager;

class RLMMPluginManagerTab : public QWidget
{
Q_OBJECT
public:
    RLMMPluginManagerTab(PluginManager& pluginManager, QNetworkAccessManager& networkManager, QWidget* parent = nullptr);

    QString name() const;

    void loadInstalledPlugins();

protected:
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Row {
        QString repo;
        QPushButton* install = nullptr;
        QPushButton* uninstall = nullptr;
        QVariantAnimation* flash = nullptr;    // Of its background
        QColor flashColor;
        bool isTabFlashing = false;            // Together with the row
        bool busy = false;
        QString loadedFrom;     // Not the installed version after an update, empty if not loaded
        QString note;           // Shown instead of the usual status
    };

    int indexOf(const QString& repo) const;
    void setUpTable();
    void addRow(const QString& repo);
    QVariantAnimation* createFlash(const QString& repo);
    void startFlash(Row& row, const QColor& color, bool isTabFlashing);
    void updateRow(int index, const QString& message = {});
    QIcon statusIcon(const Row& row, const QString& message) const;
    void loadPlugin(Row& row);
    void loadDuplicate();
    QString createLink(const Row& row) const;
    QString describe(const Row& row) const;

    void checkAll();
    void check(int index);
    void onAddClicked();
    void onInstallClicked(const QString& repo);
    void onUninstallClicked(const QString& repo);
    void onInstalled(const QString& repo);

    PluginManager& mPluginManager;
    PluginInstaller mInstaller;

    QTableWidget mTable;
    QLineEdit mRepoEdit;
    QPushButton mAddButton;
    QPushButton mCheckButton;

    QList<Row> mRows;       // In the order of the table
    bool mChecked = false;
};
