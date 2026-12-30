#include "core/stdafx.h"
#include "stonedata.h"

const int stoneLife[STONE_COLOR_COUNT][STONE_RANK_COUNT] = {
    {3200,3400,3700,3900,4000},
    {3200,3400,3700,3900,4000},
    {3200,3400,3700,3900,4000},
    {3200,3400,3700,3900,4000}
};

const char *stoneSub[STONE_COLOR_COUNT] = {"StoneR","StoneB","StoneY","StoneG"};
const char *stoneAttack[STONE_COLOR_COUNT][STONE_RANK_COUNT] = {
    {"StoneAttackLevel_R1","StoneAttackLevel_R2","StoneAttackLevel_R3","StoneAttackLevel_R4","StoneAttackLevel_R5"},
    {"StoneAttackLevel_B1","StoneAttackLevel_B2","StoneAttackLevel_B3","StoneAttackLevel_B4","StoneAttackLevel_B5"},
    {"StoneAttackLevel_Y1","StoneAttackLevel_Y2","StoneAttackLevel_Y3","StoneAttackLevel_Y4","StoneAttackLevel_Y5"},
    {"StoneAttackLevel_G1","StoneAttackLevel_G2","StoneAttackLevel_G3","StoneAttackLevel_G4","StoneAttackLevel_G5"}
};

DWORD stoneColors[STONE_COLOR_COUNT] = {0xffff4040,0xff4040ff,0xfff0f040,0xff40f040};
