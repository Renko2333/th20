#pragma once
#include "playdata.h"
#include "hitid.h"
#include "../core/move.h"
#include "../core/sprtlib.h"
#include "../core/task.h"

class BombBaseInf {
public:
    int state = 0;
    CTimer time, time2;
    MoveInf move;
    SprtID sprite, effect;
    int state78 = 0, state7c = 0;
    InterpolateInf<int> change;
    HitID hit;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    virtual ~BombBaseInf();
    virtual int Init(int index);
    virtual int Calc() { return 0; }
    virtual int Draw() { return 0; }
    virtual int StopAttack() { return 0; }
    virtual int Hit(const FVector *, const Vector2 *) { return 0; }
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
};

class BombInf : public TaskInf {
public:
    int state10 = 0;
    BombBaseInf *base = nullptr;
    int state = 0;
    CTimer timer;
    int state2c = 0, state30 = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    BombInf() noexcept;
    ~BombInf() override;
    int Calc();
    int Draw();
    int Hit(const FVector *pos, const Vector2 *size);
    int Init(int index);
    int Start();
    int StopAttack();
    bool isAble();
    bool isActive() { return state == 1; }
    bool hasBombStarted(int frames) { return state == 1 && timer < frames; }
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

BombInf *startBomb(int index);
void endBomb(int index);

using BombFactory = BombBaseInf *(*)(int index);
BombBaseInf *startBombReimuA(int index);
BombBaseInf *startBombMarisaA(int index);
extern BombFactory g_BombTable[2];
