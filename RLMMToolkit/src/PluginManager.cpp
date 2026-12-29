#include "PluginManager.h"
#include "RLMMInterface.h"

#include <QDir>
#include <QPluginLoader>

PluginManager::PluginManager(QTabWidget& tabs, QObject* parent) :
    QObject(parent),
    mTabs(tabs)
{
}

void PluginManager::loadPlugins(const QString& directory) {
    QDir dir(directory);
    for (const QString& file : dir.entryList({ "*.dll" }, QDir::Files)) {
        loadPlugin(dir.absoluteFilePath(file));
    }
}

void PluginManager::loadPlugin(const QString& path) {
    auto* loader = new QPluginLoader(path, this);
    auto* instance = qobject_cast<RLMMInterface*>(loader->instance());

    if (!instance) {
        loader->deleteLater();
        return;
    }

    mLoaders.append(loader);
    mTabs.addTab(&instance->widget(), instance->name());
}