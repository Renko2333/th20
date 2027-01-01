#pragma once
#include "../core/config.h"
#include "../core/task.h"
#include "../core/timer.h"
#include "playdata.h"

class GameInf : TaskInf {
public:
    CTimer time;
    CTimer stageTime;
    int state30 = 0;
    int phaseStep = 0;
    ConfigInf config;
    struct {
        unsigned bit0 : 1;
        unsigned bit1 : 1;
        unsigned loading : 1;
        unsigned loadFailed : 1;
        unsigned suspended : 1;
        unsigned bit5 : 1;
        unsigned clear : 1;
        unsigned ending : 1;
        unsigned bit8 : 1;
        unsigned bits9 : 2;
        unsigned bit11 : 1;
        unsigned changing : 1;
        unsigned bits13 : 3;
        unsigned bit16 : 1;
        unsigned bit17 : 1;
        unsigned bit18 : 1;
        unsigned bit19 : 1;
        unsigned bits20 : 3;
        unsigned bit23 : 1;
        unsigned bits24 : 2;
        unsigned started : 1;
    } state = {};
    int stateEc = 0;
    int stateF0 = 0;
    int stateF4 = 0;
    double timeF8 = 0;
    double time100 = 0;
    ReplayMode playMode = REPLAY_RECORD;
    int endingFrames = 0;

    GameInf() noexcept;
    ~GameInf() override;
    static GameInf *start(ReplayMode mode);
    static void end(void *game);
    int LoadStage();
    static void StageThread(void *);
    void turnOnFlag17() { state.bit17 = 1; }
    void setBit23(int n) { state.bit23 = n; }
    int InitStage();
    int NextStage();
    int StageEnd();
    int Calc();
    int Draw();
    static int calcFunc(void *p) { return static_cast<GameInf *>(p)->Calc(); }
    static int drawFunc(void *p) { return static_cast<GameInf *>(p)->Draw(); }
    void setClear() { state.clear = 1; endingFrames = 0; }
    bool isSuspended() { return state.suspended; }
    void setActiveEnding() { state.ending = 1; endingFrames = 0; }
    void resetClear() { state.clear = 0; }
    void setStep(int n) { g_GameData.play.setStep(n); phaseStep = n; }
    int getCount() { return time.Get(); }
    ReplayMode isReplay() { return playMode; }
    int isPaused() { return state.bit0 | state.loading; }
    int isLoading() { return state.loading; }
    int isStopped() { return state.bit1; }
    int isState16() { return state.bit16; }
    bool isBlocked() { return state.ending; }
    bool hasClearFlag() { return state.clear; }
    int isFlag19() { return state.bit19; }
    int isActive() { return calc && calc->isActive(); }
    int isStageEmpty();
};

inline GameInf *g_Game;
extern int g_ExtraGalleryMode;
extern int continueLimit[6];
extern int minRank[6];
extern int maxRank[6];
const char *getDataPath(const char *filename);
