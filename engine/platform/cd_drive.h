#pragma once
// The audio tracks of a CD in a drive (real or emulated) into the game folder, see audio/cd_import.h. Windows only,
// elsewhere an error.
#include <string>

#include "audio/cd_import.h"

namespace funk {

struct CdDriveImport : audio::CdImport {
    char drive = 0;  // the letter of the drive with the audio CD, 0: none, then error says so
};

// Takes the first CD drive that holds a disc with audio tracks.
CdDriveImport import_cd_drive(const std::string& game_dir, const audio::CdProgress& progress = nullptr);

}  // namespace funk
