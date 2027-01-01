#include "installedPrograms.hpp"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>

namespace {

const char* const STEAM_LIBRARIES = "steamapps/libraryfolders.vdf";
const char* const STEAM_GAME = "steamapps/common/rocketleague";
const char* const EPIC_INSTALLATIONS = "Epic/UnrealEngineLauncher/LauncherInstalled.dat";    // In ProgramData
const char* const EPIC_GAME = "Sugar";    // Epic's name for Rocket League

QByteArray readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The one for all users comes first, because the other one is in lower case
QStringList steamFolders() {
    const QSettings computer("HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Valve\\Steam", QSettings::NativeFormat);
    const QSettings user("HKEY_CURRENT_USER\\Software\\Valve\\Steam", QSettings::NativeFormat);
    QStringList folders = { computer.value("InstallPath").toString(), user.value("SteamPath").toString() };
    folders.removeAll(QString());
    return folders;
}

// Games can be on any drive. Steam's own folder is a library as well.
QStringList steamLibraries(const QString& steam) {
    // In newer versions, each one has a "path". Older ones only have numbers, which newer ones use for other things as well
    static const QRegularExpression entry("\"(?:path|\\d+)\"[ \\t]+\"([^\"]+)\"");
    QStringList libraries = { steam };
    const QString list = QString::fromUtf8(readFile(QDir(steam).filePath(STEAM_LIBRARIES)));
    for (const QRegularExpressionMatch& match : entry.globalMatch(list)) {
        const QString library = QDir::fromNativeSeparators(match.captured(1).replace("\\\\", "\\"));
        if (QDir::isAbsolutePath(library)) {
            libraries.append(library);
        }
    }
    return libraries;
}

QStringList epicFolders(const QString& installations) {
    QStringList folders;
    const QJsonArray list = QJsonDocument::fromJson(readFile(installations)).object().value("InstallationList").toArray();
    for (const QJsonValue& installation : list) {
        if (installation["AppName"].toString() == EPIC_GAME) {
            folders.append(QDir::fromNativeSeparators(installation["InstallLocation"].toString()));
        }
    }
    return folders;
}

}

QStringList installedRocketLeagueFolders() {
    QStringList folders;
    for (const QString& steam : steamFolders()) {
        for (const QString& library : steamLibraries(steam)) {
            folders.append(QDir(library).filePath(STEAM_GAME));
        }
    }
    const QString programData = qEnvironmentVariable("ProgramData");
    if (!programData.isEmpty()) {
        folders.append(epicFolders(QDir(programData).filePath(EPIC_INSTALLATIONS)));
    }
    return folders;
}
