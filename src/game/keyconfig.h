#pragma once
#include "select.h"
#include "../core/task.h"
#include "../core/timer.h"
#include "../core/vector.h"

class KeyConfigTaskInf : public TaskInf {
public:
    int state10 = 0;
    CursorInf select;
    short pad[16] = {}, xinput[16] = {}, keyboard[16] = {};
    CTimer timer, flash;
    FVector position;
    CTimer shake;
    int state = 0, sub = 0;
    int devices[2] = {};
    int player = 0, refresh = 0;

    KeyConfigTaskInf() noexcept;
    ~KeyConfigTaskInf() override;
    void Play() override;
    int Init(const FVector &pos);
    void setState(int n);
    void setPhase(int n) { sub = n; timer = 0; }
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
