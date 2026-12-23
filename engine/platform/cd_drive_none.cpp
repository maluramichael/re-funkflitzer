// Outside Windows: no reading of audio CDs from a drive. The import from an image (audio/cd_import.h) works everywhere.
#include "platform/cd_drive.h"

namespace funk {

CdDriveImport import_cd_drive(const std::string&, const audio::CdProgress&) {
    CdDriveImport result;
    result.error = "reading from a CD drive works on Windows only, choose the .cue of an image";
    return result;
}

}  // namespace funk
