#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/random.h"

struct fanSparkInf
{
    static constexpr int PointCount = 60;

    std::array<Vector2, PointCount> points;
    std::array<EffectColor, PointCount> colors;
    std::array<float, PointCount> radius = {};

    void Init(DWORD color);
    void Calc(float size);
    void Draw(FVector &pos);
};

class EffectFanSparkInf : public SprtFuncBaseInf
{
  public:
    std::array<fanSparkInf, 1> fans;
    float radius = 0;
    CTimer timer;
    int player = 0;

    EffectFanSparkInf(SprtInf *sprite);
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

EffectFanSparkInf::EffectFanSparkInf(SprtInf *sprite) : SprtFuncBaseInf(sprite)
{
}

void fanSparkInf::Init(DWORD color)
{
    colors.fill(color);
    colors[0] = 0x80ffff80;
    radius.fill(32);
}

void fanSparkInf::Calc(float size)
{
    for (auto &c : colors)
    {
        c.rgba.r = BYTE(g_EffectRandom.GetRandSigned() * 16 + 224);
    }

    for (auto &r : radius)
    {
        r += g_EffectRandom.GetRandSigned() * 2;
        if (r > size + size / 4)
        {
            r = size + size / 4;
        }
        else if (r < size - size / 4)
        {
            r = size - size / 4;
        }
    }

    int i = 0;
    Radian angle(0);
    radius[0] = 0;

    for (auto &point : points)
    {
        setSpeedXY(point, angle, radius[i]);
        angle += PI * 2 / (PointCount - 2);
        ++i;
    }

    points[PointCount - 1] = points[1];
}

void fanSparkInf::Draw(FVector &pos)
{
    g_Sprt->DrawFillPolygon(
        PointCount,
        (Vector2 &)pos,
        points.data(),
        (DWORD *)&colors[0]);
}

int EffectFanSparkInf::Init(EffectParam *param, int index)
{
    player = index;
    radius = param->radius;
    timer = 0;

    fans[0].Init(0xff0000);

    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_SPARK);
    sprite->setInterpAlpha(30, 0, 255, 0);
    sprite->setBlendMode(1);
    return 0;
}

int EffectFanSparkInf::Calc()
{
    if (timer.Passed())
    {
        for (auto &fan : fans)
        {
            fan.Calc(sprite->getSprtScaleW());
        }
    }

    timer++;
    return 0;
}

int EffectFanSparkInf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    for (auto &fan : fans)
    {
        fan.Draw(pos);
    }
    return 0;
}

int NewFanSpark(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectFanSparkInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
