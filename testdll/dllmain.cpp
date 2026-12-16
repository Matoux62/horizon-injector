#include <windows.h>

#include <filesystem>
#include <format>
#include <string>

namespace {

std::filesystem::path module_path(HMODULE module)
{
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(module, buffer, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        return {};
    }
    return buffer;
}

std::string to_utf8(const std::wstring& text)
{
    const int length = static_cast<int>(text.size());
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(), size, nullptr, nullptr);
    return result;
}

void write_log(HMODULE module)
{
    std::filesystem::path log_path = module_path(module);
    if (log_path.empty()) {
        return;
    }
    log_path.replace_extension(L".log");

    SYSTEMTIME now{};
    GetLocalTime(&now);

    const std::string line = to_utf8(std::format(
        L"{:04}-{:02}-{:02} {:02}:{:02}:{:02} loaded into {} (PID {})\r\n",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
        module_path(nullptr).filename().wstring(), GetCurrentProcessId()));

    const HANDLE file = CreateFileW(log_path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD written = 0;
    WriteFile(file, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
    CloseHandle(file);
}

}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        write_log(module);
    }
    return TRUE;
}