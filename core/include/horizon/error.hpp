#pragma once

#include <string>
#include <string_view>

#include <windows.h>

namespace horizon{

enum class Step
{
    OpenProcess,
    CreateSnapshot,
    ProcessEnum,
    ModuleEnum,
};

std::wstring_view to_string(Step step) noexcept;

std::wstring_view to_string(Step step) noexcept;

class Error {
public:
    Error(Step step, DWORD code);

    Step step() const noexcept { return step_; }
    DWORD code() const noexcept { return code_; }
    const std::wstring& message() const noexcept { return message_; }

    std::wstring format() const;

private:
    Step step_;
    DWORD code_;
    std::wstring message_;
};

Error last_error(Step step);

}