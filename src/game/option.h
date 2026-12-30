#pragma once
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"

class OptionTaskInf : public TaskInf {
public:
    int state = 0;
    CursorInf select;
    CTimer timer;
    FVector position;
    CTimer timer2, timer3;
    int inGame = 0;
    int sub = 0;

    OptionTaskInf() noexcept;
    ~OptionTaskInf() override;
    void Play() override;
    int Init(const FVector &pos);
    int Calc();
    int Draw();
    void setVolume();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    void SetInGame(int n) { inGame = n; }
    void setSub(int n) { sub = n; timer = 0; }
};

extern OptionTaskInf *g_Option;
OptionTaskInf *startOption(const FVector &pos);
