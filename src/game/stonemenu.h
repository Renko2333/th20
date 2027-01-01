#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "select.h"
#include "stone.h"

class PlayerSlotInf;

class StoneMenuInf : public TaskInf {
public:
    enum Position {
        Center, Main = STONE_MAIN + 1, Normal = STONE_NORMAL + 1,
        Focused = STONE_FOCUSED + 1, Attack = STONE_ATTACK + 1, PositionCount
    };
    enum Display { SelectEquipment, InGame, RecordMarker };
    static constexpr int StandardEntries = enumCount<CharacterType> * enumCount<StoneType> * enumCount<StoneSlot>;
    static constexpr int TextEntries = StandardEntries + CHARACTER_COUNT * MAIN_STONE_COUNT;

    SprtGroupInf *group = nullptr;
    enum Mode { Hidden, Equipment, Status, Confirmed };
    Mode mode = Hidden;
    CTimer time;
    CursorInf slot, choice;
    int selected = 0;
    SprtID base, icon, left, right, guide, label, cursor, panel, marker;
    FVector position;
    using TextLine = char[256];
    TextLine names[TextEntries] = {};
    static constexpr int DescriptionLines = 5;
    TextLine description[TextEntries][DescriptionLines] = {};
    enum Phase {
        Closed, Opening, Reopening, SelectSlot, SelectStone,
        Closing, OpenPanel, UpdatePanel, ShowMarker
    };
    Phase phase = Closed;
    bool playerOverPanel = false;
    int player = 0;
    PlayerSlotInf *owner = nullptr;

    StoneMenuInf() {}
    ~StoneMenuInf() override;
    void Play() override { TaskInf::Play(); }
    SprtGroupInf *getSprtGroup() { return group; }
    const char *getName(int index) const { return names[index * STONE_SLOT_COUNT]; }
    void setSlot(int index);
    int Init(int index);
    int Calc();
    int Draw();
    enum MainPreview { NoPreview, MainSlot, MainList };
    MainPreview isAlternate();
    bool isDisplayed() { return mode != Hidden; }
    bool isFinished() { return mode == Confirmed; }
    void setMenuMarker(int n) { marker.sendInterruptNowVariant(n); }
    void Show(Display action);
    void End();
    void Erase();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};

StoneMenuInf *getUpgradeMenu();
