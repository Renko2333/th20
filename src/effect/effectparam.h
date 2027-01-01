#pragma once
#include "../core/color.h"

struct EffectParam {
    FVector position;
    FVector offset;
    float angle = 0, turn = 0;
    EffectColor color = 0;
    float radius = 0;
    bool follow = true;
    FVector direction;
};
