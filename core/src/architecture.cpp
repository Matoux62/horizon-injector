#include "architecture.hpp"

#include <fstream>

namespace horizon {

std::expected<bool, Error> is_x64_dll(const std::filesystem::path& dll_path)
{
    std::ifstream file(dll_path, std::ios::binary);
    if (!file) {
        return std::unexpected(Error(Step::CheckArchitecture, L"cannot open the DLL file"));
    }

    IMAGE_DOS_HEADER dos{};
    file.read(reinterpret_cast<char*>(&dos), sizeof(dos));
    if (!file || dos.e_magic != IMAGE_DOS_SIGNATURE) {
        return std::unexpected(Error(Step::CheckArchitecture, L"the file is not a valid DLL"));
    }

    DWORD signature = 0;
    IMAGE_FILE_HEADER header{};
    file.seekg(dos.e_lfanew);
    file.read(reinterpret_cast<char*>(&signature), sizeof(signature));
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!file || signature != IMAGE_NT_SIGNATURE) {
        return std::unexpected(Error(Step::CheckArchitecture, L"the file is not a valid DLL"));
    }

    return header.Machine == IMAGE_FILE_MACHINE_AMD64;
}

std::expected<bool, Error> is_x64_process(HANDLE process)
{
    USHORT process_machine = IMAGE_FILE_MACHINE_UNKNOWN;
    USHORT native_machine = IMAGE_FILE_MACHINE_UNKNOWN;
    if (!IsWow64Process2(process, &process_machine, &native_machine)) {
        return std::unexpected(last_error(Step::CheckArchitecture));
    }
    return process_machine == IMAGE_FILE_MACHINE_UNKNOWN
        && native_machine == IMAGE_FILE_MACHINE_AMD64;
}

}
