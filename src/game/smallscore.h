#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "playdata.h"

struct SmallScoreEntry {
    BYTE digits[12] = {};
    FVector position;
    float speed = 0;
    DWORD color = 0;
    CTimer time;
    float value30 = 0, value34 = 0;
    bool active = false;
    BYTE count = 0;
    int bonus = 0;
    float multiplier = 0;
};

class SmallScoreInf : public TaskInf {
public:
    SprtGroupInf *group = nullptr;
    int next = 0, state18 = 0;
    SprtInf sprite;
    SmallScoreEntry scores[18], secondary[18];
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    SmallScoreInf() noexcept;
    ~SmallScoreInf() override;
    void Play() override { calc->setFuncActive(); draw->setFuncActive(); }
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); }
    int Init(int index);
    void New(const FVector &position, int value, DWORD color);
    void NewBonus(const FVector &position, int value, float multiplier, DWORD color);
    int Calc();
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

SmallScoreInf *startSmallScore(int player);
void endSmallScore(int player);
