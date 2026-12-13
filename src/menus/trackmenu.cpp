// the screens to choose a cup
#include "menus/tracklist.h"
#include "sim/track.h"

// a button of the menus, only what is used here; name invented
struct MenuButton {
    virtual void Draw();

    char m_unk0x04[0x1c];
    int m_id;          // 0x20
    char m_unk0x24[0x30];
    int m_firstImage;  // 0x54
    char m_unk0x58[8];
    int m_image;       // 0x60
};

// the buttons of the eight cups
// GLOBAL: RCRACERS 0x004633f4
extern const int g_cupButtons[8] = {0x6ab, 0x6ac, 0x6ad, 0x6ae, 0x6af, 0x6b0, 0x6b1, 0x6b2};

// used by the screen behind this one; the loop over g_cupButtons ends on its address
// GLOBAL: RCRACERS 0x00463414
extern const int g_unk0x00463414[2] = {10009, 10010};

// the button of the chosen kind of tracks, 0x6a7 to 0x6aa
// GLOBAL: RCRACERS 0x0046a970
int g_trackKind = 0x6a7;

// GLOBAL: RCRACERS 0x010d90e0
int g_dialogChoice;

// GLOBAL: RCRACERS 0x010d90e4
void* g_trackMenu;

int __fastcall IsCupDone(const char* p_cup, int p_kind);

// FUNCTION: RCRACERS 0x004288e0
bool AskContinueCup()
{
    OpenDialog("cont_circuit.tbi", OnContinueDialog, SetupContinueDialog, &g_unk0x0046ff80);
    return g_dialogChoice == 1;
}

// FUNCTION: RCRACERS 0x00428af0
void __fastcall OnDrawCupButton(MenuButton* p_button)
{
    for (int cup = 1; cup < 9; cup++) {
        if (g_cupButtons[cup - 1] == p_button->m_id) {
            const char* name = GetCupName(cup);

            if (name) {
                int done = 0;

                if ((unsigned char) IsCupDone(name, g_trackKind)) {
                    done = 2;
                }

                p_button->m_image = p_button->m_firstImage + done;
            }

            break;
        }
    }

    p_button->Draw();
}

// FUNCTION: RCRACERS 0x00428b50
int __fastcall IsCupDone(const char* p_cup, int p_kind)
{
    TrackList* list = 0;

    switch (p_kind) {
    case 0x6a7:
        list = &g_amateurTracks;
        break;
    case 0x6a8:
        list = &g_proTracks;
        break;
    case 0x6a9:
        list = &g_superTracks;
        break;
    case 0x6aa:
        list = &g_randomTracks;
        break;
    }

    if (p_cup && list && list->Find(p_cup) != -1) {
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00428e40
void __fastcall SelectTrackKind(int p_kind)
{
    g_trackKind = p_kind;

    if (p_kind == 0x6aa) {
        g_randomTracks.Shuffle();
    }

    UpdateMenu(g_trackMenu);
}
