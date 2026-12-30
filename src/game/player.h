#pragma once
#include "playdata.h"
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "../core/move.h"
#include "effect.h"
#include "enemyid.h"
#include "hitid.h"

struct PlayerPoint {
    int x = 0, y = 0;
    PlayerPoint() = default;
    PlayerPoint(int x, int y) : x(x), y(y) {}
    PlayerPoint operator+(const PlayerPoint &b) const { return PlayerPoint(x+b.x,y+b.y); }
    PlayerPoint operator-(const PlayerPoint &p) const { return PlayerPoint(x-p.x,y-p.y); }
    PlayerPoint operator*(int n) const { return PlayerPoint(x*n,y*n); }
    PlayerPoint operator/(int n) const { return PlayerPoint(x/n,y/n); }
    PlayerPoint operator+=(const PlayerPoint &p) { x += p.x; y += p.y; return *this; }
    Vector2 getVector() {
        Vector2 v;
        v.x = x/128.f;
        v.y = y/128.f;
        return v;
    }
    void convert(const Vector2 &p) { x = int(p.x*128); y = int(p.y*128); }
    void convert(FVector &p) { p.x = x/128.f; p.y = y/128.f; p.z = 0; }
};

inline bool operator!=(const PlayerPoint &p, int n) { return p.x == n && p.y == n ? 0 : 1; }

class PlayerShotCtrlInf;

struct ShotDefinitionInf {
    signed char period, phase;
    short damage;
    float x, y, width, height, angle, value18, speed, value20, value24;
    signed char option, type;
    short sprite, sound, value2e, value30;
    signed char period2, phase2;
    int duration, group, value3c, value40, value44;
    int init, calc, draw, hit;
    int args[4];
    float f0, f1, f2, f3;
};

// The indexed tables start at 0x28, 0x88, 0xa8 and 0xd4.
struct PlayerShotDataInf {
    unsigned short state00, patternCount;
    int state04[3];
    float speed, slow, diagonal, slowDiagonal;
    int levels, step;
    int shots[8][3];
    int options[8], fullPower[8];
    int stateC8[3];
    Vector2 points[8][2][10];
    ShotDefinitionInf *patterns[1];  // Trailing patternCount entries in the file.
};

class PlayerOptionInf {
public:
    int state = 0;
    FVector position, target;
    FVector positions[7];
    PlayerPoint point, next;
    PlayerPoint trail[7];
    PlayerPoint delta, shift;
    FVector offset;
    Radian angle;
    float valueD8 = 0;
    SprtID sprite, secondary;
    CTimer timer;
    int stateF4 = 0, index = 0, stateFc = 0;
    struct {
        unsigned bit0 : 1;
        unsigned bit1 : 1;
        bool focused;
    } flags = {};
    int state108 = 0, state10c = 0;
    float value110 = 0;
    SprtID effect;
    int state118 = 0;
    void (PlayerOptionInf::*calcFocused)() = nullptr;
    void (PlayerOptionInf::*calcNormal)() = nullptr;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    void setRotation(float a) { angle = a; }
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); }
    void calcOrbitR();
    void calcOrbitM();
    void calcFollowDelta();
    void Stay() {}
    void calcWaveR();
    void calcWaveM();
    FVector &GetTarget() { return target; }
    PlayerPoint &getNext() { return next; }
    int getFireIndex() { return index; }
};

class ShotInf {
public:
    using InitFunc = int (ShotInf::*)(int);
    using CalcFunc = int (ShotInf::*)();
    using HitFunc = int (ShotInf::*)(const FVector &, const Vector2 *, float, float);
    LinkInf<ShotInf *> link;
    int state = 0;
    SprtID sprite;
    CTimer timer, timer2;
    struct { unsigned bit0 : 1, focused : 1, mode : 4; } flags = {};
    InitFunc initFunc = nullptr;
    CalcFunc calcFunc = nullptr, drawFunc = nullptr;
    HitFunc onHit = nullptr;
    MoveInf move;
    Radian angle;
    int state9c = 0;
    EnemyID target;
    int stateA4 = 1, stateA8 = 0, stateAc = 0;
    Vector2 size;
    std::array<float,8> vars = {};
    int shotID = 0;
    HitID hit = 0;
    float values[8] = {};
    FVector offset;
    SprtGroupInf *group = nullptr;
    PlayerOptionInf *option = nullptr;
    char state114 = 0;
    int player = 0;
    PlayerShotCtrlInf *owner = nullptr;
    PlayerSlotInf *slot = nullptr;
    bool hasExtra() { return state & 0x1000000 ? true : false; }
    void setSlot(int index);
    void Init(int index) { setSlot(index); }
    int New(int id, int t, const FVector &pos, PlayerOptionInf *opt, int player);
    int Calc();
    int InitClearTarget(int);
    int InitAimNearest(int);
    int InitAimColumn(int);
    int InitBeam(int);
    int InitSlowBeam(int);
    int InitScatterFive(int);
    int InitAimLoose(int);
    int InitScatterFour(int);
    int InitScatterByData(int);
    int InitAimHighest(int);
    int InitOscillate(int);
    int NoInit(int);
    int InitOption(int);
    int InitResetHoming(int);
    int InitAimNear(int);
    int InitSpreadHalf(int);
    int InitSpreadNarrow(int);
    int InitShiftWide(int);
    int InitAimOut(int);
    int InitShiftBelow(int);
    int InitAcquire(int);
    int InitAcquireLoose(int);
    int InitPierce(int);
    int InitDrift(int);
    int InitFollowInput(int);
    int InitDriftAngle(int);
    int InitSpreadQuarter(int);

    SprtID getShotVisual() { return sprite; }
    CTimer &GetTimer() { return timer; }
    CTimer &GetTimer2() { return timer2; }
    void setCounter2(int n) { timer2 = n; }
    void addCounter2(int n) { timer2 += n; }

    int CalcGuide();
    int CalcRunAccel();
    int CalcSeekRow();
    int CalcStraight();
    int CalcBeam();
    int CalcWideBeam();
    int CalcReflect();
    int CalcAccelerateSlow();
    int CalcDecelerate();
    int CalcSlowStart();
    int CalcRandomDrift();
    int CalcTrail();
    int CalcClearPath();
    int CalcCurveUp();

    int HitSpark(const FVector &, const Vector2 *, float, float);
    int HitBeam(const FVector &, const Vector2 *, float, float);
    int HitWideBeam(const FVector &, const Vector2 *, float, float);
    int HitBurst(const FVector &, const Vector2 *, float, float);
    int HitExpanding(const FVector &, const Vector2 *, float, float);
    int HitGlint(const FVector &, const Vector2 *, float, float);
    int HitLargeGlint(const FVector &, const Vector2 *, float, float);
    int HitNormal(const FVector &, const Vector2 *, float, float);
    int HitSound(const FVector &, const Vector2 *, float, float);
    int Hit();
    void setFree();
};

class PlayerShotCtrlInf {
public:
    std::array<ShotInf,256> pool;
    CTimer timer, timer2, timer3;
    LinkListInf<ShotInf *> live, free;
    int nextID = 0, state12464 = 0;
    std::array<int,30> state12468 = {};
    std::array<ShotInf *,30> beams = {};
    PlayerShotDataInf *data = nullptr;
    struct { unsigned bit0 : 1, firing : 1, bit2 : 1, reduced : 1; } flags = {};
    Radian angle;
    float value12564 = 0;
    CTimer timer4;
    int state12578 = 0;
    bool state1257c = false;
    CTimer timer5;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    int getShotClock() { return timer.Get(); }
    int getShotActive() { return flags.firing; }
    int isActive() { return flags.bit0; }
    bool isTriggerReduced() { return flags.reduced ? 1 : 0; }
    void setSpecialShot(int value) { flags.reduced = value; }
    float getTargetAngle();
    float getSpread() { return value12564; }
    int getCycle() { return timer5.Get(); }
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }
    void setLaser(int index, ShotInf *p) { beams[index] = p; }
    ShotInf *getFireLaser(int index) { return beams[index]; }
    int getFireLaserState(int index, int) { return state12468[index]; }
    void setLaserState(int index, int n, int) { state12468[index] = n; }
    void Init(int index);
    void addID();
    ShotInf *getNewShot();
    int Make(int t, int t2, int index);
    int Calc();
    int Shoot();
    int ShootPosition(int index, int t, int t2, const FVector &pos);
    int ShootOne(int id, int t, const FVector &pos, PlayerOptionInf *opt);
    ShotInf *getShot(int id);
    void setShotClock(int t) { timer = t; }
    void setOptionFlag(int value) { flags.bit0 = value; }
    void setFree(ShotInf *shot);
    void Clear();
};

struct PlayerActionInf {
    CTimer time, start, duration;
    int hits = 0, displayed = 0, state38 = 0, state3c = 0;
    FVector position;
    SprtID sprite;
    bool dimmed = false;
    int player = 0;
    PlayerSlotInf *slot = nullptr;
    void setSlot(int n) { player = n; slot = g_GameData.GetSlot(player); }
    void Init(int index);
    void Calc();
    ~PlayerActionInf() { sprite.setErase(); }
    int isActive() { return time > 0; }
    void PerformHit(int frames);
    int GetHits() { return state38; }
    void addTime(int frames, int limit) {
        if (state38 > 0) {
            if (time+frames < limit)
                time += frames;
            else
                time = limit;
        }
    }
    void Draw();
};

struct PlayerCollectInf {
    float speed = 0, pickup = 0, attract = 0, valueC = 0, line = 0;
};

struct PlayerAreaInf {
    float width = 0, height = 0;
    FVector minPos, maxPos;
};

class PlayerInf : public TaskInf {
public:
    int state10 = 0;
    struct {
        unsigned bit0 : 1;
        unsigned withdrawing : 1;
        unsigned bombing : 1;
        unsigned state3 : 1;
        unsigned state4 : 1;
        unsigned bit5 : 1;
        unsigned bits6 : 2;
        unsigned mode : 2;
        unsigned bit10 : 1;
    } flags = {};
    Radian angle;
    SprtGroupInf *group = nullptr;
    int state20 = 0;
    SprtGroupInf *shotGroup = nullptr;
    SprtInf sprite;
    SprtID spriteA, spriteB;
    FVector position;
    PlayerPoint point, previous, delta;
    FVector velocity;
    CTimer timer, timer2, timer3;
    int lastX = 0, lastY = 0, direction = 0, optionCount = 0;
    static constexpr size_t MaxOptions = 10;
    std::array<PlayerOptionInf,MaxOptions> options;
    static constexpr size_t MaxSubOptions = 12;
    std::array<PlayerOptionInf,MaxSubOptions> subOptions;
    bool focused = false;
    CTimer timer4, timer5, timer6;
    PlayerCollectInf collect;
    PlayerAreaInf range;
    int moveSpeed = 0, slowSpeed = 0, diagonalSpeed = 0, slowDiagonalSpeed = 0;
    FVector pos20c4, pos20d0;
    PlayerPoint point20dc;
    int optionRate = 0, withdrawTime = 0;
    float value20ec = 0;
    FVector pos20f0;
    static constexpr size_t HistorySize = 33;
    std::array<PlayerPoint,HistorySize> history;
    int state2204 = 0;
    PlayerShotDataInf *data = nullptr;
    InterpolateInf<float> change;
    float value2238 = 0, value223c = 0;
    int state2240 = 0;
    PlayerActionInf action;
    int scripts[5] = {};
    PlayerShotCtrlInf shots;
    Radian angle1484c;
    int state14850; // Uninitialized in the constructor. Its type is still uncertain.
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    PlayerInf() noexcept;
    ~PlayerInf() override;
    void Play() override;
    void setSlot(int n) { player = n; slot = g_GameData.GetSlot(player); }
    int Init(int index);
    int Calc();
    int Draw();
    int Move();
    int MoveOption(PlayerOptionInf *option);
    void processMove(int x, int y);
    void setPosition(float x, float y);
    void Reset();
    void setHidden();
    void clearPlayer() {
        flags.withdrawing = 1;
        for (int i = 0; i < 10; ++i) {
            options[i].sprite.sendInterrupt3();
            options[i].secondary.sendInterrupt3();
        }
        for (int i = 0; i < 12; ++i) {
            subOptions[i].sprite.sendInterrupt3();
            subOptions[i].secondary.sendInterrupt3();
        }
        withdrawTime = 0;
    }
    void onReturn();
    void Dead();
    void DeadEnd() { timer = 60; SetState(1); }
    int setWarp(int n) { timer6 = 0; return flags.bits6 = n; }
    void OptionResetSub(int n) {
        for (auto &option : subOptions)
            option.stateFc = n;
    }
    static int calcFunc(void *p) { return static_cast<PlayerInf *>(p)->Calc(); }
    static int drawFunc(void *p) { return static_cast<PlayerInf *>(p)->Draw(); }
    SprtGroupInf *getSprtGroup() { return group; }
    SprtGroupInf *GetShotGroup() { return shotGroup; }
    void SetShotGroup(SprtGroupInf *p) { shotGroup = p; }
    PlayerShotDataInf *getPlayerShotData() { return data; }
    ShotDefinitionInf *getShotType(int id) { return data->patterns[id>>8]+(id&255); }
    PlayerOptionInf *getAssist(int i) { return i >= 100 ? &subOptions[i-100] : &options[i]; }
    PlayerOptionInf *getPrimaryOption(int i) { return &options[i]; }
    PlayerPoint &getOptionPos(int i) { return getAssist(i)->next; }
    float getOptionRotation(int i) { return getAssist(i)->angle; }
    int LoadShots(PlayerShotDataInf **out, const char *name);
    int getOptionCount() { return optionCount; }
    FVector &getPosition() { return position; }
    PlayerPoint &getPoint() { return point; }
    bool setFocused(bool enabled) { focused = enabled; return enabled; }
    void resetHistory() {
        for (int i = 0; i < HistorySize; ++i)
            history[i] = getPoint();
    }
    void OptionReset(int state) {
        for (auto &option : options)
            option.stateFc = state;
        for (auto &option : subOptions)
            option.stateFc = state;
    }
    void setInputPoint(const PlayerPoint &p) {
        point = p;
        position.x = point.x / 128.0f;
        position.y = point.y / 128.0f;
        OptionReset(1);
    }
    void OptionCalc(int level);
    float getItemLine() { return collect.line; }
    float getCollectSpeed() { return collect.speed; }
    float getCollectRadius() { return collect.pickup; }
    float getAttractRadius() { return collect.attract; }
    bool getFocus() { return focused ? 1 : 0; }
    void setBarrierTime(int n) { timer4 = n; }
    void setDeathClear(int n) { flags.bit10 = n; }
    void setBombStart() { flags.bombing = 1; }
    void setBombStop() { flags.bombing = 0; }
    void setBombSpeed(float value) { value20ec = value; }
    FVector &getPositionInput() { return pos20c4; }
    PlayerShotCtrlInf *getShots();
    PlayerActionInf *getAttackState() { return &action; }
    float getAim(const FVector &origin);
    float getAimTo(const FVector &pos);
    int GetState() { return state10; }
    void SetState(int n) { state10 = n; }
    int isBoosted() { return flags.state4; }
    void setRateUp(int n) { flags.bit5 = n; }
    int isDamageUp() { return flags.bit5; }
    int isWarping() { return flags.bits6; }
    float getMoveSpeedBomb() { return value20ec; }
    void setVectorOffset(const FVector &v) { pos20f0 = v; }
    int isTriggerEnabled() { return !flags.bombing ? 1 : 0; }
    int getAttackEnabled() { return timer.Passed(); }
    void setAttackRate(float n) { value223c = n; }
    float getAttackRate() { return value223c; }
    void setDelay(int n) { state2204 = n; }
    ShotInf *getShot(int id) { return shots.getShot(id); }
    int getAttackLimit();
    void DeathHit();
    void Graze(const FVector &pos, DWORD color);
    int HitBox(const FVector &pos, const Vector2 &size, int grazeOnly);
    int HitCircle(const FVector &pos, float radius, int grazeOnly);
    int HitRect(const FVector &pos, float angle, float height, float width, int grazeOnly);
};

PlayerInf *startPlayer(int index);
void endPlayer(int index);
