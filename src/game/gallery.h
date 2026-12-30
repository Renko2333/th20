#pragma once
#include "stone.h"

constexpr int ENDING_CONTINUE = CHARACTER_COUNT * MAIN_STONE_COUNT;
constexpr int ENDING_COUNT = ENDING_CONTINUE + CHARACTER_COUNT;

enum TrophyID {
    TROPHY_EXTRA = ENDING_COUNT,
    TROPHY_NO_CONTINUE = TROPHY_EXTRA + CHARACTER_COUNT * MAIN_STONE_COUNT,
    TROPHY_NO_MISS = TROPHY_NO_CONTINUE + 4,
    TROPHY_NO_MISS_LUNATIC,
    TROPHY_ALL_CARDS,
    TROPHY_COUNT
};

constexpr int TROPHY_CAPACITY = 128;

class TrophyInf;

const char *getTrophyTitle(int index);
const char *getTrophyLine(int index, int unlocked, int line);
TrophyInf *startTrophy(int id);
