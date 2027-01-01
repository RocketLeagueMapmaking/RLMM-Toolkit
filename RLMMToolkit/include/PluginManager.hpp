#pragma once
#include <QBrush>
#include <QTabWidget>
#include <QList>
#include <QString>
#include <QStringList>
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

// Plugins can use this to find each other. They only know it as a QObject, which is the property "rlmmPlugins"
// of the application, and find the method and signals by name. So do not rename them, and do not change their
// parameters. All of it is for the UI thread:
//
//   QObject* plugins = qApp->property("rlmmPlugins").value<QObject*>();    // Null in toolkits without this
//   QObject* other = nullptr;
//   QMetaObject::invokeMethod(plugins, "findPlugin", Q_RETURN_ARG(QObject*, other), Q_ARG(QString, "OtherPlugin"));
//
// Keep the other plugin in a QPointer, because it can be uninstalled or updated at any time. Do not look for it
// only in start(), because plugins are loaded one after the other.
class PluginManager : public QObject {
    Q_OBJECT
public:
    // Why a plugin was not loaded. It can be once the other one is unloaded.
    static const QString DUPLICATE_ID;

    explicit PluginManager(QTabWidget& tabs, QObject* parent = nullptr);
    ~PluginManager();

    // The IDs of plugins whose tabs come first, in this order, until the user drags them somewhere else
    void setDefaultTabOrder(const QStringList& ids) { mDefaultTabOrder = ids; }

    // Returns why no plugin could be loaded, or an empty string if at least one was. The version and
    // the readme are used instead of those in the manifest, unless they are empty.
    QString loadPlugins(const QString& directory, const QString& version = {}, const QUrl& readme = {});

    // Closes the tabs of the plugins from this directory. Windows keeps their DLLs locked.
    void unloadPlugins(const QString& directory);

    // The plugin that a tab belongs to, or that was loaded from a directory
    PluginInfo plugin(const QWidget* tab) const;
    PluginInfo plugin(const QString& directory) const;

    void tabOpened(const QWidget* tab);

    // The background of the tabs of the plugins from this directory, while they are not open
    void setTabBackground(const QString& directory, const QBrush& background);

    // The plugin with this ID, or null if it is not loaded. What it can do is up to that plugin.
    Q_INVOKABLE QObject* findPlugin(const QString& id) const;

signals:
    // Plugins that are updated are unloaded and loaded again. While one is unloading, it still exists, but
    // findPlugin() does not return it anymore.
    void pluginLoaded(const QString& id);
    void pluginUnloading(const QString& id);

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
    int tabIndex(const QString& id) const;
    void saveTabOrder();

    QTabWidget& mTabs;
    QStringList mDefaultTabOrder;
    QList<LoadedPlugin> mPlugins;
};
