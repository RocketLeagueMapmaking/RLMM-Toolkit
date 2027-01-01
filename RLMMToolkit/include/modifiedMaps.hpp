#pragma once

#include <QString>
#include <QStringList>

// The names of those maps of Rocket League that UtopiaOverwrite.bat and similar tools replace with custom ones, and that are
// replaced right now. UDK Installer has the same check.
QStringList modifiedMaps(const QString& rocketLeagueFolder);
