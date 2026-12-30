#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/random.h"
#include "../game/player.h"

class EffectLineStoneInf : public SprtFuncBaseInf
{
  public:
    static constexpr int PointCount = 80;

    std::array<Vector2, PointCount> points;
    std::array<EffectColor, PointCount> colors;

    float angle = 0;
    float turn = 0;
    CTimer timer;
    int player = 0;

    EffectLineStoneInf(SprtInf *sprite);

    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

EffectLineStoneInf::EffectLineStoneInf(SprtInf *sprite)
    : SprtFuncBaseInf(sprite)
{
}

int EffectLineStoneInf::Init(EffectParam *param, int index)
{
    player = index;

    points[0].x = 0;
    points[0].y = 0;
    turn = param->turn;
    angle = param->angle;
    timer = 1;

    int fade = 0;
    for (int i = 0; i < PointCount; ++i)
    {
        colors[i].rgba.r = 255;
        colors[i].rgba.b = BYTE((PointCount - i) * 3);
        colors[i].rgba.g = g_EffectRandom.Char();
        colors[i].rgba.a = BYTE((PointCount - i) * 3);
        if (i >= PointCount / 2)
        {
            colors[i].rgba.a = BYTE(255 - fade * 32);
            ++fade;
        }

        if (i < 8)
        {
            colors[i].rgba.a = BYTE(i * 32);
        }
    }

    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_LINE);
    sprite->setInterpAlpha(PointCount, 0, 255, 0);

    return 0;
}

int EffectLineStoneInf::Calc()
{
    if (timer < PointCount)
    {
        if (timer.Passed())
        {
            int count = timer.Get();
            if (count >= 50)
            {
                for (int i = 0; i < PointCount; ++i)
                {
                    colors[i].rgba.a -= BYTE(
                        colors[i].rgba.a /
                        (g_EffectRandom.GetRandFloat() * 4 + 8));
                }
            }

            if (count < 16)
            {
                setSpeedXY(points[count], angle, 8);
                angle = normalizeAngleAdd(angle, turn - count * turn / 100);
            }
            else
            {
                setSpeedXY(
                    points[count],
                    angle,
                    g_EffectRandom.GetRandFloat() * 1 + 4);
                angle = normalizeAngleAdd(
                    angle,
                    turn - g_EffectRandom.GetRandAngle() * 0.1f);
            }

            if (count > 0)
            {
                points[count] += points[count - 1];
            }

            if (getPlayer(0))
            {
                sprite->setWorld(getPlayer(0)->getPosition());
            }
        }
    }
    else
    {
        return 1;
    }

    timer++;

    return 0;
}

int EffectLineStoneInf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    g_Sprt->DrawLineStrip(
        timer.Get(),
        (Vector2 &)pos,
        points.data(),
        (DWORD *)&colors[0]);

    return 0;
}

int NewLineStone(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectLineStoneInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
