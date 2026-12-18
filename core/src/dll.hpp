#pragma once

#include <expected>
#include <filesystem>
#include <string_view>

#include <horizon/error.hpp>

namespace horizon {

std::expected<std::filesystem::path, Error> resolve_dll_path(std::wstring_view input);

}
