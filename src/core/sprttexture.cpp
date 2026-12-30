#include "core/stdafx.h"
#include "sprtlib.h"

struct PixelA8R8G8B8 { BYTE b, g, r, a; };
struct PixelA1R5G5B5 { WORD b : 5, g : 5, r : 5, a : 1; };
struct PixelA4R4G4B4 { WORD b : 4, g : 4, r : 4, a : 4; };
struct PixelA8R3G3B2 { WORD b : 2, g : 3, r : 3, a : 8; };

template<class Pixel>
void AddPixel(unsigned *rgb, Pixel *pixel, unsigned *count)
{
    if (!rgb)
        return;
    if (pixel->a) {
        rgb[0] += pixel->r;
        rgb[1] += pixel->g;
        rgb[2] += pixel->b;
        ++*count;
    }
}

// Color transparent texels from their non-transparent axial neighbors.
// Alpha stays at zero, so subsequent samples never propagate the new colors.
#define FILL_TRANSPARENT(Pixel)                                                      \
    {                                                                                \
        unsigned rgb[3] = {};                                                        \
        for (unsigned y = 0; y < desc.Height; ++y) {                                 \
            Pixel *p = (Pixel *)((BYTE *)locked.pBits + locked.Pitch * y);            \
            for (unsigned x = 0; x < desc.Width; ++x) {                              \
                if (!p[0].a) {                                                       \
                    rgb[0] = rgb[1] = rgb[2] = 0;                                    \
                    unsigned count = 0;                                              \
                    if (x > 0) AddPixel(rgb, &p[-1], &count);                         \
                    if (x < desc.Width - 1) AddPixel(rgb, &p[1], &count);              \
                    if (y > 0) AddPixel(rgb, &p[-locked.Pitch / int(sizeof(Pixel))], &count); \
                    if (y < desc.Height - 1) AddPixel(rgb, &p[locked.Pitch / int(sizeof(Pixel))], &count); \
                    if (count > 1) {                                                 \
                        rgb[0] /= count;                                              \
                        rgb[1] /= count;                                              \
                        rgb[2] /= count;                                              \
                    }                                                                \
                    p[0].r = BYTE(rgb[0]);                                           \
                    p[0].g = BYTE(rgb[1]);                                           \
                    p[0].b = BYTE(rgb[2]);                                           \
                }                                                                    \
                ++p;                                                                 \
            }                                                                        \
        }                                                                            \
    }

void SprtCtrlInf::updateTexture(IDirect3DTexture9 *tex)
{
    IDirect3DSurface9 *surface = nullptr;
    tex->GetSurfaceLevel(0, &surface);
    if (!surface)
        return;
    D3DSURFACE_DESC desc;
    surface->GetDesc(&desc);
    D3DLOCKED_RECT locked;
    surface->LockRect(&locked, nullptr, 0);
    switch (desc.Format) {
    case D3DFMT_UNKNOWN:
    case D3DFMT_A8R8G8B8:
        FILL_TRANSPARENT(PixelA8R8G8B8);
        break;
    case D3DFMT_A1R5G5B5:
        FILL_TRANSPARENT(PixelA1R5G5B5);
        break;
    case D3DFMT_A4R4G4B4:
        FILL_TRANSPARENT(PixelA4R4G4B4);
        break;
    case D3DFMT_A8R3G3B2:
        FILL_TRANSPARENT(PixelA8R3G3B2);
        break;
    }
    surface->UnlockRect();
    surface->Release();
}
#undef FILL_TRANSPARENT
