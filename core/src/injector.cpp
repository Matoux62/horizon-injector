#include <horizon/injector.hpp>

#include "architecture.hpp"
#include "dll.hpp"
#include "module.hpp"
#include "unique_handle.hpp"

#include <string>
#include <system_error>

namespace horizon {

namespace {

constexpr DWORD load_timeout_ms = 10'000;

std::expected<bool, Error> is_loaded(DWORD pid, const std::filesystem::path& dll_path)
{
    const auto modules = list_modules(pid);
    if (!modules) {
        return std::unexpected(modules.error());
    }
    for (const auto& module : *modules) {
        std::error_code ec;
        if (std::filesystem::equivalent(module.path, dll_path, ec)) {
            return true;
        }
    }
    return false;
}

}

std::expected<void, Error> inject_dll(DWORD pid, const std::filesystem::path& dll_path)
{
    const auto resolved = resolve_dll_path(dll_path.native());
    if (!resolved) {
        return std::unexpected(resolved.error());
    }

    const auto x64_dll = is_x64_dll(*resolved);
    if (!x64_dll) {
        return std::unexpected(x64_dll.error());
    }
    if (!*x64_dll) {
        return std::unexpected(Error(Step::CheckArchitecture, L"the DLL is not 64-bit (x64)"));
    }

    const UniqueHandle process(OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION
            | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid));
    if (!process) {
        const Error error = last_error(Step::OpenProcess);
        if (error.code() == ERROR_ACCESS_DENIED) {
            return std::unexpected(Error(Step::OpenProcess,
                L"access denied, try running Horizon as administrator"));
        }
        if (error.code() == ERROR_INVALID_PARAMETER) {
            return std::unexpected(Error(Step::OpenProcess,
                L"no process with this PID, it may have been closed"));
        }
        return std::unexpected(error);
    }

    const auto x64_process = is_x64_process(process.get());
    if (!x64_process) {
        return std::unexpected(x64_process.error());
    }
    if (!*x64_process) {
        return std::unexpected(Error(Step::CheckArchitecture,
            L"the target process is not 64-bit (x64)"));
    }

    const auto already_loaded = is_loaded(pid, *resolved);
    if (!already_loaded) {
        return std::unexpected(already_loaded.error());
    }
    if (*already_loaded) {
        return std::unexpected(Error(Step::CheckModules,
            L"the DLL is already loaded in the target process"));
    }

    const HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    const FARPROC load_library = kernel32 ? GetProcAddress(kernel32, "LoadLibraryW") : nullptr;
    if (load_library == nullptr) {
        return std::unexpected(last_error(Step::FindLoadLibrary));
    }

    const std::wstring& path = resolved->native();
    const SIZE_T size = (path.size() + 1) * sizeof(wchar_t);

    void* remote_path = VirtualAllocEx(
        process.get(), nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (remote_path == nullptr) {
        return std::unexpected(last_error(Step::AllocateMemory));
    }

    if (!WriteProcessMemory(process.get(), remote_path, path.c_str(), size, nullptr)) {
        const Error error = last_error(Step::WriteMemory);
        VirtualFreeEx(process.get(), remote_path, 0, MEM_RELEASE);
        return std::unexpected(error);
    }

    const UniqueHandle thread(CreateRemoteThread(
        process.get(), nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(load_library),
        remote_path, 0, nullptr));
    if (!thread) {
        const Error error = last_error(Step::CreateThread);
        VirtualFreeEx(process.get(), remote_path, 0, MEM_RELEASE);
        return std::unexpected(error);
    }

    const DWORD wait = WaitForSingleObject(thread.get(), load_timeout_ms);
    if (wait == WAIT_TIMEOUT) {
        return std::unexpected(Error(Step::WaitThread, L"timed out, the DLL may still be loading"));
    }
    if (wait != WAIT_OBJECT_0) {
        return std::unexpected(last_error(Step::WaitThread));
    }
    VirtualFreeEx(process.get(), remote_path, 0, MEM_RELEASE);

    DWORD exit_code = 0;
    if (!GetExitCodeThread(thread.get(), &exit_code)) {
        return std::unexpected(last_error(Step::GetExitCode));
    }
    if (exit_code == 0) {
        return std::unexpected(Error(Step::LoadDll, L"the target process could not load the DLL"));
    }

    const auto confirmed = is_loaded(pid, *resolved);
    if (!confirmed) {
        return std::unexpected(confirmed.error());
    }
    if (!*confirmed) {
        return std::unexpected(Error(Step::CheckModules,
            L"the DLL is not in the target process after injection"));
    }
    return {};
}

}
