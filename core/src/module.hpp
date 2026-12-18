#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <vector>

#include <windows.h>

#include <horizon/error.hpp>

namespace horizon {

struct ModuleInfo {
    std::wstring name;
    std::filesystem::path path;
    void* base = nullptr;
};

std::expected<std::vector<ModuleInfo>, Error> list_modules(DWORD pid);

}
