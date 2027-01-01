#pragma once
#include "../core/sprtlib.h"
#include "effectparam.h"

class EffectShortLineEffectInf : public SprtFuncBaseInf {
public:
    std::array<Vector2, 20> points;
    std::array<EffectColor, 20> colors;
    float angle = 0;
    CTimer timer;

    EffectShortLineEffectInf(SprtInf *sprite) : SprtFuncBaseInf(sprite) {}
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
};
