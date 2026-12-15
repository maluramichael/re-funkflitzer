#include "platform/window.h"

#include <stdexcept>

#include "core/background.h"

namespace funk {
namespace {

constexpr wchar_t kClass[] = L"FunkFlitzer";

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_ERASEBKGND:
            return 1;  // the presenter fills every pixel
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

}  // namespace

Window::Window(const wchar_t* title, int client_w, int client_h) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClass;
    RegisterClassW(&wc);  // fails harmlessly when a second window registers it again

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, client_w, client_h};
    AdjustWindowRect(&r, style, FALSE);
    const int w = r.right - r.left, h = r.bottom - r.top;
    const bool background = background_mode();
    // In background mode created off all screens right away: Windows may replace the first ShowWindow with the
    // caller's start mode, the position still holds.
    const int x = background ? re::kBackgroundPos : CW_USEDEFAULT;
    const int y = background ? re::kBackgroundPos : CW_USEDEFAULT;
    hwnd_ = CreateWindowExW(background ? WS_EX_NOACTIVATE : 0, kClass, title, style, x, y, w, h, nullptr, nullptr,
                            instance, nullptr);
    if (!hwnd_) throw std::runtime_error("CreateWindow failed");
    if (background) {
        SetWindowPos(hwnd_, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    } else {
        ShowWindow(hwnd_, SW_SHOW);
    }
}

Window::~Window() {
    if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
}

bool Window::pump() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            hwnd_ = nullptr;
            return false;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

}  // namespace funk
