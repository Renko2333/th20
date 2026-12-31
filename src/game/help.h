#pragma once
#include "sprtgroup.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"

class HelpInf : public TaskInf {
public:
    int state = 0;
    CTimer timer;
    CursorInf select;
    SprtID sprites[14];
    int finished = 0;
    float offset = 0;
    SprtGroupInf *group = nullptr;
    void *data = nullptr;
    int stateB8 = 0;
    char file[128] = {};
    unsigned size = 0;

    HelpInf() noexcept;
    ~HelpInf() override;
    void Play() override;
    int Init();
    int Calc();
    void sprtNew(int script, const FVector &pos);
    void selectItem(int i) { g_Sprt->sendInterruptNow(sprites[i],2); }
    void sendInterrupt3(int i) { g_Sprt->sendInterruptNow(sprites[i],3); }
    void sendInterrupt1(int i) { g_Sprt->sendInterrupt(sprites[i],1); }
    void sendInterrupt(int i, short event) { sprites[i].sendInterruptNow(event); }
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static void GroupLoadThread(void *);
    static void FileReadThread(void *);
    void setYOffset(float y) { offset = y; }
    int isFinished() { return finished; }
};

extern HelpInf *g_Help;
HelpInf *startHelp();
