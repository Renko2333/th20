#pragma once
#include "../core/sprtlib.h"
#include "effectparam.h"

class EffectShortLineEffect2Inf : public SprtFuncBaseInf {
public:
    std::array<Vector2, 30> points;
    std::array<EffectColor, 30> colors;
    float angle = 0;
    CTimer timer;

    EffectShortLineEffect2Inf(SprtInf *sprite) : SprtFuncBaseInf(sprite) {}
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};
