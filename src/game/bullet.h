#pragma once
#include "playdata.h"
#include "effect.h"
#include "etama.h"
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "../core/angle.h"

struct BulletTypeInf {
    int script = 0;
    int values[16][5] = {};
    float radius = 0;
    int layer = 0, clearType = 0, points = 0, effect = 0;
};

extern BulletTypeInf g_BulletTypes[50];
inline int getEtamaAnim(int type) { return g_BulletTypes[type].script; }
inline float getEtamaRadius(int type) { return g_BulletTypes[type].radius; }
BulletTypeInf *getEtamaData(int type);
int BulletSpriteValue(SprtInf *spr, int index);

union EtamaFuncFlags {
    std::uint64_t value;
    struct {
        unsigned initialSpeed : 1;
        unsigned bit1 : 1;
        unsigned accelerate : 1;
        unsigned turn : 1;
        unsigned change : 1;
        unsigned bit5 : 1;
        unsigned bounce : 1;
        unsigned bit7 : 1;
        unsigned delay : 1;
        unsigned bits9 : 3;
        unsigned wrap : 1;
        unsigned bits13 : 4;
        unsigned move : 1;
        unsigned bit18 : 1;
        unsigned addVelocity : 1;
        unsigned bit20 : 1;
        unsigned accelerateTo : 1;
        unsigned resize : 1;
        unsigned bits23 : 3;
        unsigned hide : 1;
        unsigned bits27 : 3;
        unsigned wait : 1;
        unsigned guide : 1;
        unsigned bit32 : 1;
        unsigned noGrazeEffect : 1;
    };
};
float getFireAngle(int player, float angle, const FVector &pos, float value, float offset);

// The same action slots are used by bullets and lasers.
enum EtamaActionSlot {
    ACT_INITIAL_SPEED, ACT_ACCEL, ACT_TURN, ACT_CHANGE, ACT_BOUNCE, ACT_WAIT,
    ACT_WRAP, ACT_GUIDE, ACT_MOVE, ACT_ADD_VELOCITY, ACT_ACCEL_TO, ACT_KEEP,
    ACT_SAVE, ACT_HIDE, ETAMA_ACTION_COUNT
};

struct EtamaFuncInf {
    CTimer time;
    float value10 = 0, value14 = 0;
    FVector pos, speed;
    int state30 = 0, state34 = 0, state38 = 0, state3c = 0;
};

struct EtamaFlags {
    unsigned active : 1;
    unsigned moving : 1;
    unsigned bit2 : 1;
    unsigned pendingDelete : 1;
    unsigned circle : 1;
    unsigned bit5 : 1;
    unsigned scaled : 1;
    unsigned bit7 : 1;
    unsigned grazeOnly : 1;
    unsigned hidden : 1;
    unsigned updated : 1;
    unsigned clearMode : 2;
};

class EtamaInf {
public:
    LinkInf<EtamaInf *> link{this};
    EtamaFlags flags = {};
    int protectedTime = 0;
    SprtInf *sprite = nullptr;
    float speed = 0, initialSpeed = 0;
    int index = 0, state2c = 0, state30 = 0, clearScript = 0;
    int step = 0, state3c = 0, sound = 0, layer = 0;
    float scale = 0;
    short type = {}, variant = {};
    int state = 0, state54 = 0;
    BulletTypeInf *info = nullptr;
    SprtID effect;
    EtamaInf *drawNext = nullptr;
    FVector position, velocity;
    Vector2 size;
    Radian angle{0};
    EffectColor color;
    EtamaFuncFlags mask = {};
    std::shared_ptr<EtamaArgInf> pattern;
    std::array<EtamaFuncInf, ETAMA_ACTION_COUNT> actions;
    InterpolateInf<FVector> motion;
    InterpolateInf<float> resize;
    CTimer grazeTimer, grazeDuration, outOfRangeTime;
    int grazeInterval = 0, grazesLeft = 0;
    CTimer time, time2, timer, timer2;
    int state518 = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    int Break(int drop);
    int calcPlayerHit(int grazeOnly);
    int Calc();
    int move();
    int RunInitialSpeed();
    int RunAccel();
    int RunAccel2();
    int ResetAngleStep();
    int ResetAngle();
    int Rebound();
    int ReboundTop();
    int ReboundBottom();
    int ReboundLeft();
    int ReboundRight();
    int Guide();
    int MoveTo();
    int AddVelocity();
    int Keep();
    int Repeat();
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); }
    int getBaseType() { return type; }
    int getEtamaSubType() { return variant; }
    void Delete();
    void Exec();
    FVector &getPosition() { return position; }
    SprtInf *GetSprite() { return sprite; }
    void setVelocityScale(float t) { time = t; }
    void setNoCancel() { protectedTime = 10; }
    void resetProtection() { protectedTime = 0; }
    void BreakItem(const FVector &pos, int drop);
};

class BulletInf : public TaskInf {
public:
    EtamaInf *first = nullptr;
    EtamaInf *heads[6] = {nullptr};
    EtamaInf *tails[6] = {nullptr};
    int activeCount = 0;
    float value48 = 0;
    Vector2 pos1, pos2;
    std::array<EtamaInf,2001> pool;
    std::array<SprtID,2001> effects;
    LinkListInf<EtamaInf *> free, live;
    int frameCount = 0, drops = 0, state286d84 = 0, cancelled = 0;
    SprtGroupInf *group = nullptr;
    int state286d90 = 0, state286d94 = 0, state286d98 = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    BulletInf() noexcept;
    ~BulletInf() override;
    int Init(int index);
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); }
    Vector2 &getReboundSize() { return pos1; }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    int Calc();
    int Draw();
    int Draw(int i);
    void Play() override {
        if (calc)
            calc->setFuncActive();
        if (draw)
            draw->setFuncActive();
    }
    void Stop() override;
    LinkListInf<EtamaInf *> &getList() { return live; }
    LinkListInf<EtamaInf *> &getFree() { return free; }
    int getNumUsed() { return activeCount; }
    void setNoBulletRange(float n) { value48 = n; }
    void setPosition(float x, float y) { pos1.x = x; pos1.y = y; }
    int Make(EtamaFireInf *shot, std::shared_ptr<EtamaArgInf> pattern);
    int MakeOne(EtamaFireInf *shot, std::shared_ptr<EtamaArgInf> pattern, int index, int layer, float aim);
    SprtGroupInf *getSprtGroup() { return group; }
    void setBulletEffect(int i, SprtID id) { effects[i] = id; }
    SprtID getEffect(int i) { return effects[i]; }
    int BreakAll(int drop);
    int BreakArea(const FVector &pos, const FVector &size, float angle, int drop, int mode);
    int BreakArea(const FVector &pos, float radius, int drop, int limit, int mode);
    int BreakCircle(const FVector &pos, float radius, int drop);
    int BreakCircle(const FVector &pos, float radius, std::function<int(FVector &)> check);
    void ResetPool();
};

BulletInf *startBullet(int index);
void endBullet(int index);
