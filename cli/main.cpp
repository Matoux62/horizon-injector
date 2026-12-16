#include <horizon/dll.hpp>
#include <horizon/process.hpp>
#include <horizon/version.hpp>
#include <horizon/injector.hpp>

#include <fcntl.h>
#include <io.h>

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <limits>
#include <optional>
#include <string_view>

namespace {

// Prints the version and the command-line help.
// Takes:   out - the stream to write to (std::wcout or std::wcerr).
// Returns: nothing.
void print_usage(std::wostream& out)
{
    out << L"Horizon " << horizon::version() << L" - DLL injector (LoadLibraryW)\n\n"
        << L"Usage:\n"
        << L"  horizon_cli <process.exe | --pid N> <path\\to\\file.dll>\n"
        << L"  horizon_cli --list\n"
        << L"  horizon_cli --help\n";
}

// Reports a command-line mistake on stderr, followed by the help.
// Takes:   message - the text describing the mistake.
// Returns: 1, the exit code for a failure.
int usage_error(std::wstring_view message)
{
    std::wcerr << L"error: " << message << L"\n\n";
    print_usage(std::wcerr);
    return 1;
}

// Converts text to a PID, accepting decimal digits only.
// Takes:   text - the argument typed by the user.
// Returns: the PID, or std::nullopt if the text is empty, not a number or too large.
std::optional<DWORD> parse_pid(std::wstring_view text)
{
    if (text.empty()) {
        return std::nullopt;
    }

    std::uint64_t value = 0;
    for (wchar_t c : text) {
        if (c < L'0' || c > L'9') {
            return std::nullopt;
        }
        value = value * 10 + (c - L'0');
        if (value > std::numeric_limits<DWORD>::max()) {
            return std::nullopt;
        }
    }
    return static_cast<DWORD>(value);
}

// Finds the only process with the given name; prints an error otherwise.
// Takes:   name - the executable name, case-insensitive (e.g. notepad.exe).
// Returns: its PID, or std::nullopt if none or several match, or if listing fails.
std::optional<DWORD> find_target(std::wstring_view name)
{
    const auto processes = horizon::list_processes();
    if (!processes) {
        std::wcerr << L"error: " << processes.error().format() << L"\n";
        return std::nullopt;
    }

    const auto pids = horizon::find_pids(*processes, name);
    if (pids.empty()) {
        std::wcerr << L"error: no process named " << name << L"\n";
        return std::nullopt;
    }
    if (pids.size() > 1) {
        std::wcerr << L"error: several processes named " << name << L":\n";
        for (DWORD pid : pids) {
            std::wcerr << L"  " << pid << L"\n";
        }
        std::wcerr << L"Run again with --pid N to choose one.\n";
        return std::nullopt;
    }
    return pids.front();
}

// Prints the PID and name of every running process (--list).
// Takes:   nothing.
// Returns: the exit code: 0 on success, 1 if listing fails.
int run_list()
{
    const auto processes = horizon::list_processes();
    if (!processes) {
        std::wcerr << L"error: " << processes.error().format() << L"\n";
        return 1;
    }
    for (const auto& process : *processes) {
        std::wcout << process.pid << L"\t" << process.name << L"\n";
    }
    return 0;
}

// Validates the DLL path, then injects the DLL into the target process.
// Takes:   pid - the target process; dll_argument - the DLL path typed by the user.
// Returns: the exit code: 0 if the DLL was loaded, 1 otherwise.
int run_inject(DWORD pid, std::wstring_view dll_argument)
{
    const auto dll = horizon::resolve_dll_path(dll_argument);
    if (!dll) {
        std::wcerr << L"error: " << dll.error().format() << L"\n";
        return 1;
    }
    const auto injected = horizon::inject_dll(pid, *dll);
    if (!injected) {
        std::wcerr << L"error: " << injected.error().format() << L"\n";
        return 1;
    }
    std::wcout << L"injected " << dll->wstring() << L" into PID " << pid << L"\n";
    return 0;
}

}

// Entry point: recognizes the command and calls the matching function.
// Takes:   argc - the number of arguments; argv - the arguments (argv[0] is the program).
// Returns: the exit code: 0 on success, 1 on failure.
int wmain(int argc, wchar_t* argv[])
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);

    if (argc < 2) {
        return usage_error(L"missing arguments");
    }

    const std::wstring_view first = argv[1];

    if (argc == 2 && first == L"--help") {
        print_usage(std::wcout);
        return 0;
    }
    if (argc == 2 && first == L"--list") {
        return run_list();
    }
    if (argc == 4 && first == L"--pid") {
        const auto pid = parse_pid(argv[2]);
        if (!pid) {
            return usage_error(L"invalid PID");
        }
        return run_inject(*pid, argv[3]);
    }
    if (argc == 3 && !first.starts_with(L"--")) {
        const auto pid = find_target(first);
        if (!pid) {
            return 1;
        }
        return run_inject(*pid, argv[2]);
    }

    return usage_error(L"invalid arguments");
}
