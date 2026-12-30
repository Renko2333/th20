#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/random.h"

struct lineSparkInf
{
    static constexpr int PointCount = 60;

    std::array<Vector2, PointCount> points;
    std::array<EffectColor, PointCount> colors;
    std::array<float, PointCount> radius = {};

    void Init(DWORD color);
    void Calc(float size);
    void Draw(FVector &pos);
};

class EffectLineSparkInf : public SprtFuncBaseInf
{
  public:
    std::array<lineSparkInf, 3> lines;
    float radius = 0;
    CTimer timer;
    int player = 0;

    EffectLineSparkInf(SprtInf *sprite);
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

EffectLineSparkInf::EffectLineSparkInf(SprtInf *sprite)
    : SprtFuncBaseInf(sprite)
{
}

void lineSparkInf::Init(DWORD color)
{
    colors.fill(color);
    radius.fill(32);
}

void lineSparkInf::Calc(float size)
{
    for (auto &r : radius)
    {
        r += g_EffectRandom.GetRandSigned() * 2;
        if (r > size + 4)
        {
            r = size + 4;
        }
        else if (r < size - 4)
        {
            r = size - 4;
        }
    }

    int i = 0;
    Radian angle(0);
    for (auto &point : points)
    {
        setSpeedXY(point, angle, radius[i]);
        angle += PI * 2 / (PointCount - 1);
        ++i;
    }
    points[PointCount - 1] = points[0];
}

void lineSparkInf::Draw(FVector &pos)
{
    g_Sprt->DrawLineStrip(
        PointCount,
        (Vector2 &)pos,
        points.data(),
        (DWORD *)&colors[0]);
}

int EffectLineSparkInf::Init(EffectParam *param, int index)
{
    player = index;
    radius = param->radius;
    timer = 0;

    lines[0].Init(0xffff4040);
    lines[1].Init(0xffc040ff);
    lines[2].Init(0xffffff40);

    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_SPARK);
    sprite->setInterpAlpha(30, 0, 255, 0);
    sprite->setBlendMode(1);
    return 0;
}

int EffectLineSparkInf::Calc()
{
    if (timer.Passed())
    {
        for (auto &line : lines)
        {
            line.Calc(sprite->getSprtScaleW());
        }
    }

    timer++;
    return 0;
}

int EffectLineSparkInf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    sprite->getScreenVector(pos);
    for (auto &line : lines)
    {
        line.Draw(pos);
    }
    return 0;
}

int NewLineSpark(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectLineSparkInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
