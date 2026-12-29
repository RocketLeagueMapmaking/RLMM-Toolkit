#include "PluginManager.hpp"
#include "OutputLog.hpp"
#include "RLMMInterface.hpp"

#include <QDir>
#include <QFileInfo>
#include <QPluginLoader>

PluginManager::PluginManager(QTabWidget& tabs, QObject* parent) :
    QObject(parent),
    mTabs(tabs)
{
}

// A plugin's widget belongs to the plugin, but its tab would delete it as well. Unloading the
// plugin first deletes it the right way, which also removes the tab.
PluginManager::~PluginManager() {
    for (const LoadedPlugin& plugin : mPlugins) {
        plugin.loader->unload();
    }
}

QString PluginManager::loadPlugins(const QString& directory, const QString& version, const QUrl& readme) {
    QDir dir(directory);
    bool loaded = false;
    QString error = "There is no DLL in " + QDir::toNativeSeparators(directory);
    for (const QString& file : dir.entryList({ "*.dll" }, QDir::Files)) {
        const QString reason = loadPlugin(dir.absoluteFilePath(file), version, readme);
        if (reason.isEmpty()) {
            loaded = true;
        }
        else {
            error = reason;
        }
    }
    return loaded ? QString() : error;
}

void PluginManager::unloadPlugins(const QString& directory) {
    const QString path = QDir(directory).canonicalPath();
    for (int i = int(mPlugins.size()) - 1; i >= 0; --i) {
        if (QFileInfo(mPlugins[i].loader->fileName()).canonicalPath() == path) {
            const LoadedPlugin plugin = mPlugins.takeAt(i);
            plugin.loader->unload();
            delete plugin.loader;
            qCInfo(toolkitLog).noquote() << "Unloaded" << plugin.info.name;
        }
    }
}

PluginInfo PluginManager::plugin(const QWidget* tab) const {
    for (const LoadedPlugin& plugin : mPlugins) {
        if (plugin.tab == tab) {
            return plugin.info;
        }
    }
    return {};
}

QString PluginManager::loadPlugin(const QString& path, const QString& version, const QUrl& readme) {
    auto* loader = new QPluginLoader(path, this);
    auto* instance = qobject_cast<RLMMInterface*>(loader->instance());

    if (!instance) {
        const QString error = loader->isLoaded() ? "It is not a plugin for RLMM Toolkit" : loader->errorString();
        loader->deleteLater();
        return error;
    }

    mPlugins.append(LoadedPlugin{ loader, &instance->widget(), PluginInfo{ instance->name(), version, readme } });
    mTabs.addTab(&instance->widget(), instance->name());
    qCInfo(toolkitLog).noquote() << "Loaded" << instance->name() << "from" << QDir::toNativeSeparators(path);
    return {};
}