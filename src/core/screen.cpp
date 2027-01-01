#include "core/stdafx.h"
#include "screen.h"
#include "main.h"
#include "random.h"
#include "sprtlib.h"
#include "task.h"
#include "timer.h"
#include "vector.h"
#include "../game/field.h"
#include "../game/game.h"
#include "../game/mother.h"

struct ScreenRect {
    float left, top, right, bottom;
};

class ScreenInf : public TaskInf {
    struct ScreenVertex {
        FVector position;
        float rhw = 0;
        unsigned color = 0;
    };

public:
    ScreenEffect type = SCREEN_FADE_IN_ALL;
    int state14 = 0;
    int alpha = 0;
    union {
        struct { int a, b, c; unsigned d; } args = {0, 0, 0, 0};
        struct { int duration, color; } fade;
        struct { int duration, count, color; } flash;
        struct { int duration, start, end; } linear;
        struct { int amplitude, rise, hold; unsigned fall; } shake;
    };
    int closing = 0;
    CTimer timer;
    int slot = 0;

    ScreenInf() noexcept;
    ~ScreenInf() override;
    void Init(ScreenEffect effect, int a, int b, int c, int d, int priority);
    static void DrawRect(const ScreenRect &rect, unsigned color);
};

int g_CancelScreen;
static ScreenInf g_Screen;

ScreenInf::ScreenInf() noexcept
{
    DebugPrint("initialize ScreenInf\n");
}

#define SCREEN(p) static_cast<ScreenInf *>(p)

static int screenCalcFadeIn(void *p)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (SCREEN(p)->fade.duration)
    {
        SCREEN(p)->alpha =
            int(255.0f -
                SCREEN(p)->timer.GetFloat() * 255.0f / SCREEN(p)->fade.duration);
        if (SCREEN(p)->alpha < 0)
        {
            SCREEN(p)->alpha = 0;
        }
    }

    if (SCREEN(p)->timer >= SCREEN(p)->fade.duration)
    {
        return FUNC_FINISH;
    }
    SCREEN(p)->timer++;

    return FUNC_NEXT;
}

static int screenCalcFadeInHalf(void *p)
{
    if (!SCREEN(p)->closing)
    {
        if (SCREEN(p)->fade.duration && SCREEN(p)->timer <= SCREEN(p)->fade.duration)
        {
            SCREEN(p)->alpha = int(
                SCREEN(p)->timer.GetFloat() * 128.0f / SCREEN(p)->fade.duration);
        }
    }
    else
    {
        if (SCREEN(p)->timer <= 8)
        {
            SCREEN(p)->alpha =
                128 - int(SCREEN(p)->timer.GetFloat() * 128.0f / 8.0f);
        }
        else
        {
            return FUNC_FINISH;
        }
    }
    SCREEN(p)->timer++;

    return FUNC_NEXT;
}

static int screenCalcFadeOut(void *p)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (SCREEN(p)->fade.duration)
    {
        if (SCREEN(p)->timer < SCREEN(p)->fade.duration)
        {
            SCREEN(p)->alpha = int(
                SCREEN(p)->timer.GetFloat() * 255.0f / SCREEN(p)->fade.duration);
        }
        else
        {
            SCREEN(p)->alpha = 255;
        }

        if (SCREEN(p)->alpha < 0)
        {
            SCREEN(p)->alpha = 0;
        }
    }

    if (SCREEN(p)->timer >= SCREEN(p)->fade.duration + 2)
    {
        return FUNC_FINISH;
    }

    if (!g_Game || !g_Game->isPaused())
    {
        SCREEN(p)->timer++;
    }
    return FUNC_NEXT;
}

static int screenCalcFlash(void *p)
{
    unsigned alpha =
        (static_cast<unsigned>(SCREEN(p)->flash.color) >> 24) & 0xff;
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (SCREEN(p)->timer < SCREEN(p)->flash.duration)
    {
        SCREEN(p)->alpha = alpha - int(SCREEN(p)->timer.GetFloat() * alpha /
                                      SCREEN(p)->flash.duration);
        if (SCREEN(p)->alpha < 0)
        {
            SCREEN(p)->alpha = 0;
        }
    }
    else
    {
        SCREEN(p)->alpha = 0;
        // Keep args active when updating the flash count.
        SCREEN(p)->args.b--;
        if (SCREEN(p)->flash.count <= 0)
        {
            return FUNC_FINISH;
        }
        SCREEN(p)->timer = 0;
    }
    SCREEN(p)->timer++;

    return FUNC_NEXT;
}

static int screenCalcHold(void *p)
{
    SCREEN(p)->alpha = 255;
    if (SCREEN(p)->timer >= SCREEN(p)->fade.duration)
    {
        return FUNC_FINISH;
    }
    SCREEN(p)->timer++;

    return FUNC_NEXT;
}

static int screenFinish(void *p)
{
    DELETE_OBJECT_NO_CLEAR(SCREEN(p));
    p = nullptr;
    return 0;
}

static int screenCalcShake(void *p)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (g_Game)
    {
        if (g_Game->isPaused() || g_Game->isStopped() ||
            g_Game->state.suspended || g_Game->state.bit5 ||
            g_Game->state.clear)
        {
            return FUNC_NEXT;
        }
    }
    else
    {
        return FUNC_NEXT;
    }
    SCREEN(p)->timer++;
    float magnitude;
    if (SCREEN(p)->timer < SCREEN(p)->shake.rise)
    {
        magnitude = SCREEN(p)->timer.GetFloat() / SCREEN(p)->shake.rise;
    }
    else if (SCREEN(p)->timer.Get() < SCREEN(p)->shake.rise + SCREEN(p)->shake.hold)
    {
        magnitude = 1.0f;
    }
    else if (
        SCREEN(p)->timer.Get() <
        int(SCREEN(p)->shake.rise + SCREEN(p)->shake.hold + SCREEN(p)->shake.fall))
    {
        magnitude = float(SCREEN(p)->shake.rise + SCREEN(p)->shake.hold +
                          SCREEN(p)->shake.fall - SCREEN(p)->timer.Get()) /
                    float(SCREEN(p)->shake.fall);
    }
    else
    {
        return FUNC_FINISH;
    }
    magnitude = SCREEN(p)->shake.amplitude * magnitude;
    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[SCREEN(p)->slot].x = 0;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = 0;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = 0;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[SCREEN(p)->slot].x = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[SCREEN(p)->slot].x = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = scaled;

            break;
        }
    }

    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[SCREEN(p)->slot].y = 0;
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = 0;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = 0;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[SCREEN(p)->slot].y = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[SCREEN(p)->slot].y = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = scaled;

            break;
        }
    }
    return FUNC_NEXT;
}

static int screenCalcShakeAlways(void *p)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }
    SCREEN(p)->timer++;
    if (SCREEN(p)->timer >= SCREEN(p)->linear.duration)
    {
        return FUNC_FINISH;
    }
    float magnitude =
        SCREEN(p)->timer.GetFloat() * (SCREEN(p)->linear.end - SCREEN(p)->linear.start);
    magnitude /= SCREEN(p)->linear.duration;
    magnitude = SCREEN(p)->linear.start + magnitude;
    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[0].x = 0;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = 0;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = 0;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[0].x = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[0].x = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].x = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].x = scaled;

            break;
        }
    }

    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = 0;
            g_Mother.camera[3].shift[2].y = 0;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = 0;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[0].y = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[0].y = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[0].shift[SCREEN(p)->slot].y = scaled;
            g_Mother.camera[5].shift[SCREEN(p)->slot].y = scaled;

            break;
        }
    }
    return FUNC_NEXT;
}

void ScreenInf::DrawRect(const ScreenRect &rect, unsigned color)
{
    g_Sprt->flush();
    ScreenVertex vertices[4];
    vertices[0].position = FVector(rect.left, rect.top, 0);
    vertices[1].position = FVector(rect.right, rect.top, 0);
    vertices[2].position = FVector(rect.left, rect.bottom, 0);
    vertices[3].position = FVector(rect.right, rect.bottom, 0);
    vertices[0].position.x += g_Sprt->offsetX;
    vertices[0].position.y += g_Sprt->offsetY;
    vertices[1].position.x += g_Sprt->offsetX;
    vertices[1].position.y += g_Sprt->offsetY;
    vertices[2].position.x += g_Sprt->offsetX;
    vertices[2].position.y += g_Sprt->offsetY;
    vertices[3].position.x += g_Sprt->offsetX;
    vertices[3].position.y += g_Sprt->offsetY;
    vertices[0].rhw = vertices[1].rhw = vertices[2].rhw =
        vertices[3].rhw = 1.0f;
    vertices[0].color = vertices[1].color = vertices[2].color =
        vertices[3].color = color;

    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_ALPHAOP,
        D3DTOP_SELECTARG1);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_COLOROP,
        D3DTOP_SELECTARG1);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_ALPHAARG1,
        D3DTA_DIFFUSE);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_COLORARG1,
        D3DTA_DIFFUSE);
    g_Mother.GetDevice()->SetRenderState(
        D3DRS_DESTBLEND,
        D3DBLEND_INVSRCALPHA);
    g_Mother.GetDevice()->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    g_Mother.GetDevice()->DrawPrimitiveUP(
        D3DPT_TRIANGLESTRIP,
        2,
        vertices,
        sizeof(ScreenVertex));
    g_Sprt->resetDrawPath();
    g_Sprt->resetBoundTile();
    g_Sprt->resetSpriteTexture();
    g_Sprt->resetBlendMode();
    g_Sprt->resetBlend();
    g_Sprt->resetColor();
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_ALPHAOP,
        D3DTOP_MODULATE);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_COLOROP,
        D3DTOP_MODULATE);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_ALPHAARG1,
        D3DTA_TEXTURE);
    g_Mother.GetDevice()->SetTextureStageState(
        0,
        D3DTSS_COLORARG1,
        D3DTA_TEXTURE);
}

static int screenDrawAll(void *p)
{
    ScreenRect rect =
        {0, 0, float(g_Main.width), float(g_Main.height)};
    g_Sprt->flush();
    g_Mother.setCamera(2);
    ScreenInf::DrawRect(rect, (SCREEN(p)->alpha << 24) | SCREEN(p)->fade.color);

    return FUNC_NEXT;
}

static int screenDrawField(void *p)
{
    // The selected slot is read even though the field bounds are shared.
    int slot = SCREEN(p)->slot;
    ScreenRect rect = {
        FIELD_LEFT,
        FIELD_TOP,
        FIELD_LEFT + FIELD_WIDTH,
        FIELD_TOP + FIELD_HEIGHT};
    ScreenInf::DrawRect(rect, (SCREEN(p)->alpha << 24) | SCREEN(p)->fade.color);

    return FUNC_NEXT;
}

static int screenDrawFill(void *p)
{
    ScreenRect rect =
        {0, 0, float(g_Main.width), float(g_Main.height)};
    ScreenInf::DrawRect(rect, (SCREEN(p)->alpha << 24) | SCREEN(p)->fade.color);

    return FUNC_NEXT;
}

static int screenDrawFlash(void *p)
{
    ScreenRect rect = {
        float(g_Main.getOffsetX()),
        float(g_Main.getOffsetY()),
        float(g_Main.getOffsetX()) + g_Main.getMainWidth(),
        float(g_Main.getOffsetY()) + g_Main.getMainHeight()};
    ScreenInf::DrawRect(
        rect,
        (SCREEN(p)->alpha << 24) | (SCREEN(p)->flash.color & 0xffffff));
    return FUNC_NEXT;
}

#undef SCREEN

void ScreenInf::Init(ScreenEffect effect, int a, int b, int c, int d, int priority)
{
    switch (effect)
    {
        default:
            break;
        case SCREEN_FADE_IN_ALL:
            calc = createCalcFunc(24, screenCalcFadeIn, this);
            draw = createDrawFunc(priority, screenDrawAll, this);
            break;
        case SCREEN_SHAKE_LINEAR:
            calc = createCalcFunc(24, screenCalcShakeAlways, this);
            break;
        case SCREEN_FADE_OUT:
            calc = createCalcFunc(24, screenCalcFadeOut, this);
            draw = createDrawFunc(priority, screenDrawFill, this);
            break;
        case SCREEN_FADE_IN:
            alpha = 255;
            calc = createCalcFunc(24, screenCalcFadeIn, this);
            draw = createDrawFunc(priority, screenDrawFill, this);
            break;
        case SCREEN_FADE_OUT_ALL:
            calc = createCalcFunc(24, screenCalcFadeOut, this);
            draw = createDrawFunc(priority, screenDrawAll, this);
            break;
        case SCREEN_FLASH:
            calc = createCalcFunc(24, screenCalcFlash, this);
            draw = createDrawFunc(priority, screenDrawFlash, this);
            break;
        case SCREEN_DIM:
            calc = createCalcFunc(24, screenCalcFadeInHalf, this);
            draw = createDrawFunc(priority, screenDrawFill, this);
            break;
        case SCREEN_DIM_FIELD:
            calc = createCalcFunc(24, screenCalcFadeInHalf, this);
            draw = createDrawFunc(priority, screenDrawField, this);
            break;
        case SCREEN_SHAKE:
            calc = createCalcFunc(24, screenCalcShake, this);
            break;
        case SCREEN_HOLD:
            calc = createCalcFunc(24, screenCalcHold, this);
            draw = createDrawFunc(priority, screenDrawFill, this);
            break;
    }
    calc->setOnDelete(screenFinish);
    timer = 0;
    type = effect;
    args.a = a;
    args.b = b;
    args.c = c;
    args.d = d;
}

ScreenInf *screenNew(ScreenEffect type, int a, int b, int c, int d)
{
    return screenNew(type, a, b, c, d, 109, 0);
}

ScreenInf *screenNew(
    ScreenEffect type,
    int a,
    int b,
    int c,
    int d,
    int priority)
{
    return screenNew(type, a, b, c, d, priority, 0);
}

ScreenInf *screenNew(
    ScreenEffect type,
    int a,
    int b,
    int c,
    int d,
    int priority,
    int slot)
{
    auto screen = NEW_OBJECT(ScreenInf);
    if (!screen)
    {
        return nullptr;
    }
    screen->slot = slot;
    screen->Init(type, a, b, c, d, priority);

    return screen;
}

ScreenInf::~ScreenInf()
{
    DebugPrint("shutdown ScreenInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
}
