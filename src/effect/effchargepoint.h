#pragma once
#include "../game/effect.h"

class EffectChargePointInf : public SprtFuncBaseInf {
public:
    std::array<SprtID, 200> particles;
    std::array<FVector, 200> midpoint;
    std::array<FVector, 200> tangent;
    std::array<int, 200> state = {};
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
