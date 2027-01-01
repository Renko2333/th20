#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "message.h"

class EndingMsgInf {
    enum Command : BYTE {
        Stop, ShowLine = 3, ClearText, Wait, WaitPage, LoadGroup, ShowSprite,
        TextColor, PlayMusic, FadeMusic, Credits, FadeIn, FadeOut, ShowNormal,
        ShowHard, ShowLunatic
    };

public:
    int number = 0;
    CTimer time, scriptTime, wait;
    static constexpr int LineCount = 5;
    std::array<SprtID,LineCount> text, ruby;
    MsgCommand *data;
    FVector positions[2];
    const char *filename = nullptr;
    struct {
        unsigned bit0 : 1;
        unsigned credits : 1;
        unsigned loading : 1;
    } flags = {};
    int line = 0;
    DWORD color = 0xffffff, edge = 0xffffff;
    std::array<SprtGroupInf *,4> groups = {};
    std::array<SprtID,16> sprites;
    ThreadInf worker;
    int group = 0;

    EndingMsgInf(MsgCommand *source, int id);
    ~EndingMsgInf();
    int Anim();
    int Calc();
    int Load();
    int isLoading() { return flags.loading; }
    int isOnCredits() { return flags.credits; }
    void startCredits() { flags.credits = 1; }
};

class EndingInf : public TaskInf {
public:
    int state = 0;
    MessageTable *file = nullptr;
    EndingMsgInf *message = nullptr;
    int number = 0;
    struct {
        unsigned first : 1;
        unsigned firstCredits : 1;
        unsigned playback : 1;
        unsigned finished : 1;
    } flags = {};
    int frame = 0;

    EndingInf() noexcept;
    ~EndingInf() override;
    void Play() override { calc->setFuncActive(); draw->setFuncActive(); }
    int Init();
    int Calc();
    int Draw() { return FUNC_NEXT; }
    static int calcFunc(void *p) { return static_cast<EndingInf *>(p)->Calc(); }
    static int drawFunc(void *p) { return static_cast<EndingInf *>(p)->Draw(); }
    static int LoadThread(void *);
    int Load();
    int isFirst() { return flags.first; }
    int isFirstCredits() { return flags.firstCredits; }
    int isPlayback() { return flags.playback; }
    int isEnd() { return flags.finished; }
    MessageTable *read(const char *name);
};

extern EndingInf *g_Ending;
extern int g_EndingIndex;
EndingInf *startEnding();
