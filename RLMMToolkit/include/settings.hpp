#pragma once

#include <QSettings>
#include <QString>

// The settings of the toolkit. Plugins can read them as well, by the same names.
inline QSettings toolkitSettings() {
    return QSettings("RLMM", "RLMMToolkit");
}

static const QString SETTING_LIGHT_THEME = "lightTheme";
static const QString SETTING_TAB_ORDER = "tabOrder";    // The IDs of plugins

// Folders that the user sets on the Home tab. Plugins use them as well instead of asking for their own,
// and can change them. They have / between folders, and are empty or missing if they are not set.
static const QString SETTING_ROCKET_LEAGUE_PATH = "rocketLeaguePath";    // Has TAGame in it
static const QString SETTING_UDK_PATH = "udkPath";                       // Has UDKGame in it
static const QString SETTING_BLENDER_PATH = "blenderPath";               // Has blender.exe in it
