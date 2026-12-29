#pragma once
#include <QTabWidget>
#include <QList>
#include <QString>
#include <QUrl>

class QPluginLoader;

struct PluginInfo {
    QString name;       // Empty if there is no such plugin
    QString version;    // Empty if it is unknown
    QUrl readme;        // Empty if there is none
};

class PluginManager : public QObject {
    Q_OBJECT
public:
    explicit PluginManager(QTabWidget& tabs, QObject* parent = nullptr);
    ~PluginManager();

    // Returns why no plugin could be loaded, or an empty string if at least one was.
    QString loadPlugins(const QString& directory, const QString& version = {}, const QUrl& readme = {});

    // Closes the tabs of the plugins from this directory. Windows keeps their DLLs locked.
    void unloadPlugins(const QString& directory);

    // The plugin that a tab belongs to
    PluginInfo plugin(const QWidget* tab) const;

private:
    struct LoadedPlugin {
        QPluginLoader* loader;
        const QWidget* tab;
        PluginInfo info;
    };

    QString loadPlugin(const QString& path, const QString& version, const QUrl& readme);

    QTabWidget& mTabs;
    QList<LoadedPlugin> mPlugins;
};