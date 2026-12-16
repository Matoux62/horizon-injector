#pragma once

#include <expected>
#include <filesystem>

#include <windows.h>

#include <horizon/error.hpp>

namespace horizon {

std::expected<void, Error> inject_dll(DWORD pid, const std::filesystem::path& dll_path);

}