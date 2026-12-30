#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/random.h"

class EffectLineEffectInf : SprtFuncBaseInf
{
  public:
    enum
    {
        PointCount = 64,
        FadeStart = PointCount / 2
    };

    std::array<Vector2, PointCount> points;
    std::array<EffectColor, PointCount> colors;

    float angle = 0;
    CTimer timer;
    int player = 0;

    EffectLineEffectInf(SprtInf *sprite);

    int Init(EffectParam *param, int index);
    int Init2(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

EffectLineEffectInf::EffectLineEffectInf(SprtInf *sprite)
    : SprtFuncBaseInf(sprite)
{
}

int EffectLineEffectInf::Init(EffectParam *param, int index)
{
    player = index;

    points[0].x = 0;
    points[0].y = 0;
    angle = g_EffectRandom.GetRandSigned(PI);
    timer = 1;

    int fade = 0;
    for (int i = 0; i < PointCount; ++i)
    {
        colors[i].value = 0xff0080ff;
        if (i < 8)
        {
            colors[i].rgba.r = BYTE(255 - i * 32);
        }

        if (i >= FadeStart)
        {
            colors[i].rgba.a = BYTE(255 - fade * 16);
            ++fade;
        }
    }

    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_BACK_ITEM);
    sprite->setBlendAdd();
    sprite->setInterpAlpha(PointCount, 0, 255, 0);
    return 0;
}

int NewLine(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectLineEffectInf, sprite);
    effect->Init((EffectParam *)arg, player);
    return 0;
}

int EffectLineEffectInf::Calc()
{
    if (timer < PointCount)
    {
        if (timer.Passed())
        {
            int count = timer.Get();
            for (int i = 0; i < count; ++i)
            {
                if (colors[i].rgba.a >= 16)
                {
                    colors[i].rgba.a -= 16;
                }
                else
                {
                    colors[i].rgba.a = 0;
                }
            }
            setSpeedXY(points[count],
                       angle,
                       g_EffectRandom.GetRandFloat() * 5 + 4);
            if (count > 0)
            {
                points[count] += points[count - 1];
            }
            angle = normalizeAngleAdd(angle, g_EffectRandom.GetRandAngle() / 5);
        }
    }
    else
    {
        return 1;
    }
    timer++;
    return 0;
}

int EffectLineEffectInf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    g_Sprt->DrawLineStrip(timer.Get(),
                          (Vector2 &)pos,
                          points.data(),
                          (DWORD *)&colors[0]);
    return 0;
}

int EffectLineEffectInf::Init2(EffectParam *param, int)
{
    points[0].x = 0;
    points[0].y = 0;
    angle = g_EffectRandom.GetRandSigned(PI);
    timer = 1;

    int fade = 0;
    for (int i = 0; i < PointCount; ++i)
    {
        colors[i].value = 0xff505050;
        if (i < 8)
        {
            colors[i].rgba.b = BYTE(255 - i * 32);
        }

        if (i >= FadeStart)
        {
            colors[i].rgba.a = BYTE(255 - fade * 16);
            ++fade;
        }
    }

    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_ENTITY_EFFECT);
    sprite->setBlend();
    return 0;
}

int NewLine2(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectLineEffectInf, sprite);
    return effect->Init2((EffectParam *)arg, player);
}
