#pragma once

#include <QColor>
#include <QIcon>
#include <QString>
#include <QWidget>

#include <oclero/qlementine/icons/Icons16.hpp>

using oclero::qlementine::icons::Icons16;

// The color of images/logo_rlmm_blender.svg
inline const QColor LOGO_GREEN("#2FBF24");

// Of icons that show a state. Visible on both themes, and the same as in UDK Installer
inline const QColor STATE_GREEN("#4CAF50");
inline const QColor STATE_YELLOW("#F9A825");
inline const QColor STATE_RED("#E53935");

// Which icon is used for what. Browse them at https://oclero.github.io/qlementine-icons (the 16 px ones)
namespace Icons {

inline constexpr Icons16 PLUGINS = Icons16::File_Plugin;

inline constexpr Icons16 LOG = Icons16::File_FileText;
inline constexpr Icons16 REOPEN = Icons16::Action_Refresh;
inline constexpr Icons16 EXIT = Icons16::Action_LogOut;
inline constexpr Icons16 GITHUB = Icons16::Brand_GithubFill;
inline constexpr Icons16 README = Icons16::Misc_BookOpen;

inline constexpr Icons16 DISCORD = Icons16::Brand_DiscordFill;
inline constexpr Icons16 WEBSITE = Icons16::Misc_Globe;
inline constexpr Icons16 FOUND = Icons16::Shape_CheckTick;
inline constexpr Icons16 FOUND_WARNING = Icons16::Misc_Warning;
inline constexpr Icons16 NOT_FOUND = Icons16::Action_Close;
inline constexpr Icons16 BROWSE = Icons16::File_FolderOpen;
inline constexpr Icons16 FIND = Icons16::Navigation_Search;
inline constexpr Icons16 WAITING = Icons16::Misc_Hourglass;

inline constexpr Icons16 ADD = Icons16::Action_Plus;
inline constexpr Icons16 CHECK_FOR_UPDATES = Icons16::Action_Update;
inline constexpr Icons16 INSTALL = Icons16::Action_Download;
inline constexpr Icons16 RELOAD = Icons16::Action_Refresh;
inline constexpr Icons16 UNINSTALL = Icons16::Action_Trash;
inline constexpr Icons16 REMOVE = Icons16::Action_Close;

inline constexpr Icons16 STATUS_BUSY = Icons16::Misc_Clock;
inline constexpr Icons16 STATUS_UP_TO_DATE = Icons16::Shape_CheckTick;
inline constexpr Icons16 STATUS_UPDATE = Icons16::Action_Download;
inline constexpr Icons16 STATUS_RESTART = Icons16::Action_Refresh;
inline constexpr Icons16 STATUS_PROBLEM = Icons16::Misc_Warning;
inline constexpr Icons16 STATUS_NOT_RUNNING = Icons16::Action_Close;

}

// The icons are black, but RLMMStyle gives them the color of the text next to them. It does so for
// all icons that are masks, on buttons, tabs, menus and lists. Plugins can use them as well, by path:
//
//   QIcon icon(":/qlementine/icons/16/action/trash.svg");
//   icon.setIsMask(true);
QIcon themeIcon(Icons16 id);

// By the name in the browser, such as "action/trash". For plugins, which name theirs in the manifest.
QIcon themeIcon(const QString& name);

// The icon in one color, or unchanged if it is not a mask
QIcon tintedIcon(const QIcon& icon, const QColor& color);

// An icon on its own, in the color of the text or another one
class IconLabel : public QWidget {
public:
    explicit IconLabel(Icons16 id, QWidget* parent = nullptr);

    void setIcon(Icons16 id, const QColor& color = {});

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QIcon mIcon;
    QColor mColor;    // Invalid for that of the text
};
