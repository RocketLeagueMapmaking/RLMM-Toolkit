#pragma once
#include <QTabWidget>
#include <QList>
#include <QString>
#include <QUrl>

class QPluginLoader;
class RLMMInterface;

// From the plugin's manifest. Fields that it does not have are empty, and so are all of them if
// there is no such plugin.
struct PluginInfo {
    QString id;
    QString title;
    QString author;
    QString version;
    QString description;
    QUrl readme;
};

class PluginManager : public QObject {
    Q_OBJECT
public:
    // Why a plugin was not loaded. It can be once the other one is unloaded.
    static const QString DUPLICATE_ID;

    explicit PluginManager(QTabWidget& tabs, QObject* parent = nullptr);
    ~PluginManager();

    // Returns why no plugin could be loaded, or an empty string if at least one was. The version and
    // the readme are used instead of those in the manifest, unless they are empty.
    QString loadPlugins(const QString& directory, const QString& version = {}, const QUrl& readme = {});

    // Closes the tabs of the plugins from this directory. Windows keeps their DLLs locked.
    void unloadPlugins(const QString& directory);

    // The plugin that a tab belongs to, or that was loaded from a directory
    PluginInfo plugin(const QWidget* tab) const;
    PluginInfo plugin(const QString& directory) const;

    void tabOpened(const QWidget* tab);

private:
    struct LoadedPlugin {
        QPluginLoader* loader;
        RLMMInterface* instance;
        QWidget* tab;
        PluginInfo info;
    };

    QString loadPlugin(const QString& path, const QString& version, const QUrl& readme);
    QString startPlugin(QPluginLoader& loader, const QString& version, const QUrl& readme);
    void unloadPlugin(const LoadedPlugin& plugin);

    QTabWidget& mTabs;
    QList<LoadedPlugin> mPlugins;
};
