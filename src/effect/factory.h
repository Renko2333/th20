#pragma once
class SprtInf;

typedef int EffectInitFunc(SprtInf *sprite, void *arg, int player);

struct EffectDefinition {
    short group, script;
    EffectInitFunc *init;
    // Each entry is 32 bytes. These six words are zero in all fifteen records.
    int parameters[6];
};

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
