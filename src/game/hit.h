#pragma once
#include "../core/move.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "playdata.h"
#include "enemyid.h"
#include "hitid.h"

class ShotInf;

class HitInf {
public:
    using HitFunc = int (*)(HitInf *, const FVector &, const Vector2 *, float, float);
    enum Callback { NoCallback, ShotCallback, BeamCallback, CallbackCount };
    enum Shape : unsigned { Box, Circle, Ellipse, Polygon, Star };
    static constexpr int DamageGroups = 4;

    HitInf() noexcept {}
    LinkInf<HitInf *> link{this};
    struct {
        unsigned active : 1;
        Shape shape : 3;
        unsigned bomb : 1;
        unsigned kill : 1;
        unsigned itemReward : 1;
    } flags = {};
    float radius = 0, innerRadius = 0, growth = 0;
    Radian angle;
    float turn = 0;
    Vector2 size;
    MoveInf move;
    CTimer timer;
    HitID id;
    int shotID = 0, damage = 0, totalDamage = 0, limit = 0, hitInterval = 0;
    EnemyID last;
    int delay = 0, damageGroup = 0;
    EnemyID target;
    Callback callback = NoCallback;
    int outerVertexCount = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    bool isExtra() { return id.getID() & 0x1000000 ? true : false; }
    void setPosition(const FVector &pos) { move.SetPosition(pos); }
    void setBomb() { flags.bomb = 1; }
    void setInterval(int n) { hitInterval = n; }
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
    void setHitCallback(Callback n) { callback = n; }
    void setShotID(int n) { shotID = n; }
    void setShotFlag(int value) { flags.itemReward = value; }
    int GetDamage() { return totalDamage; }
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

HitCtrlInf *startHit(int index);
void endHit(int index);
