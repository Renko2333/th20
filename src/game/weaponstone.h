#pragma once
#include "player.h"
#include "stone.h"
#include "itemdata.h"
#include "scenes.h"

// The slot numbers on unidentified virtual functions refer to the base class.
// Every slot is also present in all sixteen weapon-specific tables.
class StoneBaseInf {
public:
    int index = 0;
    int state08 = 0;
    int slot = 0;
    int level = 1;
    CTimer timer, timer2;
    bool active = false, attacking = false;

    StoneBaseInf() {}
    ~StoneBaseInf() {}
    CTimer &GetTimer() { return timer; }
    void SetSlot(int value) { slot = value; }
    void SetIndex(int value) { index = value; }
    void setStoneAttack(bool value) { attacking = value; }
    virtual void Init() {
        timer = 0;
        timer2 = 0;
        active = false;
        attacking = false;
    }
    virtual void Finish() {}
    virtual void MainShot(int, int, int) {}
    virtual void NarrowShot(int, int, int) {}
    virtual void OptionShot(int, int, int) {}
    virtual Vector2 *getNarrowPoint(int, int) { return nullptr; }
    virtual Vector2 *getWidePoint(int, int) { return nullptr; }
    virtual void InitMain() {}
    virtual void InitNarrow() {}
    virtual void InitWide() {}
    virtual void NarrowInit(PlayerOptionInf *, int) {}
    virtual void OptionInit(PlayerOptionInf *, int) {}
    virtual void OptionFunc12(PlayerOptionInf *, int) {}
    virtual void OptionFunc13(PlayerOptionInf *, int) {}
    virtual void OptionBonus() {}
    virtual void CalcMain() {}
    virtual void UpdateFocused() {}
    virtual void UpdateNormal() {}
    virtual void CalcSub() { attacking = false; }
    virtual int getOptionType() { return 0; }
    virtual void Start() {}
    virtual int OnStoneAttack() { return 0; }
    virtual int End();
    virtual int Stop() { return 0; }
    virtual FVector *getPosition() { return nullptr; }
    virtual int getShotIndex();
    virtual bool hasBaseEffect() { return active; }
    virtual bool isNormalActive();
    virtual bool hasFocusEffect();
    virtual bool isAttackActive() { return attacking; }
};

#define STONE_OPTION_POINT(Name, focus)                                             \
    Vector2 *Name(int power, int n) override                                        \
    {                                                                               \
        switch (power) {                                                            \
        default:                                                                    \
            return &getPlayer(0)->getPlayerShotData()->points[index][focus][0];     \
            break;                                                                  \
        case 1:                                                                     \
            return &getPlayer(0)->getPlayerShotData()->points[index][focus][n];     \
            break;                                                                  \
        case 2:                                                                     \
            return &getPlayer(0)->getPlayerShotData()->points[index][focus][n+1];   \
            break;                                                                  \
        case 3:                                                                     \
            return &getPlayer(0)->getPlayerShotData()->points[index][focus][n+3];   \
            break;                                                                  \
        case 4:                                                                     \
            return &getPlayer(0)->getPlayerShotData()->points[index][focus][n+6];   \
        }                                                                           \
    }

struct StoneGaugeInf {
    int value = 0, limit = 1500;
    void Reset() { value = 0; }
    void addGauge(const FVector &pos, int n, ItemType type);
};

int getStoneTime();
StoneBaseInf *startStoneRedReimu();
StoneBaseInf *startStoneRedReimu2();
StoneBaseInf *startStoneRedMarisa();
StoneBaseInf *startStoneRedMarisa2();
StoneBaseInf *startStoneBlueReimu();
StoneBaseInf *startStoneBlueReimu2();
StoneBaseInf *startStoneBlueMarisa();
StoneBaseInf *startStoneBlueMarisa2();

StoneBaseInf *startStoneGreenReimu();
StoneBaseInf *startStoneGreenReimu2();
StoneBaseInf *startStoneGreenMarisa2();
StoneBaseInf *startStoneGreenMarisa();

StoneBaseInf *startStoneYellowReimu();
StoneBaseInf *startStoneYellowReimu2();
StoneBaseInf *startStoneYellowMarisa2();
StoneBaseInf *startStoneYellowMarisa();

using StoneFactory = StoneBaseInf *(*)();
extern StoneFactory g_StoneTable[CHARACTER_COUNT][STONE_TYPE_COUNT];

class WeaponStoneInf : public TaskInf {
public:
    CTimer timer;
    SprtID sprite;
    SprtGroupInf *group = nullptr;
    StoneBaseInf *main = nullptr;
    StoneBaseInf *focused = nullptr;
    StoneBaseInf *normal = nullptr;
    StoneBaseInf *attack = nullptr;
    StoneGaugeInf gauge;
    RenderMeshInf *mesh = nullptr;
    CTimer timer2;
    int state54 = 0;
    FVector position;
    CTimer timer3;
    float value74 = 0;
    bool disabled = false;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    WeaponStoneInf() {}
    ~WeaponStoneInf() override;
    void Play() override;
    int Init(int index);
    int End();
    int Reset();
    void addPower(int n);
    void startStoneAttack();
    void startEffect();
    void startEffectEnd();
    void calcEffect();
    int Calc();
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    void Stop() override { TaskInf::Stop(); }
    void setSlot(int i) { player = i; slot = g_GameData.GetSlot(player); }
    bool isStoneDisabled() { return disabled; }
    void setActive() { disabled = false; }
    void setDisabled() { disabled = true; }
    bool isStoneActive() { return state54 == 1; }
    int getStoneState() { return state54; }
    void setState(int n) { state54 = n; }
    StoneBaseInf *getStoneAttack() { return attack; }
    void addGauge(const FVector &pos, int n, ItemType type) { gauge.addGauge(pos,n,type); }
    Vector2 *getNarrowPoint(int level, int n) { return focused->getNarrowPoint(level,n); }
    Vector2 *getWidePoint(int level, int n) { return normal->getWidePoint(level,n); }
    int getOptionType();
    int getShotIndex();
    void InitOption(PlayerOptionInf *option, int index);
    void setMain(int character, int type);
    void setWide(int character, int type);
    void setNarrow(int character, int type);
    void setSpecial(int character, int type);
    void createWeapons(int character);
    bool hasBaseEffect() { return main && main->hasBaseEffect(); }
    bool isNormalActive() { return normal && normal->isNormalActive(); }
    bool hasFocusEffect() { return focused && focused->hasFocusEffect(); }
    bool isAttackActive() { return attack && attack->isAttackActive(); }
    void InitAll(bool all);
    void MainShot(int t, int t2, int level);
};

inline bool isAllDisabled() { return getWeaponStone(0)->isStoneDisabled(); }
