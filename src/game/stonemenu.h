#pragma once
#include "effect.h"
#include "select.h"
#include "stone.h"

class PlayerSlotInf;

class StoneMenuInf : public TaskInf {
public:
    SprtGroupInf *group = nullptr;
    int mode = 0;
    CTimer time;
    CursorInf slot, choice;
    int selected = 0;
    SprtID base, icon, left, right, guide, label, cursor, panel, marker;
    FVector position;
    char names[88][256] = {};
    char description[88][5][256] = {};
    int drawMode = 0;
    bool state210f8 = false;
    int player = 0;
    PlayerSlotInf *owner = nullptr;

    StoneMenuInf() {}
    ~StoneMenuInf() override;
    void Play() override { TaskInf::Play(); }
    SprtGroupInf *getSprtGroup() { return group; }
    char *getName(int index) { return names[index*4]; }
    void setSlot(int index);
    int Init(int index);
    int Calc();
    int Draw();
    int isAlternate();
    bool isDisplayed() { return mode != 0; }
    bool isFinished() { return mode == 3; }
    void setMenuMarker(int n) { marker.sendInterruptNowVariant(n); }
    void Show(int action);
    void End();
    void Erase();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

StoneMenuInf *getUpgradeMenu();
