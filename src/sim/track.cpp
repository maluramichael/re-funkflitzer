// the loaded track and the copy of its file on the hard disk
#include "chaos/common.h"
#include "menus/settings.h"
#include "chaos/graph/bitmap.h"
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/io/file.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resblock.h"
#include "chaos/io/resource.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "sim/dirty.h"
#include "sim/messages.h"
#include "sim/particles.h"
#include "sim/script.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/sounds.h"
#include "sim/view.h"
#include "sim/vmodel.h" // font.h and race.h after it: the order decides two commutative operands in OnLoading
#include "chaos/graph/font.h"
// only a part of the class is used here, all of sim/players.h would swap two operands in OnLoading
struct Players {
    const char* GetName(); // 0x428790

    char m_unk0x00[0x117c];
    int m_current; // 0x117c
    int m_inHeats; // 0x1180
};
struct Profile {
    char m_unk0x00[0x68];
    Players m_cup; // 0x68
};
extern Profile g_profile; // 0x10d91b0
#include "sim/race.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "shell/app.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\sim\\track.cpp"

// globals with constructors are defined in stubs.cpp
extern IniFile g_gameIni;
extern FrameClock g_raceClock;
extern Font g_font;
extern Race g_race;

extern const char* g_dataPaths[];    // 0x468dc4, directories with the data, 0 ends the list
extern char g_gamePath[];            // 0x46fe0c, directory of the game
extern HCURSOR g_waitCursor;         // 0x46ff38
extern int g_pressedKey;             // 0x10dbf74
extern int g_mouseButtons[3];        // 0x10dbf50
extern int g_unk0x010dbf64;          // 0x10dbf64
extern unsigned char g_scaleLine[];    // 0x10f0288, also used for texts
extern unsigned short g_backdrop[];  // 0x894528, the depth of the backdrop
extern unsigned char g_unpackStorage[0x10000]; // 0x10e0288, also used for the copy

void ReleaseResource(void* p_data); // 0x414eb0

// copies the resource file of a track to Data\swap.rbx while the race loads, name invented
struct TrackCopy {
    unsigned char m_isCopy;   // 0x00, the swap file is in use
    char m_sourcePath[0x104]; // 0x01
    char m_targetPath[0x104]; // 0x105
    char m_loaded[0x0c];      // 0x209, name of the track in the swap file
    File m_source; // 0x218
    File m_target; // 0x234
    int m_size;    // 0x250
    int m_copied;  // 0x254
};

// GLOBAL: RCRACERS 0x010d48a0
Track g_track;

// GLOBAL: RCRACERS 0x010d5050
ResBlock g_trackResources;

// GLOBAL: RCRACERS 0x010d4df8
TrackCopy g_trackCopy;

// the picture behind the race
// GLOBAL: RCRACERS 0x004753d0
unsigned char g_backdropPixels[2400 * 1800];

// frame the current loading screen began
// GLOBAL: RCRACERS 0x010d4898
unsigned int g_loadingStart;

// the loading bar
// GLOBAL: RCRACERS 0x010d5080
BitmapSet* g_loadingBitmaps;

// GLOBAL: RCRACERS 0x00462940
extern const char g_insertCdText[] =
    "Vergewissern Sie sich, dass die Funk-Flitzer-CD eingelegt ist, und versuchen Sie es erneut.";

// GLOBAL: RCRACERS 0x0046299c
extern const char g_errorTitle[] = "Fehler";

// GLOBAL: RCRACERS 0x004629a4
extern const char g_cdMissingText[] = "CD-ROM-Daten f\xfcr den %s-Kurs nicht gefunden.";

// GLOBAL: RCRACERS 0x004629d4
extern const char g_cdOpenText[] = "Kann CD-Daten f\xfcr den %s-Kurs nicht \xf6" "ffnen.";

// GLOBAL: RCRACERS 0x00462a00
extern const char g_cdReadText[] = "Kann CD-Daten f\xfcr den %s-Kurs nicht lesen.";

// GLOBAL: RCRACERS 0x00462a2c
extern const char g_diskFullText[] = "Zu wenig Festplattenspeicher f\xfcr den %s-Kurs.";

// GLOBAL: RCRACERS 0x00462a5c
extern const char g_cdInvalidText[] = "Ung\xfcltige CD-Daten f\xfcr den %s-Kurs.";

// sounds played by name of the track, at the title and by number of laps or minutes
// GLOBAL: RCRACERS 0x00462e90
extern const int g_trackNameSounds[9] = {0, 0xbed, 0xbec, 0xbee, 0xbeb, 0xbf0, 0xbef, 0xbf2, 0xbf1};

// GLOBAL: RCRACERS 0x00462eb4
extern const int g_titleSounds[4] = {0xc98, 0xc99, 0xc9a, 0xc9b};

// GLOBAL: RCRACERS 0x00462ec4
extern const int g_lapSounds[7] = {0xc9c, 0xc9d, 0xc9e, 0xc9f, 0xca0, 0xca1, 0xca2};

// GLOBAL: RCRACERS 0x00462ee0
extern const int g_minuteSounds[4] = {0xca3, 0, 0xca4, 0xca5};

// SYNTHETIC: RCRACERS 0x0041b4a0
// $E5

// SYNTHETIC: RCRACERS 0x0041b4b0
// $E2

// SYNTHETIC: RCRACERS 0x0041b4c0
// $E4

// SYNTHETIC: RCRACERS 0x0041b4d0
// $E3

// SYNTHETIC: RCRACERS 0x0041b4e0
// $E10

// SYNTHETIC: RCRACERS 0x0041b4f0
// $E7

// SYNTHETIC: RCRACERS 0x0041b500
// $E9

// SYNTHETIC: RCRACERS 0x0041b510
// $E8

// SYNTHETIC: RCRACERS 0x0041b520
// $E15

// SYNTHETIC: RCRACERS 0x0041b530
// $E12

// SYNTHETIC: RCRACERS 0x0041b540
// $E14

// SYNTHETIC: RCRACERS 0x0041b550
// $E13

// SYNTHETIC: RCRACERS 0x0041b560
// TrackCopy::~TrackCopy

// SYNTHETIC: RCRACERS 0x0041b5c0
// TrackCopy::TrackCopy

// FUNCTION: RCRACERS 0x0041b610
Track::Track()
{
    m_model = 0;
    m_grid = 0;
    m_state = 0;
}

// FUNCTION: RCRACERS 0x0041b630
Track::~Track()
{
    Close();
}

// FUNCTION: RCRACERS 0x0041b640
void Track::SetValue(int p_id, int p_value)
{
    if (p_id >= 800 && p_id <= 803) {
        int index = p_id - 800;

        if (index >= 0 && index < 4 && p_value > 0 && p_value <= g_trackParts.m_count) {
            Vehicle* vehicle = g_vehicles.m_vehicles;
            View* view = g_views.m_views;

            for (unsigned int i = 0; i < g_views.m_count; i++, view++, vehicle++) {
                if (view->m_number == index) {
                    const Vector3& position = g_trackParts.m_parts[p_value].m_position;
                    Vector3 offset;
                    offset.x = position.x;
                    offset.y = position.y;
                    offset.z = position.z;
                    offset.x -= vehicle->m_position.x;
                    offset.y -= vehicle->m_position.y;
                    offset.z -= vehicle->m_position.z;
                    vehicle->Unk0x004231a0(offset);
                    break;
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0041b710
void Track::Close()
{
    StopAllSounds();
    g_trackResources.Close();
    g_script.Release();
    g_vehicles.Release();
    g_particles.~Particles();
    ReleaseResource(m_model);
    ReleaseResource(m_grid);
    m_model = 0;
    m_grid = 0;
}

// FUNCTION: RCRACERS 0x0041b770
int FindTracks(TrackCallback p_callback, void* p_param)
{
    int count = 0;

    for (int i = 0; g_dataPaths[i]; i++) {
        char pattern[260];
        sprintf(pattern, "%s%s", g_dataPaths[i], "*.cs");

        WIN32_FIND_DATAA find;
        HANDLE handle = FindFirstFileA(pattern, &find);

        if (handle != INVALID_HANDLE_VALUE) {
            do {
                if (strcmp(find.cFileName, ".") && strcmp(find.cFileName, "..")) {
                    char name[256];
                    _splitpath(find.cFileName, 0, 0, name, 0);

                    ScriptInfo info;

                    if (ReadScriptInfo(name, &info)) {
                        count++;
                        p_callback(count, &info, p_param);
                    }
                }
            } while (FindNextFileA(handle, &find));

            FindClose(handle);
        }
    }

    return count;
}

// FUNCTION: RCRACERS 0x0041b8d0
void* Track::LoadFile(int p_number, const char* p_name, int p_flags)
{
    char path[20];

    if (p_number > 0) {
        sprintf(path, "file%04d.%s", p_number, p_name);
    } else {
        sprintf(path, "%s", p_name);
    }

    return g_trackResources.Find(path, p_flags);
}

// FUNCTION: RCRACERS 0x0041b930
void LoadBackdrop()
{
    BitmapSet* bitmaps = (BitmapSet*) g_track.LoadFile(-1, "track.bmx", 1);

    if (bitmaps) {
        Bitmap* bitmap = bitmaps->GetFrame(0);
        bitmap->CopyTo(g_backdropPixels);
        g_resources.Release(bitmaps);
    } else {
        memset(g_backdropPixels, 0, sizeof(g_backdropPixels));
    }
}

// FUNCTION: RCRACERS 0x0041b980
void Track::SetInfo(const ScriptInfo* p_info)
{
    memcpy(m_info.m_name, p_info->m_name, sizeof(m_info.m_name));
    memcpy(m_info.m_title, p_info->m_title, sizeof(m_info.m_title));
    memcpy(m_info.m_description, p_info->m_description, sizeof(m_info.m_description));
    m_info.m_unk0xf4 = p_info->m_unk0xf4;
}

// FUNCTION: RCRACERS 0x0041b9d0
void Track::Open()
{
    Close();
    SetCursor(g_waitCursor);
    m_state = 4;
}

// FUNCTION: RCRACERS 0x0041b9f0
void Track::Reload()
{
    if (m_state == 0 || m_state == 8) {
        if (!g_trackResources.Load(g_trackCopy.m_targetPath)) {
            Assert(SOURCE_FILE, 284, g_trackCopy.m_targetPath, 1);
        }

        m_model = (ModelData*) LoadFile(-1, "track.mod", 1);
        m_grid = (Grid*) LoadFile(-1, "track.grd", 1);
        m_camera.SetModel((const char*) m_model + 8);
        g_route.Load();

        for (int i = 0; i < 4; i++) {
            g_carTypes[i].Init();
        }

        g_particles.Init(g_gameIni.GetInt("Physics", "ParticleCount", 128));
        g_script.Load();
        g_loadingBitmaps = 0;
        m_state = 1;
    }
}

// FUNCTION: RCRACERS 0x0041bae0
void Track::LoadPalette()
{
    char name[20];
    sprintf(name, "load%d.plx", GetTrackNumber(m_info.m_name));
    g_resources.Load(name, 1, m_palette, sizeof(m_palette));
}

// FUNCTION: RCRACERS 0x0041bb30
tagPALETTEENTRY* Track::GetPalette()
{
    return (tagPALETTEENTRY*) m_palette;
}

inline int ClampPercent(int p_value)
{
    if (p_value >= 100) {
        return 100;
    }

    if (p_value <= 0) {
        return 0;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0041bb40
void Track::ApplyPalette()
{
    LoadPalette();

    int offset = g_gameIni.GetInt("GammaOffset", m_info.m_name, 0);
    int gamma = ClampPercent(g_prefs.m_gamma + offset * 10);

    if (gamma != 50) {
        ApplyGamma((PALETTEENTRY*) m_palette, 10, gamma * 0.02, 245);
    }

    FindFixedColors((PALETTEENTRY*) m_palette);

    if (!g_prefs.m_resolution) {
        SetDisplayPalette((PALETTEENTRY*) m_palette, 10, 236);
    }
}

// FUNCTION: RCRACERS 0x0041bbe0
bool Track::OnFrame(const Message& p_message)
{
    switch (m_state) {
    case 6:
        m_state = OpenTrackCopy() ? 7 : 9;
        break;
    case 7:
        if (CopyTrackChunk()) {
            if (g_trackCopy.m_copied == g_trackCopy.m_size) {
                m_state = 8;
            }
        } else {
            m_state = 9;
        }
        break;
    case 9:
        memset(g_trackCopy.m_loaded, 0, sizeof(g_trackCopy.m_loaded));
        g_race.Finish(0);
        break;
    }

    return m_state != 0;
}

// copies the data of the track from the CD if need be; message is the text of the failure or 0
inline void StartTrackCopy(const char* p_path, const char*& p_message)
{
    if (!stricmp(p_path, "Data\\")) {
        sprintf(g_trackCopy.m_targetPath, "%sData\\%s.rbx", g_gamePath, g_track.m_info.m_name);
        g_trackCopy.m_size = 1;
        g_trackCopy.m_copied = 1;
        g_trackCopy.m_isCopy = 0;
        p_message = 0;
        return;
    }

    if (!stricmp(g_trackCopy.m_loaded, g_track.m_info.m_name)) {
        g_trackCopy.m_size = 1;
        g_trackCopy.m_copied = 1;
        g_trackCopy.m_isCopy = 1;
        p_message = 0;
        return;
    }

    if (g_trackCopy.m_isCopy) {
        RemoveFile(g_trackCopy.m_targetPath);
    }

    sprintf(g_trackCopy.m_sourcePath, "%s%s.rbx", p_path, g_track.m_info.m_name);
    sprintf(g_trackCopy.m_targetPath, "%sData\\swap.rbx", g_gamePath);

    char sourceDrive[_MAX_DRIVE];
    char targetDrive[_MAX_DRIVE];
    _splitpath(g_trackCopy.m_sourcePath, sourceDrive, 0, 0, 0);
    _splitpath(g_trackCopy.m_targetPath, targetDrive, 0, 0, 0);

    if (stricmp(sourceDrive, targetDrive) && sourceDrive[0]) {
        if (g_trackCopy.m_source.Open(g_trackCopy.m_sourcePath, 0)) {
            g_trackCopy.m_size = g_trackCopy.m_source.GetSize();
            g_trackCopy.m_copied = 0;
            g_trackCopy.m_isCopy = 1;
            p_message = g_diskFullText;

            if (DiskFreeSpace(targetDrive[0]) > g_trackCopy.m_size &&
                g_trackCopy.m_target.Open(g_trackCopy.m_targetPath, 7)) {
                p_message = 0;
                return;
            }

            char tempPath[260];

            if (GetTempPathA(sizeof(tempPath), tempPath) &&
                GetTempFileNameA(tempPath, "mg_", 0, g_trackCopy.m_targetPath)) {
                _splitpath(g_trackCopy.m_targetPath, targetDrive, 0, 0, 0);

                if (DiskFreeSpace(targetDrive[0]) > g_trackCopy.m_size &&
                    g_trackCopy.m_target.Open(g_trackCopy.m_targetPath, 7)) {
                    p_message = 0;
                    return;
                }
            }
        } else {
            p_message = g_cdOpenText;
        }
    } else {
        strcpy(g_trackCopy.m_targetPath, g_trackCopy.m_sourcePath);
        g_trackCopy.m_size = 1;
        g_trackCopy.m_copied = 1;
        g_trackCopy.m_isCopy = 0;
        p_message = 0;
    }
}

// FUNCTION: RCRACERS 0x0041bca0
bool OpenTrackCopy()
{
    bool hint = 0;
    const char* message;

    sprintf(g_trackCopy.m_sourcePath, "%s.rbx", g_track.m_info.m_name);
    const char* path = FindPath(g_trackCopy.m_sourcePath, g_dataPaths);
    ScriptInfo info;

    if (path && !ReadScriptInfo(g_track.m_info.m_name, &info)) {
        message = g_cdInvalidText;
        hint = 1;
    } else if (!path) {
        message = g_cdMissingText;
        hint = 1;
    } else {
        StartTrackCopy(path, message);
    }

    if (message) {
        memset(g_trackCopy.m_loaded, 0, sizeof(g_trackCopy.m_loaded));
        g_race.Finish(0);
        g_unk0x0046ff80.Unk0x00409c60();

        char* text = (char*) g_scaleLine;
        sprintf(text, message, g_track.m_info.m_title);

        if (hint) {
            strcat(text, "  ");
            strcat(text, g_insertCdText);
        }

        MessageBoxA(0, text, g_errorTitle, MB_ICONHAND);
        return 0;
    }

    return 1;
}

// FUNCTION: RCRACERS 0x0041bff0
bool CopyTrackChunk()
{
    const char* message = 0;

    if (g_trackCopy.m_copied < g_trackCopy.m_size) {
        int length = g_trackCopy.m_size - g_trackCopy.m_copied;

        if (length > 0x10000) {
            length = 0x10000;
        }

        g_trackCopy.m_source.Read(g_unpackStorage, length);

        if (!g_trackCopy.m_source.TakeErrors()) {
            g_trackCopy.m_target.Write(g_unpackStorage, length);

            if (!g_trackCopy.m_target.TakeErrors()) {
                g_trackCopy.m_copied += length;
            } else {
                message = g_diskFullText;
            }
        } else {
            message = g_cdReadText;
        }
    }

    if (!message) {
        if (g_trackCopy.m_copied == g_trackCopy.m_size) {
            g_trackCopy.m_source.Close();
            g_trackCopy.m_target.Close();

            if (g_trackCopy.m_isCopy) {
                strcpy(g_trackCopy.m_loaded, g_track.m_info.m_name);
            }
        }

        return 1;
    }

    MessageBoxA(0, Format(message, g_track.m_info.m_name), g_errorTitle, MB_ICONHAND);
    return 0;
}

// FUNCTION: RCRACERS 0x0041c0e0
bool Track::OnStep(const Message& p_message)
{
    g_particles.Update();
    return m_state != 0;
}

// amount 0 gives from, 1 gives to
inline int Mix(int p_from, int p_to, float p_amount, float p_rest)
{
    return (int) (p_from * p_rest + p_to * p_amount);
}

inline int Zoom(int p_from, int p_to, float p_amount)
{
    return Mix(p_from, p_to, p_amount, 1.0f - p_amount);
}

// FUNCTION: RCRACERS 0x0041c100
bool Track::OnLoading(const Message& p_message)
{
    switch (m_state) {
    case 4: {
        char name[20];
        sprintf(name, "loading%d.bmx", GetTrackNumber(g_track.m_info.m_name));
        g_loadingBitmaps = (BitmapSet*) g_resources.Find(name, 1);
        g_track.ApplyPalette();
        SetBackdropSize(2400, 1800);
        OpenViews();
        StopMusicTrack();
        StartSound(g_trackNameSounds[GetTrackNumber(m_info.m_name)], &g_defaultSound);
        m_state = 5;
        break;
    }
    case 5: {
        g_track.ApplyPalette();

        char name[20];
        int number = GetTrackNumber(g_track.m_info.m_name);
        sprintf(name, "load%d.bmx", number);
        BitmapSet* bitmaps = (BitmapSet*) g_resources.Find(name, 1);
        Bitmap* bitmap = bitmaps->GetFrame(0);
        bitmap->CopyTo(g_backdropPixels);

        Bitmap picture = *bitmap;
        picture.SetData(g_backdropPixels);

        if (g_screen.m_first.m_width != bitmap->m_width) {
            g_screen.DrawPlainPart(&picture, 0, 0, g_screen.m_first.m_width, g_screen.m_first.m_height);
        } else {
            g_screen.DrawPlain(&picture, 0, 0);
        }

        g_resources.Release(bitmaps);
        DrawRaceTitle();
        ShowWindow(g_app.m_frontWindow, SW_SHOW);
        SetWindowPos(g_app.m_frontWindow, 0, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        SetFocus(g_app.m_frontWindow);
        g_loadingStart = g_raceClock.m_frames;
        m_state = 6;
        break;
    }
    case 7:
        DrawLoadingBar();
        break;
    case 8:
        DrawLoadingBar();
        Reload();
        break;
    case 1:
        LoadBackdrop();
        LoadBackdropDepth();
        g_vehicles.SetView(0);
        m_state = 2;
        break;
    case 2: {
        bool pressed;

        if (g_unk0x010dbf64 || g_pressedKey || g_mouseButtons[0]) {
            pressed = 1;
        } else {
            pressed = 0;
        }

        unsigned int elapsed = g_raceClock.m_frames - g_loadingStart;

        if (IsSoundStarted() && (elapsed >= 300 || pressed)) {
            StopSound(g_trackNameSounds[GetTrackNumber(m_info.m_name)]);
            StartTrackMusic(m_info.m_name, 0);
            g_loadingStart = g_raceClock.m_frames;
            m_state = 3;
        }
        break;
    }
    case 3: {
        Point from;
        Point to;
        unsigned int elapsed = g_raceClock.m_frames - g_loadingStart;

        if (elapsed >= 60) {
            m_state = 0;
        } else {
            float amount = elapsed * (1.0f / 60.0f);
            float rest = 1.0f - amount;
            float origin = 0.0f; // left and top of the whole picture
            from.x = (int) (g_scrollX * amount + origin * rest);
            from.y = (int) (g_scrollY * amount + origin * rest);
            Point full;
            Point end;
            full.x = g_backdropPitch - 1;
            full.y = g_backdropHeight - 1;
            end.x = g_scrollX + g_screen.m_first.m_width - 1;
            end.y = g_scrollY + g_screen.m_first.m_height - 1;
            to.x = Zoom(full.x, end.x, amount);
            to.y = Zoom(full.y, end.y, amount);
            int width = to.x - from.x + 1;
            int height = to.y - from.y + 1;
            DrawBackdropPart(from.x, from.y, width, height);
        }
        break;
    }
    }

    return m_state != 0;
}

// FUNCTION: RCRACERS 0x0041c4b0
void LoadBackdropDepth()
{
    BitmapSet* bitmaps = (BitmapSet*) g_track.LoadFile(-1, "track.zbx", 0);

    if (bitmaps) {
        Bitmap* bitmap = bitmaps->GetFrame(0);
        bitmap->CopyTo(g_backdrop);
        g_resources.Release(bitmaps);
    } else {
        memset(g_backdrop, 0xff, 2400 * 1800 * sizeof(unsigned short));
    }
}

// FUNCTION: RCRACERS 0x0041c500
void DrawLoadingBar()
{
    int percent = 100;

    if (g_trackCopy.m_size) {
        percent = (int) (g_trackCopy.m_copied * 100.0f / g_trackCopy.m_size);
    }

    if (g_loadingBitmaps) {
        int last = g_loadingBitmaps->m_count - 1;
        int frame = last * percent / 100;
        Bitmap* bitmap = g_loadingBitmaps->GetFrame(frame >= last ? last : frame > 0 ? frame : 0);

        Point position;
        position.x = bitmap->m_originX - g_loadingBitmaps->m_width + g_screen.m_first.m_width;
        position.y = bitmap->m_originY - g_loadingBitmaps->m_height + g_screen.m_first.m_height;
        bitmap->Draw(position, 0);
    }
}

// FUNCTION: RCRACERS 0x0041c5b0
void DrawRaceTitle()
{
    if (g_race.m_mode == 1) {
        g_screen.m_stipple = 1;

        int centerX = g_screen.m_first.m_width / 2;
        int centerY = g_screen.m_first.m_height / 2;
        Rect box;
        box.SetOrigin(centerX - 200, centerY - 75);
        box.SetEnd(centerX + 200, centerY + 75);
        g_screen.FillRect(&box, g_fixedColorIndex[0]);
        g_screen.m_stipple = 0;

        int y = g_screen.m_first.m_height / 2 - g_font.m_data->m_height * 3 / 2;
        g_messages.Print(g_track.m_info.m_title, 0, y, g_fixedColorIndex[16], &g_font);
        y += g_font.m_data->m_height + 1;
        const char* name = g_profile.m_cup.GetName();
        g_messages.Print(name, 0, y, g_fixedColorIndex[16], &g_font);
        y += g_font.m_data->m_height + 1;

        char text[80];

        if (g_race.m_unk0x04 == 1) {
            sprintf(text, "Rennen \xfc" "ber %d Runde(n)", g_race.m_laps);
        } else {
            unsigned int seconds = g_race.m_time / 60;
            sprintf(text, "Rennen \xfc" "ber %d:%02d", seconds / 60, seconds % 60);
        }

        g_messages.Print(text, 0, y, g_fixedColorIndex[16], &g_font);

        if (g_race.m_mode == 1 && !g_profile.m_cup.m_inHeats) {
            if (g_profile.m_cup.m_current == 0 || g_profile.m_cup.m_current == 3) {
                StartSound(g_titleSounds[g_random.Step() & 3], 0);
            }

            if (g_race.m_unk0x04 == 1) {
                if (g_race.m_laps >= 1 && g_race.m_laps <= 7) {
                    StartSound(g_lapSounds[g_race.m_laps - 1], 0);
                }
            } else if (g_race.m_unk0x04 == 0) {
                int minutes = g_race.m_time / 3600;

                if (minutes >= 1 && minutes <= 4) {
                    StartSound(g_minuteSounds[minutes - 1], 0);
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0041c7d0
bool Track::OnMessage(const Message& p_message)
{
    switch (p_message.m_id) {
    case 0x1001:
        return OnFrame(p_message);
    case 0x1002:
        return OnStep(p_message);
    case 0x1003:
        return OnLoading(p_message);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0041c810
void Track::Refresh()
{
    if (!m_state) {
        m_state = 1;
    }
}

// FUNCTION: RCRACERS 0x0041c830
void RemoveSwapFile()
{
    if (g_trackCopy.m_isCopy) {
        RemoveFile(g_trackCopy.m_targetPath);
    }

    char path[260];
    sprintf(path, "%sData\\swap.rbx", g_gamePath);
    RemoveFile(path);
}
