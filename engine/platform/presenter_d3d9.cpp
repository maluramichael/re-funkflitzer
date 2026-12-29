// Direct3D 9 output, runs from Windows XP on. d3d9.dll is loaded at run time: without DirectX 9 or a HAL device the
// constructor throws and make_presenter("auto") falls back to GDI. The image is copied into a system-memory surface,
// uploaded and shown 1:1 (StretchRect without scaling), so the result is the same as with GDI. The race view is
// uploaded as 8-bit indices and drawn by a pixel shader (view_ps.hlsl); without pixel shader 2.0 or textures of any
// size it takes the software way of the base class.
#include <d3d9.h>

#include <cstdio>
#include <cstring>
#include <stdexcept>

#include "core/background.h"
#include "platform/presenter.h"
#include "platform/view_ps.h"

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
    bool draw_view(const IndexedImage& picture, const Palette& palette, int w, int h, int center_x, int center_y,
                   float zoom) override;
    bool view_on_card() const override { return on_card_; }
    bool read_back(Image& out) override;

private:
    void cleanup();
    void drop_surfaces();
    bool reset();
    bool usable();
    bool ensure_size(int w, int h);
    void drop_textures();
    bool ensure_textures(int picture_w, int picture_h, int w, int h);
    bool upload_view(const IndexedImage& picture, const Palette& palette);
    bool draw_quad();
    void draw_overlay();

    HMODULE dll_ = nullptr;
    IDirect3D9* d3d_ = nullptr;
    IDirect3DDevice9* dev_ = nullptr;
    HWND own_ = nullptr;  // hidden window when none is given (tests)
    D3DPRESENT_PARAMETERS pp_ = {};
    IDirect3DSurface9* upload_ = nullptr;  // system memory, the finished image goes here
    IDirect3DSurface9* gpu_ = nullptr;     // video memory, same size: UpdateSurface target, then StretchRect 1:1
    int w_ = 0, h_ = 0;

    // draw_view on the card: the shader, its four textures and what is in the three that rarely change
    IDirect3DPixelShader9* shader_ = nullptr;  // nullptr: software
    IDirect3DTexture9* picture_ = nullptr;
    IDirect3DTexture9* columns_ = nullptr;
    IDirect3DTexture9* rows_ = nullptr;
    IDirect3DTexture9* palette_ = nullptr;
    int picture_w_ = 0, picture_h_ = 0;
    ViewMap uploaded_map_;
    Palette uploaded_palette_{};
    bool on_card_ = false;

    IDirect3DTexture9* overlay_tex_ = nullptr;  // the performance display
    int overlay_w_ = 0, overlay_h_ = 0;
    std::uint32_t overlay_revision_ = 0;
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
    D3DCAPS9 caps = {};
    if (SUCCEEDED(dev_->GetDeviceCaps(&caps)) && !(caps.TextureCaps & D3DPTEXTURECAPS_POW2) &&
        FAILED(dev_->CreatePixelShader(kViewPixelShader, &shader_)))
        shader_ = nullptr;
}

PresenterD3D9::~PresenterD3D9() {
    cleanup();
}

void PresenterD3D9::cleanup() {
    drop_surfaces();
    release(shader_);
    release(dev_);
    release(d3d_);
    if (own_) DestroyWindow(own_);
    own_ = nullptr;
    if (dll_) FreeLibrary(dll_);
    dll_ = nullptr;
}

void PresenterD3D9::drop_textures() {
    release(picture_);
    release(columns_);
    release(rows_);
    release(palette_);
    picture_w_ = picture_h_ = 0;
    uploaded_map_ = {};
}

void PresenterD3D9::drop_surfaces() {
    drop_textures();
    release(overlay_tex_);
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
    if (FAILED(st)) return false;
    draw_overlay();
    return SUCCEEDED(dev_->Present(nullptr, nullptr, nullptr, nullptr));
}

bool PresenterD3D9::ensure_textures(int picture_w, int picture_h, int w, int h) {
    if (picture_ && picture_w_ == picture_w && picture_h_ == picture_h &&
        uploaded_map_.x.size() == static_cast<std::size_t>(w) && uploaded_map_.y.size() == static_cast<std::size_t>(h))
        return true;
    drop_textures();
    const auto make = [this](int tw, int th, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture9** out) {
        return SUCCEEDED(
            dev_->CreateTexture(static_cast<UINT>(tw), static_cast<UINT>(th), 1, usage, format, pool, out, nullptr));
    };
    if (!make(picture_w, picture_h, D3DUSAGE_DYNAMIC, D3DFMT_L8, D3DPOOL_DEFAULT, &picture_) ||
        !make(w, 1, 0, D3DFMT_R32F, D3DPOOL_MANAGED, &columns_) ||
        !make(h, 1, 0, D3DFMT_R32F, D3DPOOL_MANAGED, &rows_) ||
        !make(256, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &palette_)) {
        drop_textures();
        return false;
    }
    picture_w_ = picture_w;
    picture_h_ = picture_h;
    uploaded_palette_ = {};
    uploaded_palette_[0] = 1;  // no palette of the game, so the first one is uploaded
    return true;
}

bool PresenterD3D9::upload_view(const IndexedImage& picture, const Palette& palette) {
    D3DLOCKED_RECT lr = {};
    if (FAILED(picture_->LockRect(0, &lr, nullptr, D3DLOCK_DISCARD))) return false;
    const std::size_t row = static_cast<std::size_t>(picture.width);
    for (int y = 0; y < picture.height; ++y)
        std::memcpy(static_cast<char*>(lr.pBits) + static_cast<std::size_t>(y) * lr.Pitch,
                    &picture.pixels[static_cast<std::size_t>(y) * row], row);
    picture_->UnlockRect(0);
    // the texture coordinate of the middle of the source texel, -1 outside
    const auto put = [](IDirect3DTexture9* texture, const std::vector<int>& index, int size) {
        D3DLOCKED_RECT r = {};
        if (FAILED(texture->LockRect(0, &r, nullptr, 0))) return false;
        auto* out = static_cast<float*>(r.pBits);
        for (std::size_t i = 0; i < index.size(); ++i)
            out[i] = index[i] < 0 ? -1.0f : (static_cast<float>(index[i]) + 0.5f) / static_cast<float>(size);
        texture->UnlockRect(0);
        return true;
    };
    if (uploaded_map_.x != map_.x || uploaded_map_.y != map_.y) {
        if (!put(columns_, map_.x, picture.width) || !put(rows_, map_.y, picture.height)) return false;
        uploaded_map_ = map_;
    }
    if (uploaded_palette_ != palette) {
        if (FAILED(palette_->LockRect(0, &lr, nullptr, 0))) return false;
        std::memcpy(lr.pBits, palette.data(), sizeof(palette));
        palette_->UnlockRect(0);
        uploaded_palette_ = palette;
    }
    return true;
}

// The window as one rectangle through the shader. Pixel centres are whole numbers, hence the half pixel.
bool PresenterD3D9::draw_quad() {
    struct Vertex {
        float x, y, z, rhw, u, v;
    };
    const float right = static_cast<float>(w_) - 0.5f;
    const float bottom = static_cast<float>(h_) - 0.5f;
    const Vertex quad[4] = {{-0.5f, -0.5f, 0, 1, 0, 0},
                            {right, -0.5f, 0, 1, 1, 0},
                            {-0.5f, bottom, 0, 1, 0, 1},
                            {right, bottom, 0, 1, 1, 1}};
    IDirect3DTexture9* const textures[4] = {picture_, columns_, rows_, palette_};
    for (DWORD i = 0; i < 4; ++i) {
        dev_->SetTexture(i, textures[i]);
        dev_->SetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        dev_->SetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        dev_->SetSamplerState(i, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev_->SetSamplerState(i, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    }
    dev_->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev_->SetRenderState(D3DRS_DITHERENABLE, FALSE);
    dev_->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    dev_->SetPixelShader(shader_);
    if (FAILED(dev_->BeginScene())) return false;
    const HRESULT hr = dev_->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
    dev_->EndScene();
    dev_->SetPixelShader(nullptr);
    return SUCCEEDED(hr);
}

bool PresenterD3D9::draw_view(const IndexedImage& picture, const Palette& palette, int w, int h, int center_x,
                              int center_y, float zoom) {
    on_card_ = false;
    if (w <= 0 || h <= 0 || picture.width <= 0 || picture.height <= 0 || !usable()) return false;
    if (!shader_ || !ensure_size(w, h) || !ensure_textures(picture.width, picture.height, w, h))
        return Presenter::draw_view(picture, palette, w, h, center_x, center_y, zoom);
    map_view(map_, picture.width, picture.height, w, h, center_x, center_y, zoom);
    if (!upload_view(picture, palette) || !draw_quad()) return false;
    draw_overlay();
    on_card_ = SUCCEEDED(dev_->Present(nullptr, nullptr, nullptr, nullptr));
    return on_card_;
}

// The performance display over the finished back buffer: its own small texture on one rectangle, alpha blended. A card
// that cannot make the texture shows no display.
void PresenterD3D9::draw_overlay() {
    const re::perf::Image* i = overlay_image(w_, h_);
    if (!i) return;
    const UINT tw = static_cast<UINT>(i->width), th = static_cast<UINT>(i->height);
    if (!overlay_tex_ || overlay_w_ != i->width || overlay_h_ != i->height) {
        release(overlay_tex_);
        if (FAILED(dev_->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &overlay_tex_, nullptr))) return;
        overlay_w_ = i->width;
        overlay_h_ = i->height;
        overlay_revision_ = 0;
    }
    if (overlay_revision_ != i->revision) {
        D3DLOCKED_RECT lr = {};
        if (FAILED(overlay_tex_->LockRect(0, &lr, nullptr, 0))) return;
        for (int y = 0; y < i->height; ++y)
            std::memcpy(static_cast<char*>(lr.pBits) + static_cast<std::size_t>(y) * lr.Pitch,
                        i->pixels + static_cast<std::size_t>(y) * i->width, static_cast<std::size_t>(i->width) * 4);
        overlay_tex_->UnlockRect(0);
        overlay_revision_ = i->revision;
    }
    struct Vertex {
        float x, y, z, rhw, u, v;
    };
    const float left = static_cast<float>(i->x) - 0.5f, top = static_cast<float>(i->y) - 0.5f;
    const float right = left + static_cast<float>(i->width * i->scale);
    const float bottom = top + static_cast<float>(i->height * i->scale);
    const Vertex quad[4] = {
        {left, top, 0, 1, 0, 0}, {right, top, 0, 1, 1, 0}, {left, bottom, 0, 1, 0, 1}, {right, bottom, 0, 1, 1, 1}};
    dev_->SetTexture(0, overlay_tex_);
    dev_->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    dev_->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    dev_->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev_->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev_->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev_->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev_->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev_->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    dev_->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev_->SetRenderState(D3DRS_DITHERENABLE, FALSE);
    dev_->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev_->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev_->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev_->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    if (SUCCEEDED(dev_->BeginScene())) {
        dev_->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
        dev_->EndScene();
    }
    dev_->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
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
