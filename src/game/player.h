#pragma once
#include "playdata.h"
#include "shotdata.h"
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "../core/move.h"
#include "effect.h"
#include "enemyid.h"
#include "hitid.h"

class PlayerShotCtrlInf;

class PlayerOptionInf {
public:
    int state = 0;
    FVector position04, position;
    FVector positions[7];
    PlayerPoint targetPoint, point;
    PlayerPoint offsets[7];
    PlayerPoint delta, shift;
    FVector offset;
    Radian angle;
    float valueD8 = 0;
    SprtID sprite, secondary;
    CTimer timer;
    int stateF4 = 0, index = 0, snapFrames = 0;
    struct {
        unsigned bit0 : 1;
        unsigned bit1 : 1;
        bool focused;
    } flags = {};
    int state108 = 0, state10c = 0;
    float value110 = 0;
    SprtID effect;
    int state118 = 0;
    using CalcFunc = void (PlayerOptionInf::*)();
    CalcFunc calcFocused = nullptr;
    CalcFunc calcNormal = nullptr;
    DECLARE_PLAYER_SLOT()

    void setRotation(float a) { angle = a; }
    void calcOrbitR();
    void calcOrbitM();
    void calcFixed();
    void Stay() {}
    void calcWaveR();
    void calcWaveM();
    FVector &getPosition() { return position; }
    PlayerPoint &getPoint() { return point; }
    int getFireIndex() { return index; }
};

class ShotInf {
public:
    using InitFunc = int (ShotInf::*)(int);
    using CalcFunc = int (ShotInf::*)();
    using HitFunc = int (ShotInf::*)(const FVector &, const Vector2 *, float, float);
    LinkInf<ShotInf *> link;
    int instanceID = 0;
    SprtID sprite;
    CTimer timer, timer2;
    enum SeekState : unsigned { Searching, Turning, Launched };
    struct {
        unsigned syncHit : 1;
        unsigned focused : 1;
        SeekState seek : 4;
    } flags = {};
    InitFunc initFunc = nullptr;
    CalcFunc calcFunc = nullptr, drawFunc = nullptr;
    HitFunc onHit = nullptr;
    MoveInf move;
    Radian angle;
    enum State { Free, Active, Ending };
    State state = Free;
    EnemyID target;
    int beamContact = 1, beamEffect = 0;
    int damage = 0;
    Vector2 size;
    std::array<float,8> vars = {};
    int definitionID = 0;
    HitID hit = 0;
    float values[8] = {};
    FVector rowTarget;
    SprtGroupInf *group = nullptr;
    PlayerOptionInf *option = nullptr;
    char pierce = 0;
    int player = 0;
    PlayerShotCtrlInf *owner = nullptr;
    PlayerSlotInf *slot = nullptr;
    bool hasExtra() { return instanceID & 0x1000000 ? true : false; }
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
    static constexpr int Capacity = 256;
    static constexpr int BeamGroups = 30;
    std::array<ShotInf,Capacity> pool;
    CTimer shotClock, longClock, startTime;
    LinkListInf<ShotInf *> live, free;
    int nextID = 0, activeCount = 0;
    std::array<int,BeamGroups> beamActive = {};
    std::array<ShotInf *,BeamGroups> beams = {};
    PlayerShotDataInf *data = nullptr;
    struct { unsigned optionChanged : 1, firing : 1, inhibit : 1, reduced : 1; } flags = {};
    Radian angle;
    float spread = 0;
    CTimer timer4;
    int state12578 = 0;
    bool state1257c = false;
    CTimer cycle;
    DECLARE_PLAYER_SLOT()

    int getShotClock() { return shotClock.Get(); }
    int getShotActive() { return flags.firing; }
    int isActive() { return flags.optionChanged; }
    bool isTriggerReduced() { return flags.reduced ? 1 : 0; }
    void setSpecialShot(int value) { flags.reduced = value; }
    float getTargetAngle();
    float getSpread() { return spread; }
    int getCycle() { return cycle.Get(); }
    void setLaser(int index, ShotInf *p) { beams[index] = p; }
    ShotInf *getFireLaser(int index) { return beams[index]; }
    int getFireLaserState(int index, int) { return beamActive[index]; }
    void setLaserState(int index, int n, int) { beamActive[index] = n; }
    void Init(int index);
    void addID();
    ShotInf *getNewShot();
    int Make(int t, int t2, int index);
    int Calc();
    int Shoot();
    int ShootPosition(int index, int t, int t2, const FVector &pos);
    int ShootOne(int id, int t, const FVector &pos, PlayerOptionInf *opt);
    ShotInf *getShot(int id);
    void setShotClock(int t) { shotClock = t; }
    void setOptionFlag(int value) { flags.optionChanged = value; }
    void setFree(ShotInf *shot);
    void Clear();
};

struct PlayerActionInf {
    CTimer time, displayTime, duration;
    int lastHits = 0, displayed = 0, hits = 0, maxHits = 0;
    FVector position;
    SprtID sprite;
    bool dimmed = false;
    DECLARE_PLAYER_SLOT()
    void Init(int index);
    void Calc();
    ~PlayerActionInf() { sprite.setErase(); }
    int isActive() { return time > 0; }
    void PerformHit(int frames);
    int GetHits() { return hits; }
    void addTime(int frames, int limit) {
        if (hits > 0) {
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
    float normalSize = 0, focusedSize = 0;
    FVector normalHalf, focusedHalf;
};

enum PlayerHitResult : int { PLAYER_NO_HIT, PLAYER_HIT, PLAYER_GRAZE };

class PlayerInf : public TaskInf {
public:
    enum State { Returning, Playing, Dying, State3, HitPending, Drifting, Hidden };
    State state = Returning;
    struct {
        unsigned bit0 : 1;
        unsigned withdrawing : 1;
        unsigned bombing : 1;
        unsigned state3 : 1;
        unsigned boosted : 1;
        unsigned bit5 : 1;
        unsigned warp : 2;
        unsigned mode : 2;
        unsigned clearOnDeath : 1;
    } flags = {};
    Radian angle;
    SprtGroupInf *group = nullptr;
    int state20 = 0;
    SprtGroupInf *shotGroup = nullptr;
    SprtInf sprite;
    SprtID focusSprite, spriteB;
    FVector position;
    PlayerPoint point, previous, focusPoint;
    FVector deathPosition;
    CTimer timer, timeSinceReset, timer3;
    enum Direction { Still, Up, Down, Left, Right, UpLeft, UpRight, DownLeft, DownRight };
    int lastX = 0, lastY = 0;
    Direction direction = Still;
    int optionCount = 0;
    static constexpr size_t MaxOptions = 10;
    std::array<PlayerOptionInf,MaxOptions> options;
    static constexpr size_t MaxSubOptions = 12;
    std::array<PlayerOptionInf,MaxSubOptions> subOptions;
    bool focused = false;
    CTimer barrierTime, timer5, warpTime;
    PlayerCollectInf collect;
    PlayerAreaInf range;
    int moveSpeed = 0, slowSpeed = 0, diagonalSpeed = 0, slowDiagonalSpeed = 0;
    FVector inputVelocity, lastInputVelocity;
    PlayerPoint moveStep;
    int optionRate = 0, withdrawTime = 0;
    float moveRate = 0;
    FVector moveOffset;
    static constexpr size_t HistorySize = 33;
    std::array<PlayerPoint,HistorySize> history;
    int deathDelay = 0;
    PlayerShotDataInf *data = nullptr;
    InterpolateInf<float> scaleChange;
    float spriteScale = 0, attackRate = 0;
    int state2240 = 0;
    PlayerActionInf action;
    int scripts[5] = {};
    PlayerShotCtrlInf shots;
    Radian angle1484c;
    int state14850; // Uninitialized in the constructor. Its type is still uncertain.
    DECLARE_PLAYER_SLOT()

    PlayerInf() noexcept;
    ~PlayerInf() override;
    void Play() override;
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
    void DeadEnd() { timer = 60; SetState(Playing); }
    int setWarp(int n) { warpTime = 0; return flags.warp = n; }
    void OptionResetSub(int frames) {
        for (auto &option : subOptions)
            option.snapFrames = frames;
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
    PlayerPoint &getOptionPos(int i) { return getAssist(i)->point; }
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
    void OptionReset(int frames) {
        for (auto &option : options)
            option.snapFrames = frames;
        for (auto &option : subOptions)
            option.snapFrames = frames;
    }
    void setInputPoint(const PlayerPoint &p) {
        point = p;
        position.x = float(point.x) / PlayerPoint::Scale;
        position.y = float(point.y) / PlayerPoint::Scale;
        OptionReset(1);
    }
    void OptionCalc(int level);
    float getItemLine() { return collect.line; }
    float getCollectSpeed() { return collect.speed; }
    float getCollectRadius() { return collect.pickup; }
    float getAttractRadius() { return collect.attract; }
    bool getFocus() { return focused ? 1 : 0; }
    void setBarrierTime(int n) { barrierTime = n; }
    void setDeathClear(int n) { flags.clearOnDeath = n; }
    void setBombStart() { flags.bombing = 1; }
    void setBombStop() { flags.bombing = 0; }
    void setBombSpeed(float value) { moveRate = value; }
    FVector &getPositionInput() { return inputVelocity; }
    PlayerShotCtrlInf *getShots();
    PlayerActionInf *getAttackState() { return &action; }
    float getAim(const FVector &origin);
    float getAimTo(const FVector &pos);
    State GetState() { return state; }
    void SetState(State n) { state = n; }
    int isBoosted() { return flags.boosted; }
    void setRateUp(int n) { flags.bit5 = n; }
    int isDamageUp() { return flags.bit5; }
    int isWarping() { return flags.warp; }
    float getMoveSpeedBomb() { return moveRate; }
    void setVectorOffset(const FVector &v) { moveOffset = v; }
    int isTriggerEnabled() { return !flags.bombing ? 1 : 0; }
    int getAttackEnabled() { return timer.Passed(); }
    void setAttackRate(float n) { attackRate = n; }
    float getAttackRate() { return attackRate; }
    void setDelay(int n) { deathDelay = n; }
    ShotInf *getShot(int id) { return shots.getShot(id); }
    int getAttackLimit();
    void DeathHit();
    void Graze(const FVector &pos, DWORD color);
    PlayerHitResult HitBox(const FVector &pos, const Vector2 &size, int grazeOnly);
    PlayerHitResult HitCircle(const FVector &pos, float radius, int grazeOnly);
    PlayerHitResult HitRect(const FVector &pos, float angle, float height, float width, int grazeOnly);
};

PlayerInf *startPlayer(int index);
void endPlayer(int index);
