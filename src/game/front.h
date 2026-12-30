#pragma once
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"
#include "message.h"
#include "stagedata.h"
#include <cstdint>

class MsgInf {
public:
    int state = 0;
    CTimer time, time2, time3;
    std::array<SprtID,STAGE_ACTOR_COUNT> faces, portraits;
    SprtID id54, id58, id5c, id60, id64, id68, id6c, id70;
    int state74 = 0, state78 = 0;
    CursorInf choice;
    int stateC8 = 0;
    MsgCommand *data = nullptr;
    FVector positions[4];
    int state100 = 0;
    struct {
        unsigned bit0 : 1 = 0;
        unsigned bit1 : 1 = 0;
        unsigned state2 : 4 = 0;
        unsigned bit6 : 1 = 0;
    } flags;
    int state108 = 0, state10c = 0, state110 = 0;
    int line = 0;
    int lines[4] = {};
    FVector position;
    float value134 = 0;
    int state138 = 0, state13c = 0;

    explicit MsgInf(MsgCommand *data);
    ~MsgInf();
    int getTextResult() { return state100; }
    int Anim();
    void setLinePosition(SprtInf *sprite);
    void setDisplay();
    void setLinesHidden();
    void eraseBubble() { id6c.setErase(); }
    void sprtNewMessage(float x, float y, float width, int style);
    void setSize(float width, int style);
    int Calc();
};

class FrontInf : public TaskInf {
public:
    static constexpr size_t MaxIcons = 7;
    std::array<SprtID,MaxIcons> lives, bombs;
    std::array<SprtID,2> pair;
    std::array<SprtInf *,MaxIcons> lifeIcons = {nullptr};
    std::array<SprtInf *,MaxIcons> bombIcons = {nullptr};
    std::array<SprtInf *,2> pairIcons = {nullptr};
    SprtID id90;
    std::array<SprtID,10> digits;
    std::array<SprtID,3> items;
    SprtID idC8, idCC;
    std::array<SprtID,10> counters;
    SprtID idF8, idFC, id100, id104, id108, id10c, id110, id114, id118;
    int state11c = 0;
    float value120 = 0, value124 = 0;
    int state128 = 0, state12c = 0, state130 = 0, state134 = 0, state138 = 0;
    SprtID id13c;
    CTimer timer;
    funcChainInf *drawField = nullptr;
    std::uint64_t highScore = 0, score = 0, previous = 0;
    SprtGroupInf *logo = nullptr;
    float value174 = 0, value178 = 0;
    int state17c = 0, state180 = 0;
    struct {
        float value = 0;
        int state = 0;
    } gauges[4];
    struct {
        unsigned bit0 : 1 = 0;
        unsigned state1 : 2 = 0;
        unsigned bit3 : 1 = 0;
        unsigned bit4 : 1 = 0;
        unsigned dirty : 3 = 0;
        unsigned bit8 : 1 = 0;
        unsigned state9 : 2 = 0;
        unsigned state11 : 2 = 0;
        unsigned bit13 : 1 = 0;
    } flags;
    CTimer timer2;
    int state1b8 = 0;
    MsgInf *message = nullptr;
    MessageTable *messageData = nullptr;
    int state1c4 = 0, state1c8 = 0;
    int state1cc = 0;
    struct {
        float fill = 0, target = 0;
        int life = 0, state0c = 0;
        struct {
            float value = 0;
            int state = 0;
        } gauges[4];
        SprtID sprites[7];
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
    void setMarkCount(int value) { state180 = value; }
    void eraseNotice();
    void requestFade() { items[0].sendInterrupt1(); }
    void setBonusDraw();
    void setBonusHidden();
    void sprtHidePair() { pairIcons[0]->setHidden(); pairIcons[1]->setHidden(); }
    void setDone() { flags.bit4 = 1; }
    void setCardTime(int seconds, int fraction) {
        state1c4 = seconds > 99 ? 99 : seconds;
        state1c8 = seconds > 99 ? 99 : fraction;
    }
    MsgInf *getLastMessage() { return message; }
    SprtGroupInf *getSprtGroupLogo() { return logo; }
    void sprtNewNotice() { id104 = getSprtGroup()->sprtNew("front",48); }
    void setLives(int n, int pieces, int limit);
    void setBombs(int bombs, int pieces, int limit);
    void startBonus(int result, int value);
    void CalcScore();
    void OnStageEnd();
    SprtGroupInf *getSprtGroup() { return group; }
    void sprtNewName();
    void startLogo();
    void setTargetGauge(int boss, int index, float value, int state) {
        bars[boss].gauges[index].value = value;
        bars[boss].gauges[index].state = state;
    }
    void FinishBonus();
    void setSpellCard() {
        pairIcons[0]->sendAnimInterrupt2();
        pairIcons[1]->sendAnimInterrupt2();
    }
    void setSpellCardEnd() {
        pairIcons[0]->sendAnimInterrupt3();
        pairIcons[1]->sendAnimInterrupt3();
    }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int drawFieldFunc(void *p);
};

inline FrontInf *g_Front;
inline FrontInf *getFront() { return g_Front; }
