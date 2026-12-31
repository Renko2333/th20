#pragma once
#include "select.h"
#include "../core/task.h"
#include "../core/main.h"
#include "../core/sprtlib.h"

class ReplayInf;
struct ReplayDataHeaderInf;

struct PauseFlags {
    enum View : unsigned { Normal, ReplayList, ReplayName };
    View mode : 2 = Normal;
    unsigned cleared : 1 = 0;
    PauseFlags() {}
};

class PauseInf : public TaskInf {
public:
    CTimer timer, timer2;
    CursorInf select, sub;
    SprtID sprite, cursor;
    enum State { Closed, Paused, GameOver, Cleared };
    enum Menu {
        StartPause, StartReplayEnd, StartGameOver, StartClear, Result4, StartSpellClear,
        SelectAction, ConfirmLeave, FinishConfirm, ConfirmSave, LoadSlots, SelectSlot,
        EnterReplayName, ViewHelp = 14, EnterScoreName, ViewOptions, FinishMenu = 18
    };

    State state = Closed, previous = Closed;
    Menu menu = StartPause;
    int namePos = 0;
    int clearResult = 0, skipName = 0, replayEnded = 0;
    int savedWaitIndex = FRAME_WAIT_DEFAULT;
    std::array<ReplayInf *,50> replays = {nullptr};
    char name[9] = {};
    float savedSpeed = 0;
    double savedSoundTime = 0;
    char savedSoundName[256] = {};
    PauseFlags flags;
    SprtGroupInf *group = nullptr;

    PauseInf();
    ~PauseInf() override;
    void Play() override;
    int Init();
    int isPaused() { return state; }
    void setState(State n);
    void setMenuSub(Menu n) { menu = n; timer = 0; }
    void PauseCapture();
    void OpenGameOver();
    void OpenReplayEnd();
    void OpenClear();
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
