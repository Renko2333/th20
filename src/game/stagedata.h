#pragma once
#include "stone.h"

constexpr int STAGE_ACTOR_COUNT = 4;

struct StageActorInf {
    using Sprite = int[2];  // Group, script.

    int spell[2][3];        // Group, script, keep background.
    Sprite animation;
    Sprite name;
    Sprite portrait;
    int nameIndex;
};

struct StageDataInf {
    int stage;
    const char *background;
    const char *script;
    const char *music[2];
    const char *messages[CHARACTER_COUNT * MAIN_STONE_COUNT];
    const char *logo;
    int musicIndex[2];
    int state60;
    StageActorInf actors[STAGE_ACTOR_COUNT];
};

extern StageDataInf g_Stages[8];
extern StageDataInf *g_Stage;
