#pragma once
#include "scenes.h"
#include "../core/task.h"
#include "../core/sprtlib.h"

class StageClearInf : public TaskInf {
public:
    SprtGroupInf *group = nullptr;
    SprtID panel, effect;
    enum State { Initial, ShowBonus, Prepare, Wait = 4, Closing = 6 };
    int state1c = 0, mode = 0;
    State state = Initial;
    int bonus = 0;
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
