#include <horizon/dll.hpp>

#include <cwctype>
#include <string>
#include <system_error>

namespace horizon {

std::expected<std::filesystem::path, Error> resolve_dll_path(std::wstring_view input)
{
    std::filesystem::path path{std::wstring(input)};

    std::error_code ec;
    std::filesystem::path absolute = std::filesystem::absolute(path, ec);
    if (ec) {
        return std::unexpected(Error(Step::ResolveDllPath,
            L"cannot resolve path: " + std::wstring(input)));
    }

    if (!std::filesystem::is_regular_file(absolute, ec)) {
        return std::unexpected(Error(Step::ResolveDllPath,
            L"file not found: " + absolute.wstring()));
    }

    std::wstring ext = absolute.extension().wstring();
    for (wchar_t& c : ext) {
        c = static_cast<wchar_t>(std::towlower(c));
    }
    if (ext != L".dll") {
        return std::unexpected(Error(Step::ResolveDllPath,
            L"not a .dll file: " + absolute.wstring()));
    }

    return absolute;
}

}
