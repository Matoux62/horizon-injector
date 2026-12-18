#include <horizon/injector.hpp>
#include <horizon/unique_handle.hpp>
#include <horizon/dll.hpp>

#include <string>

namespace horizon {

namespace {

constexpr DWORD load_timeout_ms = 10'000;

}

std::expected<void, Error> inject_dll(DWORD pid, const std::filesystem::path& dll_path)
{
    const auto resolved = resolve_dll_path(dll_path.native());
    if (!resolved) {
        return std::unexpected(resolved.error());
    }

    const UniqueHandle process(OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION
            | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid));
    if (!process) {
        return std::unexpected(last_error(Step::OpenProcess));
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
    return {};
}

}
