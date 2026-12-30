#pragma once
#include "select.h"
#include "../core/task.h"
#include "../core/sprtlib.h"

class ReplayInf;
struct ReplayDataHeaderInf;

struct PauseFlags {
    unsigned mode : 2 = 0;
    unsigned bit2 : 1 = 0;
    PauseFlags() {}
};

class PauseInf : public TaskInf {
public:
    CTimer timer, timer2;
    CursorInf select, sub;
    SprtID sprite, cursor;
    int state = 0, stateD4 = 0, stateD8 = 0, stateDc = 0;
    int stateE0 = 0, stateE4 = 0, stateE8 = 0, stateEc = 0;
    std::array<ReplayInf *,50> tasks = {nullptr};
    char name[9] = {};
    float value1c4 = 0;
    double value1c8 = 0;
    char path[256] = {};
    PauseFlags flags;
    SprtGroupInf *group = nullptr;

    PauseInf();
    ~PauseInf() override;
    void Play() override;
    int Init();
    int isPaused() { return state; }
    void setState(int n);
    void setMenuSub(int n) { stateD8 = n; timer = 0; }
    void PauseCapture();
    void OpenPracticeEnd();
    void OpenReplayEnd();
    void OpenGameOver();
    int Calc();
    int Draw();
    void OpenRegular();
    void End();
    void EndPause();
    void CalcMenu();
    void RankCheck();
    void DrawName(FVector pos);
    void DrawReplayRow(int index, FVector &pos, ReplayDataHeaderInf *header);
    void DrawReplayList();
    void DrawReplaySave();
    void DrawScores();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};
extern PauseInf *g_Pause;
inline PauseInf *getPause() { return g_Pause; }

PauseInf *startPause();

extern const char *g_NameChars;
extern const char *g_CharacterNames[];
extern const char *g_CharacterNamesJ[];
extern const char *g_DifficultyNames[];
extern const char *g_StageNames[];
extern const char *g_ReplayStageNames[];
extern const char *g_StoneNames[];
extern const char *g_ReplayDifficulty[];
