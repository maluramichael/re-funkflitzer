#include "platform/cd_drive.h"

#include <windows.h>

#include <winioctl.h>

namespace funk {

namespace {

// As in ntddcdrm.h, which the XP toolset (SDK 7.1A) does not ship.
constexpr DWORD kReadToc = CTL_CODE(FILE_DEVICE_CD_ROM, 0x0000, METHOD_BUFFERED, FILE_READ_ACCESS);
constexpr DWORD kRawRead = CTL_CODE(FILE_DEVICE_CD_ROM, 0x000F, METHOD_OUT_DIRECT, FILE_READ_ACCESS);
constexpr ULONG kModeCdda = 2;
constexpr UCHAR kDataTrack = 0x04;  // bit of Control
constexpr UCHAR kLeadOut = 0xAA;

struct TocTrack {
    UCHAR reserved;
    UCHAR control_adr;  // Control in the low four bits
    UCHAR number;
    UCHAR reserved1;
    UCHAR address[4];  // 0, minute, second, frame
};

struct Toc {
    UCHAR length[2];
    UCHAR first;
    UCHAR last;
    TocTrack tracks[100];
};

struct RawReadInfo {
    LARGE_INTEGER offset;  // sector * 2048, whatever the sector holds
    ULONG count;
    ULONG mode;
};

// 00:02:00 is sector 0
long sector_of(const TocTrack& t) {
    return (t.address[1] * 60L + t.address[2]) * 75 + t.address[3] - 150;
}

bool has_audio(const Toc& toc) {
    for (int i = 0; i <= toc.last - toc.first && i < 99; i++) {
        if (!(toc.tracks[i].control_adr & kDataTrack)) return true;
    }
    return false;
}

void copy_tracks(HANDLE cd, const Toc& toc, const std::string& game_dir, const audio::CdProgress& progress,
                 audio::CdImport& result) {
    // the entry after the last track is the lead out, so every track ends where the next entry starts
    // ponytail: the share counts from the first audio track to the lead out, a data track behind it would be in it
    for (int i = 0; i <= toc.last - toc.first && i < 99 && !result.total; i++) {
        if (!(toc.tracks[i].control_adr & kDataTrack))
            result.total =
                static_cast<std::uint32_t>(sector_of(toc.tracks[toc.last - toc.first + 1]) - sector_of(toc.tracks[i]));
    }
    for (int i = 0; i <= toc.last - toc.first && i < 99; i++) {
        const TocTrack& track = toc.tracks[i];
        const TocTrack& next = toc.tracks[i + 1];
        if ((track.control_adr & kDataTrack) || track.number == kLeadOut) continue;
        const long first = sector_of(track);
        long sectors = sector_of(next) - first;
        // a data track after audio starts a new session, 11400 sectors of lead out and lead in lie before it
        if (next.number != kLeadOut && (next.control_adr & kDataTrack)) sectors -= 11400;
        if (first < 0 || sectors <= 0) continue;
        const auto read = [cd, first](std::uint32_t at, std::uint32_t count, std::uint8_t* out) {
            RawReadInfo info = {};
            info.offset.QuadPart = (first + static_cast<LONGLONG>(at)) * 2048;
            info.count = count;
            info.mode = kModeCdda;
            const DWORD bytes = count * audio::kCdSectorBytes;
            for (int attempt = 0; attempt < 3; attempt++) {
                DWORD got = 0;
                if (DeviceIoControl(cd, kRawRead, &info, sizeof(info), out, bytes, &got, nullptr) && got == bytes)
                    return true;
            }
            return false;
        };
        if (!audio::write_cd_track(game_dir, track.number, static_cast<std::uint32_t>(sectors), read, progress, result))
            return;
    }
}

}  // namespace

CdDriveImport import_cd_drive(const std::string& game_dir, const audio::CdProgress& progress) {
    CdDriveImport result;
    const UINT old_mode = SetErrorMode(SEM_FAILCRITICALERRORS);  // no "insert a disk" box for an empty drive
    const DWORD drives = GetLogicalDrives();
    for (char letter = 'A'; letter <= 'Z' && !result.drive; letter++) {
        const wchar_t root[] = {static_cast<wchar_t>(letter), L':', L'\\', 0};
        if (!(drives & (1u << (letter - 'A'))) || GetDriveTypeW(root) != DRIVE_CDROM) continue;
        const wchar_t device[] = {L'\\', L'\\', L'.', L'\\', static_cast<wchar_t>(letter), L':', 0};
        HANDLE cd =
            CreateFileW(device, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (cd == INVALID_HANDLE_VALUE) continue;
        Toc toc = {};
        DWORD got = 0;
        if (DeviceIoControl(cd, kReadToc, nullptr, 0, &toc, sizeof(toc), &got, nullptr) && has_audio(toc)) {
            result.drive = letter;
            copy_tracks(cd, toc, game_dir, progress, result);
        }
        CloseHandle(cd);
    }
    SetErrorMode(old_mode);
    if (!result.drive) result.error = "no CD with audio tracks in a drive";
    return result;
}

}  // namespace funk
