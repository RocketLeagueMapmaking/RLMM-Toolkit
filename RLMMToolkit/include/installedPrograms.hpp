#pragma once

#include <QString>
#include <QStringList>

// Where Steam and the Epic Games Launcher have installed Rocket League, according to their own lists. There can be several, such
// as one of each. The folders do not have to exist anymore. Only reads files and settings on this computer, and does not use
// anything in them about other games.
QStringList installedRocketLeagueFolders();
