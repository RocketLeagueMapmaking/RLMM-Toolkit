#include "OutputLog.hpp"

#include <QDir>
#include <QFileInfo>
#include <QMutex>

#include <filesystem>
#include <system_error>

Q_LOGGING_CATEGORY(toolkitLog, "RLMMToolkit")

namespace {

QMutex mutex;                              // Any thread can log
OutputLog* currentLog = nullptr;
QtMessageHandler previousHandler = nullptr;    // Prints to the console or the debugger

}

OutputLog::OutputLog(const QString& directory, QObject* parent) :
    QObject(parent),
    mFile(directory + "/output.log")
{
    QDir().mkpath(directory);

    // Unlike QFile::rename(), this replaces the older log, and only if it works
    std::error_code error;
    if (mFile.exists()) {
        std::filesystem::rename(QFileInfo(mFile).filesystemFilePath(),
            QFileInfo(directory + "/output_prev.log").filesystemFilePath(), error);
    }

    // Unbuffered, so that the last messages before a crash are in the file as well
    const bool opened = mFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Unbuffered);

    qSetMessagePattern("%{time yyyy-MM-dd HH:mm:ss.zzz} [%{type}] %{if-category}%{category}: %{endif}%{message}");
    currentLog = this;
    previousHandler = qInstallMessageHandler(&OutputLog::handleMessage);

    if (!opened) {
        qCWarning(toolkitLog).noquote() << "Could not write to" << path() + ":" << mFile.errorString();
    }
    else if (error) {
        // Windows does not move files that are open
        qCWarning(toolkitLog) << "This continues the previous log, which is in use. Is the toolkit running twice?";
    }
}

OutputLog::~OutputLog() {
    qInstallMessageHandler(previousHandler);
    const QMutexLocker locker(&mutex);
    currentLog = nullptr;
}

void OutputLog::handleMessage(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    if (type != QtDebugMsg) {
        const QMutexLocker locker(&mutex);
        if (currentLog && currentLog->mFile.isOpen()) {
            currentLog->mFile.write((qFormatLogMessage(type, context, message) + '\n').toUtf8());

            const QString category = context.category;
            const bool hasCategory = !category.isEmpty() && category != "default";
            emit currentLog->written(((hasCategory ? category + ": " : QString()) + message).simplified());
        }
    }
    if (previousHandler) {
        previousHandler(type, context, message);
    }
}
