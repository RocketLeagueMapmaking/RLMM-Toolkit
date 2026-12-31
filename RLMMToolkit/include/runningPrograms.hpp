#pragma once

#include <optional>

#include <QString>

// The path of a running program, such as "RocketLeague.exe", or nothing if it is not running.
// The path is empty if Windows does not tell where the program is.
std::optional<QString> runningProgramPath(const QString& executable);
