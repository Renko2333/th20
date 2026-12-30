#pragma once
#include "playdata.h"
#include "../core/sprtlib.h"
#include "../core/task.h"

extern int g_CardDifficulty[113];
extern int g_PracticeCards[8][13][5];
extern BYTE g_CardStage[113];
int getCardCount(int difficulty);

class CardInf : public TaskInf {
public:
    SprtID label, parts[3], bonus;
    CTimer timer;
    char name[64] = {};
    int number = 0;
    struct {
        unsigned running : 1;
        unsigned eligible : 1;
        unsigned dimmed : 1;
        unsigned fixedValue : 1;
        unsigned bit4 : 1;
        unsigned bombActive : 1;
        unsigned timing : 1;
        unsigned bit7 : 1;
        unsigned bottom : 1;
        unsigned keepBackground : 1;
    } flags = {};
    int value = 0, initialValue = 0, duration = 0;
    int sequence = 0, state8c = 0, state90 = 0;
    double start = 0, elapsed = 0;
    int resultTime = 0;
    FVector position;
    int stateB8 = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    CardInf() noexcept;
    ~CardInf() override;
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    int Init(int index);
    int Calc();
    int Draw();
    bool isActive() { return flags.running != 0; }
    int GetFrames() { return state90; }
    int isBonusTime() { return timer >= 60; }
    int isUnder() { return flags.bottom; }
    void ResetBonus();
    int isLocked() { return flags.fixedValue; }
    void NoDecay() { flags.fixedValue = 1; }
    void NoBonus() { flags.bit4 = 1; bonus.setErase(); }
    void setTextBottom(int n) { flags.bottom = n; }
    bool isReduced() { return isActive() && flags.bombActive; }
    void setTimeOver() { flags.bit7 = 1; }
    void Start(int id, char *title, int frames, int actor);
    void End();
    void resetTimeOver() { flags.bit7 = 0; }
    int isTimeOver() { return flags.bit7; }
    void setBackground(int enabled) { flags.keepBackground = enabled; }
    void CalcTime();
    void setCardTime(int seconds, int fraction) {
        resultTime = (seconds+66) % 1000 * 100;
        resultTime += (fraction+33) % 100;
        resultTime += (seconds+fraction+22) * 100000;
    }
    int checkTime() {
        int seconds = resultTime / 100 % 1000;
        int fraction = resultTime % 100;
        int sum = resultTime / 100000;
        return sum - 22 != (seconds+934) % 1000 + (fraction+67) % 100;
    }
    void getCardTime(int *seconds, int *fraction) {
        if (checkTime()) {
            *seconds = 999;
            *fraction = 99;
        } else {
            *seconds = (resultTime / 100 % 1000 + 934) % 1000;
            *fraction = (resultTime % 100 + 67) % 100;
        }
    }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

CardInf *startCard(int index);
void CalcTimeAll();

void endCard(int index);
