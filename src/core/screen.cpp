#include "core/stdafx.h"
#include "screen.h"
#include "main.h"
#include "memory.h"
#include "random.h"
#include "sprtlib.h"
#include "../game/field.h"
#include "../game/game.h"
#include "../game/mother.h"

int g_CancelScreen;
ScreenInf g_Screen;

ScreenInf::ScreenInf() noexcept
{
    DebugPrint("initialize ScreenInf\n");
}

void ScreenInf::Init(
    int effect,
    int a,
    int b,
    int c,
    int d,
    int priority)
{
    switch (effect)
    {
        default:
            break;
        case 0:
            calc = createCalcFunc(24, (FuncPtr)screenCalcFadeIn, this);
            draw =
                createDrawFunc(priority, (FuncPtr)screenDrawAll, this);
            break;
        case 1:
            calc = createCalcFunc(
                24,
                (FuncPtr)screenCalcShakeAlways,
                this);
            break;
        case 2:
            calc =
                createCalcFunc(24, (FuncPtr)screenCalcFadeOut, this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawFill,
                this);
            break;
        case 3:
            alpha = 255;
            calc = createCalcFunc(24, (FuncPtr)screenCalcFadeIn, this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawFill,
                this);
            break;
        case 5:
            calc =
                createCalcFunc(24, (FuncPtr)screenCalcFadeOut, this);
            draw =
                createDrawFunc(priority, (FuncPtr)screenDrawAll, this);
            break;
        case 4:
            calc = createCalcFunc(24, (FuncPtr)screenCalcFlash, this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawFlash,
                this);
            break;
        case 6:
            calc = createCalcFunc(
                24,
                (FuncPtr)screenCalcFadeInHalf,
                this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawFill,
                this);
            break;
        case 7:
            calc = createCalcFunc(
                24,
                (FuncPtr)screenCalcFadeInHalf,
                this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawField,
                this);
            break;
        case 8:
            calc = createCalcFunc(24, (FuncPtr)screenCalcShake, this);

            break;
        case 9:
            calc = createCalcFunc(24, (FuncPtr)screenCalcHold, this);
            draw = createDrawFunc(
                priority,
                (FuncPtr)screenDrawFill,
                this);
            break;
    }
    calc->setOnDelete((FuncPtr)screenFinish);
    timer = 0;
    type = effect;
    duration = a;
    arg2 = b;
    arg3 = c;
    arg4 = d;
}

int screenCalcFadeIn(ScreenInf *screen)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (screen->duration)
    {
        screen->alpha =
            int(255.0f -
                screen->timer.GetFloat() * 255.0f / screen->duration);
        if (screen->alpha < 0)
        {
            screen->alpha = 0;
        }
    }

    if (screen->timer >= screen->duration)
    {
        return FUNC_FINISH;
    }
    screen->timer++;

    return FUNC_NEXT;
}

int screenCalcFadeInHalf(ScreenInf *screen)
{
    if (!screen->closing)
    {
        if (screen->duration && screen->timer <= screen->duration)
        {
            screen->alpha = int(
                screen->timer.GetFloat() * 128.0f / screen->duration);
        }
    }
    else
    {
        if (screen->timer <= 8)
        {
            screen->alpha =
                128 - int(screen->timer.GetFloat() * 128.0f / 8.0f);
        }
        else
        {
            return FUNC_FINISH;
        }
    }
    screen->timer++;

    return FUNC_NEXT;
}

int screenCalcFadeOut(ScreenInf *screen)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (screen->duration)
    {
        if (screen->timer < screen->duration)
        {
            screen->alpha = int(
                screen->timer.GetFloat() * 255.0f / screen->duration);
        }
        else
        {
            screen->alpha = 255;
        }

        if (screen->alpha < 0)
        {
            screen->alpha = 0;
        }
    }

    if (screen->timer >= screen->duration + 2)
    {
        return FUNC_FINISH;
    }

    if (!g_Game || !g_Game->isPaused())
    {
        screen->timer++;
    }
    return FUNC_NEXT;
}

int screenCalcFlash(ScreenInf *screen)
{
    unsigned alpha =
        (static_cast<unsigned>(screen->arg3) >> 24) & 0xff;
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }

    if (screen->timer < screen->duration)
    {
        screen->alpha = alpha - int(screen->timer.GetFloat() * alpha /
                                    screen->duration);
        if (screen->alpha < 0)
        {
            screen->alpha = 0;
        }
    }
    else
    {
        screen->alpha = 0;
        screen->arg2--;
        if (screen->arg2 <= 0)
        {
            return FUNC_FINISH;
        }
        screen->timer = 0;
    }
    screen->timer++;

    return FUNC_NEXT;
}

int screenCalcHold(ScreenInf *screen)
{
    screen->alpha = 255;
    if (screen->timer >= screen->duration)
    {
        return FUNC_FINISH;
    }
    screen->timer++;

    return FUNC_NEXT;
}

int screenFinish(ScreenInf *screen)
{
    DELETE_OBJECT(screen);

    return 0;
}

int screenCalcShake(ScreenInf *screen)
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
    screen->timer++;
    float magnitude;
    if (screen->timer < screen->arg2)
    {
        magnitude = screen->timer.GetFloat() / screen->arg2;
    }
    else if (screen->timer.Get() < screen->arg2 + screen->arg3)
    {
        magnitude = 1.0f;
    }
    else if (
        screen->timer.Get() <
        screen->arg2 + screen->arg3 + screen->arg4)
    {
        magnitude = float(unsigned(
                        screen->arg2 + screen->arg3 + screen->arg4 -
                        screen->timer.Get())) /
                    float(unsigned(screen->arg4));
    }
    else
    {
        return FUNC_FINISH;
    }
    magnitude = screen->duration * magnitude;
    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[screen->slot].x = 0;
            g_Mother.camera[1].shift[screen->slot].x = 0;
            g_Mother.camera[0].shift[screen->slot].x = 0;
            g_Mother.camera[5].shift[screen->slot].x = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[screen->slot].x = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].x = scaled;
            g_Mother.camera[0].shift[screen->slot].x = scaled;
            g_Mother.camera[5].shift[screen->slot].x = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[screen->slot].x = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].x = scaled;
            g_Mother.camera[0].shift[screen->slot].x = scaled;
            g_Mother.camera[5].shift[screen->slot].x = scaled;

            break;
        }
    }

    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[screen->slot].y = 0;
            g_Mother.camera[1].shift[screen->slot].y = 0;
            g_Mother.camera[0].shift[screen->slot].y = 0;
            g_Mother.camera[5].shift[screen->slot].y = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[screen->slot].y = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].y = scaled;
            g_Mother.camera[0].shift[screen->slot].y = scaled;
            g_Mother.camera[5].shift[screen->slot].y = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[screen->slot].y = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].y = scaled;
            g_Mother.camera[0].shift[screen->slot].y = scaled;
            g_Mother.camera[5].shift[screen->slot].y = scaled;

            break;
        }
    }
    return FUNC_NEXT;
}

int screenCalcShakeAlways(ScreenInf *screen)
{
    if (g_CancelScreen)
    {
        return FUNC_FINISH;
    }
    screen->timer++;
    if (screen->timer >= screen->duration)
    {
        return FUNC_FINISH;
    }
    float magnitude =
        screen->timer.GetFloat() * (screen->arg3 - screen->arg2);
    magnitude /= screen->duration;
    magnitude = screen->arg2 + magnitude;
    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[3].shift[0].x = 0;
            g_Mother.camera[1].shift[screen->slot].x = 0;
            g_Mother.camera[0].shift[screen->slot].x = 0;
            g_Mother.camera[5].shift[screen->slot].x = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[0].x = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].x = scaled;
            g_Mother.camera[0].shift[screen->slot].x = scaled;
            g_Mother.camera[5].shift[screen->slot].x = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[0].x = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].x = scaled;
            g_Mother.camera[0].shift[screen->slot].x = scaled;
            g_Mother.camera[5].shift[screen->slot].x = scaled;

            break;
        }
    }

    switch (g_EffectRandom.Rand(3))
    {
        default:
        case 0:
            g_Mother.camera[1].shift[screen->slot].y = 0;
            g_Mother.camera[3].shift[2].y = 0;
            g_Mother.camera[0].shift[screen->slot].y = 0;
            g_Mother.camera[5].shift[screen->slot].y = 0;

            break;
        case 1: {
            g_Mother.camera[3].shift[0].y = magnitude;
            float scaled = magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].y = scaled;
            g_Mother.camera[0].shift[screen->slot].y = scaled;
            g_Mother.camera[5].shift[screen->slot].y = scaled;

            break;
        }
        case 2: {
            g_Mother.camera[3].shift[0].y = -magnitude;
            float scaled = -magnitude * g_Main.scale;
            g_Mother.camera[1].shift[screen->slot].y = scaled;
            g_Mother.camera[0].shift[screen->slot].y = scaled;
            g_Mother.camera[5].shift[screen->slot].y = scaled;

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

int screenDrawAll(ScreenInf *screen)
{
    ScreenRect rect =
        {0, 0, float(g_Main.width), float(g_Main.height)};
    g_Sprt->flush();
    g_Mother.setCamera(2);
    ScreenInf::DrawRect(rect, (screen->alpha << 24) | screen->arg2);

    return FUNC_NEXT;
}

int screenDrawField(ScreenInf *screen)
{
    // The selected slot is read even though the field bounds are shared.
    int slot = screen->slot;
    ScreenRect rect = {
        FIELD_LEFT,
        FIELD_TOP,
        FIELD_LEFT + FIELD_WIDTH,
        FIELD_TOP + FIELD_HEIGHT};
    ScreenInf::DrawRect(rect, (screen->alpha << 24) | screen->arg2);

    return FUNC_NEXT;
}

int screenDrawFill(ScreenInf *screen)
{
    ScreenRect rect =
        {0, 0, float(g_Main.width), float(g_Main.height)};
    ScreenInf::DrawRect(rect, (screen->alpha << 24) | screen->arg2);

    return FUNC_NEXT;
}

int screenDrawFlash(ScreenInf *screen)
{
    ScreenRect rect = {
        float(g_Main.getOffsetX()),
        float(g_Main.getOffsetY()),
        float(g_Main.getOffsetX()) + g_Main.getMainWidth(),
        float(g_Main.getOffsetY()) + g_Main.getMainHeight()};
    ScreenInf::DrawRect(
        rect,
        (screen->alpha << 24) | (screen->arg3 & 0xffffff));
    return FUNC_NEXT;
}

ScreenInf *screenNew(int type, int a, int b, int c, int d)
{
    return screenNew(type, a, b, c, d, 109, 0);
}

ScreenInf *screenNew(
    int type,
    int a,
    int b,
    int c,
    int d,
    int priority)
{
    return screenNew(type, a, b, c, d, priority, 0);
}

ScreenInf *screenNew(
    int type,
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
