#include <horizon/version.hpp>

#include <fcntl.h>
#include <io.h>
#include <cstdio>
#include <iostream>

namespace {

void print_usage()
{
    std::wcout
        << L"Horizon " << horizon::version() << L" - DLL injector (LoadLibraryW)\n\n"
        << L"Usage:\n"
        << L"  horizon_cli <process.exe | --pid N> <path\\to\\file.dll>\n"
        << L"  horizon_cli --list\n"
        << L"  horizon_cli --help\n";
}

}

int wmain(int, wchar_t*[])
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);

    print_usage();
    return 0;
}