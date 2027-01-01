#include "RLMMHomeTab.hpp"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <utility>

#include "icons.hpp"
#include "installedPrograms.hpp"
#include "modifiedMaps.hpp"
#include "OutputLog.hpp"
#include "RLMMStyle.hpp"
#include "runningPrograms.hpp"
#include "settings.hpp"

namespace {

// Can have HTML in it, such as <p>, <b> and <a href="...">
const char* const INTRODUCTION = R"(
<p>Thank you for using the Rocket League Mapmaking Toolkit! This framework is meant to provide an open, standardized platform for community members to share custom tools to assist with the creation of custom Rocket League maps. For any questions or concerns, please reach out to mr.swaggles on Discord.</p>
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

const int WAIT_INTERVAL = 1000;    // Milliseconds

QLabel* createText(const QString& html) {
    auto* label = new QLabel(html);
    label->setTextFormat(Qt::RichText);
    label->setOpenExternalLinks(true);
    label->setWordWrap(true);
    return label;
}

// The closest folder with this content that a file or folder is in, or an empty string.
QString findFolder(const QString& path, const QString& content) {
    if (!QDir::isAbsolutePath(path)) {
        return {};
    }
    QDir folder = QFileInfo(path).isDir() ? QDir(path) : QFileInfo(path).dir();
    do {
        if (folder.exists(content)) {
            return folder.absolutePath();
        }
    } while (folder.cdUp());
    return {};
}

QString modifiedMapsWarning(const QString& rocketLeagueFolder) {
    const QStringList maps = modifiedMaps(rocketLeagueFolder);
    return maps.isEmpty() ? QString() : maps.join(" and ") + (maps.size() == 1 ? " has" : " have")
        + " been modified. To undo this, verify Rocket League's files in Steam or the Epic Games Launcher";
}

}

RLMMHomeTab::RLMMHomeTab(QWidget* parent) :
    QWidget(parent),
    mRocketLeague{ "Rocket League", SETTING_ROCKET_LEAGUE_PATH, "Binaries/Win64/RocketLeague.exe", "RocketLeague.exe", installedRocketLeagueFolders, modifiedMapsWarning },
    mUdk{ "UDK", SETTING_UDK_PATH, "UDKGame", "" },
    mBlender{ "Blender", SETTING_BLENDER_PATH, "blender.exe", "blender.exe" }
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
    auto* box = new QGroupBox("Connections");
    auto* layout = new QGridLayout(box);
    for (Connection* connection : { &mRocketLeague, &mUdk, &mBlender }) {
        addConnection(*connection, *layout);
    }
    return box;
}

void RLMMHomeTab::addConnection(Connection& connection, QGridLayout& layout) {
    connection.edit.setPlaceholderText(QString("The folder where %1 is installed").arg(connection.program));
    connection.installations.setEditable(true);
    connection.installations.setInsertPolicy(QComboBox::NoInsert);
    connection.installations.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);    // Not as wide as the paths
    connection.installations.lineEdit()->setPlaceholderText("Select a folder");
    connection.installations.setFocusPolicy(Qt::StrongFocus);
    connection.installations.installEventFilter(this);
    connection.installations.hide();
    connection.browseButton.setText("Browse...");
    connection.browseButton.setIcon(themeIcon(Icons::BROWSE));
    connection.findButton.setDefault(true);    // Green
    connection.waitTimer.setInterval(WAIT_INTERVAL);
    setWaiting(connection, false);
    connection.problem.setWordWrap(true);
    connection.problem.hide();

    const int row = layout.rowCount();
    layout.addWidget(&connection.status, row, 0);
    layout.addWidget(new QLabel(connection.program + " File Path"), row, 1);
    auto* path = new QHBoxLayout();
    layout.addLayout(path, row, 2);
    path->addWidget(&connection.edit, 1);
    path->addWidget(&connection.installations, 1);
    path->addWidget(&connection.findButton);
    layout.addWidget(&connection.browseButton, row, 3);
    layout.addWidget(&connection.problem, row + 1, 2, 1, 2);

    readConnection(connection);
    findInstalled(connection);
    const auto onEdited = [this, &connection]() { setPath(connection, shownPath(connection)); };
    connect(&connection.edit, &QLineEdit::editingFinished, this, onEdited);
    connect(connection.installations.lineEdit(), &QLineEdit::editingFinished, this, onEdited);
    connect(&connection.installations, &QComboBox::activated, this, onEdited);
    connect(&connection.findButton, &QPushButton::clicked, this, [this, &connection]() { onFindClicked(connection); });
    connect(&connection.waitTimer, &QTimer::timeout, this, [this, &connection]() { findRunning(connection); });
    connect(&connection.browseButton, &QPushButton::clicked, this, [this, &connection]() { onBrowseClicked(connection); });
}

void RLMMHomeTab::updateConnections() {
    for (Connection* connection : { &mRocketLeague, &mUdk, &mBlender }) {
        const bool isChanged = connection->saved != toolkitSettings().value(connection->setting).toString();

        // The program can be moved or installed at any time. What was entered but not saved stays as it is.
        const bool isSaved = shownPath(*connection) == QDir::toNativeSeparators(connection->saved);
        const bool isFound = !findFolder(connection->saved, connection->content).isEmpty();
        if (isChanged || (isSaved && isFound != connection->isFound)) {
            readConnection(*connection);
        }
        else {
            showStatus(*connection);    // There can be something new to look at
        }
    }
}

// When the user comes back from another program, which can have changed something
bool RLMMHomeTab::event(QEvent* event) {
    if (event->type() == QEvent::WindowActivate) {
        updateConnections();
    }
    return QWidget::event(event);
}

void RLMMHomeTab::readConnection(Connection& connection) {
    connection.saved = toolkitSettings().value(connection.setting).toString();
    const QString folder = findFolder(connection.saved, connection.content);
    if (!folder.isEmpty() && folder != connection.saved) {
        // It was a folder inside of the program's folder
        toolkitSettings().setValue(connection.setting, folder);
        connection.saved = folder;
    }
    showPath(connection, connection.saved);

    setFound(connection, !folder.isEmpty());
    const bool isMissing = !connection.saved.isEmpty() && !connection.isFound;
    if (isMissing) {
        const QString problem = QString("%1 is not in this folder anymore.").arg(connection.program);
        qCWarning(toolkitLog).noquote() << problem << QDir::toNativeSeparators(connection.saved);
        connection.problem.setText(problem);
    }
    connection.problem.setVisible(isMissing);
}

void RLMMHomeTab::setFound(Connection& connection, bool isFound) {
    connection.isFound = isFound;
    showStatus(connection);

    connection.findButton.setVisible(!isFound && !connection.executable.isEmpty());
    if (isFound) {
        setWaiting(connection, false);
    }
}

void RLMMHomeTab::showStatus(Connection& connection) {
    if (!connection.isFound) {
        connection.status.setIcon(Icons::NOT_FOUND, STATE_RED);
        connection.status.setToolTip(connection.program + " not found");
        return;
    }
    const QString warning = connection.warning ? connection.warning(connection.saved) : QString();
    connection.status.setIcon(warning.isEmpty() ? Icons::FOUND : Icons::FOUND_WARNING, warning.isEmpty() ? STATE_GREEN : STATE_YELLOW);
    connection.status.setToolTip(warning.isEmpty() ? connection.program + " found" : warning);
}

void RLMMHomeTab::setPath(Connection& connection, const QString& path) {
    // Explorer's "Copy as path" adds quotes
    const QString entered = QDir::fromNativeSeparators(QString(path).remove('"').trimmed());
    const QString folder = findFolder(entered, connection.content);

    if (entered.isEmpty()) {
        toolkitSettings().remove(connection.setting);
        connection.saved.clear();
        connection.problem.setText(QString("%1 is installed in several folders. Please select one of them.").arg(connection.program));
    }
    else if (!folder.isEmpty()) {
        if (folder != connection.saved) {
            qCInfo(toolkitLog).noquote() << "The" << connection.program << "File Path is now" << QDir::toNativeSeparators(folder);
        }
        toolkitSettings().setValue(connection.setting, folder);
        connection.saved = folder;
        showPath(connection, folder);
        findInstalled(connection);    // This one can be new
    }
    else {
        showPath(connection, entered);
        connection.problem.setText(QString("Not saved. %1 is not in this folder, because there is no %2 in it.").arg(connection.program, QDir::toNativeSeparators(connection.content)));
    }
    setFound(connection, !folder.isEmpty());
    connection.problem.setVisible(folder.isEmpty() && (!entered.isEmpty() || hasChoice(connection)));
}

// ---------- installed programs ----------

QString RLMMHomeTab::shownPath(const Connection& connection) {
    return hasChoice(connection) ? connection.installations.currentText() : connection.edit.text();
}

void RLMMHomeTab::showPath(Connection& connection, const QString& path) {
    connection.edit.setText(QDir::toNativeSeparators(path));
    connection.installations.setEditText(QDir::toNativeSeparators(path));
}

// Never replaces a path that is already set. If there is none and the program is only installed once, this is the right one.
void RLMMHomeTab::findInstalled(Connection& connection) {
    if (!connection.installedFolders) {
        return;
    }
    // Also those that are not in the lists of the launchers, which were selected before
    QStringList paths = connection.installedFolders();
    paths.append(connection.saved);
    for (int i = 0; i < connection.installations.count(); ++i) {
        paths.append(connection.installations.itemText(i));
    }
    QStringList folders;
    for (const QString& path : std::as_const(paths)) {
        const QString folder = QDir::toNativeSeparators(findFolder(QDir::fromNativeSeparators(path), connection.content));
        if (!folder.isEmpty() && !folders.contains(folder, Qt::CaseInsensitive)) {
            folders.append(folder);
        }
    }

    const QString shown = shownPath(connection);
    connection.installations.clear();
    connection.installations.addItems(folders);
    connection.installations.setCurrentIndex(-1);
    connection.edit.setVisible(!hasChoice(connection));
    connection.installations.setVisible(hasChoice(connection));
    showPath(connection, shown);

    if (connection.saved.isEmpty() && shown.isEmpty()) {
        setPath(connection, folders.size() == 1 ? folders.first() : QString());
    }
}

// The wheel would change the path if the mouse happens to be on it
bool RLMMHomeTab::eventFilter(QObject* watched, QEvent* event) {
    const auto* widget = qobject_cast<const QWidget*>(watched);
    if (event->type() == QEvent::Wheel && widget && !widget->hasFocus()) {
        event->ignore();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void RLMMHomeTab::setWaiting(Connection& connection, bool isWaiting) {
    if (isWaiting) {
        connection.waitTimer.start();
    }
    else {
        connection.waitTimer.stop();
    }
    connection.findButton.setProperty(PROPERTY_WAITING, isWaiting);
    connection.findButton.setText(QString(isWaiting ? "Please start %1" : "Find %1").arg(connection.program));
    connection.findButton.setIcon(themeIcon(isWaiting ? Icons::WAITING : Icons::FIND));
    const QString running = QString("Finds the folder while %1 is running").arg(connection.program);
    connection.findButton.setToolTip(isWaiting ? "Click to stop waiting"
        : connection.installedFolders ? "Looks in the lists of Steam and the Epic Games Launcher. If it is not in there:\n" + running : running);
}

// Sets the path if the program is running
void RLMMHomeTab::findRunning(Connection& connection) {
    const std::optional<QString> path = runningProgramPath(connection.executable);
    if (!path) {
        return;
    }

    setWaiting(connection, false);
    if (!path->isEmpty()) {
        setPath(connection, *path);
        return;
    }
    const QString problem = QString("%1 is running, but Windows does not tell where it is. Please choose the folder with Browse.").arg(connection.program);
    qCWarning(toolkitLog).noquote() << problem;
    connection.problem.setText(problem);
    connection.problem.show();
}

void RLMMHomeTab::onFindClicked(Connection& connection) {
    if (connection.waitTimer.isActive()) {
        setWaiting(connection, false);
        return;
    }
    findInstalled(connection);
    if (connection.isFound) {
        return;
    }
    if (hasChoice(connection)) {
        connection.installations.showPopup();
        return;
    }
    if (connection.installations.count() == 1) {
        setPath(connection, connection.installations.itemText(0));
        return;
    }
    setWaiting(connection, true);
    findRunning(connection);    // Can be running already
}

void RLMMHomeTab::onBrowseClicked(Connection& connection) {
    const QString folder = QFileDialog::getExistingDirectory(this, QString("Choose the %1 folder").arg(connection.program), connection.edit.text());
    if (!folder.isEmpty()) {
        setPath(connection, folder);
    }
}
