#pragma once
#include "playdata.h"
#include "../script/sptlib.h"
#include "enemyid.h"
#include "itemdata.h"
#include "etama.h"
#include "effect.h"
#include "../core/move.h"
#include "../core/interpolate.h"
#include <list>
#include <forward_list>

struct EnemyParams {
    int i0 = 0, i1 = 0, i2 = 0, i3 = 0;
    float f0 = 0, f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0, f6 = 0, f7 = 0;
    void init() {
        i0 = i1 = i2 = i3 = 0;
        f0 = f1 = f2 = f3 = f4 = f5 = f6 = f7 = 0;
    }
};

struct EnemySpawnInf {
    FVector position;
    int value = 0;
    ItemType item = ITEM_NONE;
    int life = 0, mirror = 0;
    struct { unsigned untargetable : 1; } flags = {};
    EnemyParams params;
    EnemyID parent;
};

struct EnemySpriteInf {
    SprtID sprite;
    FVector offset;
    int baseSprite = -1;
};

struct EtamaEmitterInf {
    std::shared_ptr<EtamaArgInf> pattern;
    EtamaFireInf shot;
    int nextStep = 0;
    FVector origin, offset;
};

struct InterpolatedMoveInf {
    MoveInf move;
    AxisInterpolateInf<FVector, 3> motion;
    InterpolateInf<float> angle, speed;
    InterpolateInf<Vector2> orbit, ellipse;
};

struct ScriptInterruptInf {
    int life = -1, time = -1;
    char lifeSub[64] = {}, timeSub[64] = {};
};

struct EnemyHPInf {
    static constexpr int DamageScale = 7;

    int current = 0, maximum = 0;
    int lifeToThreshold = 0, scaledLife = 0, threshold = 0;
    int totalDamage = 0;
    struct { unsigned scaled : 1, dead : 1; } state = {};
    void Init();
    int getHP() { return current; }
    void SetLife(int n) { current = n; }
    void SetMaxLife(int n) { maximum = n; }
    void setHitValue(int n) { lifeToThreshold = n; }
    void setDamageBase(int n) { scaledLife = n * DamageScale; }
    void setDamageScale(int n) { state.scaled = n; }
    void SetBase(int n) { threshold = n; }
    int operator-=(int n);
    void addTotalDamage(int n) { totalDamage += n; }
    int isAlive() { return current > 0; }
    int isDefeated() { return state.dead; }
    void setDead() { state.dead = 1; }
    int operator=(int n) { return current = n; }
    int GetMaxLife() { return maximum; }
    int GetValue() { return lifeToThreshold; }
};

struct EnemyItemInf {
    int player = 0;
    ItemType item = ITEM_NONE, alternate = ITEM_NONE;
    std::array<int,ITEM_TYPE_COUNT> counts = {}, timed = {};
    int duration = 0;
    CTimer timer;
    float width = 0, height = 0;
    void Init();
    void CreateItems(const FVector &pos);
    void Drop(const FVector &pos, bool bomb);
    void CalcDrop() { timer++; }
    // Both bomb paths call the same empty member in this build.
    void OnBomb() {}
    void InitCounts() {
        counts.fill(0);
        duration = 0;
        timer = 0;
    }
    void setNumber(int type, int n) { counts[type-1] = n; }
    void setNumber(ItemType type, int n) { setNumber(int(type),n); }
    void setNumTimed(int type, int n) { timed[type-1] = n; }
    void setItemTime(int frames) { duration = frames; timer = 0; }
    void setPositionRange(float w, float h) { width = w; height = h; }
    void setItemAlternate(int type) { alternate = ItemType(type); }
    ItemType getItem() { return item; }
    void SetItem(ItemType n) { item = n; }
};

struct EnemyScriptFlags {
    unsigned noCollision : 1;
    unsigned noContact : 1;
    unsigned keepX : 1;
    unsigned keepY : 1;
    unsigned invulnerable : 1;
    unsigned hidden : 1;
    unsigned bit6 : 1;
    unsigned keepAlive : 1;
    unsigned forceRemove : 1;
    unsigned graze : 1;
    unsigned protectedEnemy : 1;
    unsigned dieOnBomb : 1;
    unsigned rectangular : 1;
    unsigned noFlash : 1;
};

struct EnemyFlags {
    EnemyScriptFlags script;

    unsigned entered : 1;
    unsigned limited : 1;
    unsigned updated : 1;
    unsigned mirrored : 1;
    unsigned directional : 1;
    unsigned damaged : 1;
    unsigned bit38 : 1;
    unsigned boss : 1;
    unsigned timedOut : 1;
    unsigned parentGone : 1;
    unsigned untargetable : 1;
    unsigned noTarget : 1;
    unsigned reactToBomb : 1;
    unsigned bombActive : 1;
    unsigned highLife : 1;
    unsigned flashMagenta : 1;
    unsigned slowed : 1;
    unsigned bit17 : 1;
    unsigned uncounted : 1;
    unsigned bits19 : 6;
    unsigned bit25 : 1;
    unsigned scriptDone : 1;
    unsigned keepAfterDeath : 1;
    unsigned bit60 : 1;
    unsigned bit61 : 1;
    unsigned weak : 1;

    StoneColor stoneColor : 2;
    unsigned linkChildren : 1;
    unsigned followParent : 1;
    unsigned reward : 1;
    unsigned bomb : 1;
    unsigned inField : 1;
};

class EnemyDataInf {
public:
    using UpdateFunc = int (EnemyDataInf::*)();
    using DamageFunc = int (EnemyDataInf::*)(int);
    using ContactFunc = void (EnemyDataInf::*)();

    struct BossRenderInf {
        RenderMeshInf *mesh = nullptr;
        int state04 = 0;
        float targetRadius = 0, radius = 0;
        DWORD color = 0;
        Radian phaseX, phaseY;
        ~BossRenderInf();
    };

    enum Facing { Left = -1, Center, Right };
    enum DirectionScriptOffset {
        Idle, MoveLeft, MoveRight, StopLeft, StopRight, DirectionScriptCount
    };

    EnemyID id, parent;
    EnemyInf *owner = nullptr;
    std::pmr::vector<EnemySpriteInf> sprites;
    int spriteGroup = 0, mainGroup = 0, mainScript = 0, directionScript = 0;
    Facing facing = Center;
    int tag = 0, layer = 0;
    float spriteAngle = 0, slowdown = 0, value40 = 0;
    unsigned motionIndex = 0;
    int pendingDamage = 0;
    float bombDamageRate = 0;
    int difficulty = 0, bombScript = 0, savedDirectionScript = 0;
    Vector2 size, hitSize;
    FVector offset;
    EnemyParams params;
    CTimer time, timer;
    MoveInf previous, absolute;
    std::pmr::vector<InterpolatedMoveInf> motions;
    std::pmr::forward_list<EtamaEmitterInf> emitters;
    Vector2 spriteSize;
    Vector4 range;
    struct SpawnValue {
        int value = 0;
        void Set(int n) { value = n; }
    } spawnValue;
    EnemyHPInf life;
    EnemyItemInf drops;
    int deathSound = 0, deathScript = 0, deathGroup = 0;
    int flashWait = 0, state260 = 0, hitSound = 0;
    int damageFrames = 0, killFrames = 0, bossIndex = 0;
    float noBulletRangeSq = 0;
    int points = 10, deathSub = -1;
    struct { int step, weight; } phase = {0, 0};
    CTimer damageDelay, contactDelay, hitTimer;
    std::pmr::vector<ScriptInterruptInf> interrupts;
    EnemyFlags flags = {};
    BossRenderInf *render = nullptr;
    int state2d8 = 0;
    DamageFunc onDamage = nullptr;
    UpdateFunc onUpdate = nullptr;
    ContactFunc onContact = nullptr;
    DECLARE_PLAYER_SLOT()

    int Init();
    int Exec();
    EnemyID getID() { return id; }
    bool isNoCollision() { return flags.script.noCollision; }
    bool isNoBarFlag() { return flags.script.hidden; }
    bool isUntargetable() { return flags.untargetable; }
    bool isNoTarget() { return flags.noTarget; }
    int ExecEnemy();
    std::pair<EtamaEmitterInf *,EtamaArgInf *> getEtamaRead(unsigned index);
    std::pair<EtamaEmitterInf *,EtamaArgInf *> getEtamaEdit(unsigned index);
    int ExecAnim();
    void ExecAnimCommand();
    int SlowField();
    int ResetField();
    void RunMoveSum();
    int RunMove();
    void BossDraw();
    int processScript();
    int HitCheck();
    bool isWeak() { return flags.weak; }
    EnemyHPInf *getHP() { return &life; }
    int Simulate();
    FVector &getPosition() { return absolute.getPosition(); }
    bool isMirror() { return flags.mirrored != 0; }
    int getValueI(int i);
    int getValueI(int i, int value);
    float getValueF(int i);
    float getValueF(int i, float value);
    float *findFloatArg(int i);
    int *findIntArg(int i);
    int isNotTarget() {
        return flags.script.noCollision || flags.script.hidden || flags.noTarget || flags.untargetable;
    }
};

class EnemyInf : public SptInf {
public:
    struct { unsigned state; } flags = {};
    LinkInf<EnemyInf *> link{this};
    EnemyDataInf data;
    EnemySpawnInf spawn;
    LinkListInf<EnemyInf *> children;
    LinkInf<EnemyInf *> childLink;
    std::function<int(EnemyInf *)> callback = nullptr;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    EnemyInf() noexcept {}
    ~EnemyInf() override;
    void InitEnemy(int player, const char *name);
    int Spawn(const EnemySpawnInf &info);
    int Simulate();
    EnemyInf *getParent() { return childLink.GetList()->Owner(); }
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); data.setSlot(i); }
    unsigned getPlayerKey(unsigned mask);
    int Exec() override;
    int getValueInt(int value) override;
    int *findIntVar(int id) override;
    float getValueFloat(int value) override;
    float *findFloatVar(int id) override;
    FVector &getPosition() { return data.absolute.getPosition(); }
    EnemyID getID() { return data.id; }
    void FreeParent() { data.flags.parentGone = 1; }
    void setBomb(int value) { data.flags.bomb = value; }
    int isNotTarget() { return data.isNotTarget(); }
    EnemyHPInf *getHP() { return &data.life; }
    EnemyDataInf *getData() { return &data; }
    SprtInf *getSprite(int i) { return data.sprites[i].sprite.getSprt(); }
    EnemyItemInf *getRewards() { return &data.drops; }
    EnemyParams *getScriptParams() { return &data.params; }
    void setCallback(std::function<int(EnemyInf *)> func) { callback = func; }
    int hasMarker() { return !data.flags.script.hidden; }
    int isVisibleBar() { return !data.flags.script.noCollision; }
    int Die();
    void setInterrupt(unsigned index, int life, int frames, const char *sub);
    void setInterruptTime(unsigned index, const char *sub);
    SprtGroupInf *getSprtGroup(int index);
    bool isUnderBomb() { return data.flags.bomb; }
    bool isGivingReward() { return data.flags.reward; }
    void setItemReward(int n) { data.flags.reward = n; }
    bool isWeak() { return data.flags.weak; }
    char *calcLifeInterrupt();
    char *calcTimeInterrupt();
    bool isNoBar() {
        return data.flags.script.hidden || data.flags.script.noCollision ||
               data.flags.script.invulnerable || data.damageDelay > 0;
    }
};

class EclResourceInf : public SptResourceInf {
public:
    EclResourceInf() noexcept {}
    DECLARE_PLAYER_SLOT()
    int Load(const char *name) override;
    int EclIncludes(char *data) override;
};

struct EnemyCtrlState {
    EnemyParams params;
    int state30 = 0, state34 = 0, lifeLost = 0, bombs = 0, state40 = 0;
    std::array<EnemyID,16> bosses;
    struct { unsigned hideTimer : 1; } state = {};
    int limit = 0;
    CTimer timer;
    struct { int bomb, normal; } damage = {0, 0};
};

extern unsigned g_LastEnemyID;
extern int g_NextEnemyID;

class EnemyCtrlInf : public TaskInf {
public:
    EnemyCtrlState stage;
    std::pmr::vector<std::pmr::string> names;
    int stateC4 = 0, stateC8 = 0, stateCC = 0;
    CTimer timer;
    int stateE0 = 0;
    enum SpriteGroup { BulletGroup, EffectGroup, FirstScriptGroup, BackgroundGroup = 7 };
    static constexpr size_t MaxGroups = 8;
    std::array<SprtGroupInf *,MaxGroups> groups = {};
    EclResourceInf *resource = nullptr;
    LinkListInf<EnemyInf *> live;
    LinkInf<EnemyInf *> *current = nullptr;
    int count = 0;
    Radian angle;
    DECLARE_PLAYER_SLOT()

    EnemyCtrlInf() noexcept;
    int Init(int index, const char *script);
    int Init2(const char *script);
    int Calc();
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p) { return static_cast<EnemyCtrlInf *>(p)->Draw(); }
    LinkListInf<EnemyInf *> &GetList() { return live; }
    ~EnemyCtrlInf() override;
    int incrementID();
    int getIssuedID() { return g_NextEnemyID; }
    int GetLimit() { return stage.limit; }
    void setEnemyLimit(int n) { stage.limit = n; }
    EclResourceInf *GetResource() { return resource; }
    EnemyInf *Spawn(const char *name, const EnemySpawnInf &info, EnemyInf *parent = nullptr);
    void Shutdown();
    void Delete(EnemyInf *enemy);
    int getEnemyCount() { return count; }
    int getNum();
    int getNumMarked();
    int getLifeLost() { return stage.lifeLost; }
    void addLifeLost(int n) { stage.lifeLost += n; }
    int getBombCount() { return stage.bombs; }
    int getField40() { return stage.state40; }
    void setField40(int n) { stage.state40 = n; }
    unsigned getLastID() { return g_LastEnemyID; }
    bool hasBoss();
    EnemyInf *getBossFirst();
    int hideTimer() { return stage.state.hideTimer; }
    void setHideTimer(int n) { stage.state.hideTimer = n; }
    void markBomb() {
        for (auto item : live)
            item->getData()->setBomb(1);
    }
    void Break();
    void Break(int tag);
    void BreakNoScript();
    void BreakNormal();
    void setLastAngle(float value) { angle = value; }
    void addBomb(int n) { stage.bombs += n; }
    SprtGroupInf *getSprtGroup(int index);
    EnemyInf *getEnemy(int id) {
        if (!id)
            return nullptr;
        for (auto item : live) {
            if (item->getData()->data.id.getID() == unsigned(id))
                return item->getData();
        }
        return nullptr;
    }
    bool isEnemy(int id) {
        if (!id)
            return false;
        for (auto node : live) {
            if (node->getData()->data.id.getID() == unsigned(id))
                return true;
        }
        return false;
    }
    SprtGroupInf *setScriptGroup(int i, SprtGroupInf *group) { return groups.at(i) = group; }
    EnemyID getNearest(const FVector &pos, float range);
    EnemyInf *getBoss(int i) { return stage.bosses.at(i).getEnemy(); }
    void setBoss(int i, EnemyInf *enemy) {
        stage.bosses.at(i) = enemy ? enemy->getID().getID() : 0;
    }
};

int getBeamHitRange(float *nearHit, float *farHit, const FVector &origin, float angle,
                     const FVector &center, float radius);
EnemyCtrlInf *startEnemy(int index, const char *script);
void endEnemy(int index);
