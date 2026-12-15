// Direct3D 9 output, runs from Windows XP on. d3d9.dll is loaded at run time: without DirectX 9 or a HAL device the
// constructor throws and make_presenter("auto") falls back to GDI. The image is copied into a system-memory surface,
// uploaded and shown 1:1 (StretchRect without scaling), so the result is the same as with GDI.
#include <d3d9.h>

#include <cstdio>
#include <cstring>
#include <stdexcept>

#include "core/background.h"
#include "platform/presenter.h"

namespace funk {
namespace {

template <class T>
void release(T*& p) {
    if (p) p->Release();
    p = nullptr;
}

std::string hr_text(HRESULT hr) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%08lX", static_cast<unsigned long>(hr));
    return buf;
}

class PresenterD3D9 final : public Presenter {
public:
    PresenterD3D9(HWND hwnd, bool vsync);
    ~PresenterD3D9() override;
    PresenterD3D9(const PresenterD3D9&) = delete;
    PresenterD3D9& operator=(const PresenterD3D9&) = delete;
    PresenterD3D9(PresenterD3D9&&) = delete;
    PresenterD3D9& operator=(PresenterD3D9&&) = delete;

    std::string name() const override { return "Direct3D 9"; }
    bool draw(const Image& frame) override;
    bool read_back(Image& out) override;

private:
    void cleanup();
    void drop_surfaces();
    bool reset();
    bool usable();
    bool ensure_size(int w, int h);

    HMODULE dll_ = nullptr;
    IDirect3D9* d3d_ = nullptr;
    IDirect3DDevice9* dev_ = nullptr;
    HWND own_ = nullptr;  // hidden window when none is given (tests)
    D3DPRESENT_PARAMETERS pp_ = {};
    IDirect3DSurface9* upload_ = nullptr;  // system memory, the finished image goes here
    IDirect3DSurface9* gpu_ = nullptr;     // video memory, same size: UpdateSurface target, then StretchRect 1:1
    int w_ = 0, h_ = 0;
};

PresenterD3D9::PresenterD3D9(HWND hwnd, bool vsync) {
    dll_ = LoadLibraryW(L"d3d9.dll");
    if (!dll_) throw std::runtime_error("d3d9.dll missing (DirectX 9 not installed)");
    using CreateFn = IDirect3D9*(WINAPI*)(UINT);
    const auto create = reinterpret_cast<CreateFn>(GetProcAddress(dll_, "Direct3DCreate9"));
    d3d_ = create ? create(D3D_SDK_VERSION) : nullptr;
    if (!d3d_) {
        cleanup();
        throw std::runtime_error("Direct3DCreate9 returned nothing");
    }
    if (!hwnd) {
        own_ = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, GetModuleHandleW(nullptr),
                               nullptr);
        hwnd = own_;
    }
    RECT rc = {};
    GetClientRect(hwnd, &rc);
    pp_.Windowed = TRUE;
    pp_.SwapEffect = D3DSWAPEFFECT_COPY;  // the back buffer keeps its content after Present: read_back reads it
    pp_.BackBufferFormat = D3DFMT_UNKNOWN;
    pp_.BackBufferCount = 1;
    pp_.BackBufferWidth = static_cast<UINT>(rc.right > 0 ? rc.right : 16);
    pp_.BackBufferHeight = static_cast<UINT>(rc.bottom > 0 ? rc.bottom : 16);
    pp_.hDeviceWindow = hwnd;
    pp_.PresentationInterval = background_mode() || !vsync ? D3DPRESENT_INTERVAL_IMMEDIATE : D3DPRESENT_INTERVAL_ONE;
    // D3DCREATE_FPU_PRESERVE: otherwise Direct3D switches the FPU to single precision and changes the game's float
    // math.
    const DWORD flags = D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE;
    const HRESULT hr = d3d_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, flags, &pp_, &dev_);
    IDirect3DSurface9* back = nullptr;
    D3DSURFACE_DESC desc = {};
    if (SUCCEEDED(hr) && SUCCEEDED(dev_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back))) {
        back->GetDesc(&desc);
        back->Release();
    }
    if (FAILED(hr) || desc.Format != D3DFMT_X8R8G8B8) {
        const std::string why =
            FAILED(hr) ? "Direct3D 9 without a device (" + hr_text(hr) + ")" : "Direct3D 9 needs a 32-bit desktop";
        cleanup();
        throw std::runtime_error(why);
    }
}

PresenterD3D9::~PresenterD3D9() {
    cleanup();
}

void PresenterD3D9::cleanup() {
    drop_surfaces();
    release(dev_);
    release(d3d_);
    if (own_) DestroyWindow(own_);
    own_ = nullptr;
    if (dll_) FreeLibrary(dll_);
    dll_ = nullptr;
}

void PresenterD3D9::drop_surfaces() {
    release(upload_);
    release(gpu_);
    w_ = h_ = 0;
}

bool PresenterD3D9::reset() {
    drop_surfaces();
    return SUCCEEDED(dev_->Reset(&pp_));
}

// A lost device (locked screen) stays unusable for a while and then wants a Reset.
bool PresenterD3D9::usable() {
    const HRESULT hr = dev_->TestCooperativeLevel();
    if (hr == D3D_OK) return true;
    if (hr == D3DERR_DEVICENOTRESET) return reset();
    return false;
}

bool PresenterD3D9::ensure_size(int w, int h) {
    if (gpu_ && w_ == w && h_ == h) return true;
    drop_surfaces();
    if (static_cast<int>(pp_.BackBufferWidth) != w || static_cast<int>(pp_.BackBufferHeight) != h) {
        pp_.BackBufferWidth = static_cast<UINT>(w);
        pp_.BackBufferHeight = static_cast<UINT>(h);
        if (!reset()) return false;
    }
    const UINT uw = static_cast<UINT>(w), uh = static_cast<UINT>(h);
    if (FAILED(dev_->CreateOffscreenPlainSurface(uw, uh, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &upload_, nullptr)) ||
        FAILED(dev_->CreateOffscreenPlainSurface(uw, uh, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &gpu_, nullptr))) {
        drop_surfaces();
        return false;
    }
    w_ = w;
    h_ = h;
    return true;
}

bool PresenterD3D9::draw(const Image& frame) {
    if (frame.width <= 0 || frame.height <= 0 || !usable() || !ensure_size(frame.width, frame.height)) return false;
    D3DLOCKED_RECT lr = {};
    if (FAILED(upload_->LockRect(&lr, nullptr, 0))) return false;
    const std::size_t row = static_cast<std::size_t>(frame.width) * 4;
    for (int y = 0; y < frame.height; ++y)
        std::memcpy(static_cast<char*>(lr.pBits) + static_cast<std::size_t>(y) * lr.Pitch,
                    &frame.pixels[static_cast<std::size_t>(y) * frame.width], row);
    upload_->UnlockRect();
    if (FAILED(dev_->UpdateSurface(upload_, nullptr, gpu_, nullptr))) return false;
    IDirect3DSurface9* back = nullptr;
    if (FAILED(dev_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back))) return false;
    const HRESULT st = dev_->StretchRect(gpu_, nullptr, back, nullptr, D3DTEXF_POINT);
    back->Release();
    return SUCCEEDED(st) && SUCCEEDED(dev_->Present(nullptr, nullptr, nullptr, nullptr));
}

bool PresenterD3D9::read_back(Image& out) {
    if (!upload_) return false;
    IDirect3DSurface9* back = nullptr;
    if (FAILED(dev_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back))) return false;
    const HRESULT hr = dev_->GetRenderTargetData(back, upload_);
    back->Release();
    D3DLOCKED_RECT lr = {};
    if (FAILED(hr) || FAILED(upload_->LockRect(&lr, nullptr, D3DLOCK_READONLY))) return false;
    Image img(w_, h_);
    for (int y = 0; y < h_; ++y) {
        const auto* src = reinterpret_cast<const std::uint32_t*>(static_cast<const char*>(lr.pBits) +
                                                                 static_cast<std::size_t>(y) * lr.Pitch);
        for (int x = 0; x < w_; ++x) img.pixels[static_cast<std::size_t>(y) * w_ + x] = src[x] | 0xFF000000u;
    }
    upload_->UnlockRect();
    out = std::move(img);
    return true;
}

}  // namespace

std::unique_ptr<Presenter> make_presenter(const std::string& name, HWND hwnd, bool vsync) {
    if (name == "d3d9") return std::make_unique<PresenterD3D9>(hwnd, vsync);
    if (name == "gdi") return make_presenter_gdi(hwnd);
    if (name == "auto") {
        try {
            return std::make_unique<PresenterD3D9>(hwnd, vsync);
        } catch (const std::exception&) {
            return make_presenter_gdi(hwnd);
        }
    }
    throw std::runtime_error("unknown renderer: " + name);
}

}  // namespace funk
