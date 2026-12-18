#pragma once

#include <expected>
#include <filesystem>

#include <windows.h>

#include <horizon/error.hpp>

namespace horizon {

std::expected<bool, Error> is_x64_dll(const std::filesystem::path& dll_path);

std::expected<bool, Error> is_x64_process(HANDLE process);

}
