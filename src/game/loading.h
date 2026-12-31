#pragma once
#include "sprtgroup.h"
#include "../core/task.h"
#include "../core/sprtlib.h"

class LoadingInf : public TaskInf {
public:
    ThreadInf worker;
    int state20 = 0;
    SprtInf sprite;
    SprtID id;
    SprtGroupInf *group = nullptr;
    int showLogo = 0;
    int showText = 0;
    int frames = 0;

    LoadingInf() noexcept;
    ~LoadingInf() override;
    static LoadingInf *start();
    int getCount() { return frames; }
    void closeLogo() { g_Sprt->deleteSprtGroup(SPRT_GROUP_SIG); }
    int Init();
    int Calc();
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int LoadThread(LoadingInf *loading);
};

extern LoadingInf *g_Loading;
