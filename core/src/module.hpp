#pragma once

#include <expected>
#include <string>
#include <vector>

#include <windows.h>

#include <horizon/error.hpp>

namespace horizon {

struct ModuleInfo {
    std::wstring name;
    void* base = nullptr;
};

std::expected<std::vector<ModuleInfo>, Error> list_modules(DWORD pid);

}
