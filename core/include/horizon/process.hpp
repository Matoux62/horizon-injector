#pragma once

#include <expected>
#include <string>
#include <vector>

#include <windows.h>

#include <horizon/error.hpp>

namespace horizon {

struct ProcessInfo {
    DWORD pid = 0;
    std::wstring name;
};

std::expected<std::vector<ProcessInfo>, Error> list_processes();

std::vector<DWORD> find_pids(const std::vector<ProcessInfo>& processes, std::wstring_view name);

struct ModuleInfo {
    std::wstring name;
    void* base = nullptr;
};

std::expected<std::vector<ModuleInfo>, Error> list_modules(DWORD pid);

}