#pragma once

#include <QFile>
#include <QLoggingCategory>
#include <QObject>
#include <QString>

// What the toolkit itself logs, such as qCInfo(toolkitLog) << "Something happened";
Q_DECLARE_LOGGING_CATEGORY(toolkitLog)

// Writes everything that is logged with Qt to output.log, by the toolkit, its plugins and Qt itself.
// The log of the previous session is kept as output_prev.log.
//
// Plugins only have to use Qt's qInfo(), qWarning() and qCritical(), from any thread, or better the
// variants for a category of their own, whose name is then in front of the message. qDebug() is for
// development: it is not in the log, but still in the console or the debugger.
class OutputLog : public QObject {
    Q_OBJECT
public:
    explicit OutputLog(const QString& directory, QObject* parent = nullptr);
    ~OutputLog();

    QString path() const { return mFile.fileName(); }

signals:
    // Comes from the thread that logged something. The entry is on one line, and without the time.
    void written(const QString& entry);

private:
    static void handleMessage(QtMsgType type, const QMessageLogContext& context, const QString& message);

    QFile mFile;
};
