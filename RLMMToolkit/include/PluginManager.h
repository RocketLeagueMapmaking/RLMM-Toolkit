#pragma once
#include <QTabWidget>
#include <QList>

class QPluginLoader;

class PluginManager : public QObject {
	Q_OBJECT
public:
	explicit PluginManager(QTabWidget& tabs, QObject* parent = nullptr);

	void loadPlugins(const QString& directory);

private:
	void loadPlugin(const QString& path);

	QTabWidget& mTabs;
	QList<QPluginLoader*> mLoaders;
};