#pragma once

#include <QByteArray>
#include <QDir>
#include <QHash>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrl>

struct Plugin {
    QString repo;       // "owner/name" on GitHub
    QString version;    // Empty if not installed
    QString folder;     // Where that version is, relative to the plugins folder

    bool isInstalled() const { return !version.isEmpty(); }
};

// Downloads plugins from the latest release of their GitHub repos, and keeps track of what is
// installed. Loading them is up to PluginManager.
//
// Windows locks the DLLs of loaded plugins, so every version gets a folder of its own. Folders
// that are no longer in use are deleted at the next start, before anything is loaded.
class PluginInstaller : public QObject {
    Q_OBJECT
public:
    PluginInstaller(QNetworkAccessManager& networkManager, const QString& directory, QObject* parent = nullptr);

    // "owner/name" from that or from a GitHub URL, empty if it is neither
    static QString parseRepo(const QString& text);
    static bool isDefault(const QString& repo);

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
    bool load();
    bool save() const;
    void deleteUnusedFolders();
    QString unpack(const QString& repo, const Release& release, const QByteArray& zip);

    QNetworkAccessManager& mNam;
    QDir mDir;
    QList<Plugin> mPlugins;
    QHash<QString, Release> mReleases;
};
