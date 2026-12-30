#include "core/stdafx.h"
#include "effshortline3.h"
#include "factory.h"

void ShortLineInf::Init(float angle, float step, float radius, EffectColor color)
{
    float speed = radius / 30;
    int i = 0;
    int alpha = 0;
    for (auto &c : colors)
    {
        c.value = color.Get();
        if (i < 8)
        {
            colors[i].rgba.a = BYTE(alpha);
            alpha += 32;
        }
        else if (i >= 14)
        {
            alpha -= 8;
            colors[i].rgba.a = BYTE(alpha);
        }
        ++i;
    }
    for (auto &point : points)
    {
        setSpeedXY(point, angle, radius);
        angle += step;
        radius -= speed;
    }
}

void ShortLineInf::Draw(FVector &pos, int start, int count)
{
    g_Sprt->DrawLineStrip(
        count,
        (Vector2 &)pos,
        points.data() + start,
        (DWORD *)(colors.data() + start));
}

int EffectShortLineEffect3Inf::Init(EffectParam *param, int)
{
    timer = 1;
    for (Radian angle(param->angle), step(param->turn); auto &line : lines)
    {
        line.Init(angle, step, param->radius, param->color);
        angle += PI * 2 / lines.size();
        step *= -1;
    }
    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_LINE);
    sprite->setBlend();
    return 0;
}

int EffectShortLineEffect3Inf::Calc()
{
    if (timer >= 60)
    {
        return 1;
    }
    timer++;
    return 0;
}

int EffectShortLineEffect3Inf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    for (auto &line : lines)
    {
        line.Draw(pos,
                  timer < 30 ? 0 : timer - 30,
                  timer < 30 ? timer.Get() : 60 - timer.Get());
    }
    return 0;
}

int NewShortLine3(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectShortLineEffect3Inf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
