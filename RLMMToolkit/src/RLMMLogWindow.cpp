#include "RLMMLogWindow.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QUrl>
#include <QVBoxLayout>

#include "icons.hpp"
#include "OutputLog.hpp"

namespace {

const int MAX_LINES = 10000;    // The oldest ones are removed from the window, but not from the file

}

RLMMLogWindow::RLMMLogWindow(const OutputLog& log, QWidget* parent) :
    QWidget(parent, Qt::Window),
    mFile(log.path())
{
    setWindowTitle("Log");
    resize(800, 450);

    mText.setReadOnly(true);
    mText.setLineWrapMode(QPlainTextEdit::NoWrap);
    mText.setMaximumBlockCount(MAX_LINES);
    mText.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    mText.setPlaceholderText("Could not read " + QDir::toNativeSeparators(log.path()));

    mFolderButton.setText("Open folder");
    mFolderButton.setIcon(themeIcon(Icons::BROWSE));
    connect(&mFolderButton, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(mFile).path()));
        });

    auto* bottom = new QHBoxLayout();
    bottom->addStretch();
    bottom->addWidget(&mFolderButton);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(&mText);
    layout->addLayout(bottom);

    // Queued, because painting text can log something as well
    connect(&log, &OutputLog::written, this, &RLMMLogWindow::readNewLines, Qt::QueuedConnection);
    mFile.open(QIODevice::ReadOnly);
    readNewLines();
}

// Stays at the bottom while new lines arrive, unless someone has scrolled up.
void RLMMLogWindow::readNewLines() {
    const QByteArray data = mUnfinishedLine + mFile.readAll();
    const qsizetype end = data.lastIndexOf('\n');
    mUnfinishedLine = data.mid(end + 1);
    if (end >= 0) {
        mText.appendPlainText(QString::fromUtf8(data.left(end)));
    }
}
