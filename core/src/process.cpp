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

namespace {

bool iequals(std::wstring_view a, std::wstring_view b)
{
    return CompareStringOrdinal(
        a.data(), static_cast<int>(a.size()),
        b.data(), static_cast<int>(b.size()),
        TRUE) == CSTR_EQUAL;
}

}

std::vector<DWORD> find_pids(const std::vector<ProcessInfo>& processes, std::wstring_view name)
{
    std::vector<DWORD> pids;
    for (const auto& process : processes) {
        if (iequals(process.name, name)) {
            pids.push_back(process.pid);
        }
    }
    return pids;
}

}