#pragma once

#include <QByteArray>
#include <QDir>
#include <QHash>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

struct Plugin {
    QString repo;       // "owner/name" on GitHub, or the path of a local DLL or zip file
    QString version;    // Empty if not installed
    QString folder;     // Where that version is, relative to the plugins folder

    bool isInstalled() const { return !version.isEmpty(); }
};

// Downloads plugins from the latest release of their GitHub repos, and keeps track of what is
// installed. Loading them is up to PluginManager.
//
// A DLL or zip file on this computer works the same way, for plugins in development. Its version
// is the time at which it was built. Only a copy is loaded, so that it can be built again meanwhile.
//
// Windows locks the DLLs of loaded plugins, so every version gets a folder of its own. Folders
// that are no longer in use are deleted at the next start, before anything is loaded.
class PluginInstaller : public QObject {
    Q_OBJECT
public:
    PluginInstaller(QNetworkAccessManager& networkManager, const QString& directory, QObject* parent = nullptr);

    // "owner/name" from that or from a GitHub URL, or the path of a DLL or zip file. Empty if
    // it is none of them
    static QString parseRepo(const QString& text);
    static bool isLocal(const QString& repo);
    static bool isDefault(const QString& repo);
    static QString defaultTitle(const QString& repo);    // Empty for all other plugins
    static QStringList defaultIds();

    const QList<Plugin>& plugins() const { return mPlugins; }
    Plugin plugin(const QString& repo) const;
    QString path(const Plugin& plugin) const;

    // Known once checked() was emitted
    QString latestVersion(const QString& repo) const;
    bool isUpdateAvailable(const QString& repo) const;

    bool add(const QString& repo);
    void check(const QString& repo);
    void install(const QString& repo);
    bool uninstall(const QString& repo);
    bool remove(const QString& repo);

signals:
    void checked(const QString& repo);
    void progress(const QString& repo, int percent);
    void installed(const QString& repo);
    void failed(const QString& repo, const QString& reason);

private:
    struct Release {
        QString version;
        QUrl url;
        QByteArray sha256;
    };

    int indexOf(const QString& repo) const;
    void explainNotFound(const QString& repo);
    void checkLocal(const QString& repo);
    void installLocal(const QString& repo);
    bool load();
    bool save() const;
    void deleteUnusedFolders();

    // Writes a version to a new folder, and makes it the installed one. The name gets a number if
    // there is such a folder already. Returns what went wrong, or an empty string.
    QString store(const QString& repo, const QString& version, const QString& folderName,
        const std::function<QString(const QDir&)>& write);

    QNetworkAccessManager& mNam;
    QDir mDir;
    QList<Plugin> mPlugins;
    QHash<QString, Release> mReleases;
};
