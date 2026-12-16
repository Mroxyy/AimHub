#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {

template <class T>
void release(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

D2D1_COLOR_F cf(Color c, float alpha = 1.f) {
    return D2D1::ColorF(c.r / 255.f, c.g / 255.f, c.b / 255.f,
                        std::clamp(alpha, 0.f, 1.f));
}

std::uint64_t rgb(Color c) {
    return (std::uint64_t(c.r) << 16) | (std::uint64_t(c.g) << 8) | c.b;
}

std::wstring utf8ToWide(const std::string& value) {
    const int needed = MultiByteToWideChar(CP_UTF8, 0, value.c_str(),
                                           static_cast<int>(value.size()), nullptr, 0);
    std::wstring wide(static_cast<size_t>(std::max(0, needed)), L'\0');
    if (needed > 0) {
        MultiByteToWideChar(CP_UTF8, 0, value.c_str(),
                            static_cast<int>(value.size()), &wide[0], needed);
    }
    return wide;
}

// --- Exe icine gomulu fontlari DirectWrite'a tanitan kucuk yukleyiciler ---
template <class I>
class ComBase : public I {
public:
    virtual ~ComBase() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (iid == __uuidof(IUnknown) || iid == __uuidof(I)) {
            *out = static_cast<I*>(this);
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = InterlockedDecrement(&refs_);
        if (left == 0) {
            delete this;
        }
        return left;
    }

private:
    LONG refs_ = 1;
};

// Anahtar: 4 baytlik kaynak kimligi.
class ResourceStream : public ComBase<IDWriteFontFileStream> {
public:
    ResourceStream(const BYTE* data, UINT64 size) : data_(data), size_(size) {}
    HRESULT STDMETHODCALLTYPE ReadFileFragment(const void** start, UINT64 offset,
                                               UINT64 length, void** context) override {
        *context = nullptr;
        if (offset > size_ || length > size_ - offset) {
            *start = nullptr;
            return E_FAIL;
        }
        *start = data_ + offset;
        return S_OK;
    }
    void STDMETHODCALLTYPE ReleaseFileFragment(void*) override {}
    HRESULT STDMETHODCALLTYPE GetFileSize(UINT64* size) override {
        *size = size_;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetLastWriteTime(UINT64* time) override {
        *time = 0;
        return S_OK;
    }

private:
    const BYTE* data_;
    UINT64 size_;
};

class ResourceLoader : public ComBase<IDWriteFontFileLoader> {
public:
    HRESULT STDMETHODCALLTYPE CreateStreamFromKey(const void* key, UINT32 keySize,
                                                  IDWriteFontFileStream** out) override {
        *out = nullptr;
        if (keySize != sizeof(UINT32)) {
            return E_INVALIDARG;
        }
        const UINT32 id = *static_cast<const UINT32*>(key);
        HRSRC res = FindResource(nullptr, MAKEINTRESOURCE(id), RT_RCDATA);
        HGLOBAL mem = res ? LoadResource(nullptr, res) : nullptr;
        const void* data = mem ? LockResource(mem) : nullptr;
        if (!data) {
            return E_FAIL;
        }
        *out = new ResourceStream(static_cast<const BYTE*>(data),
                                  SizeofResource(nullptr, res));
        return S_OK;
    }
};

class FontEnumerator : public ComBase<IDWriteFontFileEnumerator> {
public:
    FontEnumerator(IDWriteFactory* factory, IDWriteFontFileLoader* loader)
        : factory_(factory), loader_(loader) {}
    ~FontEnumerator() override { release(file_); }
    HRESULT STDMETHODCALLTYPE MoveNext(BOOL* has) override {
        release(file_);
        *has = FALSE;
        // 101 Rajdhani (govde), 102 Oxanium (baslik), 103 JetBrains Mono (sayilar)
        if (next_ > 103) {
            return S_OK;
        }
        const UINT32 id = next_++;
        const HRESULT hr = factory_->CreateCustomFontFileReference(
            &id, sizeof(id), loader_, &file_);
        *has = SUCCEEDED(hr) ? TRUE : FALSE;
        return hr;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile** out) override {
        *out = file_;
        if (!file_) {
            return E_FAIL;
        }
        file_->AddRef();
        return S_OK;
    }

private:
    IDWriteFactory* factory_;
    IDWriteFontFileLoader* loader_;
    IDWriteFontFile* file_ = nullptr;
    UINT32 next_ = 101;
};

class CollectionLoader : public ComBase<IDWriteFontCollectionLoader> {
public:
    explicit CollectionLoader(IDWriteFontFileLoader* files) : files_(files) {}
    HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(
        IDWriteFactory* factory, const void*, UINT32,
        IDWriteFontFileEnumerator** out) override {
        *out = new FontEnumerator(factory, files_);
        return S_OK;
    }

private:
    IDWriteFontFileLoader* files_;
};

}  // namespace

Color Renderer::shade(Color color, float factor) {
    const auto ch = [factor](unsigned char v) {
        return static_cast<unsigned char>(
            std::clamp(static_cast<float>(v) * factor, 0.f, 255.f));
    };
    return Color{ch(color.r), ch(color.g), ch(color.b)};
}

Color Renderer::mix(Color a, Color b, float t) {
    const auto blend = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::clamp(
            static_cast<float>(x) * (1.f - t) + static_cast<float>(y) * t,
            0.f, 255.f));
    };
    return Color{blend(a.r, b.r), blend(a.g, b.g), blend(a.b, b.b)};
}

Renderer::Renderer(HWND hwnd, int width, int height)
    : hwnd_(hwnd), width_(std::max(1, width)), height_(std::max(1, height)) {
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory_);
    initText();
    createTarget();
}

Renderer::~Renderer() {
    releaseTarget();
    for (auto& entry : formats_) {
        release(entry.second);
    }
    release(fontCollection_);
    if (dwrite_) {
        if (collectionLoader_) {
            dwrite_->UnregisterFontCollectionLoader(collectionLoader_);
        }
        if (fileLoader_) {
            dwrite_->UnregisterFontFileLoader(fileLoader_);
        }
    }
    release(collectionLoader_);
    release(fileLoader_);
    release(dwrite_);
    release(factory_);
}

void Renderer::initText() {
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                        reinterpret_cast<IUnknown**>(&dwrite_));
    if (!dwrite_) {
        return;
    }
    fileLoader_ = new ResourceLoader();
    collectionLoader_ = new CollectionLoader(fileLoader_);
    dwrite_->RegisterFontFileLoader(fileLoader_);
    dwrite_->RegisterFontCollectionLoader(collectionLoader_);
    const UINT32 key = 1;
    dwrite_->CreateCustomFontCollection(collectionLoader_, &key, sizeof(key),
                                        &fontCollection_);
}

void Renderer::createTarget() {
    if (!factory_) {
        return;
    }
    // 96 DPI: 1 birim = 1 piksel. IMMEDIATELY: ekran tazelemesini bekleme.
    const auto props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN), 96.f, 96.f);
    const auto hwndProps = D2D1::HwndRenderTargetProperties(
        hwnd_, D2D1::SizeU(width_, height_), D2D1_PRESENT_OPTIONS_IMMEDIATELY);
    if (FAILED(factory_->CreateHwndRenderTarget(props, hwndProps, &window_))) {
        return;
    }
    rt_ = window_;
    rt_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    rt_->CreateSolidColorBrush(D2D1::ColorF(0.f, 0.f, 0.f), &solid_);
}

void Renderer::releaseTarget() {
    for (auto& e : radials_) {
        release(e.second);
    }
    for (auto& e : linears_) {
        release(e.second);
    }
    radials_.clear();
    linears_.clear();
    release(logo_);
    release(solid_);
    release(cache_);
    release(window_);
    rt_ = nullptr;
    cacheKey_ = -1;
    capturing_ = false;
}

void Renderer::resize(int width, int height) {
    width = std::max(1, width);
    height = std::max(1, height);
    if (width == width_ && height == height_) {
        return;
    }
    width_ = width;
    height_ = height;
    release(cache_);
    cacheKey_ = -1;
    if (window_) {
        window_->Resize(D2D1::SizeU(width_, height_));
    }
}

void Renderer::begin() {
    if (!window_) {
        createTarget();
    }
    if (window_) {
        // Degisken alfa/renk kullanan fircalar birikmesin.
        if (radials_.size() > 512) {
            for (auto& e : radials_) release(e.second);
            radials_.clear();
        }
        if (linears_.size() > 512) {
            for (auto& e : linears_) release(e.second);
            linears_.clear();
        }
        rt_ = window_;
        window_->BeginDraw();
    }
}

void Renderer::end() {
    if (window_ && window_->EndDraw() == D2DERR_RECREATE_TARGET) {
        releaseTarget();  // surucu sifirlandi: sonraki karede yeniden kur
    }
}

ID2D1SolidColorBrush* Renderer::solid(Color color, float alpha) {
    solid_->SetColor(cf(color, alpha));
    return solid_;
}

void Renderer::clear(Color color) {
    if (rt_) {
        rt_->Clear(cf(color));
    }
}

void Renderer::fillRect(int x, int y, int w, int h, Color color) {
    fillRectA(x, y, w, h, color, 1.f);
}

void Renderer::fillRectA(int x, int y, int w, int h, Color color, float alpha) {
    if (!rt_ || w <= 0 || h <= 0) {
        return;
    }
    rt_->FillRectangle(D2D1::RectF(float(x), float(y), float(x + w), float(y + h)),
                       solid(color, alpha));
}

void Renderer::rect(int x, int y, int w, int h, Color color, int thickness) {
    const int t = std::max(1, thickness);
    fillRect(x, y, w, t, color);
    fillRect(x, y + h - t, w, t, color);
    fillRect(x, y, t, h, color);
    fillRect(x + w - t, y, t, h, color);
}

void Renderer::line(int x1, int y1, int x2, int y2, Color color, int thickness) {
    if (!rt_) {
        return;
    }
    if (thickness >= 2) {
        lineA(float(x1), float(y1), float(x2), float(y2), color, 1.f, float(thickness));
        return;
    }
    rt_->DrawLine(D2D1::Point2F(x1 + 0.5f, y1 + 0.5f),
                  D2D1::Point2F(x2 + 0.5f, y2 + 0.5f), solid(color), 1.f);
}

void Renderer::polygon(const D2D1_POINT_2F* points, int count, Color color) {
    if (!rt_ || count < 3) {
        return;
    }
    ID2D1PathGeometry* path = nullptr;
    if (FAILED(factory_->CreatePathGeometry(&path))) {
        return;
    }
    ID2D1GeometrySink* sink = nullptr;
    if (SUCCEEDED(path->Open(&sink))) {
        sink->BeginFigure(points[0], D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(points + 1, static_cast<UINT32>(count - 1));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();
        sink->Release();
        rt_->FillGeometry(path, solid(color));
    }
    path->Release();
}

void Renderer::lineA(float x1, float y1, float x2, float y2, Color color,
                     float alpha, float width) {
    if (!rt_) {
        return;
    }
    rt_->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2),
                  solid(color, alpha), width);
    if (width >= 2.f) {  // yuvarlak uclar
        circleA(x1, y1, width * 0.5f, color, alpha);
        circleA(x2, y2, width * 0.5f, color, alpha);
    }
}

void Renderer::circle(float cx, float cy, float r, Color fill, Color outline,
                      int outlineWidth) {
    if (r <= 0.f) {
        return;
    }
    circleA(cx, cy, r, fill, 1.f);
    if (outlineWidth > 0) {
        ringA(cx, cy, r, outline, 1.f, float(outlineWidth));
    }
}

void Renderer::circleA(float cx, float cy, float r, Color color, float alpha) {
    if (!rt_ || r <= 0.f) {
        return;
    }
    rt_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), solid(color, alpha));
}

void Renderer::ring(float cx, float cy, float r, Color color, int width) {
    ringA(cx, cy, r, color, 1.f, float(width));
}

void Renderer::ringA(float cx, float cy, float r, Color color, float alpha,
                     float width) {
    if (!rt_ || r <= 0.f) {
        return;
    }
    rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r),
                     solid(color, alpha), width);
}

void Renderer::target(float cx, float cy, float r, Color color, bool highlighted) {
    glow(cx, cy, r * 2.2f, color, 0.35f);
    circle(cx, cy, r, highlighted ? mix(color, Color{255, 255, 255}, 0.6f) : color,
           Color{245, 245, 245}, 2);
    circle(cx, cy, r * 0.55f, shade(color, 0.65f), shade(color, 0.4f), 1);
    circle(cx, cy, r * 0.16f, Color{255, 255, 255}, Color{255, 255, 255}, 0);
}

ID2D1RadialGradientBrush* Renderer::radial(std::uint64_t key,
                                           const D2D1_GRADIENT_STOP* stops,
                                           UINT count) {
    auto it = radials_.find(key);
    if (it != radials_.end()) {
        return it->second;
    }
    ID2D1GradientStopCollection* collection = nullptr;
    ID2D1RadialGradientBrush* brush = nullptr;
    if (SUCCEEDED(window_->CreateGradientStopCollection(stops, count, &collection))) {
        window_->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties(D2D1::Point2F(), D2D1::Point2F(), 1.f, 1.f),
            collection, &brush);
        collection->Release();
    }
    radials_[key] = brush;
    return brush;
}

void Renderer::sphere(float cx, float cy, float r, Color color, bool highlighted) {
    if (!rt_ || r < 1.f) {
        return;
    }
    glow(cx, cy, r * 2.1f, color, highlighted ? 0.55f : 0.38f);

    const Color lit = mix(color, Color{255, 255, 255}, highlighted ? 0.55f : 0.35f);
    const D2D1_GRADIENT_STOP stops[2] = {{0.f, cf(lit)}, {1.f, cf(shade(color, 0.55f))}};
    const std::uint64_t key = (1ull << 60) | (rgb(color) << 1) | (highlighted ? 1 : 0);
    if (auto* brush = radial(key, stops, 2)) {
        brush->SetCenter(D2D1::Point2F(cx, cy));
        brush->SetGradientOriginOffset(D2D1::Point2F(-r * 0.28f, -r * 0.32f));
        brush->SetRadiusX(r);
        brush->SetRadiusY(r);
        rt_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), brush);
    }
    ringA(cx, cy, r, mix(color, Color{255, 255, 255}, 0.45f), 0.9f, 1.5f);
    circleA(cx - r * 0.32f, cy - r * 0.36f, std::max(1.5f, r * 0.14f),
            Color{255, 255, 255}, 0.75f);
}

void Renderer::glow(float cx, float cy, float r, Color color, float alpha) {
    if (!rt_ || r < 2.f || alpha <= 0.f) {
        return;
    }
    const int step = static_cast<int>(std::clamp(alpha, 0.f, 1.f) * 100.f + 0.5f);
    const float a = step / 100.f;
    const D2D1_GRADIENT_STOP stops[4] = {{0.f, cf(color, a)},
                                         {0.25f, cf(color, a * 0.55f)},
                                         {0.55f, cf(color, a * 0.22f)},
                                         {1.f, cf(color, 0.f)}};
    const std::uint64_t key = (2ull << 60) | (rgb(color) << 8) | step;
    if (auto* brush = radial(key, stops, 4)) {
        brush->SetCenter(D2D1::Point2F(cx, cy));
        brush->SetGradientOriginOffset(D2D1::Point2F(0.f, 0.f));
        brush->SetRadiusX(r);
        brush->SetRadiusY(r);
        rt_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), brush);
    }
}

void Renderer::panel(int x, int y, int w, int h, Color fill, Color border) {
    fillRect(x, y, w, h, fill);
    rect(x, y, w, h, border, 1);
}

void Renderer::card(int x, int y, int w, int h, int radius, Color fill,
                    Color border, bool shadow) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (shadow) {
        for (int i = 6; i >= 1; --i) {
            roundRectA(x - i + 1, y + 3 + i, w + (i - 1) * 2, h + 2, radius + i,
                       Color{0, 0, 0}, 0.045f);
        }
    }
    roundRectGrad(x, y, w, h, radius, shade(fill, 1.22f), fill, false, 0.90f);
    roundRectBorder(x, y, w, h, radius, border, 0.95f, 1.f);
    if (w > radius * 2 + 6) {
        lineA(float(x + radius), y + 0.5f, float(x + w - radius), y + 0.5f,
              Color{255, 255, 255}, 0.07f, 1.f);
    }
}

void Renderer::accentLine(int x, int y, int w, Color color, int thickness) {
    fillRect(x, y, w, thickness, color);
}

void Renderer::chip(int x, int y, int w, int h, const std::string& label,
                    Color labelColor, Color fill, Color border) {
    roundRectA(x, y, w, h, h / 2, fill, 1.f);
    roundRectBorder(x, y, w, h, h / 2, border, 1.f, 1.f);
    drawText(x + w / 2, y + (h > 30 ? 9 : 6), label, labelColor,
             h > 30 ? 13 : 12, true, true, false, false, false);
}

void Renderer::bar(int x, int y, int w, int h, float fraction, Color color) {
    const int r = h / 2;
    roundRectA(x, y, w, h, r, Color{255, 255, 255}, 0.08f);
    const int filled = static_cast<int>(std::clamp(fraction, 0.f, 1.f) * w);
    if (filled > 1) {
        roundRectGrad(x, y, std::max(filled, h), h, r, shade(color, 0.75f),
                      mix(color, Color{255, 255, 255}, 0.25f), true, 1.f);
    }
}

void Renderer::fillShape(int x, int y, int w, int h, int radius, ID2D1Brush* brush) {
    const float r = std::max(0.f, std::min(float(radius), std::min(w, h) * 0.5f));
    const auto area = D2D1::RectF(float(x), float(y), float(x + w), float(y + h));
    if (r < 0.5f) {
        rt_->FillRectangle(area, brush);
    } else {
        rt_->FillRoundedRectangle(D2D1::RoundedRect(area, r, r), brush);
    }
}

void Renderer::roundRectA(int x, int y, int w, int h, int radius, Color color,
                          float alpha) {
    if (!rt_ || w <= 0 || h <= 0) {
        return;
    }
    fillShape(x, y, w, h, radius, solid(color, alpha));
}

void Renderer::roundRectGrad(int x, int y, int w, int h, int radius, Color a,
                             Color b, bool horizontal, float alpha) {
    if (!rt_ || w <= 0 || h <= 0 || alpha <= 0.f) {
        return;
    }
    const int step = static_cast<int>(std::clamp(alpha, 0.f, 1.f) * 100.f + 0.5f);
    const std::uint64_t key = (rgb(a) << 32) | (rgb(b) << 8) | step;
    auto it = linears_.find(key);
    if (it == linears_.end()) {
        const D2D1_GRADIENT_STOP stops[2] = {{0.f, cf(a, step / 100.f)},
                                             {1.f, cf(b, step / 100.f)}};
        ID2D1GradientStopCollection* collection = nullptr;
        ID2D1LinearGradientBrush* brush = nullptr;
        if (SUCCEEDED(window_->CreateGradientStopCollection(stops, 2, &collection))) {
            window_->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(), D2D1::Point2F()),
                collection, &brush);
            collection->Release();
        }
        it = linears_.emplace(key, brush).first;
    }
    if (!it->second) {
        return;
    }
    it->second->SetStartPoint(D2D1::Point2F(float(x), float(y)));
    it->second->SetEndPoint(D2D1::Point2F(float(horizontal ? x + w : x),
                                          float(horizontal ? y : y + h)));
    fillShape(x, y, w, h, radius, it->second);
}

void Renderer::roundRectBorder(int x, int y, int w, int h, int radius,
                               Color color, float alpha, float thickness) {
    if (!rt_ || w <= 1 || h <= 1) {
        return;
    }
    const float r = std::max(0.f, std::min(float(radius), std::min(w, h) * 0.5f));
    rt_->DrawRoundedRectangle(
        D2D1::RoundedRect(D2D1::RectF(x + 0.5f, y + 0.5f, x + w - 0.5f, y + h - 0.5f), r, r),
        solid(color, alpha), thickness);
}

void Renderer::glass(int x, int y, int w, int h, int radius, Color tint,
                     float fillAlpha, float borderAlpha, bool shadow) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (shadow) {
        for (int i = 8; i >= 1; --i) {
            roundRectA(x - i + 2, y + 4 + i, w + (i - 2) * 2, h + 2,
                       radius + i, Color{0, 0, 0}, 0.04f);
        }
    }
    roundRectGrad(x, y, w, h, radius, mix(tint, Color{255, 255, 255}, 0.10f),
                  tint, false, fillAlpha);
    roundRectBorder(x, y, w, h, radius, Color{255, 255, 255}, borderAlpha, 1.f);
}

IDWriteTextFormat* Renderer::getFormat(int size, bool bold, bool mono, bool display,
                                       bool italic, bool center) {
    const auto key = std::make_tuple(size, bold, mono, display, italic, center);
    auto it = formats_.find(key);
    if (it != formats_.end()) {
        return it->second;
    }
    const wchar_t* face = display ? L"Oxanium" : (mono ? L"JetBrains Mono" : L"Rajdhani");
    IDWriteTextFormat* format = nullptr;
    if (dwrite_) {
        dwrite_->CreateTextFormat(
            face, fontCollection_,
            bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
            italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, float(std::max(1, size)), L"tr-TR", &format);
    }
    if (format) {
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        format->SetTextAlignment(center ? DWRITE_TEXT_ALIGNMENT_CENTER
                                        : DWRITE_TEXT_ALIGNMENT_LEADING);
    }
    formats_[key] = format;
    return format;
}

void Renderer::drawText(int x, int y, const std::string& value, Color color,
                        int size, bool bold, bool center, bool mono,
                        bool display, bool italic) {
    if (!rt_ || value.empty()) {
        return;
    }
    IDWriteTextFormat* format = getFormat(size, bold, mono, display, italic, center);
    if (!format) {
        return;
    }
    const std::wstring wide = utf8ToWide(value);
    const float left = center ? x - 2000.f : float(x);
    rt_->DrawText(wide.c_str(), static_cast<UINT32>(wide.size()), format,
                  D2D1::RectF(left, float(y), left + 4000.f, y + size * 3.f),
                  solid(color));
}

void Renderer::text(int x, int y, const std::string& value, Color color,
                    int size, bool bold, bool center, bool display,
                    bool italic) {
    drawText(x, y, value, color, size, bold, center, false, display, italic);
}

void Renderer::textMono(int x, int y, const std::string& value, Color color,
                        int size, bool bold, bool center) {
    drawText(x, y, value, color, size, bold, center, true, false, false);
}

void Renderer::crosshair(float x, float y, Color color, int gap, int len,
                         int thickness) {
    const float px = std::round(x);
    const float py = std::round(y);
    const float t = static_cast<float>(std::max(1, thickness));
    lineA(px - gap - len, py, px - gap, py, color, 1.f, t);
    lineA(px + gap, py, px + gap + len, py, color, 1.f, t);
    lineA(px, py - gap - len, px, py - gap, color, 1.f, t);
    lineA(px, py + gap, px, py + gap + len, color, 1.f, t);
    circle(px, py, 1.5f, color, color, 0);
}

bool Renderer::beginBackdrop(int key) {
    if (!window_ || capturing_) {
        return false;
    }
    if (cache_ && cacheKey_ == key) {
        ID2D1Bitmap* bitmap = nullptr;
        if (SUCCEEDED(cache_->GetBitmap(&bitmap))) {
            rt_->DrawBitmap(bitmap);
            bitmap->Release();
        }
        return true;
    }
    release(cache_);
    if (FAILED(window_->CreateCompatibleRenderTarget(&cache_))) {
        return false;  // onbellek yoksa dogrudan ekrana ciz
    }
    cacheKey_ = key;
    cache_->BeginDraw();
    rt_ = cache_;
    capturing_ = true;
    return false;
}

void Renderer::endBackdrop() {
    if (!capturing_) {
        return;
    }
    cache_->EndDraw();
    rt_ = window_;
    capturing_ = false;
    ID2D1Bitmap* bitmap = nullptr;
    if (SUCCEEDED(cache_->GetBitmap(&bitmap))) {
        rt_->DrawBitmap(bitmap);
        bitmap->Release();
    }
}

void Renderer::logo(int x, int y, int size) {
    if (!rt_) {
        return;
    }
    if (!logo_) {
        // 104: 128x128 onceden carpilmis BGRA ham veri (assets/aimhub_mark.raw).
        HRSRC resource = FindResource(nullptr, MAKEINTRESOURCE(104), RT_RCDATA);
        HGLOBAL memory = resource ? LoadResource(nullptr, resource) : nullptr;
        const void* data = memory ? LockResource(memory) : nullptr;
        if (!data || SizeofResource(nullptr, resource) < 128u * 128u * 4u) {
            return;
        }
        window_->CreateBitmap(
            D2D1::SizeU(128, 128), data, 128 * 4,
            D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                     D2D1_ALPHA_MODE_PREMULTIPLIED)),
            &logo_);
    }
    if (logo_) {
        rt_->DrawBitmap(logo_, D2D1::RectF(float(x), float(y), float(x + size),
                                           float(y + size)));
    }
}
