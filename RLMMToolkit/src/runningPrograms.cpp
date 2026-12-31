#include "runningPrograms.hpp"

#include <windows.h>
#include <tlhelp32.h>

namespace {

// Asks for as little as Task Manager does. Anti-cheat software can object to programs that want to
// know more about a game, such as what is in its memory.
QString programPath(DWORD processId) {
    const HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!process) {
        return {};
    }
    wchar_t path[4096];
    DWORD length = 4096;
    const bool isRead = QueryFullProcessImageNameW(process, 0, path, &length);
    CloseHandle(process);
    return isRead ? QString::fromWCharArray(path, static_cast<int>(length)) : QString();
}

}

std::optional<QString> runningProgramPath(const QString& executable) {
    const HANDLE processes = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (processes == INVALID_HANDLE_VALUE) {
        return std::nullopt;
    }

    std::optional<QString> path;
    PROCESSENTRY32W process{};
    process.dwSize = sizeof(process);
    for (BOOL isValid = Process32FirstW(processes, &process); isValid; isValid = Process32NextW(processes, &process)) {
        if (executable.compare(QString::fromWCharArray(process.szExeFile), Qt::CaseInsensitive) == 0) {
            path = programPath(process.th32ProcessID);
            if (!path->isEmpty()) {
                break;
            }
        }
    }
    CloseHandle(processes);
    return path;
}
