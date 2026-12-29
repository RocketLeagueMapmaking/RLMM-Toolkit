#include "RLMMHomeTab.hpp"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "icons.hpp"
#include "OutputLog.hpp"
#include "settings.hpp"

namespace {

// Can have HTML in it, such as <p>, <b> and <a href="...">
const char* const INTRODUCTION = R"(
<p>Thank you for using the Rocket League Mapmaking Toolkit Framework. This framework is meant to provide an open, standardized platform for community members to share custom tools to assist with the creation of custom Rocket League maps. For any questions or concerns, please reach out to mr.swaggles on Discord.</p>
)";

struct HomeLink {
    Icons16 icon;
    const char* label;    // In front of the link, can be empty
    const char* text;
    const char* url;
};

const HomeLink LINKS[] = {
    { Icons::DISCORD, "", "https://discord.gg/PWu3ZWa", "https://discord.gg/PWu3ZWa" },
    { Icons::WEBSITE, "", "RocketLeagueMapmaking.com", "https://rocketleaguemapmaking.com" },
    { Icons::GITHUB, "", "https://github.com/RocketLeagueMapmaking", "https://github.com/RocketLeagueMapmaking" },
};

QLabel* createText(const QString& html) {
    auto* label = new QLabel(html);
    label->setTextFormat(Qt::RichText);
    label->setOpenExternalLinks(true);
    label->setWordWrap(true);
    return label;
}

// The folder of the game that a file or folder is in, or an empty string.
QString findRocketLeague(const QString& path) {
    if (!QDir::isAbsolutePath(path)) {
        return {};
    }
    QDir folder = QFileInfo(path).isDir() ? QDir(path) : QFileInfo(path).dir();
    do {
        if (folder.exists("TAGame")) {
            return folder.absolutePath();
        }
    } while (folder.cdUp());
    return {};
}

}

RLMMHomeTab::RLMMHomeTab(QWidget* parent) :
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(createIntroduction());
    layout->addWidget(createLinks());
    layout->addWidget(createConnections());
    layout->addStretch();
}

QString RLMMHomeTab::name() const {
    return "Home";
}

QGroupBox* RLMMHomeTab::createIntroduction() {
    auto* box = new QGroupBox("RLMM Toolkit");
    auto* layout = new QVBoxLayout(box);
    layout->addWidget(createText(INTRODUCTION));
    return box;
}

QGroupBox* RLMMHomeTab::createLinks() {
    auto* box = new QGroupBox("Links");
    auto* layout = new QVBoxLayout(box);
    for (const HomeLink& link : LINKS) {
        auto* row = new QHBoxLayout();
        row->addWidget(new IconLabel(link.icon));
        row->addWidget(createText(QString("%1<a href=\"%2\">%3</a>").arg(link.label, link.url, link.text)), 1);
        layout->addLayout(row);
    }
    return box;
}

// ---------- connections ----------

QGroupBox* RLMMHomeTab::createConnections() {
    mPathEdit.setPlaceholderText("The folder where Rocket League is installed");
    mBrowseButton.setText("Browse...");
    mBrowseButton.setIcon(themeIcon(Icons::BROWSE));
    mPathProblem.setWordWrap(true);
    mPathProblem.hide();

    auto* box = new QGroupBox("Connections");
    auto* layout = new QGridLayout(box);
    layout->addWidget(new QLabel("Rocket League File Path"), 0, 0);
    layout->addWidget(&mPathEdit, 0, 1);
    layout->addWidget(&mBrowseButton, 0, 2);
    layout->addWidget(&mPathProblem, 1, 1, 1, 2);

    const QString saved = toolkitSettings().value(SETTING_ROCKET_LEAGUE_PATH).toString();
    mPathEdit.setText(QDir::toNativeSeparators(saved));
    if (!saved.isEmpty() && findRocketLeague(saved).isEmpty()) {
        qCWarning(toolkitLog).noquote() << "Rocket League is not in this folder anymore:" << QDir::toNativeSeparators(saved);
        mPathProblem.setText("Rocket League is not in this folder anymore.");
        mPathProblem.show();
    }

    connect(&mPathEdit, &QLineEdit::editingFinished, this, [this]() { setRocketLeaguePath(mPathEdit.text()); });
    connect(&mBrowseButton, &QPushButton::clicked, this, &RLMMHomeTab::onBrowseClicked);
    return box;
}

void RLMMHomeTab::setRocketLeaguePath(const QString& path) {
    // Explorer's "Copy as path" adds quotes
    const QString entered = QDir::fromNativeSeparators(QString(path).remove('"').trimmed());
    const QString folder = findRocketLeague(entered);

    if (entered.isEmpty()) {
        toolkitSettings().remove(SETTING_ROCKET_LEAGUE_PATH);
    }
    else if (!folder.isEmpty()) {
        if (folder != toolkitSettings().value(SETTING_ROCKET_LEAGUE_PATH).toString()) {
            qCInfo(toolkitLog).noquote() << "The Rocket League File Path is now" << QDir::toNativeSeparators(folder);
        }
        toolkitSettings().setValue(SETTING_ROCKET_LEAGUE_PATH, folder);
        mPathEdit.setText(QDir::toNativeSeparators(folder));
    }
    else {
        mPathEdit.setText(QDir::toNativeSeparators(entered));
        mPathProblem.setText("Not saved. Rocket League is not in this folder, because it has no TAGame folder.");
    }
    mPathProblem.setVisible(!entered.isEmpty() && folder.isEmpty());
}

void RLMMHomeTab::onBrowseClicked() {
    const QString folder = QFileDialog::getExistingDirectory(this, "Choose the Rocket League folder", mPathEdit.text());
    if (!folder.isEmpty()) {
        setRocketLeaguePath(folder);
    }
}
