#include "module.hpp"
#include "unique_handle.hpp"

#include <tlhelp32.h>

namespace horizon {

std::expected<std::vector<ModuleInfo>, Error> list_modules(DWORD pid)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return std::unexpected(last_error(Step::CreateSnapshot));
    }
    UniqueHandle snap(snapshot);

    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (!Module32FirstW(snap.get(), &entry)) {
        return std::unexpected(last_error(Step::ModuleEnum));
    }

    std::vector<ModuleInfo> modules;
    do {
        modules.push_back(ModuleInfo{entry.szModule, entry.modBaseAddr});
    } while (Module32NextW(snap.get(), &entry));

    return modules;
}

}
