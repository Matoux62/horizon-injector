#include <horizon/process.hpp>
#include <horizon/unique_handle.hpp>

#include <tlhelp32.h>

namespace horizon {

std::expected<std::vector<ProcessInfo>, Error> list_processes()
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return std::unexpected(last_error(Step::CreateSnapshot));
    }
    UniqueHandle snap(snapshot);

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (!Process32FirstW(snap.get(), &entry)) {
        return std::unexpected(last_error(Step::ProcessEnum));
    }

    std::vector<ProcessInfo> processes;
    do {
        processes.push_back(ProcessInfo{entry.th32ProcessID, entry.szExeFile});
    } while (Process32NextW(snap.get(), &entry));

    return processes;
}

}