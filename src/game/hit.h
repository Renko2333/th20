#pragma once
#include "../core/move.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "playdata.h"
#include "enemyid.h"

class HitInf;
class ShotInf;

class HitID {
    int number = 0;
public:
    HitID() noexcept {}
    HitID(int n) noexcept : number(n) {}
    int getID() { return number; }
    void operator=(int n) { number = n; }
    int operator==(const HitID &other) const { return number == other.number; }
    HitInf *getHit();
    HitID setBomb();
    void setPosition(const FVector &pos);
    void setFree();
};

class HitInf {
public:
    HitInf() noexcept {}
    LinkInf<HitInf *> link{this};
    struct {
        unsigned active : 1;
        unsigned shape : 3;
        unsigned bit4 : 1;
        unsigned bit5 : 1;
        unsigned bit6 : 1;
    } flags = {};
    float radius = 0, value1c = 0, growth = 0;
    Radian angle;
    float turn = 0;
    Vector2 size;
    MoveInf move;
    CTimer timer;
    HitID id;
    int state90 = 0, damage = 0, state98 = 0, limit = 0, stateA0 = 0;
    EnemyID last;
    int interval = 0, stateAc = 0;
    EnemyID target;
    int stateB4 = 0, stateB8 = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    bool isExtra() { return id.getID() & 0x1000000 ? true : false; }
    void setPosition(const FVector &pos) { move.SetPosition(pos); }
    void setBomb() { flags.bit4 = 1; }
    void setInterval(int n) { stateA0 = n; }
    void SetLimit(int n) { limit = n; }
    void SetWidth(float w) { size.x = w; }
    void setAngle(float a) { angle = a; }
    void setRotation(float a) { move.setRotation(a); angle = a; }
    void setBoxSize(const Vector2 &s) { size = s; }
    void setDamage(int n) { damage = n; }
    void setPositionMove(const MoveInf &v);
    void setSpeed(float n) { move.setSpeed(n); }
    int getDamagePower() { return damage; }
    float getSizeY() { return size.y; }
    void setHitCallback(int n) { stateB4 = n; }
    void setShotID(int n) { state90 = n; }
    void setShotFlag(int value) { flags.bit6 = value; }
    int GetDamage() { return state98; }
    PlayerSlotInf *getSlot() { return slot; }
    FVector &getPosition() { return move.getPosition(); }
    ShotInf *getShot();
    bool isHit(const FVector &pos, const Vector2 *extent, float rotation, float r);
    int setBox(const FVector &pos, float w, float h, float a, int duration, int power);
    int setCircle(const FVector &pos, float r, float rate, int duration, int power);
    void Calc();
    void setFree();
};

class HitCtrlInf : public TaskInf {
public:
    std::array<HitInf,256> pool;
    int nextID = 0;
    LinkListInf<HitInf *> live, free;
    int count = 0;
    CTimer timer;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    HitCtrlInf() noexcept;
    ~HitCtrlInf() override;
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    int Init(int index);
    int Calc();
    int Damage(const FVector &pos, const Vector2 *extent, float rotation, float radius,
               int *bomb, FVector *contact, int probe, EnemyID enemy);
    static int calcFunc(void *p);
    void advanceID();
    HitInf *getHit(HitID id);
    HitInf *getNewHit();
    void setFree(HitInf *hit);
    HitID newBox(const FVector &pos, float w, float h, float angle, int duration, int power);
    HitID newCircle(const FVector &pos, float r, float growth, int duration, int power);
};

using HitCallback = int (*)(HitInf *, const FVector &, const Vector2 *, float, float);
extern HitCallback const g_HitCallbacks[3];

HitCtrlInf *startHit(int index);
void endHit(int index);
