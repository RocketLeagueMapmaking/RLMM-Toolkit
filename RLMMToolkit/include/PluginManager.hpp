#pragma once
#include <QTabWidget>
#include <QList>

class QPluginLoader;

class PluginManager : public QObject {
    Q_OBJECT
public:
    explicit PluginManager(QTabWidget& tabs, QObject* parent = nullptr);
    ~PluginManager();

    // Returns why no plugin could be loaded, or an empty string if at least one was.
    QString loadPlugins(const QString& directory);

private:
    QString loadPlugin(const QString& path);

    QTabWidget& mTabs;
    QList<QPluginLoader*> mLoaders;
};