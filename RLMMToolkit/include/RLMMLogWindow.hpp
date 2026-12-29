#pragma once

#include <QByteArray>
#include <QFile>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QWidget>

class OutputLog;

// Shows the log of this session, and follows it as it is written
class RLMMLogWindow : public QWidget {
public:
    explicit RLMMLogWindow(const OutputLog& log, QWidget* parent = nullptr);

private:
    void readNewLines();

    QFile mFile;
    QByteArray mUnfinishedLine;
    QPlainTextEdit mText;
    QPushButton mFolderButton;
};
