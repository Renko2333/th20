#pragma once
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"
#include "message.h"
#include "stagedata.h"
#include <cstdint>

class MsgInf {
    enum Command : BYTE {
        Stop, CreateFace, CreatePortrait, RemoveFace = 4, RemovePortrait, EraseText,
        FaceSpeaker, PortraitSpeaker, NoSpeaker, EnableSkip, Wait, Signal,
        ChangeFace, ChangePortrait, TextFirst, TextSecond, ShowLine, ClearText,
        BossMusic, ShowName, StageClear, FadeMusic, FaceEvent, PortraitEvent,
        TextOffset, UseMincho, Fade, SetPosition, BubbleType, SecondPortrait = 31,
        SetSpeaker, DimPortrait, LightPortrait, ShowNotice, SetGameFlag17
    };

public:
    int number = 0;
    CTimer time, scriptTime, wait;
    std::array<SprtID,STAGE_ACTOR_COUNT> faces, portraits;
    SprtID id54;
    SprtID text1, text2, ruby1, ruby2;
    SprtID nameSprite, bubble, id70;
    int state74 = 0, state78 = 0;
    CursorInf choice;
    int stateC8 = 0;
    MsgCommand *data = nullptr;
    FVector positions[4];
    int signalTime = 0;
    struct {
        unsigned allowSkip : 1 = 0;
        unsigned useMincho : 1 = 0;
        unsigned bubbleType : 4 = 0;
        unsigned skipPressed : 1 = 0;
    } flags;
    int textLine = 0, state10c = 0, inputDelay = 0;
    int speaker = 0;
    DWORD textColors[4] = {};
    FVector position;
    float bubbleWidth = 0;
    int state138 = 0, bubbleStyle = 0;

    explicit MsgInf(MsgCommand *data);
    ~MsgInf();
    int getTextResult() { return signalTime; }
    int Anim();
    void setLinePosition(SprtInf *sprite);
    void setDisplay();
    void setLinesHidden();
    void eraseBubble() { bubble.setErase(); }
    void sprtNewMessage(float x, float y, float width, int style);
    void setSize(float width, int style);
    int Calc();
};

class FrontInf : public TaskInf {
public:
    static constexpr size_t MaxIcons = 7;
    std::array<SprtID,MaxIcons> lives, bombs;
    static constexpr int TimeDigits = 2;
    std::array<SprtID,TimeDigits> cardTimeDigits;
    std::array<SprtInf *,MaxIcons> lifeIcons = {nullptr};
    std::array<SprtInf *,MaxIcons> bombIcons = {nullptr};
    std::array<SprtInf *,TimeDigits> cardTimeSprites = {nullptr};
    SprtID id90;
    std::array<SprtID,10> bonusDigits;
    std::array<SprtID,3> notices;
    SprtID idC8, bossName;
    static constexpr int MaxMarks = 10;
    std::array<SprtID,MaxMarks> marks;
    SprtID idF8, idFC, id100, id104, id108, id10c, id110, cardTimePanel, id118;
    int state11c = 0;
    float value120 = 0, value124 = 0;
    int state128 = 0, state12c = 0, state130 = 0, state134 = 0, showCardTime = 0;
    SprtID id13c;
    CTimer timer;
    funcChainInf *drawField = nullptr;
    std::uint64_t highScore = 0, score = 0, scoreStep = 0;
    SprtGroupInf *logo = nullptr;
    float value174 = 0, value178 = 0;
    int state17c = 0, markCount = 0;
    struct {
        float value = 0;
        int state = 0;
    } gauges[4];
    enum TimerState : unsigned { TimerNormal, TimerNear, TimerHidden };
    struct {
        unsigned bit0 : 1 = 0;
        unsigned state1 : 2 = 0;
        unsigned bit3 : 1 = 0;
        unsigned bit4 : 1 = 0;
        unsigned dirty : 3 = 0;
        unsigned bit8 : 1 = 0;
        TimerState timerState : 2 = TimerNormal;
        unsigned state11 : 2 = 0;
        unsigned bit13 : 1 = 0;
    } flags;
    CTimer timer2;
    int state1b8 = 0;
    MsgInf *message = nullptr;
    MessageTable *messageData = nullptr;
    struct {
        int seconds, hundredths, previous;
    } countdown = {0,0,0};
    static constexpr int VisibleBars = 2;
    static constexpr int GaugeCount = 4;
    static constexpr int FirstGaugeSprite = 3;
    static constexpr int BarSprites = FirstGaugeSprite + GaugeCount;
    struct {
        float fill = 0, target = 0;
        int life = 0, state0c = 0;
        struct {
            float fraction = 0;
            int state = 0;
        } gauges[GaugeCount];
        SprtID sprites[BarSprites];
        int active = 0, dimmed = 0;
    } bars[3];
    SprtGroupInf *group;
    int state2d0 = 0;

    FrontInf();
    ~FrontInf() override;
    void Play() override;
    static FrontInf *start();
    int Init();
    int LoadStage();
    int Calc();
    int DrawFront();
    int DrawField();
    void UnloadStage();
    void ReleaseStage();
    int isMessage() { return message != nullptr; }
    int getMessageResult() { return message->getTextResult(); }
    void startMessage(int index);
    void setMarkCount(int value) { markCount = value; }
    void eraseNotice();
    void requestFade() { notices[0].sendInterrupt1(); }
    void setBonusDraw();
    void setBonusHidden();
    void sprtHidePair() { cardTimeSprites[0]->setHidden(); cardTimeSprites[1]->setHidden(); }
    void setDone() { flags.bit4 = 1; }
    void setCardTime(int seconds, int hundredths) {
        countdown.seconds = seconds > 99 ? 99 : seconds;
        countdown.hundredths = seconds > 99 ? 99 : hundredths;
    }
    MsgInf *getLastMessage() { return message; }
    SprtGroupInf *getSprtGroupLogo() { return logo; }
    void sprtNewNotice() { id104 = getSprtGroup()->sprtNew("front",48); }
    void setLives(int n, int pieces, int limit);
    void setBombs(int bombs, int pieces, int limit);
    enum Bonus {
        CardCaptured, CardFailed, FullPower, HighScore, Extend, Bonus6 = 6
    };
    void startBonus(Bonus result, int value);
    void CalcScore();
    void OnStageEnd();
    SprtGroupInf *getSprtGroup() { return group; }
    void sprtNewName();
    void startLogo();
    void setTargetGauge(int boss, int index, float fraction, int state) {
        bars[boss].gauges[index].fraction = fraction;
        bars[boss].gauges[index].state = state;
    }
    void FinishBonus();
    void setSpellCard() {
        cardTimeSprites[0]->sendAnimInterrupt2();
        cardTimeSprites[1]->sendAnimInterrupt2();
    }
    void setSpellCardEnd() {
        cardTimeSprites[0]->sendAnimInterrupt3();
        cardTimeSprites[1]->sendAnimInterrupt3();
    }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int drawFieldFunc(void *p);
};

inline FrontInf *g_Front;
inline FrontInf *getFront() { return g_Front; }
