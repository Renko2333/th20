#pragma once
#include "../core/sprtlib.h"
#include "effectparam.h"

class EffectChargePointInf : public SprtFuncBaseInf {
public:
    enum Phase { Start, ToBend, ToCenter };
    enum { Frames = 50, PerFrame = 4, Count = Frames * PerFrame };

    std::array<SprtID, Count> particles;
    std::array<FVector, Count> midpoint;
    std::array<FVector, Count> tangent;
    std::array<Phase, Count> phase = {};
    FVector bend;
    FVector farPoint;
    FVector center;
    float state192c = 0;
    CTimer timer;

    EffectChargePointInf(SprtInf *sprite) : SprtFuncBaseInf(sprite) {}
    int Init(EffectParam *param, int player);
    int Calc() override;
    int Finish() override;
    int ReceiveEvent(int n) override;
};
