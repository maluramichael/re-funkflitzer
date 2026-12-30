#include "platform/window.h"

#include <algorithm>
#include <cstdlib>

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
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));  // IDI_APP of app/funkflitzer.rc; null in the tests, no icon
    wc.lpszClassName = kClass;
    RegisterClassW(&wc);  // fails harmlessly when a second window registers it again

    RECT r = {0, 0, client_w, client_h};
    AdjustWindowRect(&r, kWindowedStyle, FALSE);
    int w = r.right - r.left, h = r.bottom - r.top;
    // A client area as big as the screen (1920x1080 on a Full HD monitor) leaves the frame and the taskbar over the
    // edge: the window must fit the work area, else the middle of the picture, where the camera keeps the car, is cut.
    RECT work = {};
    if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) {
        w = std::min<int>(w, work.right - work.left);
        h = std::min<int>(h, work.bottom - work.top);
    }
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

WindowInput Window::take_input() {
    WindowInput out = input_;
    input_.pressed = false;
    input_.double_click = false;
    input_.right_pressed = false;
    input_.mouse_dx = input_.mouse_dy = 0;
    input_.keys.clear();
    input_.released.clear();
    out.minimized = IsIconic(hwnd_) != 0;
    return out;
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
    // WM_QUIT comes once: a race that took it must not leave the menus running without a window
    return hwnd_ != nullptr;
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

void Window::move_pointer(LPARAM lp) {
    const int x = static_cast<short>(LOWORD(lp)), y = static_cast<short>(HIWORD(lp));
    if (pointer_seen_) {
        input_.mouse_dx += x - input_.mouse_x;
        input_.mouse_dy += y - input_.mouse_y;
    }
    pointer_seen_ = true;
    input_.mouse_x = x;
    input_.mouse_y = y;
}

LRESULT Window::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_KEYDOWN:
            if (wp < 256) keys_[wp] = true;
            input_.keys.push_back({static_cast<int>(wp), 0, (GetKeyState(VK_SHIFT) & 0x8000) != 0,
                                   (GetKeyState(VK_CONTROL) & 0x8000) != 0});
            break;
        case WM_KEYUP:
            if (wp < 256) keys_[wp] = false;
            input_.released.push_back(static_cast<int>(wp));
            break;
        case WM_SETFOCUS:
            input_.focused = true;
            break;
        case WM_KILLFOCUS:
            input_.focused = false;
            keys_.fill(false);
            break;
        case WM_SYSKEYUP:
            // F10 is a system key: left to Windows it opens the window menu, which takes the arrows and Enter
            input_.released.push_back(static_cast<int>(wp));
            if (wp == VK_F10) {
                keys_[wp] = false;
                return 0;
            }
            break;
        case WM_SYSKEYDOWN:
            if (wp == VK_F10) {
                keys_[wp] = true;
                input_.keys.push_back({VK_F10, 0, (GetKeyState(VK_SHIFT) & 0x8000) != 0, false});
                return 0;
            }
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
        case WM_MOUSEMOVE:
            move_pointer(lp);
            break;
        case WM_MOUSELEAVE:
            input_.mouse_x = input_.mouse_y = -1;
            break;
        case WM_LBUTTONDOWN: {
            move_pointer(lp);
            SetCapture(hwnd_);  // a release outside the window has to arrive
            input_.held = true;
            const DWORD now = GetTickCount();
            const bool close_by = std::abs(input_.mouse_x - last_press_at_.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
                                  std::abs(input_.mouse_y - last_press_at_.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
            input_.pressed = true;
            input_.double_click = close_by && now - last_press_ <= GetDoubleClickTime();
            last_press_ = input_.double_click ? 0 : now;
            last_press_at_ = {input_.mouse_x, input_.mouse_y};
            break;
        }
        case WM_RBUTTONDOWN:
            move_pointer(lp);
            SetCapture(hwnd_);
            input_.right_pressed = input_.right_held = true;
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            move_pointer(lp);
            (msg == WM_LBUTTONUP ? input_.held : input_.right_held) = false;
            if (!input_.held && !input_.right_held) ReleaseCapture();
            break;
        case WM_CAPTURECHANGED:  // taken away (Alt+Tab): no release will come. The second button takes it from itself
            if (reinterpret_cast<HWND>(lp) != hwnd_) input_.held = input_.right_held = false;
            break;
        case WM_CHAR:
            if (wp >= 0x20) input_.keys.push_back({0, static_cast<int>(wp), false, false});
            break;
        case WM_CLOSE:
            if (on_close && !on_close()) return 0;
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
