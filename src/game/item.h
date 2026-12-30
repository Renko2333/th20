#pragma once
#include "playdata.h"
#include "itemdata.h"
#include <cstring>
#include "../core/task.h"
#include "../core/sprtlib.h"

class ItemDataInf {
public:
    LinkInf<ItemDataInf *> link{this};
    LinkListInf<ItemDataInf *> *freeList = nullptr;
    SprtInf sprite, indicator;
    SprtID effect;
    FVector position, velocity;
    float speed = 0, angle = 0;
    CTimer time, timer;
    enum State { Free, Falling, StoneRise, AutoCollect, Attracted, StoneWait };
    State state = Free;
    ItemType type = ITEM_NONE;
    int aboveTop = 0;
    float collectSpeed = 0;
    int delay = 0, state38 = 0, state3c = 0, sound = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    int NewEffect();
    int NewStone();
    void Delete();
    void getPoint();
    void gainFullPower();
    void grantPower();
    void grantPowerLarge();
};

class ItemInf : public TaskInf {
public:
    int state10 = 0;
    funcChainInf *draw2 = nullptr;
    static constexpr int NormalCapacity = 512;
    static constexpr int StoneCapacity = 1024;
    std::array<ItemDataInf,NormalCapacity + StoneCapacity> pool;
    LinkListInf<ItemDataInf *> live, free, smallFree;
    float value60 = 0;
    int state64 = 0, created = 0, meter = 0, count = 0, state74 = 0, duplicates = 0;
    int state7c = 0, state80 = 0, state84 = 0;
    FVector position;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    ItemInf() noexcept;
    ~ItemInf() override;
    void Play() override;
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    void setMoveRate(float n) { value60 = n; }
    int Init(int index);
    void Reset() {
        created = 0;
        meter = 0;
        state74 = 0;
        std::memset(pool.data(),0,sizeof(ItemDataInf)*pool.size());
        live.Init(nullptr);
        free.Init(nullptr);
        for (int i = 0; i < NormalCapacity; ++i) {
            pool[i].link.InitData(&pool[i]);
            pool[i].freeList = &free;
            free.Insert(&pool[i].link);
        }
        smallFree.Init(nullptr);
        for (int i = 0; i < StoneCapacity; ++i) {
            pool[i+NormalCapacity].link.InitData(&pool[i+NormalCapacity]);
            pool[i+NormalCapacity].freeList = &smallFree;
            smallFree.Insert(&pool[i+NormalCapacity].link);
        }
        value60 = 1;
        state80 = 0;
        state7c = 100;
        duplicates = 0;
    }
    int Calc();
    int Draw(int pass);
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int drawFunc2(void *p);
    ItemDataInf *New(ItemType type, const FVector &pos, int color, float angle, float speed,
                        int delay, int mode, int sound);
    void NewWithSpread(const FVector &pos, int n, ItemType type);
};

ItemInf *startItem(int index);
void endItem(int index);
