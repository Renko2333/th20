#include "core/stdafx.h"
#include "weaponstone.h"

StoneFactory g_StoneTable[int(CharacterType::COUNT)][int(StoneType::COUNT)] =
{
    {startStoneRedReimu, startStoneRedReimu2,
     startStoneBlueReimu, startStoneBlueReimu2,
     startStoneYellowReimu, startStoneYellowReimu2,
     startStoneGreenReimu, startStoneGreenReimu2,
     startStoneRedReimu},
    {startStoneRedMarisa, startStoneRedMarisa2,
     startStoneBlueMarisa, startStoneBlueMarisa2,
     startStoneYellowMarisa, startStoneYellowMarisa2,
     startStoneGreenMarisa, startStoneGreenMarisa2,
     startStoneRedMarisa}
};
