#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"

class StageClearInf : public TaskInf {
public:
    SprtGroupInf *group = nullptr;
    SprtID panel, effect;
    int state1c = 0, mode = 0, state = 0, bonus = 0;
    CTimer timer, timer2;
    int state4c = 0;
    int values[16] = {};
    int state90 = 0, state94 = 0;

    StageClearInf() noexcept;
    ~StageClearInf() override;
    void Play() override { calc->setFuncActive(); draw->setFuncActive(); }
    int Init(int type);
    int Calc();
    int Draw();
    static int calcFunc(void *p) { return static_cast<StageClearInf *>(p)->Calc(); }
    static int drawFunc(void *p) { return static_cast<StageClearInf *>(p)->Draw(); }
};

extern StageClearInf *g_StageClear;
StageClearInf *startStageClear(int mode);
