#pragma once
#include "select.h"
#include "../core/task.h"
#include "../core/timer.h"
#include "../core/vector.h"

class KeyConfigTaskInf : public TaskInf {
public:
    int state10 = 0;
    CursorInf select;
    static constexpr int ButtonSlots = 16;
    short pad[ButtonSlots] = {}, xinput[ButtonSlots] = {}, keyboard[ButtonSlots] = {};
    CTimer timer, flash;
    FVector position;
    CTimer shake;
    enum State { Start, DeviceMenu, ButtonMenu, Closing };
    enum Phase { Prepare, Delay, Select, Confirm, Finish };
    enum DeviceItem { Device, ResetAll, Quit, DeviceItemCount };
    State state = Start;
    Phase phase = Prepare;
    int devices[2] = {};
    int player = 0, refresh = 0;

    KeyConfigTaskInf() noexcept;
    ~KeyConfigTaskInf() override;
    void Play() override;
    int Init(const FVector &pos);
    void setState(State n);
    void setPhase(Phase n) { phase = n; timer = 0; }
    int Calc();
    int Draw();
    int showPads();
    int showPadsDraw();
    int showKeys();
    int showKeysDraw();
    void swapKey(int index, int button);
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

extern KeyConfigTaskInf *g_KeyConfig;
KeyConfigTaskInf *startKeyConfig(const FVector &pos);
