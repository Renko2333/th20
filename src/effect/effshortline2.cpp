#include "core/stdafx.h"
#include "effshortline2.h"
#include "factory.h"
#include "../core/random.h"

int EffectShortLineEffect2Inf::Init(EffectParam *param, int)
{
    points[0].x = 0;
    points[0].y = 0;
    angle = g_EffectRandom.GetRandSigned(PI);
    timer = 1;
    int fade = 0;
    for (int i = 0; i < 30; ++i) {
        colors[i].value = param->color.Get();
        if (i >= 15) {
            colors[i].rgba.a = BYTE(255 - fade * 8);
            ++fade;
        }
    }
    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_LINE);
    sprite->setBlend();
    return 0;
}

int EffectShortLineEffect2Inf::Calc()
{
    if (timer < 30) {
        if (timer.Passed()) {
            int count = timer.Get();
            for (int i = 0; i < count; ++i) {
                if (colors[i].rgba.a >= 16)
                    colors[i].rgba.a -= 16;
                else
                    colors[i].rgba.a = 0;
            }
            setSpeedXY(points[count], angle, g_EffectRandom.GetRandFloat() * 8 + 1);
            if (count > 0)
                points[count] += points[count - 1];
            angle = normalizeAngleAdd(angle, g_EffectRandom.GetRandAngle() / 8);
        }
    }
    else
        return 1;
    timer++;
    return 0;
}

int EffectShortLineEffect2Inf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    g_Sprt->DrawLineStrip(timer.Get(), (Vector2 &)pos, points.data(), (DWORD *)colors.data());
    return 0;
}

int NewShortLine2(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectShortLineEffect2Inf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
