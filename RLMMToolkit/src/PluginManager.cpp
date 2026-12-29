#include "PluginManager.hpp"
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
    for (QPluginLoader* loader : mLoaders) {
        loader->unload();
    }
}

QString PluginManager::loadPlugins(const QString& directory) {
    QDir dir(directory);
    bool loaded = false;
    QString error = "There is no DLL in " + QDir::toNativeSeparators(directory);
    for (const QString& file : dir.entryList({ "*.dll" }, QDir::Files)) {
        const QString reason = loadPlugin(dir.absoluteFilePath(file));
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
    for (int i = int(mLoaders.size()) - 1; i >= 0; --i) {
        if (QFileInfo(mLoaders[i]->fileName()).canonicalPath() == path) {
            QPluginLoader* loader = mLoaders.takeAt(i);
            loader->unload();
            delete loader;
        }
    }
}

QString PluginManager::loadPlugin(const QString& path) {
    auto* loader = new QPluginLoader(path, this);
    auto* instance = qobject_cast<RLMMInterface*>(loader->instance());

    if (!instance) {
        const QString error = loader->isLoaded() ? "It is not a plugin for RLMM Toolkit" : loader->errorString();
        loader->deleteLater();
        return error;
    }

    mLoaders.append(loader);
    mTabs.addTab(&instance->widget(), instance->name());
    return {};
}