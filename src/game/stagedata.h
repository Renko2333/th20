#pragma once

struct StageActorInf {
    int sprites[2][3];
    int animation[2];
    int name[2];
    int gauge[2];
    int index;
};

struct StageDataInf {
    int stage;
    const char *background;
    const char *script;
    const char *music[2];
    const char *messages[16];
    const char *logo;
    int musicIndex[2];
    int state60;
    StageActorInf actors[4];
};

extern StageDataInf g_Stages[8];
extern StageDataInf *g_Stage;
