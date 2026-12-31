#include "core/stdafx.h"
#include "effscreenswitch.h"
#include "factory.h"
#include "../core/main.h"
#include "../game/mother.h"
#include "../game/playdata.h"

int EffectScreenSwitchInf::Init(EffectParam *, int)
{
    parts->setPriority(LAYER_BACK0);
    {
        FVector pos(320, 240, 0);
        for (int i = 0; i < 4; ++i)
        {
            getEffect(0)->getSprtGroup(EffectInf::ScreenSwitchGroup)->initSprite(
                &parts[i], i + 3, nullptr);
            parts[i].setWorld(pos);
        }
    }

    mode = 0;
    parts->setPriority(LAYER_OVERLAY_MENU1);
    {
        FVector pos(320, 240, 0);
        for (int i = 0; i < 4; ++i)
        {
            parts[i].setWorld(pos);
        }
    }

    getEffect(0)->getSprtGroup(EffectInf::ScreenSwitchGroup)->initSprite(&mask, 11, nullptr);
    return 0;
}

int NewScreenSwitch(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectScreenSwitchInf, sprite);
    sprite->setPriority(LAYER_OVERLAY_MENU1);
    return effect->Init((EffectParam *)arg, player);
}

int EffectScreenSwitchInf::Calc()
{
    int finished = 0;
    for (int i = 0; i < 4; ++i) {
        if (parts[i].anim())
            ++finished;
    }
    if (finished >= 4)
        return 1;
    mask.anim();
    ++elapsed;
    if (closing && elapsed >= 60)
        return 1;
    return 0;
}

int EffectScreenSwitchInf::Draw()
{
    if (mode == 2) {
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);

        sprtVERTEX3 v[4];
        v[0].position = FVector(128, 16, 0);
        v[1].position = FVector(512, 16, 0);
        v[2].position = FVector(128, 464, 0);
        v[3].position = FVector(512, 464, 0);
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1;
        v[0].color = 0;
        v[1].color = 0;
        v[2].color = 0;
        v[3].color = 0;
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
        g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(sprtVERTEX3));

        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_Sprt->resetBlend();
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_SRCALPHA);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);
    }
    else if (mode == 0 && g_Mother.present.BackBufferFormat == D3DFMT_A8R8G8B8) {
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);

        sprtVERTEX3 v[4];
        v[0].position = FVector(g_Sprt->offsetX, g_Sprt->offsetY, 0);
        v[1].position = FVector(g_Main.width + g_Sprt->offsetX, g_Sprt->offsetY, 0);
        v[2].position = FVector(g_Sprt->offsetX, g_Main.height + g_Sprt->offsetY, 0);
        v[3].position = FVector(g_Main.width + g_Sprt->offsetX, g_Main.height + g_Sprt->offsetY, 0);
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1;
        v[0].color = 0;
        v[1].color = 0;
        v[2].color = 0;
        v[3].color = 0;
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
        g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(sprtVERTEX3));

        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_Sprt->resetBlend();
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_SRCALPHA);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);
    }
    for (int i = 0; i < 4; ++i)
        parts[i].draw();
    if (mode == 2 || (mode == 0 && g_Mother.present.BackBufferFormat == D3DFMT_A8R8G8B8)) {
        g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        mask.draw();
        g_Sprt->flush();
    }
    return 0;
}

int EffectScreenSwitchInf::ReceiveEvent(int code)
{
    switch (code) {
    case 1:
        for (int i = 0; i < 4; ++i)
            getEffect(0)->getSprtGroup(EffectInf::ScreenSwitchGroup)->initSprite(&parts[i], i + 7, nullptr);
        closing = 1;
        elapsed = 0;
        break;
    case 7:
        mode = 0;
        parts->setPriority(LAYER_HUD_MENU1);
        {
            FVector pos(320, 240, 0);
            for (int i = 0; i < 4; ++i)
                parts[i].setWorld(pos);
        }
        break;
    case 8:
        mode = 1;
        parts->setPriority(LAYER_INGAME_HUD_ASCII_FRONT);
        {
            FVector pos(320, 240, 0);
            for (int i = 0; i < 4; ++i)
                parts[i].setWorld(pos);
        }
        break;
    case 9:
        mode = 0;
        parts->setPriority(LAYER_OVERLAY_SCREEN_START);
        {
            FVector pos(320, 240, 0);
            for (int i = 0; i < 4; ++i)
                parts[i].setWorld(pos);
        }
        break;
    case 10:
        mode = 3;
        parts->setPriority(LAYER_HUD_MENU1);
        {
            FVector pos(320, 240, 0);
            for (int i = 0; i < 4; ++i)
                parts[i].setWorld(pos);
        }
        break;
    }
    return 0;
}
