#pragma once
#include "../core/sprtlib.h"
#include "effectparam.h"

struct ShortLineInf {
    std::array<Vector2, 30> points;
    std::array<EffectColor, 30> colors;
    void Init(float angle, float step, float radius, EffectColor color);
    void Draw(const FVector &pos, int start, int count);
};

class EffectShortLineEffect3Inf : public SprtFuncBaseInf {
public:
    std::array<ShortLineInf, 32> lines;
    CTimer timer;
    EffectShortLineEffect3Inf(SprtInf *sprite) : SprtFuncBaseInf(sprite) {}
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};
