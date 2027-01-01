#pragma once
#include "select.h"
#include "../core/task.h"
#include "../core/timer.h"
#include "../core/vector.h"

class OptionTaskInf : public TaskInf {
public:
    int state = 0;
    CursorInf select;
    CTimer timer;
    FVector position;
    CTimer shake, flash;
    int inGame = 0;
    enum Item { Screen, MusicVolume, EffectVolume, KeyConfig, Defaults, Quit, ItemCount };
    enum Phase { Prepare, Delay, Select, OpenKeyConfig, ChangeDisplay, Closing };
    Phase phase = Prepare;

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
    void setPhase(Phase n) { phase = n; timer = 0; }
};

extern OptionTaskInf *g_Option;
OptionTaskInf *startOption(const FVector &pos);
