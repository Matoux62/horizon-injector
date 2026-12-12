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

}