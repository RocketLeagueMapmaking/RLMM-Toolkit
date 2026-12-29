#include "RLMMPluginManagerTab.hpp"

#include <QEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "PluginManager.hpp"

namespace {

enum Column { PluginColumn, InstalledColumn, LatestColumn, StatusColumn, InstallColumn, UninstallColumn, ColumnCount };

// The app itself may be in Program Files, where it cannot write.
QString pluginDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/plugins";
}

}

RLMMPluginManagerTab::RLMMPluginManagerTab(PluginManager& pluginManager, QNetworkAccessManager& networkManager, QWidget* parent) :
    QWidget(parent),
    mPluginManager(pluginManager),
    mInstaller(networkManager, pluginDirectory()),
    mTable(0, ColumnCount, this),
    mRepoEdit(this),
    mAddButton("Add", this),
    mCheckButton("Check for updates", this)
{
    setUpTable();

    mCheckButton.setDefault(true);
    mRepoEdit.setPlaceholderText("Add a plugin: https://github.com/owner/name or the path of a DLL or zip file");

    auto* bottom = new QHBoxLayout();
    bottom->addWidget(&mRepoEdit);
    bottom->addWidget(&mAddButton);
    bottom->addWidget(&mCheckButton);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(&mTable);
    layout->addLayout(bottom);

    for (const Plugin& plugin : mInstaller.plugins()) {
        addRow(plugin.repo);
    }

    connect(&mAddButton, &QPushButton::clicked, this, &RLMMPluginManagerTab::onAddClicked);
    connect(&mRepoEdit, &QLineEdit::returnPressed, this, &RLMMPluginManagerTab::onAddClicked);
    connect(&mCheckButton, &QPushButton::clicked, this, &RLMMPluginManagerTab::checkAll);

    connect(&mInstaller, &PluginInstaller::installed, this, &RLMMPluginManagerTab::onInstalled);
    connect(&mInstaller, &PluginInstaller::checked, this, [this](const QString& repo) {
        mRows[indexOf(repo)].busy = false;
        updateRow(indexOf(repo));
        });
    connect(&mInstaller, &PluginInstaller::failed, this, [this](const QString& repo, const QString& reason) {
        mRows[indexOf(repo)].busy = false;
        updateRow(indexOf(repo), reason);
        });
    connect(&mInstaller, &PluginInstaller::progress, this, [this](const QString& repo, int percent) {
        updateRow(indexOf(repo), QString("Downloading... %1%").arg(percent));
        });
}

QString RLMMPluginManagerTab::name() const {
    return "Plugins";
}

void RLMMPluginManagerTab::loadInstalledPlugins() {
    for (int i = 0; i < mRows.size(); ++i) {
        if (mInstaller.plugin(mRows[i].repo).isInstalled()) {
            loadPlugin(mRows[i]);
            updateRow(i);
        }
    }
}

void RLMMPluginManagerTab::loadPlugin(Row& row) {
    const Plugin plugin = mInstaller.plugin(row.repo);
    const QString path = mInstaller.path(plugin);
    const bool local = PluginInstaller::isLocal(row.repo);
    const QString version = local ? QString("(built %1)").arg(plugin.version) : plugin.version;
    const QUrl readme = local ? QUrl() : QUrl("https://github.com/" + row.repo + "#readme");

    const QString error = mPluginManager.loadPlugins(path, version, readme);
    row.loadedFrom = error.isEmpty() ? path : QString();
    row.note = error.isEmpty() ? QString() : "Could not be loaded: " + error;
}

// GitHub limits the number of requests, so wait until someone looks.
void RLMMPluginManagerTab::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!mChecked) {
        mChecked = true;
        checkAll();
    }
}

// ---------- table ----------

// All columns have a fixed width, except that the first one gets the rest of the table.
void RLMMPluginManagerTab::setUpTable() {
    mTable.setHorizontalHeaderLabels({ "Plugin", "Installed", "Latest", "Status", "", "" });
    mTable.verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    mTable.verticalHeader()->hide();
    mTable.setEditTriggers(QAbstractItemView::NoEditTriggers);
    mTable.setSelectionBehavior(QAbstractItemView::SelectRows);
    mTable.setSelectionMode(QAbstractItemView::SingleSelection);
    mTable.setFocusPolicy(Qt::NoFocus);

    QHeaderView* header = mTable.horizontalHeader();
    header->setHighlightSections(false);    // Otherwise, the titles are bold while a row is selected
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSectionResizeMode(PluginColumn, QHeaderView::Stretch);

    // Longer texts wrap. The versions of local plugins are a date and a time, which go below each other.
    const QFontMetrics metrics = mTable.fontMetrics();
    const int versionWidth = metrics.horizontalAdvance("0000-00-00") + 16;
    header->resizeSection(InstalledColumn, versionWidth);
    header->resizeSection(LatestColumn, versionWidth);
    header->resizeSection(StatusColumn, metrics.horizontalAdvance("This repository has no release") + 16);

    const int buttonWidth = QPushButton("Uninstall").sizeHint().width();    // The longest of the texts
    header->resizeSection(InstallColumn, buttonWidth);
    header->resizeSection(UninstallColumn, buttonWidth);
}

// The link and the buttons are widgets on top of the table, which does not notice clicks on them.
bool RLMMPluginManagerTab::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        const auto* widget = static_cast<QWidget*>(watched);
        mTable.selectRow(mTable.indexAt(widget->geometry().center()).row());
    }
    return QWidget::eventFilter(watched, event);
}

int RLMMPluginManagerTab::indexOf(const QString& repo) const {
    for (int i = 0; i < mRows.size(); ++i) {
        if (mRows[i].repo.compare(repo, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}

void RLMMPluginManagerTab::addRow(const QString& repo) {
    const int index = int(mRows.size());
    mTable.insertRow(index);

    QString text = repo;
    QString url = "https://github.com/" + repo;
    if (PluginInstaller::isLocal(repo)) {
        const QFileInfo file(repo);
        text = file.fileName();
        url = QUrl::fromLocalFile(file.path()).toString(QUrl::FullyEncoded);
    }
    auto* link = new QLabel(QString("<a href=\"%1\">%2</a>").arg(url.toHtmlEscaped(), text.toHtmlEscaped()));
    link->setToolTip(QDir::toNativeSeparators(repo));
    link->setOpenExternalLinks(true);
    link->setContentsMargins(6, 0, 6, 0);
    mTable.setCellWidget(index, PluginColumn, link);
    for (int column : { InstalledColumn, LatestColumn, StatusColumn }) {
        mTable.setItem(index, column, new QTableWidgetItem());
    }

    Row row;
    row.repo = repo;
    row.install = new QPushButton("Install");
    row.uninstall = new QPushButton("Uninstall");
    mTable.setCellWidget(index, InstallColumn, row.install);
    mTable.setCellWidget(index, UninstallColumn, row.uninstall);
    for (QWidget* widget : std::initializer_list<QWidget*>{ link, row.install, row.uninstall }) {
        widget->installEventFilter(this);
    }
    connect(row.install, &QPushButton::clicked, this, [this, repo]() { onInstallClicked(repo); });
    connect(row.uninstall, &QPushButton::clicked, this, [this, repo]() { onUninstallClicked(repo); });

    mRows.append(row);
    updateRow(index);
}

void RLMMPluginManagerTab::updateRow(int index, const QString& message) {
    const Row& row = mRows[index];
    const Plugin plugin = mInstaller.plugin(row.repo);
    const QString latest = mInstaller.latestVersion(row.repo);
    const bool updateAvailable = mInstaller.isUpdateAvailable(row.repo);

    QString status;
    if (!message.isEmpty()) {
        status = message;
    }
    else if (!row.note.isEmpty()) {
        status = row.note;
    }
    else if (!plugin.isInstalled()) {
        status = "Not installed";
    }
    else if (latest.isEmpty()) {
        status = "Installed";
    }
    else {
        status = updateAvailable ? "Update available" : "Up to date";
    }

    mTable.item(index, InstalledColumn)->setText(plugin.isInstalled() ? plugin.version : "-");
    mTable.item(index, LatestColumn)->setText(latest.isEmpty() ? "-" : latest);
    mTable.item(index, StatusColumn)->setText(status);
    mTable.item(index, StatusColumn)->setToolTip(status);

    if (PluginInstaller::isLocal(row.repo)) {
        // Always enabled, so that there is no need to check for updates after every build
        row.install->setText(plugin.isInstalled() ? "Reload" : "Install");
        row.install->setEnabled(!row.busy);
    }
    else {
        row.install->setText(plugin.isInstalled() ? "Update" : "Install");
        row.install->setEnabled(!row.busy && !latest.isEmpty() && (!plugin.isInstalled() || updateAvailable));
    }

    const bool removable = !plugin.isInstalled() && !PluginInstaller::isDefault(row.repo);
    row.uninstall->setText(removable ? "Remove" : "Uninstall");
    row.uninstall->setEnabled(!row.busy && (plugin.isInstalled() || removable));
}

// ---------- actions ----------

void RLMMPluginManagerTab::checkAll() {
    for (int i = 0; i < mRows.size(); ++i) {
        check(i);
    }
}

void RLMMPluginManagerTab::check(int index) {
    if (mRows[index].busy) {
        return;
    }
    mRows[index].busy = true;
    updateRow(index, "Checking...");
    mInstaller.check(mRows[index].repo);
}

void RLMMPluginManagerTab::onAddClicked() {
    const QString repo = PluginInstaller::parseRepo(mRepoEdit.text());
    if (repo.isEmpty()) {
        QMessageBox::warning(this, "Add plugin",
            "Enter the address of a GitHub repository, such as https://github.com/owner/name, or the full path of a DLL or zip file.");
        return;
    }
    const bool local = PluginInstaller::isLocal(repo);
    if (local && !QFileInfo(repo).isFile()) {
        QMessageBox::warning(this, "Add plugin", "There is no file at " + QDir::toNativeSeparators(repo));
        return;
    }

    if (indexOf(repo) < 0) {
        const auto answer = QMessageBox::question(this, "Add plugin",
            QString("Plugins can do anything on your computer that you can. Do you trust the author of %1?").arg(local ? QFileInfo(repo).fileName() : repo));
        if (answer != QMessageBox::Yes) {
            return;
        }
        if (!mInstaller.add(repo)) {
            QMessageBox::warning(this, "Add plugin", "The list of plugins could not be saved, so this one will be gone after a restart.");
        }
        addRow(repo);
    }

    mRepoEdit.clear();
    if (local) {
        onInstallClicked(repo);
    }
    else {
        check(indexOf(repo));
    }
}

void RLMMPluginManagerTab::onInstallClicked(const QString& repo) {
    const int index = indexOf(repo);
    mRows[index].busy = true;
    updateRow(index, PluginInstaller::isLocal(repo) ? "Copying..." : "Downloading...");
    mInstaller.install(repo);
}

void RLMMPluginManagerTab::onInstalled(const QString& repo) {
    const int index = indexOf(repo);
    Row& row = mRows[index];
    row.busy = false;
    if (PluginInstaller::isLocal(repo) && !row.loadedFrom.isEmpty()) {
        mPluginManager.unloadPlugins(row.loadedFrom);
        row.loadedFrom.clear();
    }
    if (row.loadedFrom.isEmpty()) {
        loadPlugin(row);
    }
    else {
        row.note = "Restart the toolkit to use this version";
    }
    updateRow(index);
}

void RLMMPluginManagerTab::onUninstallClicked(const QString& repo) {
    const int index = indexOf(repo);
    Row& row = mRows[index];

    if (!mInstaller.plugin(repo).isInstalled()) {
        mInstaller.remove(repo);
        mRows.removeAt(index);
        mTable.removeRow(index);
        return;
    }

    if (!mInstaller.uninstall(repo)) {
        updateRow(index, "Could not be uninstalled, the list of plugins could not be saved");
        return;
    }
    if (!row.loadedFrom.isEmpty()) {
        mPluginManager.unloadPlugins(row.loadedFrom);
        row.loadedFrom.clear();
    }
    row.note.clear();
    updateRow(index);
}
