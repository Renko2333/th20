#pragma once
#include "gallery.h"
#include "sprtgroup.h"
#include "imagepage.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"

class NoticeInf : public TaskInf {
public:
    enum Mode { Start, Active, Closing, ClosingExtra } state = Start;
    CTimer timer;
    CursorInf select;
    std::array<SprtID,7> sprites;
    SprtID extra;
    int finished = 0;
    float offsetX = 0;
    int number = NOTICE_NONE;
    SprtGroupInf *group = nullptr, *extraGroup = nullptr;
    ImagePageInf page = {};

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
