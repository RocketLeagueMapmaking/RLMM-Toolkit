#pragma once

#include <QSettings>
#include <QString>

// The settings of the toolkit. Plugins can read them as well, by the same names.
inline QSettings toolkitSettings() {
    return QSettings("RLMM", "RLMMToolkit");
}

static const QString SETTING_LIGHT_THEME = "lightTheme";
static const QString SETTING_TAB_ORDER = "tabOrder";    // The IDs of plugins
static const QString SETTING_ROCKET_LEAGUE_PATH = "rocketLeaguePath";    // The folder that has TAGame in it
