#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>

#include <cstdint>
#include <map>
#include <string>
#include <tuple>
#include <vector>

struct Color {
    unsigned char r = 255;
    unsigned char g = 255;
    unsigned char b = 255;
};

// Direct2D + DirectWrite cizim katmani (ekran karti hizlandirmali).
class Renderer {
public:
    Renderer(HWND hwnd, int width, int height);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void resize(int width, int height);
    void begin();
    void end();

    void clear(Color color);
    void fillRect(int x, int y, int w, int h, Color color);
    void rect(int x, int y, int w, int h, Color color, int thickness = 1);
    void line(int x1, int y1, int x2, int y2, Color color, int thickness = 1);
    void circle(float cx, float cy, float r, Color fill, Color outline, int outlineWidth = 1);
    void ring(float cx, float cy, float r, Color color, int width = 1);
    void target(float cx, float cy, float r, Color color, bool highlighted = false);
    void sphere(float cx, float cy, float r, Color color, bool highlighted = false);
    void bar(int x, int y, int w, int h, float fraction, Color color);
    void panel(int x, int y, int w, int h, Color fill, Color border);
    void card(int x, int y, int w, int h, int radius, Color fill,
              Color border, bool shadow = true);
    void accentLine(int x, int y, int w, Color color, int thickness = 2);
    void chip(int x, int y, int w, int h, const std::string& label,
              Color text, Color fill, Color border);
    void text(int x, int y, const std::string& value, Color color,
              int size = 16, bool bold = false, bool center = false,
              bool display = false, bool italic = false);
    void textMono(int x, int y, const std::string& value, Color color,
                  int size = 16, bool bold = false, bool center = false);
    void crosshair(float x, float y, Color color, int gap, int len, int thickness);

    // --- Modern katman: kenar yumuşatmalı, yarı saydam, gradyanlı çizimler ---
    void polygon(const D2D1_POINT_2F* points, int count, Color color);
    // alpha: 0 (görünmez) .. 1 (opak)
    void fillRectA(int x, int y, int w, int h, Color color, float alpha);
    void roundRectA(int x, int y, int w, int h, int radius, Color color,
                    float alpha);
    // Dikey (horizontal=false) veya yatay gradyanlı yuvarlak dikdörtgen.
    void roundRectGrad(int x, int y, int w, int h, int radius, Color a,
                       Color b, bool horizontal, float alpha = 1.f);
    void roundRectBorder(int x, int y, int w, int h, int radius, Color color,
                         float alpha, float thickness = 1.f);
    // Yumuşak radyal parlama (merkezde alpha, kenarda 0).
    void glow(float cx, float cy, float r, Color color, float alpha);
    void circleA(float cx, float cy, float r, Color color, float alpha);
    void ringA(float cx, float cy, float r, Color color, float alpha,
               float width = 1.f);
    void lineA(float x1, float y1, float x2, float y2, Color color,
               float alpha, float width = 1.f);
    // Arka plan önbelleği: pahalı gradyan/parlama katmanı bir kez çizilir,
    // sonraki karelerde tek BitBlt ile kopyalanır. true dönerse önbellekten
    // kopyalandı (çizim gerekmez); false dönerse çizim önbelleğe yapılır ve
    // endBackdrop() ile bitirilmelidir.
    bool beginBackdrop(int key);
    void endBackdrop();
    // Gerçek AimHub logosu (şeffaf hedef sembolü, exe içine gömülü).
    void logo(int x, int y, int size);
    // Cam panel: yarı saydam dolgu + ince parlak kenar + yumuşak gölge.
    void glass(int x, int y, int w, int h, int radius, Color tint,
               float fillAlpha, float borderAlpha, bool shadow = true);

    static Color shade(Color color, float factor);
    static Color mix(Color a, Color b, float t);

private:
    void initText();
    void createTarget();
    void releaseTarget();
    IDWriteTextFormat* getFormat(int size, bool bold, bool mono, bool display,
                                 bool italic, bool center);
    void drawText(int x, int y, const std::string& value, Color color,
                  int size, bool bold, bool center, bool mono,
                  bool display, bool italic);
    ID2D1SolidColorBrush* solid(Color color, float alpha = 1.f);
    ID2D1RadialGradientBrush* radial(std::uint64_t key,
                                     const D2D1_GRADIENT_STOP* stops, UINT count);
    void fillShape(int x, int y, int w, int h, int radius, ID2D1Brush* brush);

    HWND hwnd_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    ID2D1Factory* factory_ = nullptr;
    ID2D1HwndRenderTarget* window_ = nullptr;
    ID2D1RenderTarget* rt_ = nullptr;              // o anki cizim hedefi
    ID2D1BitmapRenderTarget* cache_ = nullptr;     // arka plan onbellegi
    ID2D1SolidColorBrush* solid_ = nullptr;
    ID2D1Bitmap* logo_ = nullptr;
    std::map<std::uint64_t, ID2D1RadialGradientBrush*> radials_;
    std::map<std::uint64_t, ID2D1LinearGradientBrush*> linears_;
    int cacheKey_ = -1;
    bool capturing_ = false;
    IDWriteFactory* dwrite_ = nullptr;
    IDWriteFontCollection* fontCollection_ = nullptr;
    IDWriteFontFileLoader* fileLoader_ = nullptr;
    IDWriteFontCollectionLoader* collectionLoader_ = nullptr;
    std::map<std::tuple<int, bool, bool, bool, bool, bool>, IDWriteTextFormat*> formats_;
};
