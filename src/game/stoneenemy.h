#pragma once
#include "../core/sprtlib.h"
#include "enemyid.h"

class StoneEnemyInf {
public:
    LinkInf<StoneEnemyInf *> link;
    EnemyID enemy;
    SprtID effect;
    CTimer timer;
    int color, level;

    StoneEnemyInf() { link.InitData(this); }
    EnemyID &GetEnemyID() { return enemy; }
    int Calc();
    void Finish();
    void Start(EnemyID id, int index);
};

class StoneEnemyCtrlInf {
public:
    LinkListInf<StoneEnemyInf *> enemies;
    CTimer timer, timer2;
    InterpolateInf<float> change;
    InterpolateInf<BYTE> alpha;
    InterpolateInf<float> change2;
    bool active = false;

    StoneEnemyCtrlInf() {}
    ~StoneEnemyCtrlInf();
    bool isActive() { return active; }
    void Calc();
    void Draw();
    static constexpr float echoRate(int layer) {
        return layer == 0 ? 1.f : (3-layer)*.33f;
    }
    float getEchoScale(int layer) const;
    int getStoneType();
    void New(EnemyID id, int color);
};

extern StoneEnemyCtrlInf *g_StoneEnemy;
StoneEnemyCtrlInf *getStoneEnemy();
void startStoneEnemy();
void endStoneEnemy();

extern const int stoneLife[4][5];
extern const char *stoneSub[];
extern const char *stoneAttack[4][5];
extern DWORD stoneColors[];
