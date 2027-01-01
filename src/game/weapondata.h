#pragma once
#include "stone.h"

class StoneBaseInf;

StoneBaseInf *startStoneRedReimu();
StoneBaseInf *startStoneRedReimu2();
StoneBaseInf *startStoneBlueReimu();
StoneBaseInf *startStoneBlueReimu2();
StoneBaseInf *startStoneYellowReimu();
StoneBaseInf *startStoneYellowReimu2();
StoneBaseInf *startStoneGreenReimu();
StoneBaseInf *startStoneGreenReimu2();
StoneBaseInf *startStoneRedMarisa();
StoneBaseInf *startStoneRedMarisa2();
StoneBaseInf *startStoneBlueMarisa();
StoneBaseInf *startStoneBlueMarisa2();
StoneBaseInf *startStoneYellowMarisa();
StoneBaseInf *startStoneYellowMarisa2();
StoneBaseInf *startStoneGreenMarisa();
StoneBaseInf *startStoneGreenMarisa2();

using StoneFactory = StoneBaseInf *(*)();
extern StoneFactory g_StoneTable[CHARACTER_COUNT][STONE_TYPE_COUNT];
