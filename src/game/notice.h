#pragma once
#include "sprtgroup.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"

class NoticeInf : public TaskInf {
public:
    int state = 0;
    CTimer timer;
    CursorInf select;
    std::array<SprtID,7> sprites;
    SprtID extra;
    int finished = 0;
    float offset = 0;
    int number = 0;
    SprtGroupInf *group = nullptr, *extraGroup = nullptr;
    void *data = nullptr;
    int page = 0;
    char file[128] = {};
    unsigned size = 0;

    NoticeInf() noexcept;
    ~NoticeInf() override;
    void Play() override { calc->setFuncActive(); draw->setFuncActive(); }
    void SetNumber(int n) { number = n; }
    int IsFinished() { return finished; }
    int Init();
    int Calc();
    void sprtNew(int i);
    void sendInterrupt1(int i) { g_Sprt->sendInterrupt(sprites[i],1); }
    int Draw() { return FUNC_NEXT; }
    static int calcFunc(void *p) { return static_cast<NoticeInf *>(p)->Calc(); }
    static int drawFunc(void *p) { return static_cast<NoticeInf *>(p)->Draw(); }
    static void LoadThread(void *);
};

extern NoticeInf *g_Notice;
NoticeInf *startNotice(int number);
