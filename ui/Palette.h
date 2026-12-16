#pragma once

#include "Renderer.h"

// Uygulama genelinde kullanılan tutarlı renk paleti.
namespace Palette {

inline Color bg() { return Color{9, 11, 22}; }
inline Color panel() { return Color{21, 25, 45}; }
inline Color panelHi() { return Color{32, 38, 66}; }
inline Color border() { return Color{54, 61, 94}; }
inline Color borderSoft() { return Color{40, 46, 74}; }
inline Color text() { return Color{242, 245, 249}; }
inline Color sub() { return Color{139, 149, 167}; }
inline Color dim() { return Color{95, 105, 120}; }
inline Color accent() { return Color{79, 227, 193}; }
inline Color accentDim() { return Color{38, 112, 96}; }
inline Color gold() { return Color{251, 191, 36}; }
inline Color red() { return Color{248, 113, 113}; }
inline Color violet() { return Color{139, 108, 255}; }
inline Color blue() { return Color{88, 170, 255}; }
inline Color ink() { return Color{7, 9, 18}; }

}  // namespace Palette
