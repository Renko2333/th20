#pragma once
#include "../core/sprtlib.h"
#include "effectparam.h"

class EffectScreenSwitchInf : SprtFuncBaseInf {
public:
    SprtInf parts[4];
    SprtInf mask;
    int mode = 0;
    int elapsed = 0;
    int closing = 0;

    EffectScreenSwitchInf(SprtInf *sprite) : SprtFuncBaseInf(sprite) {}
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
    int ReceiveEvent(int code) override;
};
