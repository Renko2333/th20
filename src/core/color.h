#pragma once
#include "vector.h"
#include <windows.h>

struct EffectColor {
    union { DWORD value = 0; ColorChannels rgba; };
    EffectColor() = default;
    EffectColor(DWORD c) noexcept : value(c) {}
    DWORD Get() { return value; }
    DWORD operator=(DWORD c) { return value = c; }
    void RGBMix(const EffectColor &other) {
        rgba.r = BYTE((DWORD(rgba.r) + other.rgba.r) >> 1);
        rgba.g = BYTE((DWORD(rgba.g) + other.rgba.g) >> 1);
        rgba.b = BYTE((DWORD(rgba.b) + other.rgba.b) >> 1);
    }
};
