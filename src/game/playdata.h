#pragma once
#include "sprtgroup.h"
#include "param.h"

class PlayerInf;
class EffectInf;
class WeaponStoneInf;
class CardInf;
class HitCtrlInf;
class BombInf;
class EnemyCtrlInf;
class BulletInf;
class LaserInf;
class ItemInf;
class SmallScoreInf;

class PlayerSlotInf {
public:
    BulletInf *bullet = nullptr;
    PlayerInf *player = nullptr;
    EnemyCtrlInf *enemy = nullptr;
    ItemInf *item = nullptr;
    CardInf *card = nullptr;
    LaserInf *laser = nullptr;
    BombInf *bomb = nullptr;
    SmallScoreInf *smallScore = nullptr;
    EffectInf *effect = nullptr;
    PlayerDataInf *data = nullptr;
    HitCtrlInf *hit = nullptr;
    WeaponStoneInf *weaponStone = nullptr;

    PlayerDataInf *getData() { return data; }
    void SetData(PlayerDataInf *p) { data = p; }
    PlayerInf *getPlayer() { return player; }
    void setSlot(PlayerInf *p) { player = p; }
    void deletePlayer();
    EnemyCtrlInf *getEnemy() { return enemy; }
    BulletInf *getBullet() { return bullet; }
    void SetBullet(BulletInf *p) { bullet = p; }
    void deleteBullet();
    LaserInf *getLaser() { return laser; }
    void SetLaser(LaserInf *p) { laser = p; }
    ItemInf *getItem() { return item; }
    SmallScoreInf *getSmallScore() { return smallScore; }
    void SetSmallScore(SmallScoreInf *p) { smallScore = p; }
    void deleteSmallScore();
    void deleteLaser();
    void SetItem(ItemInf *p) { item = p; }
    void deleteItem();
    void deleteEnemy();
    void deleteCard();
    void SetEnemy(EnemyCtrlInf *p) { enemy = p; }
    BombInf *getBombInf() { return bomb; }
    void setBomb(BombInf *p) { bomb = p; }
    void deleteBomb();
    CardInf *getCard() { return card; }
    void SetCard(CardInf *p) { card = p; }
    HitCtrlInf *getHit() { return hit; }
    void SetHit(HitCtrlInf *p) { hit = p; }
    void deleteHit();
    EffectInf *getEffect() { return effect; }
    void SetEffect(EffectInf *p) { effect = p; }
    void deleteEffect();
    void setWeaponStone(WeaponStoneInf *p) { weaponStone = p; }
    void deleteWeaponStone();
    WeaponStoneInf *getWeaponStone() { return weaponStone; }
};

class GameDataInf {
public:
    GameDataInf() noexcept {}
    PlayerSlotInf slots[PLAYER_SLOT_COUNT];
    std::uint64_t hiScore = 0;
    int hiDigit = 0;
    struct {
        unsigned reset : 1;
        unsigned bit1 : 1;
        unsigned nextStage : 1;
        unsigned highScore : 1;
        unsigned carry : 1;
        unsigned demoEnabled : 1;
        unsigned bit6 : 1;
    } flags = {};
    enum Mode { Normal, StagePractice, SpellPractice };
    Mode mode = Normal;
    int practiceLives = 0;
    void setPracticeLives(int n) { practiceLives = n; }
    int credits = 0;
    int idleFrames = 0;
    int demoIndex = 0;
    PlayDataInf play;
    double timeStart = 0;
    void initTime();
    void addPlayTime();
    int ending = 0;
    int getEnding();
    int savedDifficulty = 1;
    void setLastDifficulty(int d) { savedDifficulty = d; }
    int getSavedDifficulty() { return savedDifficulty; }
    void setDemoEnabled(int n) { flags.demoEnabled = n; }
    void setStateFlag6(int n) { flags.bit6 = n; }
    void incrementDemoCount() { ++idleFrames; }
    int getDemoCount() { return idleFrames; }
    void setDemoCount(int n) { idleFrames = n; }
    int getDemoIndex() { return demoIndex; }
    void setDemoIndex(int n) { demoIndex = n; }
    void setWeaponType(int n) { slots[0].getData()->SetMainStone(n); }

    PlayerSlotInf *GetSlot(int i) { return &slots[i]; }
    PlayDataInf *getGamePlayData() { return &play; }
    int getDifficulty() { return play.getDifficulty(); }
    void setRank(int n) { play.setRank(n); }
    void setStage(int n) { play.setStage(n); }
    void setStageNumber(int n) { play.setStageNumber(n); }
    int getCredits() { return credits; }
    void setCredits(int n) { credits = n; }
    void setContinues(int n) { play.setContinues(n); }
    void UseContinue() { play.addContinues(1); }
    int getStage() { return play.getStage(); }
    int getPhase() { return play.getStep(); }
    int getStageCard() { return play.getStageCard(); }
    int getStartStage() { return play.getStartStage(); }
    int getContinues() { return play.getContinues(); }
    int getCharacter() { return slots[0].getData()->getCharacter(); }
    void setCharacter(int n) { slots[0].getData()->SetCharacter(n); }
    void setStageCard(int n) { play.setStageCard(n); }
    void setMode(Mode n) {
        if (mode != SpellPractice)
            setStageCard(-1);
        mode = n;
    }
    int getWeaponType() { return slots[0].getData()->GetMainStone(); }
    int getCharaType() { return slots[0].getData()->getCharaType(); }
    std::uint64_t getHiScore() { return hiScore; }
    int getHiDigit() { return hiDigit; }
    void setHiDigit(int digit) { hiDigit = digit; }
    void setHiScoreFlag() { flags.highScore = 1; }
    int isHighScore() { return flags.highScore; }
    void setHiScore(std::uint64_t value) { hiScore = value; }
    int isState0() { return flags.reset; }
    int isFlag2() { return flags.nextStage; }
    int hasFlag4() { return flags.carry; }
    int hasFlag5() { return flags.demoEnabled; }
    void setStartStage(int n) { play.setStartStage(n); }
    std::uint64_t getSumScore() { return play.getPlayer(0)->GetScore(); }
    void addScore(unsigned n) { play.getPlayer(0)->addScore(n); }
    void setScore(unsigned n) { play.getPlayer(0)->setScore(n); }
    bool isPractice() { return mode != Normal ? 1 : 0; }
    bool isSpellPractice() { return mode == SpellPractice; }
    void resetHiScoreFlag() { flags.highScore = 0; }
    void setInternal2(int value) { flags.nextStage = value; }
    void setCarry(int value) { flags.carry = value; }
    void setReset(int value) { flags.reset = value; }
    void setInternal1(int value) { flags.bit1 = value; }
};

inline GameDataInf g_GameData;

#define DECLARE_PLAYER_SLOT() \
    int player = 0; \
    PlayerSlotInf *slot = nullptr; \
    void setSlot(int index) { player = index; slot = g_GameData.GetSlot(player); }

inline PlayDataInf *getGamePlayData() { return g_GameData.getGamePlayData(); }
inline PlayerDataInf *getCharaData(int i) { return g_GameData.GetSlot(i)->getData(); }
inline PlayerInf *getPlayer(int i) { return g_GameData.GetSlot(i)->getPlayer(); }
inline EnemyCtrlInf *getEnemy(int i) { return g_GameData.GetSlot(i)->getEnemy(); }
inline BombInf *getBombInf(int i) { return g_GameData.GetSlot(i)->getBombInf(); }
inline BulletInf *getBullet(int i) { return g_GameData.GetSlot(i)->getBullet(); }
inline LaserInf *getLaser(int i) { return g_GameData.GetSlot(i)->getLaser(); }
inline SmallScoreInf *getSmallScore(int i) { return g_GameData.GetSlot(i)->getSmallScore(); }
inline ItemInf *getItem(int i) { return g_GameData.GetSlot(i)->getItem(); }
inline CardInf *getCard(int i) { return g_GameData.GetSlot(i)->getCard(); }
inline HitCtrlInf *getHit(int i) { return g_GameData.GetSlot(i)->getHit(); }
inline WeaponStoneInf *getWeaponStone(int i) { return g_GameData.GetSlot(i)->getWeaponStone(); }
inline EffectInf *getEffect(int i) { return g_GameData.GetSlot(i)->getEffect(); }
