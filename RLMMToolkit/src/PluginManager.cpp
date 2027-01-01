#include "PluginManager.hpp"
#include "icons.hpp"
#include "OutputLog.hpp"
#include "RLMMInterface.hpp"
#include "settings.hpp"
#include "version.hpp"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QPluginLoader>
#include <QRegularExpression>
#include <QTabBar>
#include <QVersionNumber>

namespace {

// Of the application, for plugins
const char* const PLUGINS_PROPERTY = "rlmmPlugins";

QString interfaceId(const QPluginLoader& loader) {
    return loader.metaData().value("IID").toString();
}

// Whether it is a plugin for any version of the toolkit. This does not run any of its code.
bool isToolkitPlugin(const QPluginLoader& loader) {
    return interfaceId(loader).startsWith(QString(RLMMInterface_iid).section('/', 0, 0) + '/');
}

PluginInfo readManifest(const QVariantMap& manifest) {
    PluginInfo info;
    info.id = manifest.value("id").toString();
    info.title = manifest.value("title").toString();
    info.author = manifest.value("author").toString();
    info.version = manifest.value("version").toString();
    info.description = manifest.value("description").toString();

    const QUrl website(manifest.value("website").toString());
    if (website.scheme() == "https" || website.scheme() == "http") {
        info.readme = website;
    }
    if (info.title.isEmpty()) {
        info.title = info.id;
    }
    return info;
}

// Builds that are not a release are assumed to be new enough. Their version is 0.0.0 or ends with -dev.
bool isToolkitTooOld(const QString& minimumVersion) {
    const QString version = VERSION_APP;
    if (version == "0.0.0" || version.endsWith("-dev")) {
        return false;
    }
    return QVersionNumber::fromString(version) < QVersionNumber::fromString(minimumVersion);
}

QString canonicalPath(const QPluginLoader& loader) {
    return QFileInfo(loader.fileName()).canonicalPath();
}

}

const QString PluginManager::DUPLICATE_ID = "Duplicate ID, disabled";

PluginManager::PluginManager(QTabWidget& tabs, QObject* parent) :
    QObject(parent),
    mTabs(tabs)
{
    qApp->setProperty(PLUGINS_PROPERTY, QVariant::fromValue<QObject*>(this));
    connect(mTabs.tabBar(), &QTabBar::tabMoved, this, &PluginManager::saveTabOrder);
}

PluginManager::~PluginManager() {
    while (!mPlugins.isEmpty()) {
        unloadPlugin(mPlugins.takeLast());
    }
    qApp->setProperty(PLUGINS_PROPERTY, QVariant());
}

QString PluginManager::loadPlugins(const QString& directory, const QString& version, const QUrl& readme) {
    QDir dir(directory);
    bool loaded = false;
    QString error;
    QString otherError = "There is no DLL in " + QDir::toNativeSeparators(directory);
    for (const QString& file : dir.entryList({ "*.dll" }, QDir::Files)) {
        const QString path = dir.absoluteFilePath(file);

        // Plugins can come with other DLLs, so what is wrong with those matters less
        const QPluginLoader loader(path);
        if (!isToolkitPlugin(loader)) {
            otherError = "Could not be loaded: " + (interfaceId(loader).isEmpty() ? loader.errorString() : "It is not a plugin for RLMM Toolkit");
            continue;
        }

        const QString reason = loadPlugin(path, version, readme);
        if (reason.isEmpty()) {
            loaded = true;
        }
        else {
            error = reason;
        }
    }

    if (loaded) {
        return {};
    }
    return error.isEmpty() ? otherError : error;
}

void PluginManager::unloadPlugins(const QString& directory) {
    const QString path = QDir(directory).canonicalPath();
    for (int i = int(mPlugins.size()) - 1; i >= 0; --i) {
        if (canonicalPath(*mPlugins[i].loader) == path) {
            unloadPlugin(mPlugins.takeAt(i));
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

PluginInfo PluginManager::plugin(const QString& directory) const {
    const QString path = QDir(directory).canonicalPath();
    for (const LoadedPlugin& plugin : mPlugins) {
        if (canonicalPath(*plugin.loader) == path) {
            return plugin.info;
        }
    }
    return {};
}

void PluginManager::tabOpened(const QWidget* tab) {
    for (const LoadedPlugin& plugin : mPlugins) {
        if (plugin.tab == tab) {
            plugin.instance->tabOpened();
            return;
        }
    }
}

void PluginManager::setTabBackground(const QString& directory, const QBrush& background) {
    const QString path = QDir(directory).canonicalPath();
    for (const LoadedPlugin& plugin : mPlugins) {
        if (canonicalPath(*plugin.loader) == path) {
            mTabs.tabBar()->setTabData(mTabs.indexOf(plugin.tab), background);    // For RLMMStyle
        }
    }
    mTabs.tabBar()->update();
}

QObject* PluginManager::findPlugin(const QString& id) const {
    for (const LoadedPlugin& plugin : mPlugins) {
        if (plugin.info.id.compare(id, Qt::CaseInsensitive) == 0) {
            return plugin.loader->instance();
        }
    }
    return nullptr;
}

// ---------- the order of the tabs ----------

// Where the user has dragged this plugin's tab to, or its default place, or the end.
int PluginManager::tabIndex(const QString& id) const {
    QStringList order = toolkitSettings().value(SETTING_TAB_ORDER).toStringList() + mDefaultTabOrder;
    order.removeDuplicates();
    const qsizetype place = order.indexOf(id);
    int index = mTabs.count();
    if (place < 0) {
        return index;
    }
    for (const LoadedPlugin& plugin : mPlugins) {
        const qsizetype otherPlace = order.indexOf(plugin.info.id);
        if (otherPlace < 0 || otherPlace > place) {
            index = qMin(index, mTabs.indexOf(plugin.tab));
        }
    }
    return index;
}

// Plugins that are not loaded right now keep their place, so that they come back there.
void PluginManager::saveTabOrder() {
    QStringList loaded;
    for (int i = 0; i < mTabs.count(); ++i) {
        const QString id = plugin(mTabs.widget(i)).id;
        if (!id.isEmpty()) {
            loaded << id;
        }
    }

    QStringList order;
    QStringList remaining = loaded;
    for (const QString& id : toolkitSettings().value(SETTING_TAB_ORDER).toStringList()) {
        order << (loaded.contains(id) ? remaining.takeFirst() : id);
    }
    toolkitSettings().setValue(SETTING_TAB_ORDER, order + remaining);
}

// ---------- the steps in RLMMInterface.hpp ----------

QString PluginManager::loadPlugin(const QString& path, const QString& version, const QUrl& readme) {
    auto* loader = new QPluginLoader(path, this);
    const QString error = startPlugin(*loader, version, readme);
    if (!error.isEmpty()) {
        loader->unload();
        delete loader;
    }
    return error;
}

QString PluginManager::startPlugin(QPluginLoader& loader, const QString& version, const QUrl& readme) {
    // Calling a plugin with another interface would crash
    if (interfaceId(loader) != RLMMInterface_iid) {
        return "Made for another version of RLMM Toolkit";
    }
    auto* instance = qobject_cast<RLMMInterface*>(loader.instance());
    if (!instance) {
        return "Could not be loaded: " + loader.errorString();
    }

    const QVariantMap manifest = instance->manifest();
    PluginInfo info = readManifest(manifest);
    static const QRegularExpression validId("^[A-Za-z0-9_]+$");
    if (!validId.match(info.id).hasMatch()) {
        return QString("Invalid ID: \"%1\"").arg(info.id);
    }
    const QString minimumVersion = manifest.value("toolkitVersionMin").toString();
    if (isToolkitTooOld(minimumVersion)) {
        return QString("Needs RLMM Toolkit %1").arg(minimumVersion);
    }
    for (const LoadedPlugin& other : mPlugins) {
        if (other.info.id.compare(info.id, Qt::CaseInsensitive) == 0) {
            return DUPLICATE_ID;
        }
    }

    QWidget* tab = instance->start();
    if (!tab) {
        instance->stop();
        return "Could not be started";
    }

    qCInfo(toolkitLog).noquote() << "Loaded" << info.id << info.version << "from" << QDir::toNativeSeparators(loader.fileName());
    if (!version.isEmpty()) {
        info.version = version;
    }
    if (!readme.isEmpty()) {
        info.readme = readme;
    }
    mPlugins.append(LoadedPlugin{ &loader, instance, tab, info });
    mTabs.insertTab(tabIndex(info.id), tab, themeIcon(manifest.value("icon").toString()), info.title);
    emit pluginLoaded(info.id);
    return {};
}

// The plugin is not in mPlugins anymore.
void PluginManager::unloadPlugin(const LoadedPlugin& plugin) {
    emit pluginUnloading(plugin.info.id);
    mTabs.removeTab(mTabs.indexOf(plugin.tab));
    plugin.instance->stop();
    plugin.loader->unload();
    delete plugin.loader;
    qCInfo(toolkitLog).noquote() << "Unloaded" << plugin.info.id;
}
