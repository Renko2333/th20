#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/main.h"
#include "../core/random.h"
#include "../game/player.h"
#include <algorithm>

class EffectStoneGaugeLineInf : public SprtFuncBaseInf
{
  public:
    static constexpr int PointCount = 30;

    std::array<Vector2, PointCount> points;
    std::array<EffectColor, PointCount> colors;

    Radian angle;
    float amplitude = 0;
    CTimer timer;
    int player = 0;
    Vector2 direction;
    Vector2 offset;

    EffectStoneGaugeLineInf(SprtInf *sprite);
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

EffectStoneGaugeLineInf::EffectStoneGaugeLineInf(SprtInf *sprite)
    : SprtFuncBaseInf(sprite)
{
}

int EffectStoneGaugeLineInf::Init(EffectParam *param, int index)
{
    player = index;
    points[0].x = 0;
    points[0].y = 0;
    angle = param->angle;
    timer = 1;
    for (int alpha = 255; auto &color : colors)
    {
        alpha -= 8;
        color = param->color;
        color.rgba.a = BYTE(alpha);
    }

    points.fill({0, 0});
    sprite->setWorld(param->position);
    direction = Vector2{
        param->direction.x * g_Main.getWindowScale() * 0.5f,
        param->direction.y * g_Main.getWindowScale() * 0.5f};
    offset = Vector2(0, 0);
    sprite->setPriority(LAYER_INGAME_EFFECT_LINE);
    sprite->setInterpAlpha(PointCount, 0, 255, 0);

    sprite->setPriority(LAYER_HUD_MENU0);
    sprite->setScaleMode(2);
    sprite->setBlendMode(1);
    amplitude = g_EffectRandom.GetRandFloat() * 16 + 8;
    angle = g_EffectRandom.GetRandAngle();
    return 0;
}

int EffectStoneGaugeLineInf::Calc()
{
    if (timer < 60)
    {
        if (timer.Passed())
        {
            std::shift_right(points.begin(), points.end(), 1);
            if (timer <= PointCount)
            {
                offset += direction / PointCount;
            }
            Vector2 axis(direction.y, direction.x);
            Vector2 wave;
            float rate = timer < 6            ? timer / 6.0f
                         : timer > PointCount ? 0.0f
                         : timer >= 24 ? (PointCount - timer.Get()) / 6.0f
                                       : 1.0f;
            GetNormalScale(
                &wave,
                &axis,
                sinf(angle) * amplitude * rate *
                    (g_Main.getWindowScale() * 0.5f));
            if (timer <= PointCount)
            {
                angle += PI / 15;
            }
            points[0] = offset + wave;
        }
        if (getPlayer(0)->getPosition().x < -168 &&
            getPlayer(0)->getPosition().y > 320)
        {
            for (auto &color : colors)
            {
                if (color.rgba.a >= 32)
                {
                    color.rgba.a = 32;
                }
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

int EffectStoneGaugeLineInf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    g_Sprt->DrawLineStrip(
        PointCount,
        (Vector2 &)pos,
        points.data(),
        (DWORD *)&colors[0]);
    return 0;
}

int NewStoneGaugeLine(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectStoneGaugeLineInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
