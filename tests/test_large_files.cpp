// Game files larger than the address space of the 32-bit program, as sparse files that take no room on the disk.
// Windows only: the Win32 build is the one whose size_t has 32 bits.
#include <windows.h>
#include <winioctl.h>

#include <filesystem>

#include "data/resblock.h"
#include "re/test.h"

using re::test::check;

namespace {

bool make_sparse_file(const std::filesystem::path& path, long long size) {
    const HANDLE file =
        CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD returned = 0;
    LARGE_INTEGER end;
    end.QuadPart = size;
    const bool made = DeviceIoControl(file, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &returned, nullptr) &&
                      SetFilePointerEx(file, end, nullptr, FILE_BEGIN) && SetEndOfFile(file);
    CloseHandle(file);
    return made;
}

}  // namespace

// The size of a file of 4 GiB and more wraps in a 32-bit size_t: the buffer got the 16 bytes above 4 GiB and the read
// of the full size ran past its end.
RE_TEST(resblock_load_rejects_a_file_larger_than_memory) {
    namespace fs = std::filesystem;
    const fs::path folder = fs::temp_directory_path() / "funkflitzer_resblock_large";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const fs::path path = folder / "large.rbx";
    const bool made = make_sparse_file(path, (1LL << 32) + 16);
    check(made, "a sparse file of 4 GiB in the temp folder");
    if (made) {
        funk::ResBlock block;
        const bool loaded = block.load(path.string());
        check(!loaded && block.error().find("too large") != std::string::npos, "4 GiB + 16 bytes: " + block.error());
    }
    fs::remove_all(folder);
}
