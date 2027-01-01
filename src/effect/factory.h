#pragma once
#include "effectparam.h"

class SprtInf;

typedef int EffectInitFunc(SprtInf *sprite, void *arg, int player);

EffectInitFunc NewScreenSwitch;
EffectInitFunc NewChargePoint;
EffectInitFunc NewLine;
EffectInitFunc NewLine2;
EffectInitFunc NewShortLine;
EffectInitFunc NewLineStone;
EffectInitFunc NewLineStone2;
EffectInitFunc NewLineSpark;
EffectInitFunc NewFanSpark;
EffectInitFunc NewLineSpark2;
EffectInitFunc NewShortLine2;
EffectInitFunc NewShortLine3;
EffectInitFunc NewPyramid;
EffectInitFunc NewMenuWindow;
EffectInitFunc NewStoneGaugeLine;
