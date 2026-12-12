#include <horizon/process.hpp>
#include <horizon/version.hpp>

#include <fcntl.h>
#include <io.h>
#include <cstdio>
#include <iostream>
#include <string_view>

namespace {

void print_usage()
{
    std::wcout
        << L"Horizon " << horizon::version() << L" - DLL injector (LoadLibraryW)\n\n"
        << L"Usage:\n"
        << L"  horizon_cli <process.exe | --pid N> <path\\to\\file.dll>\n"
        << L"  horizon_cli --list\n"
        << L"  horizon_cli --help\n"
        << L"  horizon_cli --find <process.exe>\n";
}

}

int wmain(int argc, wchar_t* argv[])
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);

    if (argc == 2 && std::wstring_view(argv[1]) == L"--list") {
        auto result = horizon::list_processes();
        if (!result) {
            std::wcerr << result.error().format() << L"\n";
            return 1;
        }
        for (const auto& process : *result) {
            std::wcout << process.pid << L"\t" << process.name << L"\n";
        }
        return 0;
    }
    if (argc == 3 && std::wstring_view(argv[1]) == L"--find") {
        auto result = horizon::list_processes();
        if (!result) {
            std::wcerr << result.error().format() << L"\n";
            return 1;
        }
        auto pids = horizon::find_pids(*result, argv[2]);
        if (pids.empty()) {
            std::wcout << L"no process named " << argv[2] << L"\n";
            return 1;
        }
        for (DWORD pid : pids) {
            std::wcout << pid << L"\n";
        }
        return 0;
    }
    if (argc == 3 && std::wstring_view(argv[1]) == L"--modules") {
        DWORD pid = static_cast<DWORD>(_wtoi(argv[2]));
        auto result = horizon::list_modules(pid);
        if (!result) {
            std::wcerr << result.error().format() << L"\n";
            return 1;
        }
        for (const auto& module : *result) {
            std::wcout << module.base << L"\t" << module.name << L"\n";
        }
        return 0;
    }

    print_usage();
}