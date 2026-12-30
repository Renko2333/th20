#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../core/random.h"
#include <ranges>

struct lineSpark2Inf
{
    std::array<Vector2, 61> points;
    std::array<EffectColor, 61> colors;
    std::array<float, 62> radius = {};
    void Init(DWORD color);
    void Calc(float size);
    void Draw(FVector &pos);
    void DrawFan(FVector &pos);
};

class EffectLineSpark2Inf : public SprtFuncBaseInf
{
  public:
    std::array<lineSpark2Inf, 3> lines;
    float radius = 0;
    CTimer timer;
    int player = 0;
    FVector position;
    bool follow = true;

    EffectLineSpark2Inf(SprtInf *sprite) : SprtFuncBaseInf(sprite)
    {
    }
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};

void lineSpark2Inf::Init(DWORD color)
{
    colors.fill(color);
    colors[0] = 0;
    radius.fill(32);
}

void lineSpark2Inf::Calc(float size)
{
    radius[0] = 0;
    setSpeedXY(points[0], 0, radius[0]);
    for (auto &r : radius | std::views::drop(1))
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
    int i = 1;
    Radian angle(0);
    for (auto &point : points | std::views::drop(1))
    {
        setSpeedXY(point, angle, radius[i]);
        angle += PI * 2 / 59;
        ++i;
    }
    points[60] = points[1];
}

void lineSpark2Inf::Draw(FVector &pos)
{
    g_Sprt->DrawLineThick(60, (Vector2 &)pos, &points.data()[1],
                          (DWORD *)&colors[1], 16, true);
}

void lineSpark2Inf::DrawFan(FVector &pos)
{
    g_Sprt->DrawFillPolygon(61, (Vector2 &)pos, points.data(),
                            (DWORD *)&colors[0]);
}

int EffectLineSpark2Inf::Init(EffectParam *param, int index)
{
    player = index;
    radius = param->radius;
    position = param->position;
    follow = param->state28;
    timer = 0;
    lines[0].Init(0x8040f010);
    lines[1].Init(0xff20f000);
    lines[2].Init(0x80ff1010);
    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_INGAME_EFFECT_SPARK);
    sprite->setInterpAlpha(30, 0, 255, 0);
    sprite->setBlendMode(1);
    return 0;
}

int EffectLineSpark2Inf::Calc()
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

int EffectLineSpark2Inf::Draw()
{
    g_Sprt->setBlendMode(sprite);
    FVector pos;
    if (follow)
    {
        sprite->getScreenVector(pos);
    }
    else
    {
        pos = position;
    }
    for (auto &line : lines)
    {
        line.Draw(pos);
    }
    lines[0].DrawFan(pos);
    return 0;
}

int NewLineSpark2(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectLineSpark2Inf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
