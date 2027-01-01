#include "modifiedMaps.hpp"

#include <QDataStream>
#include <QDir>
#include <QFile>

namespace {

const QStringList REPLACED_MAPS = { "Labs_Utopia_P.upk", "Labs_Underpass_P.upk" };

// Whether a package is one of the game's own. Custom ones are not encrypted. Rocket League adds three numbers to the summary of
// its packages, and encrypts what follows. Without them, the names follow right after the summary.
bool isEncrypted(QFile& file) {
    const quint32 PACKAGE_TAG = 0x9E2A83C1;
    const int ROCKET_LEAGUE_NUMBERS = 3 * 4;
    const int LARGE_OFFSETS_VERSION = 22;    // Of the licensee
    const int MAX_COUNT = 100000;            // Of everything in the summary. Otherwise, it is damaged

    QDataStream summary(&file);
    summary.setByteOrder(QDataStream::LittleEndian);
    const auto readInt = [&summary]() {
        qint32 value = 0;
        summary >> value;
        return value;
    };
    const auto skip = [&summary](qint64 size) {
        if (size < 0 || size > 2 * MAX_COUNT || summary.skipRawData(int(size)) != size) {
            summary.setStatus(QDataStream::ReadCorruptData);
        }
    };
    const auto skipText = [&readInt, &skip]() {
        const qint64 size = readInt();
        skip(size < 0 ? -2 * size : size);    // Negative for two bytes per character
    };
    const auto skipAll = [&](const auto& skipOne) {
        const int count = readInt();
        for (int i = 0; i < qMin(count, MAX_COUNT) && summary.status() == QDataStream::Ok; ++i) {
            skipOne();
        }
    };

    quint32 tag = 0;
    quint16 version = 0, licenseeVersion = 0;
    summary >> tag >> version >> licenseeVersion;
    if (tag != PACKAGE_TAG) {
        return false;
    }
    skip(4);           // Size of the header
    skipText();        // Folder name
    skip(4 + 4);       // Flags, and the number of names
    const int names = readInt();
    skip(5 * 4);       // Exports, imports and dependencies
    skip(4 * 4);       // GUIDs and thumbnails
    skip(16);          // GUID
    skipAll([&skip]() { skip(3 * 4); });    // Generations
    skip(2 * 4);       // Engine and cooker version
    skip(4);           // Compression
    skipAll([&skip, licenseeVersion]() { skip(licenseeVersion >= LARGE_OFFSETS_VERSION ? 24 : 16); });    // Chunks
    skip(4);           // Package source
    skipAll(skipText);    // Additional packages
    skipAll([&skip, &skipAll]() {    // Texture allocations
        skip(5 * 4);
        skipAll([&skip]() { skip(4); });
        });
    return summary.status() == QDataStream::Ok && file.pos() + ROCKET_LEAGUE_NUMBERS <= names;
}

}

QStringList modifiedMaps(const QString& rocketLeagueFolder) {
    QStringList modified;
    const QDir folder(rocketLeagueFolder + "/TAGame/CookedPCConsole");
    for (const QString& name : REPLACED_MAPS) {
        QFile file(folder.filePath(name));
        if (file.open(QIODevice::ReadOnly) && !isEncrypted(file)) {
            modified.append(name);
        }
    }
    return modified;
}
