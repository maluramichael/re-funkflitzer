// The property page of the push buttons for the page editor: the kind of the button as radio buttons.
// NO-EH
#include <windows.h>
#include <prsht.h>

#include "chaos/gui/button.h"

// GLOBAL: RCRACERS 0x010dfa48
TBIPushButton* g_propertyButton;

// the kind was touched since the page came up
// GLOBAL: RCRACERS 0x010dfa4c
unsigned char g_buttonTypeChanged;

BOOL CALLBACK PushButtonPropertiesProc(HWND p_dialog, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

// FUNCTION: RCRACERS 0x0044b250
int TBIPushButton::GetPropertyPage(PROPSHEETPAGEA* p_page)
{
    p_page->pszTemplate = "TBIPushButton";
    p_page->pfnDlgProc = PushButtonPropertiesProc;
    p_page->pszIcon = "TBIPushButton";
    p_page->lParam = (LPARAM) this;
    return 1;
}

// FUNCTION: RCRACERS 0x0044b280
BOOL CALLBACK PushButtonPropertiesProc(HWND p_dialog, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_COMMAND:
        SendMessageA(GetParent(p_dialog), PSM_CHANGED, (WPARAM) p_dialog, 0);
        g_buttonTypeChanged = 1;
        break;

    case WM_INITDIALOG: {
        g_propertyButton = (TBIPushButton*) ((PROPSHEETPAGEA*) p_lParam)->lParam;
        int button = 0x28a0;

        switch (g_propertyButton->m_type) {
        case 1:
            button = 0x28a0;
            break;
        case 2:
            button = 0x28a1;
            break;
        case 5:
            button = 0x28a2;
            break;
        case 6:
            button = 0x28a3;
            break;
        }

        CheckRadioButton(p_dialog, 0x28a0, 0x28a3, button);
        g_buttonTypeChanged = 0;
        break;
    }

    case WM_NOTIFY:
        SetWindowLongA(p_dialog, DWL_MSGRESULT, 0);

        if (((NMHDR*) p_lParam)->code == PSN_APPLY && g_buttonTypeChanged) {
            if (IsDlgButtonChecked(p_dialog, 0x28a0)) {
                g_propertyButton->m_type = 1;
                g_propertyButton->m_flags &= ~1;
            }
            else if (IsDlgButtonChecked(p_dialog, 0x28a1)) {
                g_propertyButton->m_type = 2;
                g_propertyButton->m_flags |= 1;
            }
            else if (IsDlgButtonChecked(p_dialog, 0x28a2)) {
                g_propertyButton->m_type = 5;
                g_propertyButton->m_flags &= ~1;
            }
            else if (IsDlgButtonChecked(p_dialog, 0x28a3)) {
                g_propertyButton->m_type = 6;
                g_propertyButton->m_flags |= 1;
            }

            g_propertyButton->m_flags |= 2;
        }

        break;
    }

    return 0;
}
