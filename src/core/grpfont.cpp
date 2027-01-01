#include "core/stdafx.h"
#include "thread.h"
#include "main.h"
#include "memory.h"
#include <array>
#include <cwchar>
#include <list>
#include <memory_resource>
#include <vector>

class AflDIB
{
    static constexpr int InvalidFormat = -1;
    struct Format;
    static Format formats[];

    // The constructor clears this prefix as well. Its original type is unknown.
    BYTE state00[256];

    int format;
    int width, height;
    int imageSize, pitch;
    HDC dc;
    HGDIOBJ previous;
    HBITMAP bitmap;
    BYTE *pixels;

    Format *getFormat(int type);
    bool create(int w, int h, int type);
    int getWidth();

  public:
    AflDIB() noexcept;
    ~AflDIB();

    bool createWithFallback(int w, int h, int type);
    bool release();

    HDC getDC();
    BYTE *getImage();
    int getPitch();

    bool xorAlpha(int lines, int x, int count, int y);

    bool setOutline(
        int lines,
        int x,
        int end,
        DWORD color,
        float radius);
};

#include "grpfont.h"

enum FontIndex
{
    FONT_GOTHIC_8,
    FONT_GOTHIC_10,
    FONT_GOTHIC_12,
    FONT_GOTHIC_14,
    FONT_GOTHIC_16,
    FONT_GOTHIC_18,
    FONT_GOTHIC_20,
    FONT_GOTHIC_22,
    FONT_GOTHIC_24,
    FONT_GOTHIC_30,
    FONT_GOTHIC_32,
    FONT_GOTHIC_16_SB,

    FONT_MINCHO_12,
    FONT_MINCHO_16,
    FONT_MINCHO_20,
    FONT_MINCHO_24,
    FONT_MINCHO_30,
    FONT_MINCHO_32,

    FONT_GOTHIC_15A,
    FONT_GOTHIC_15B,
    FONT_MINCHO_15A,
    FONT_MINCHO_15B,

    FONT_COUNT
};

const float fontSize[FONT_COUNT] =
{
    8,
    10,
    12,
    14,
    16,
    18,
    20,
    22,
    24,
    30,
    32,
    16,
    12,
    16,
    20,
    24,
    30,
    32,
    15,
    15,
    15,
    15,
};

static bool meiryo;
static bool yuGothic;
static bool yuMincho;
static std::array<HFONT, FONT_COUNT> g_Fonts;
static bool *fontFound;

void finishFonts()
{
    for (auto &font : g_Fonts)
    {
        DeleteObject(font);
    }
}

struct AflDIB::Format
{
    int type;
    int bits;
    DWORD alpha;
    DWORD red;
    DWORD green;
    DWORD blue;
};

AflDIB::Format AflDIB::formats[] =
{
    {
        D3DFMT_X8R8G8B8,
        32,
        0,
        0xff0000,
        0xff00,
        0xff,
    },

    {
        D3DFMT_A8R8G8B8,
        32,
        0xff000000,
        0xff0000,
        0xff00,
        0xff,
    },

    {
        D3DFMT_X1R5G5B5,
        16,
        0,
        0x7c00,
        0x03e0,
        0x1f,
    },

    {
        D3DFMT_R5G6B5,
        16,
        0,
        0xf800,
        0x07e0,
        0x1f,
    },

    {
        D3DFMT_A1R5G5B5,
        16,
        0x8000,
        0x7c00,
        0x03e0,
        0x1f,
    },

    {
        D3DFMT_A4R4G4B4,
        16,
        0xf000,
        0x0f00,
        0x00f0,
        0x0f,
    },

    {
        InvalidFormat,
        0,
        0,
        0,
        0,
        0,
    },
};

struct OutlineSettings
{
    float scale;
    int unknown04;
};

static OutlineSettings outlineSettings = {1.0f, 1};

AflDIB::AflDIB() noexcept
{
    std::memset(this, 0, sizeof(*this));
    format = InvalidFormat;
    width = 0;
    height = 0;
    dc = nullptr;
    bitmap = nullptr;
    previous = nullptr;
    pixels = nullptr;
}

AflDIB::~AflDIB()
{
    release();
}

HDC AflDIB::getDC()
{
    return dc;
}

BYTE *AflDIB::getImage()
{
    return pixels;
}

int AflDIB::getPitch()
{
    return pitch;
}

int AflDIB::getWidth()
{
    return width;
}

AflDIB::Format *AflDIB::getFormat(int type)
{
    int i;

    for (i = 0; formats[i].type != InvalidFormat && formats[i].type != type; ++i)
    {
    }

    if (type == InvalidFormat)
    {
        return nullptr;
    }

    return &formats[i];
}

bool AflDIB::create(int w, int h, int type)
{
    release();
    BITMAPV4HEADER info = {};

    auto desc = getFormat(type);

    if (!desc)
    {
        return false;
    }

    int stride = (w * desc->bits / 8 + 3) / 4 * 4;

    info.bV4Size = sizeof(info);
    info.bV4Width = w;
    // A top-down DIB with one extra scan line.
    info.bV4Height = -(h + 1);
    info.bV4Planes = 1;
    info.bV4BitCount = WORD(desc->bits);
    info.bV4SizeImage = h * stride;

    if (type != D3DFMT_X1R5G5B5 && type != D3DFMT_X8R8G8B8)
    {
        info.bV4V4Compression = BI_BITFIELDS;
        info.bV4RedMask = desc->red;
        info.bV4GreenMask = desc->green;
        info.bV4BlueMask = desc->blue;
        info.bV4AlphaMask = desc->alpha;
    }

    void *data = nullptr;

    auto dib = CreateDIBSection(
        nullptr,
        (BITMAPINFO *)&info,
        DIB_RGB_COLORS,
        &data,
        nullptr,
        0);
    if (!dib)
    {
        return false;
    }

    auto target = CreateCompatibleDC(nullptr);

    auto old = SelectObject(target, dib);

    dc = target;
    bitmap = dib;
    pixels = (BYTE *)data;
    imageSize = info.bV4SizeImage;
    previous = old;
    width = w;
    height = h;
    format = type;
    pitch = stride;

    switch (format)
    {
        case D3DFMT_A8R8G8B8:
        {
            auto p = (DWORD *)data;

            DWORD black = 0xff000000;

            for (int i = 0; i < imageSize; i += 4, ++p)
            {
                *p = black;
            }

            break;
        }

        case D3DFMT_A4R4G4B4:
        {
            auto p = (WORD *)data;
            WORD black = 0xf000;

            for (int i = 0; i < imageSize; i += 2, ++p)
            {
                *p = black;
            }

            break;
        }
    }

    return true;
}

bool AflDIB::createWithFallback(int w, int h, int type)
{
    if (create(w, h, type))
    {
        return true;
    }

    if (type == D3DFMT_A1R5G5B5 || type == D3DFMT_A4R4G4B4)
    {
        return create(w, h, D3DFMT_A8R8G8B8);
    }

    if (type == D3DFMT_R5G6B5)
    {
        return create(w, h, D3DFMT_X8R8G8B8);
    }

    return false;
}

bool AflDIB::release()
{
    if (dc)
    {
        SelectObject(dc, previous);
        DeleteDC(dc);
        DeleteObject(bitmap);
        format = InvalidFormat;
        width = 0;
        height = 0;
        dc = nullptr;
        bitmap = nullptr;
        previous = nullptr;
        pixels = nullptr;

        return true;
    }

    return false;
}

SIZE getTextSize(const char *text, int font)
{
    HFONT face = g_Fonts[font];
    wchar_t wide[257] = {};
    MultiByteToWideChar(932, 0, text, -1, wide, 256);

    HDC dc = GetDC(g_Main.getWindow());
    HGDIOBJ old = SelectObject(dc, face);

    int count = int(wcslen(wide));
    SIZE size;
    GetTextExtentPoint32W(dc, wide, count, &size);
    size.cx += 4;
    size.cy += 4;
    SelectObject(dc, old);

    return size;
}

void setOutlineScale(float scale)
{
    outlineSettings.scale = scale;
}

static int CALLBACK
EnumFont(const LOGFONT *, const TEXTMETRIC *, DWORD, LPARAM)
{
    *fontFound = true;

    return 1;
}

struct FontColor
{
    union {
        DWORD value;
        struct
        {
            BYTE b;
            BYTE g;
            BYTE r;
            BYTE a;
        };
    };
    FontColor(DWORD c) : value(c)
    {
    }
};

struct FontColor4
{
    union {
        WORD value = 0;
        struct
        {
            WORD b : 4;
            WORD g : 4;
            WORD r : 4;
            WORD a : 4;
        };
    };
};

struct FontColor5
{
    WORD b : 5;
    WORD g : 5;
    WORD r : 5;
    WORD a : 1;
};

bool AflDIB::xorAlpha(int lines, int x, int count, int)
{
    int bytes = getPitch() * lines;

    auto data = getImage();

    switch (format)
    {
        case D3DFMT_A8R8G8B8:
        {
            for (int y = 0; y < lines; ++y)
            {
                auto p = (FontColor *)data + y * getWidth();
                p += x;

                for (int i = 0; i < count; ++i, ++p)
                {
                    p->a ^= 0xff;
                }
            }

            break;
        }

        case D3DFMT_A1R5G5B5:
        {
            auto p = (FontColor5 *)data;

            for (int i = 0; i < bytes; i += 2, ++p)
            {
                p->a ^= 1;

                if (p->a)
                {
                    // Retain the color of an opaque pixel.
                }
                else
                {
                    p->r = 0;
                    p->g = 0;
                    p->b = 0;
                }
            }

            break;
        }

        case D3DFMT_A4R4G4B4:
        {
            auto p = (FontColor4 *)data;

            for (int y = 0; y < lines; ++y)
            {
                p = (FontColor4 *)data + y * getWidth();
                p += x;

                for (int i = 0; i < count; ++i, ++p)
                {
                    p->a ^= 0xf;
                }
            }

            break;
        }

        default:
        {
            return false;
        }
    }

    return true;
}

// Both color formats use the same quarter circle of offsets.
#define OUTLINE_OFFSETS()                                              \
    float square = radius * radius;                                    \
    std::pmr::vector<std::array<int, 2>> offsets;                      \
                                                                       \
    for (int i = 0; i < int(square); ++i)                              \
    {                                                                  \
        for (int j = 0; j < int(square); ++j)                          \
        {                                                              \
            if (i * i + j * j < square && (i || j))                    \
            {                                                          \
                offsets.push_back({i, j});                             \
            }                                                          \
        }                                                              \
    }

// Test both signs on each axis against the unmodified image.
#define FIND_OUTLINE(stride, opaque, found)                            \
    for (auto &pair : offsets)                                         \
    {                                                                  \
        int dx = pair[0];                                              \
        int dy = pair[1];                                              \
                                                                       \
        if (col - dx >= 0 && row - dy >= 0)                            \
        {                                                              \
            p = &source[(row - dy) * stride + (col - dx)];             \
                                                                       \
            if (p->a != opaque)                                        \
            {                                                          \
                goto found;                                            \
            }                                                          \
        }                                                              \
                                                                       \
        if (col + dx < getWidth() && row - dy >= 0)                    \
        {                                                              \
            p = &source[(row - dy) * stride + (col + dx)];             \
                                                                       \
            if (p->a != opaque)                                        \
            {                                                          \
                goto found;                                            \
            }                                                          \
        }                                                              \
                                                                       \
        if (col - dx >= 0 && row + dy < lines)                         \
        {                                                              \
            p = &source[(row + dy) * stride + (col - dx)];             \
                                                                       \
            if (p->a != opaque)                                        \
            {                                                          \
                goto found;                                            \
            }                                                          \
        }                                                              \
                                                                       \
        if (col + dx < getWidth() && row + dy < lines)                 \
        {                                                              \
            p = &source[(row + dy) * stride + (col + dx)];             \
                                                                       \
            if (p->a != opaque)                                        \
            {                                                          \
                goto found;                                            \
            }                                                          \
        }                                                              \
    }

bool AflDIB::setOutline(
    int lines,
    int x,
    int end,
    DWORD color,
    float radius)
{
    int bytes = getPitch() * lines;

    auto data = getImage();

    auto copy = NEW_ARRAY(u_char, bytes);
    std::memcpy(copy, data, bytes);
    switch (format)
    {
    case D3DFMT_A8R8G8B8: {
        OUTLINE_OFFSETS()
        auto source = (FontColor *)copy;
        FontColor c(color);
        const int pixelSize = 4;
        int stride = getPitch() / pixelSize;
        c.a ^= 0xff;
        for (int row = 0, offset = 0; row < lines;
             ++row, offset += getPitch())
        {
            auto dest = (FontColor *)(data + (offset + x * pixelSize));
            for (int col = x; col < end; ++col, ++dest)
            {
                if (!dest->a)
                {
                    continue;
                }
                FontColor *p;
                FIND_OUTLINE(stride, 255, found32)
                dest->r = c.r;
                dest->g = c.g;
                dest->b = c.b;
                continue;
            found32:
                *dest = c;
            }
        }
    }
    break;
    case D3DFMT_A4R4G4B4: {
        OUTLINE_OFFSETS()
        auto source = (FontColor4 *)copy;
        FontColor c(color);
        FontColor4 edge;
        edge.r = c.r >> 4;
        edge.g = c.g >> 4;
        edge.b = c.b >> 4;
        edge.a = (c.a >> 4) ^ 15;
        for (int row = 0; row < lines; ++row)
        {
            auto dest = (FontColor4 *)(data + getPitch() * row) + x;
            for (int col = x; col < end; ++col, ++dest)
            {
                FontColor4 *p = &source[getPitch() * row / 2 + col];
                FIND_OUTLINE(getPitch() / 2, 15, found16)
                dest->r = edge.r;
                dest->g = edge.g;
                dest->b = edge.b;
                continue;
            found16:
                *dest = edge;
            }
        }
    }
    break;
    }
    DELETE_OBJECT(copy);
    return true;
}

#undef FIND_OUTLINE
#undef OUTLINE_OFFSETS

void setupFonts()
{
    const wchar_t *face[2];
    HDC dc = GetDC(nullptr);
    LOGFONT font = {};
    fontFound = &meiryo;
    wcscpy_s(font.lfFaceName, LF_FACESIZE, L"メイリオ");
    EnumFontFamiliesEx(dc, &font, EnumFont, 0, 0);
    fontFound = &yuMincho;
    wcscpy_s(font.lfFaceName, LF_FACESIZE, L"游明朝");
    EnumFontFamiliesEx(dc, &font, EnumFont, 0, 0);

    if (yuGothic)
    {
        face[0] = L"游ゴシック";
        g_Fonts[FONT_GOTHIC_8] =
            CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_10] =
            CreateFont(30, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_12] =
            CreateFont(36, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_14] =
            CreateFont(42, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16] =
            CreateFont(48, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_18] =
            CreateFont(54, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_20] =
            CreateFont(60, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_22] =
            CreateFont(66, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_24] =
            CreateFont(72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_30] =
            CreateFont(90, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_32] =
            CreateFont(96, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16_SB] =
            CreateFont(48, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);
    }
    else if (meiryo)
    {
        face[0] = L"メイリオ";
        g_Fonts[FONT_GOTHIC_12] =
            CreateFont(36, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_14] =
            CreateFont(42, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16] =
            CreateFont(48, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_18] =
            CreateFont(54, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_20] =
            CreateFont(60, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_22] =
            CreateFont(66, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_24] =
            CreateFont(72, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_30] =
            CreateFont(90, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_32] =
            CreateFont(96, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16_SB] =
            CreateFont(48, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);
    }
    else
    {
        face[0] = defaultFace;
        g_Fonts[FONT_GOTHIC_12] =
            CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_14] =
            CreateFont(28, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16] =
            CreateFont(32, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_18] =
            CreateFont(36, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_20] =
            CreateFont(40, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_22] =
            CreateFont(44, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_24] =
            CreateFont(48, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_30] =
            CreateFont(60, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_32] =
            CreateFont(64, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);

        g_Fonts[FONT_GOTHIC_16_SB] =
            CreateFont(32, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, SHIFTJIS_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY,
                       FIXED_PITCH | FF_ROMAN, face[0]);
    }
    if (yuMincho)
    {
        face[1] = L"Yu Mincho";
    }
    else
    {
        face[1] = L"ＭＳ 明朝";
    }
    ReleaseDC(nullptr, dc);

    g_Fonts[FONT_MINCHO_16] = CreateFont(32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_20] = CreateFont(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_24] = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_30] = CreateFont(60, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_32] = CreateFont(64, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_15A] = CreateFont(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_MINCHO_15B] = CreateFont(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[1]);

    g_Fonts[FONT_GOTHIC_15A] = CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[0]);

    g_Fonts[FONT_GOTHIC_15B] = CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             PROOF_QUALITY, FIXED_PITCH | FF_ROMAN, face[0]);
}

static std::pmr::list<std::function<void()>> g_FontQueue;

SIZE grpPrint(const RECT *rect, int x, DWORD color, DWORD edge, const char *text,
              IDirect3DTexture9 *texture, int font, int spacing, int outline,
              bool *complete, std::function<void()> callback)
{
    std::lock_guard textLock(g_Mutex.getMutex(LOCK_TEXT));
    HFONT face = g_Fonts[font];
    float radius = 2;
    int y = 2;
    auto dib = NEW_OBJECT(AflDIB);
    switch (font) {
    default:
    case FONT_GOTHIC_8:
    case FONT_GOTHIC_22:
    case FONT_GOTHIC_16_SB: radius = 2; y = 3; break;
    case FONT_GOTHIC_10: radius = 2; y = 3; break;
    case FONT_GOTHIC_12: radius = 2; y = 3; break;
    case FONT_GOTHIC_14: radius = 2; y = 3; break;
    case FONT_GOTHIC_16: radius = 2.5f; y = 3; break;
    case FONT_GOTHIC_18: radius = 2.5f; y = 3; break;
    case FONT_GOTHIC_20:
    case FONT_GOTHIC_24: radius = 3; y = 3; break;
    case FONT_GOTHIC_30: radius = 3.5f; y = 3; break;
    case FONT_GOTHIC_32: radius = 4; y = 4; break;
    case FONT_MINCHO_12:
    case FONT_MINCHO_16: radius = 2; y = 6; break;
    case FONT_MINCHO_20: radius = 3; y = 6; break;
    case FONT_MINCHO_24: radius = 3; y = 6; break;
    case FONT_MINCHO_30: radius = 4; y = 6; break;
    case FONT_MINCHO_32: radius = 4; y = 6; break;
    case FONT_GOTHIC_15A:
    case FONT_GOTHIC_15B: radius = 2; y = 2; break;
    case FONT_MINCHO_15A: radius = 3; y = 7; break;
    case FONT_MINCHO_15B: radius = 3; y = 7; break;
    }
    radius *= outlineSettings.scale;
    outlineSettings.scale = 1;
    wchar_t wide[257] = {};
    MultiByteToWideChar(932, 0, text, -1, wide, 256);
    int width = rect->right - rect->left + int(radius) + 3;
    int height = rect->bottom - rect->top + int(radius) + 3;
    dib->createWithFallback(width, height + 6, D3DFMT_A8R8G8B8);
    HDC dc = dib->getDC();
    auto old = SelectObject(dc, face);
    BYTE red = (color >> 16) & 255;
    BYTE green = (color >> 8) & 255;
    BYTE blue = color & 255;
    auto rgb = RGB(red,green,blue);
    SetBkMode(dc, TRANSPARENT);
    int length = int(wcslen(wide));
    SIZE size;
    GetTextExtentPoint32W(dc, wide, length, &size);
    if (!spacing) {
        x += 2;
        SetTextColor(dc, rgb);
        if (outline) {
            TextOutW(dc,x,y,wide,length);
            dib->setOutline(height + 6, 0, width, edge, radius);
        }
        TextOutW(dc,x,y,wide,length);
    }
    else {
        int left = x;
        wchar_t ch[2] = {};
        SetTextColor(dc, rgb);
        if (outline) {
            for (int i = 0; i < length; ++i) {
                ch[0] = wide[i];
                ch[1] = 0;
                TextOutW(dc,left,y,ch,1);
                left += spacing;
            }
            dib->setOutline(height + 6, 0, width, edge, radius);
        }
        left = x;
        for (int i = 0; i < length; ++i) {
            ch[0] = wide[i];
            ch[1] = 0;
            TextOutW(dc,left,y,ch,1);
            left += spacing;
        }
    }
    SelectObject(dc,old);
    dib->xorAlpha(height + 6, 0, width, 0);
    SelectObject(dc,old);
    {
        std::lock_guard fontLock(g_Mutex.getMutex(LOCK_FONT));
        RECT dest = *rect;
        RECT src = {0, 0, dest.right - dest.left, dest.bottom - dest.top};
        if (src.right > 1024)
            src.right = 1024;
        if (meiryo && font != FONT_GOTHIC_15B && font != FONT_GOTHIC_15A) {
            src.top += 6;
            src.bottom += 6;
        }
        g_FontQueue.push_back([dib = std::move(dib), texture, dest, src, complete, callback]() {
            IDirect3DSurface9 *surface;
            D3DLOCKED_RECT lock;
            texture->GetSurfaceLevel(0, &surface);
            surface->LockRect(&lock, &dest, 0);
            auto out = (BYTE *)lock.pBits;
            auto in = dib->getImage();
            in += dib->getPitch() * src.top;
            for (int i = 0; i < dest.bottom - dest.top; ++i) {
                std::memcpy(out, in + src.left, (src.right - src.left) * 4);
                out += lock.Pitch;
                in += dib->getPitch();
            }
            surface->UnlockRect();
            if (surface) {
                surface->Release();
                surface = nullptr;
            }
            dib->release();
            DELETE_OBJECT_NO_CLEAR(dib);
            if (complete)
                *complete = true;
            if (callback)
                callback();
        });
    }
    return size;
}

void grpPrintQueue()
{
    if (g_FontQueue.size())
    {
        std::lock_guard textLock(g_Mutex.getMutex(LOCK_TEXT));

        std::lock_guard fontLock(g_Mutex.getMutex(LOCK_FONT));
        std::function<void()> fn;
        fn = g_FontQueue.front();
        g_FontQueue.erase(g_FontQueue.begin());
        fn();
    }
}
