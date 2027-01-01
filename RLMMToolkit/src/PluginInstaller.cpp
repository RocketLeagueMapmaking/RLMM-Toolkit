#include "PluginInstaller.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringList>
#include <QVersionNumber>

#include "miniz.h"
#include "OutputLog.hpp"

namespace {

struct DefaultPlugin {
    QString repo;     // "owner/name"
    QString id;       // The same as in its manifest, which is not known until the plugin is installed
    QString title;
};

// These are always listed, also when they are not installed. Their tabs have the same order until the user drags them.
const QList<DefaultPlugin> DEFAULT_PLUGINS = {
    { "RocketLeagueMapmaking/RLMM-Toolkit-UDK-Installer", "UdkInstaller", "UDK Installer" },
    { "RocketLeagueMapmaking/RLMM-Toolkit-RLUPKTool", "RLUPKTool", "RLUPKTool" },
    { "RocketLeagueMapmaking/RLMM-Toolkit-Dummy-Classes", "DummyClasses", "Dummy Classes" },
    { "RocketLeagueMapmaking/RLMM-Toolkit-Dummy-Assets", "DummyAssets", "Dummy Assets" },
    { "RocketLeagueMapmaking/RLMM-Toolkit-Map-Template-Manager", "MapTemplateManager", "Map Templates" },
    { "RocketLeagueMapmaking/RLMM-Toolkit-UDK-Expander", "UdkExpander", "UDK Expander" },
};

const char* const STATE_FILE = "installed.json";

QNetworkRequest makeRequest(const QUrl& url) {
    QNetworkRequest request{ url };
    request.setRawHeader("User-Agent", "RLMM-Toolkit");
    request.setTransferTimeout(30000);
    return request;
}

// Returns what went wrong, or an empty string.
QString extractZip(const QByteArray& data, const QDir& destination) {
    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, data.constData(), data.size(), 0)) {
        return "This is not a valid zip file";
    }

    QString error;
    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count && error.isEmpty(); ++i) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(&zip, i, &stat)) {
            error = "The zip file is damaged";
            break;
        }

        // Some versions of Compress-Archive write backslashes
        const QString name = QDir::cleanPath(QString::fromUtf8(stat.m_filename).replace('\\', '/'));
        if (QDir::isAbsolutePath(name) || name.contains(':') || name == ".." || name.startsWith("../")) {
            error = "The zip file has a file outside of its folder: " + name;
            break;
        }
        if (stat.m_is_directory) {
            continue;
        }

        size_t size = 0;
        void* content = mz_zip_reader_extract_to_heap(&zip, i, &size, 0);
        if (!content) {
            error = "Could not unpack " + name;
            break;
        }

        const QString path = destination.filePath(name);
        QFile file(path);
        if (!QDir().mkpath(QFileInfo(path).path()) || !file.open(QIODevice::WriteOnly)
            || file.write(static_cast<const char*>(content), qint64(size)) != qint64(size) || !file.flush()) {
            error = "Could not write " + QDir::toNativeSeparators(path);
        }
        mz_free(content);
    }

    mz_zip_reader_end(&zip);
    return error;
}

}

PluginInstaller::PluginInstaller(QNetworkAccessManager& networkManager, const QString& directory, QObject* parent) :
    QObject(parent),
    mNam(networkManager),
    mDir(directory)
{
    if (load()) {
        deleteUnusedFolders();
    }
    else {
        qCWarning(toolkitLog).noquote() << "Could not read the list of installed plugins," << QDir::toNativeSeparators(mDir.filePath(STATE_FILE));
    }

    // The default ones come first
    QList<Plugin> defaults;
    for (const DefaultPlugin& plugin : DEFAULT_PLUGINS) {
        const int index = indexOf(plugin.repo);
        defaults.append(index < 0 ? Plugin{ plugin.repo, {}, {} } : mPlugins.takeAt(index));
    }
    mPlugins = defaults + mPlugins;
}

// ---------- repos ----------

QString PluginInstaller::parseRepo(const QString& input) {
    QString text = input.trimmed();

    // Explorer's "Copy as path" adds quotes, and a file that is dropped on a text field is a URL
    if (text.size() > 1 && text.startsWith('"') && text.endsWith('"')) {
        text = text.mid(1, text.size() - 2);
    }
    const QString path = QDir::fromNativeSeparators(text.startsWith("file:") ? QUrl(text).toLocalFile() : text);
    if (isLocal(path)) {
        const bool supported = path.endsWith(".dll", Qt::CaseInsensitive) || path.endsWith(".zip", Qt::CaseInsensitive);
        return supported ? QDir::cleanPath(path) : QString();
    }

    static const QRegularExpression pattern(
        "^(?:(?:https?://)?(?:www\\.)?github\\.com/)?"
        "([A-Za-z0-9-]+)/([A-Za-z0-9._-]+?)(?:\\.git)?(?:[/?#].*)?$",
        QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch match = pattern.match(text);
    const QString name = match.captured(2);
    if (!match.hasMatch() || name == "." || name == "..") {
        return {};
    }
    return match.captured(1) + '/' + name;
}

bool PluginInstaller::isLocal(const QString& repo) {
    return QDir::isAbsolutePath(repo);
}

bool PluginInstaller::isDefault(const QString& repo) {
    return !defaultTitle(repo).isEmpty();
}

QString PluginInstaller::defaultTitle(const QString& repo) {
    for (const DefaultPlugin& plugin : DEFAULT_PLUGINS) {
        if (plugin.repo.compare(repo, Qt::CaseInsensitive) == 0) {
            return plugin.title;
        }
    }
    return {};
}

QStringList PluginInstaller::defaultIds() {
    QStringList ids;
    for (const DefaultPlugin& plugin : DEFAULT_PLUGINS) {
        ids.append(plugin.id);
    }
    return ids;
}

int PluginInstaller::indexOf(const QString& repo) const {
    for (int i = 0; i < mPlugins.size(); ++i) {
        if (mPlugins[i].repo.compare(repo, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}

Plugin PluginInstaller::plugin(const QString& repo) const {
    return mPlugins.value(indexOf(repo));
}

QString PluginInstaller::path(const Plugin& plugin) const {
    return mDir.filePath(plugin.folder);
}

bool PluginInstaller::add(const QString& repo) {
    if (indexOf(repo) >= 0) {
        return true;
    }
    mPlugins.append(Plugin{ repo, {}, {} });
    return save();
}

bool PluginInstaller::remove(const QString& repo) {
    mPlugins.removeAt(indexOf(repo));
    mReleases.remove(repo);
    return save();
}

// ---------- checking for updates ----------

void PluginInstaller::check(const QString& repo) {
    if (isLocal(repo)) {
        checkLocal(repo);
        return;
    }

    QNetworkRequest request = makeRequest(QUrl("https://api.github.com/repos/" + repo + "/releases/latest"));
    request.setRawHeader("Accept", "application/vnd.github+json");

    QNetworkReply* reply = mNam.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, repo]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status == 404) {
                explainNotFound(repo);
            }
            else if (status == 403 || status == 429) {
                emit failed(repo, "GitHub's hourly request limit was reached, try again later");
            }
            else {
                emit failed(repo, reply->errorString());
            }
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QString tag = root.value("tag_name").toString();

        Release release;
        release.version = tag.startsWith('v') ? tag.mid(1) : tag;
        if (QVersionNumber::fromString(release.version).isNull()) {
            emit failed(repo, QString("The latest release has no version number: \"%1\"").arg(tag));
            return;
        }

        for (const QJsonValue& value : root.value("assets").toArray()) {
            const QJsonObject asset = value.toObject();
            if (asset.value("name").toString().endsWith(".zip")) {
                release.url = QUrl(asset.value("browser_download_url").toString());
                release.sha256 = asset.value("digest").toString().section(':', 1).toLatin1();
                break;
            }
        }
        if (release.url.isEmpty() || release.sha256.isEmpty()) {
            emit failed(repo, "The latest release has no zip file with a checksum");
            return;
        }

        mReleases.insert(repo, release);
        emit checked(repo);
        });
}

// GitHub answers the same for a repository without a release as for one that it does not show.
void PluginInstaller::explainNotFound(const QString& repo) {
    QNetworkReply* reply = mNam.get(makeRequest(QUrl("https://api.github.com/repos/" + repo)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, repo]() {
        reply->deleteLater();

        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 404) {
            emit failed(repo, "Repo incorrect or private");
        }
        else if (reply->error() == QNetworkReply::NoError) {
            emit failed(repo, "Repo has no releases");
        }
        else {
            emit failed(repo, "No release was found");
        }
        });
}

void PluginInstaller::checkLocal(const QString& repo) {
    const QFileInfo file(repo);
    if (!file.isFile()) {
        mReleases.remove(repo);
        emit failed(repo, "There is no file at " + QDir::toNativeSeparators(repo));
        return;
    }

    Release release;
    release.version = file.lastModified().toString("yyyy-MM-dd HH:mm:ss");
    mReleases.insert(repo, release);
    emit checked(repo);
}

QString PluginInstaller::latestVersion(const QString& repo) const {
    return mReleases.value(repo).version;
}

bool PluginInstaller::isUpdateAvailable(const QString& repo) const {
    const QString installed = plugin(repo).version;
    const QString latest = latestVersion(repo);
    if (installed.isEmpty() || latest.isEmpty()) {
        return false;
    }
    if (isLocal(repo)) {
        return installed != latest;
    }
    return QVersionNumber::fromString(latest) > QVersionNumber::fromString(installed);
}

// ---------- installing ----------

void PluginInstaller::install(const QString& repo) {
    if (isLocal(repo)) {
        installLocal(repo);
        return;
    }

    const Release release = mReleases.value(repo);

    QNetworkReply* reply = mNam.get(makeRequest(release.url));
    connect(reply, &QNetworkReply::downloadProgress, this, [this, repo](qint64 received, qint64 total) {
        if (total > 0) {
            emit progress(repo, int(received * 100 / total));
        }
        });
    connect(reply, &QNetworkReply::finished, this, [this, reply, repo, release]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit failed(repo, reply->errorString());
            return;
        }

        const QByteArray zip = reply->readAll();
        if (QCryptographicHash::hash(zip, QCryptographicHash::Sha256).toHex() != release.sha256.toLower()) {
            emit failed(repo, "The download does not match its checksum");
            return;
        }

        // The tag can have characters that a folder cannot, the parsed version number does not
        const QString name = QString(repo).replace('/', '.') + '-' + QVersionNumber::fromString(release.version).toString();
        const QString error = store(repo, release.version, name, [&zip](const QDir& folder) {
            return extractZip(zip, folder);
            });
        if (error.isEmpty()) {
            emit installed(repo);
        }
        else {
            emit failed(repo, error);
        }
        });
}

void PluginInstaller::installLocal(const QString& repo) {
    checkLocal(repo);    // It may have been built again since the last check
    if (!mReleases.contains(repo)) {
        return;
    }

    const QFileInfo info(repo);
    const QString error = store(repo, latestVersion(repo), info.completeBaseName() + "-local", [&info](const QDir& folder) {
        QFile file(info.filePath());
        if (info.suffix().compare("zip", Qt::CaseInsensitive) == 0) {
            return file.open(QIODevice::ReadOnly) ? extractZip(file.readAll(), folder) : "Could not read the file: " + file.errorString();
        }
        return file.copy(folder.filePath(info.fileName())) ? QString() : "Could not copy the file: " + file.errorString();
        });
    if (error.isEmpty()) {
        emit installed(repo);
    }
    else {
        emit failed(repo, error);
    }
}

QString PluginInstaller::store(const QString& repo, const QString& version, const QString& folderName,
    const std::function<QString(const QDir&)>& write) {
    QString folder = folderName;
    for (int i = 2; mDir.exists(folder); ++i) {
        folder = folderName + '-' + QString::number(i);
    }

    if (!mDir.mkpath(folder)) {
        return "Could not create " + QDir::toNativeSeparators(mDir.filePath(folder));
    }

    QString error = write(QDir(mDir.filePath(folder)));
    if (error.isEmpty()) {
        Plugin& plugin = mPlugins[indexOf(repo)];
        const Plugin previous = plugin;
        plugin.version = version;
        plugin.folder = folder;
        if (save()) {
            return {};
        }
        plugin = previous;
        error = "Could not write " + QDir::toNativeSeparators(mDir.filePath(STATE_FILE));
    }

    QDir(mDir.filePath(folder)).removeRecursively();
    return error;
}

bool PluginInstaller::uninstall(const QString& repo) {
    Plugin& plugin = mPlugins[indexOf(repo)];
    const Plugin previous = plugin;
    plugin.version.clear();
    plugin.folder.clear();
    if (!save()) {
        plugin = previous;
        return false;
    }
    return true;
}

// ---------- state ----------

// Returns false if there is a state file that could not be read.
bool PluginInstaller::load() {
    QFile file(mDir.filePath(STATE_FILE));
    if (!file.exists()) {
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) {
        return false;
    }
    for (const QJsonValue& value : document.array()) {
        const QJsonObject object = value.toObject();
        mPlugins.append(Plugin{
            object.value("repo").toString(),
            object.value("version").toString(),
            object.value("folder").toString()
            });
    }
    return true;
}

bool PluginInstaller::save() const {
    QJsonArray array;
    for (const Plugin& plugin : mPlugins) {
        array.append(QJsonObject{
            { "repo", plugin.repo },
            { "version", plugin.version },
            { "folder", plugin.folder }
            });
    }

    QSaveFile file(mDir.filePath(STATE_FILE));
    return mDir.mkpath(".") && file.open(QIODevice::WriteOnly)
        && file.write(QJsonDocument(array).toJson()) >= 0 && file.commit();
}

void PluginInstaller::deleteUnusedFolders() {
    for (const QString& folder : mDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool used = false;
        for (const Plugin& plugin : mPlugins) {
            used = used || plugin.folder == folder;
        }
        if (!used) {
            QDir(mDir.filePath(folder)).removeRecursively();
        }
    }
}
