#pragma once
#include "effect.h"
#include "select.h"
#include "stone.h"

class PlayerSlotInf;

class StoneMenuInf : public TaskInf {
public:
    static constexpr int StandardEntries = enumCount<CharacterType> * enumCount<StoneType> * enumCount<StoneSlot>;
    static constexpr int TextEntries = StandardEntries + CHARACTER_COUNT * MAIN_STONE_COUNT;

    SprtGroupInf *group = nullptr;
    int mode = 0;
    CTimer time;
    CursorInf slot, choice;
    int selected = 0;
    SprtID base, icon, left, right, guide, label, cursor, panel, marker;
    FVector position;
    char names[TextEntries][256] = {};
    char description[TextEntries][5][256] = {};
    int drawMode = 0;
    bool state210f8 = false;
    int player = 0;
    PlayerSlotInf *owner = nullptr;

    StoneMenuInf() {}
    ~StoneMenuInf() override;
    void Play() override { TaskInf::Play(); }
    SprtGroupInf *getSprtGroup() { return group; }
    char *getName(int index) { return names[index * STONE_SLOT_COUNT]; }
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
