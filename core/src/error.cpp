#include <horizon/error.hpp>

#include <format>

namespace horizon {

std::wstring_view to_string(Step step) noexcept
{
    switch (step) {
        case Step::OpenProcess:    return L"OpenProcess";
        case Step::CreateSnapshot: return L"CreateToolhelp32Snapshot";
        case Step::ProcessEnum:    return L"Process32";
        case Step::ModuleEnum:    return L"Module32";
        case Step::ResolveDllPath: return L"ResolveDllPath";
        case Step::AllocateMemory: return L"VirtualAllocEx";
        case Step::WriteMemory:    return L"WriteProcessMemory";
        case Step::FindLoadLibrary: return L"GetProcAddress";
        case Step::CreateThread:   return L"CreateRemoteThread";
        case Step::WaitThread:     return L"WaitForSingleObject";
        case Step::GetExitCode:    return L"GetExitCodeThread";
        case Step::LoadDll:        return L"LoadLibraryW";
        case Step::CheckModules:   return L"CheckModules";
        case Step::CheckArchitecture: return L"CheckArchitecture";
    }
    return L"Unknown";
}

namespace {

DWORD format_system_message(DWORD code, DWORD language, LPWSTR& buffer)
{
    return FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER
            | FORMAT_MESSAGE_FROM_SYSTEM
            | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, language,
        reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
}

std::wstring message_from_code(DWORD code)
{
    LPWSTR buffer = nullptr;
    DWORD length = format_system_message(code, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), buffer);
    if (length == 0) {
        length = format_system_message(code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), buffer);
    }

    if (length == 0 || buffer == nullptr) {
        if (buffer != nullptr) {
            LocalFree(buffer);
        }
        return L"(no message available)";
    }

    std::wstring message(buffer, length);
    LocalFree(buffer);

    while (!message.empty()
           && (message.back() == L'\r' || message.back() == L'\n')) {
        message.pop_back();
    }
    return message;
}

}

Error::Error(Step step, DWORD code)
{
    step_ =  step;
    code_ = code;
    message_ = message_from_code(code);
}

Error::Error(Step step, std::wstring message)
    : step_(step), code_(0), message_(std::move(message))
{
}

std::wstring Error::format() const
{
    if (code_ == 0) {
        return std::wstring(to_string(step_)) + L": " + message_;
    }
    return std::wstring(to_string(step_))
        + L" failed (error " + std::to_wstring(code_)
        + L"): " + message_;
}

Error last_error(Step step)
{
    return Error(step, GetLastError());
}

}