#include "platform/window.h"

#include <stdexcept>

#include "core/background.h"

namespace funk {
namespace {

constexpr wchar_t kClass[] = L"FunkFlitzer";
constexpr DWORD kWindowedStyle =
    WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
constexpr DWORD kBorderlessStyle = WS_POPUP;

}  // namespace

Window::Window(const wchar_t* title, int client_w, int client_h, WindowMode mode, bool visible) : visible_(visible) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClass;
    RegisterClassW(&wc);  // fails harmlessly when a second window registers it again

    RECT r = {0, 0, client_w, client_h};
    AdjustWindowRect(&r, kWindowedStyle, FALSE);
    const int w = r.right - r.left, h = r.bottom - r.top;
    const bool background = background_mode() && visible;
    // In background mode created off all screens right away: Windows may replace the first ShowWindow with the
    // caller's start mode, the position still holds.
    const int pos = background ? re::kBackgroundPos : CW_USEDEFAULT;
    hwnd_ = CreateWindowExW(background ? WS_EX_NOACTIVATE : 0, kClass, title, kWindowedStyle, pos, pos, w, h, nullptr,
                            nullptr, instance, this);
    if (!hwnd_) throw std::runtime_error("CreateWindow failed");
    if (background) {
        SetWindowPos(hwnd_, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    } else if (visible) {
        ShowWindow(hwnd_, SW_SHOW);
    }
    if (mode == WindowMode::Borderless) set_mode(mode);
}

Window::~Window() {
    if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
}

int Window::client_width() const {
    RECT r = {};
    GetClientRect(hwnd_, &r);
    return r.right;
}

int Window::client_height() const {
    RECT r = {};
    GetClientRect(hwnd_, &r);
    return r.bottom;
}

bool Window::set_mode(WindowMode mode) {
    if (mode == mode_) return true;
    if (visible_ && background_mode()) return false;
    const DWORD shown = visible_ ? WS_VISIBLE : 0;
    const UINT flags = SWP_FRAMECHANGED | SWP_NOOWNERZORDER | (visible_ ? SWP_SHOWWINDOW : SWP_NOACTIVATE);
    if (mode == WindowMode::Borderless) {
        placement_.length = sizeof(placement_);
        GetWindowPlacement(hwnd_, &placement_);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
        const RECT& m = mi.rcMonitor;
        SetWindowLongPtrW(hwnd_, GWL_STYLE, kBorderlessStyle | shown);
        SetWindowPos(hwnd_, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top, flags);
    } else {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, kWindowedStyle | shown);
        // GetWindowPlacement reports SW_SHOWNORMAL even for a window never shown; SetWindowPlacement would show it.
        if (!visible_) placement_.showCmd = SW_HIDE;
        SetWindowPlacement(hwnd_, &placement_);
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, flags | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
    }
    mode_ = mode;
    return true;
}

bool Window::take_mode_changed() {
    const bool changed = mode_changed_;
    mode_changed_ = false;
    return changed;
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

LRESULT CALLBACK Window::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self && self->hwnd_ == hwnd) return self->handle(msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Window::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_KEYDOWN:
        case WM_KEYUP:
            if (wp < 256) keys_[wp] = msg == WM_KEYDOWN;
            break;
        case WM_KILLFOCUS:
            keys_.fill(false);
            break;
        case WM_SYSKEYDOWN:
            // Alt+Enter: bit 29 is Alt, bit 30 a repeat. The Enter must not reach the game.
            if (wp == VK_RETURN && (lp & (1 << 29))) {
                if (!(lp & (1 << 30)) &&
                    set_mode(mode_ == WindowMode::Windowed ? WindowMode::Borderless : WindowMode::Windowed))
                    mode_changed_ = true;
                return 0;
            }
            break;
        case WM_SYSCHAR:
            if (wp == VK_RETURN) return 0;  // no beep
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd_);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_ERASEBKGND:
            return 1;  // the presenter fills every pixel
        default:
            break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

}  // namespace funk
