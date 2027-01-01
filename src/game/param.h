#pragma once
#include "stagedata.h"
#include "stone.h"
#include "../core/vector.h"
#include <algorithm>
#include <cstdint>

enum ReplayMode : int { REPLAY_RECORD, REPLAY_PLAYBACK, REPLAY_LOAD_ONLY };

constexpr int PLAYER_SLOT_COUNT = 2;

struct PlayerPoint {
    static constexpr int Scale = 128;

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
        v.x = float(x) / Scale;
        v.y = float(y) / Scale;
        return v;
    }
    void convert(const Vector2 &p) {
        x = int(p.x * Scale);
        y = int(p.y * Scale);
    }
    void convert(FVector &p) {
        p.x = float(x) / Scale;
        p.y = float(y) / Scale;
        p.z = 0;
    }
};

inline bool operator!=(const PlayerPoint &p, int n) { return p.x == n && p.y == n ? 0 : 1; }

// The bounded fields clamp even when read. The result is written back.
#define DATA_GET(Name, field, low, high) \
    int get##Name() { field = std::clamp(field, low, high); return field; }
#define DATA_SET(Name, field, low, high) \
    void set##Name(int n) { field = n; field = std::clamp(field, low, high); }
#define DATA_ADD(Name, field, low, high) \
    void add##Name(int n) { field += n; field = std::clamp(field, low, high); }
#define DATA_VALUE(Name, field, low, high) \
    DATA_GET(Name, field, low, high) \
    DATA_SET(Name, field, low, high) \
    DATA_ADD(Name, field, low, high)
#define DATA_CHARGE(Name, color) \
    void addCharge##Name(int n) { \
        stonePower##Name += n; \
        if (stonePower##Name >= getStoneLimit()) { \
            stonePower##Name = getStoneLimit(); \
            if (stoneIndex < 0) \
                stoneIndex = color; \
        } \
    }

class PlayerDataInf {
public:
    std::uint64_t score = 0;
    int character = 0;
    int mainStone = 0, focusedStone = 0, normalStone = 0, attackStone = 0;
    int mainType = 0, focusedType = 0, normalType = 0, attackType = 0;
    bool mainEnabled = false, focusedEnabled = false, normalEnabled = false, attackEnabled = false;
    int power = 0;
    int maxPower = 400;
    int minPower = 100;
    int points = 0;
    int pointLimit = 10000;
    int items = 0;
    int itemValue = 5000;
    int gauge = 0;
    int gaugeLimit = 100;
    int gaugeLevel = 1;
    int value58 = 0;
    int stonePower = 0;
    int stonePowerPool = 0;
    int stonePowerRed = 0;
    int stonePowerBlue = 0;
    int stonePowerYellow = 0;
    int stonePowerGreen = 0;
    int stoneRankRed = 0;
    int stoneRankBlue = 0;
    int stoneRankYellow = 0;
    int stoneRankGreen = 0;
    int stoneCountRed = 0;
    int stoneCountBlue = 0;
    int stoneCountYellow = 0;
    int stoneCountGreen = 0;
    int stoneCount = 0;
    int stoneIndex = -1;
    int focusedShotBonus = 0;
    int wideShotBonus = 0;
    bool valueA4 = false;
    unsigned char valueA5 = 0;
    int timeBonus = 0;
    int stoneBonus = 0;
    unsigned char grazeAttackEnabled = 0;
    int grazeCounter = 0;
    int lives = -1;
    int lifeLimit = 0;
    int lifePieces = 0;
    int extendCount = 0;
    int misses = 0;
    int bombs = 0;
    int bombPieces = 0;
    int initialBombs = 2;
    int bombLimit = 0;
    int phaseTotal = 0;
    int phaseCount = 0;
    int grazes = 0;
    int areaScale = 0;
    int playerIndex = 0;

    void NewGame(int player);
    void Calc() {}
    int getCharacter() { return character; }
    void SetCharacter(int n) { character = n; }
    int getCharaType() { return getCharacter(); }
    int GetMainStone() { return mainStone; }
    int GetFocusedStone() { return focusedStone; }
    int GetNormalStone() { return normalStone; }
    int GetAttackStone() { return attackStone; }
    bool hasBaseStone() { return mainEnabled; }
    bool hasFocusStone() { return focusedEnabled; }
    bool isNormalEnabled() { return normalEnabled; }
    bool isAttackEnabled() { return attackEnabled; }
    int getStone(int slot) {
        switch (slot) {
        default:
        case STONE_MAIN: return GetMainStone();
        case STONE_NORMAL: return GetNormalStone();
        case STONE_FOCUSED: return GetFocusedStone();
        case STONE_ATTACK: return GetAttackStone();
        }
    }
    void SetMainStone(int value) { mainStone = value; }
    void SetNormalStone(int value) { normalStone = value; }
    void SetFocusedStone(int value) { focusedStone = value; }
    void SetAttackStone(int value) { attackStone = value; }
    void setStone(StoneSlot slot, int value) {
        switch (slot) {
        default:
        case STONE_MAIN: SetMainStone(value); break;
        case STONE_NORMAL: SetNormalStone(value); break;
        case STONE_FOCUSED: SetFocusedStone(value); break;
        case STONE_ATTACK: SetAttackStone(value); break;
        }
    }
    int GetMainType() { return mainType; }
    int GetFocusedType() { return focusedType; }
    int GetNormalType() { return normalType; }
    int GetAttackType() { return attackType; }
    void SetMainType(int value) { mainType = value; }
    void SetFocusedType(int value) { focusedType = value; }
    void SetNormalType(int value) { normalType = value; }
    void SetAttackType(int value) { attackType = value; }
    int getWeapon(StoneSlot slot) {
        switch (slot) {
        default:
        case STONE_MAIN: return GetMainType();
        case STONE_NORMAL: return GetNormalType();
        case STONE_FOCUSED: return GetFocusedType();
        case STONE_ATTACK: return GetAttackType();
        }
    }
    void setStoneType(int slot, int value) {
        switch (slot) {
        default:
        case STONE_MAIN: SetMainType(value); break;
        case STONE_NORMAL: SetNormalType(value); break;
        case STONE_FOCUSED: SetFocusedType(value); break;
        case STONE_ATTACK: SetAttackType(value); break;
        }
    }
    void setMainEnabled(bool value) { mainEnabled = value; }
    void setStoneEnabled(StoneSlot slot, bool value) {
        switch (slot) {
        default:
        case STONE_MAIN: setMainEnabled(value); break;
        case STONE_NORMAL: setWideEnabled(value); break;
        case STONE_FOCUSED: setNarrowEnabled(value); break;
        case STONE_ATTACK: setSpecialEnabled(value); break;
        }
    }
    void setNarrowEnabled(bool value) { focusedEnabled = value; }
    void setWideEnabled(bool value) { normalEnabled = value; }
    void setSpecialEnabled(bool value) { attackEnabled = value; }
    bool isEnabled(StoneSlot slot) {
        switch (slot) {
        default:
        case STONE_MAIN: return hasBaseStone();
        case STONE_NORMAL: return isNormalEnabled();
        case STONE_FOCUSED: return hasFocusStone();
        case STONE_ATTACK: return isAttackEnabled();
        }
    }
    int getMainPower() { return getPower() / getPowerBase(); }
    void setSlotIndex(int index) { playerIndex = index; }
    std::uint64_t GetScore() { return score; }
    void addScore(std::uint64_t n);
    void setScore(std::uint64_t n) { score = n; }
    DATA_GET(Power, power, 0, 400)
    DATA_SET(Power, power, 0, 400)
    int addPower(int n);
    int subPower(int n);
    DATA_VALUE(PowerMax, maxPower, 400, 400)
    DATA_VALUE(PowerBase, minPower, 100, 400)
    DATA_VALUE(Point, points, 0, 1000000)
    DATA_VALUE(PointLimit, pointLimit, 10000, 1000000)
    DATA_VALUE(Tally, items, 0, 1000000)
    DATA_VALUE(TallyUnit, itemValue, 5000, 10000)
    DATA_VALUE(StrikeGauge, gauge, 0, 500)
    DATA_VALUE(StrikeGaugeLimit, gaugeLimit, 100, 500)
    DATA_VALUE(StrikeGaugeLevel, gaugeLevel, 1, 100)
    DATA_VALUE(StonePower, stonePower, 0, 10000)
    void subStonePower(int n) {
        stonePower -= n;
        stonePower = std::clamp(stonePower, 0, 10000);
    }
    DATA_VALUE(StonePowerPool, stonePowerPool, 0, 5000)
    int getStoneTotalLimit() { return 5000; }
    DATA_VALUE(StonePowerRed, stonePowerRed, 0, 1000)
    DATA_VALUE(StonePowerBlue, stonePowerBlue, 0, 1000)
    DATA_VALUE(StonePowerYellow, stonePowerYellow, 0, 1000)
    DATA_VALUE(StonePowerGreen, stonePowerGreen, 0, 1000)
    int getStoneLimit() { return 1000; }
    DATA_CHARGE(Red, STONE_COLOR_RED)
    DATA_CHARGE(Blue, STONE_COLOR_BLUE)
    DATA_CHARGE(Yellow, STONE_COLOR_YELLOW)
    DATA_CHARGE(Green, STONE_COLOR_GREEN)
    void addChargeColor(int stone, int n) {
        switch (stone) {
        default:
        case STONE_RED: case STONE_RED2: addChargeRed(n); break;
        case STONE_BLUE: case STONE_BLUE2: addChargeBlue(n); break;
        case STONE_YELLOW: case STONE_YELLOW2: addChargeYellow(n); break;
        case STONE_GREEN: case STONE_GREEN2: addChargeGreen(n); break;
        }
    }
    DATA_VALUE(StoneRankRed, stoneRankRed, 0, STONE_RANK_COUNT - 1)
    DATA_VALUE(StoneRankBlue, stoneRankBlue, 0, STONE_RANK_COUNT - 1)
    DATA_VALUE(StoneRankYellow, stoneRankYellow, 0, STONE_RANK_COUNT - 1)
    DATA_VALUE(StoneRankGreen, stoneRankGreen, 0, STONE_RANK_COUNT - 1)
    DATA_VALUE(StoneCountRed, stoneCountRed, 0, 999999)
    DATA_VALUE(StoneCountBlue, stoneCountBlue, 0, 999999)
    DATA_VALUE(StoneCountYellow, stoneCountYellow, 0, 999999)
    DATA_VALUE(StoneCountGreen, stoneCountGreen, 0, 999999)
    DATA_VALUE(StoneCountSum, stoneCount, 0, 999999)
    DATA_VALUE(StoneSelected, stoneIndex, -1, 4)
    DATA_VALUE(InputFocusBonus, focusedShotBonus, 0, 100)
    DATA_VALUE(WideShotBonus, wideShotBonus, 0, 100)
    bool hasStrikeGaugeBonus() { return valueA4; }
    void setStrikeGaugeBonus(bool n) { valueA4 = n; }
    void setPowerRepeat(unsigned char n) { valueA5 = n; }
    unsigned char hasPowerRepeat() { return valueA5; }
    DATA_VALUE(TimeBonus, timeBonus, 0, 100)
    DATA_VALUE(StoneBonus, stoneBonus, 0, 100)
    void setExtraGrazeAttack(unsigned char n) { grazeAttackEnabled = n; }
    unsigned char isGrazeAttackEnabled() { return grazeAttackEnabled; }
    DATA_VALUE(GrazeCounter, grazeCounter, 0, 100)
    DATA_GET(Life, lives, -1, 7)
    DATA_SET(Life, lives, -1, 7)
    int addLife(int n);
    void extend();
    DATA_VALUE(LifeLimit, lifeLimit, 0, 7)
    DATA_GET(LifePieces, lifePieces, 0, 10)
    DATA_SET(LifePieces, lifePieces, 0, 10)
    void addLifePieces(int n);
    DATA_VALUE(ExtendCount, extendCount, 0, 100)
    DATA_ADD(Misses, misses, 0, 999)
    DATA_GET(BombCount, bombs, 0, 10)
    void setBombCount(int n);
    void useBomb();
    DATA_GET(BombPieces, bombPieces, 0, 10)
    DATA_SET(BombPieces, bombPieces, 0, 10)
    void addBombPieces(int n);
    void addBomb(int n);
    DATA_VALUE(BombDefault, initialBombs, 2, 10)
    DATA_VALUE(BombLimit, bombLimit, 0, 7)
    DATA_ADD(PhaseTotal, phaseTotal, 0, 999999)
    DATA_ADD(PhaseCount, phaseCount, 0, 999999)
    DATA_VALUE(Grazes, grazes, 0, 99999999)
    DATA_GET(AreaScale, areaScale, 0, 100)
};

class PlayDataInf {
public:
    PlayerDataInf players[PLAYER_SLOT_COUNT];
    int difficulty = 1;
    int player = 0;
    int continues = 0;
    int totalFrames = 0;
    int stageFrames = 0;
    int stage = 0;
    int startStage = 0;
    int step = 0;
    int value200 = -1;
    int stageCard = -1;
    int totalMisses = 0;
    int value20c = 0;
    int value210 = 0;
    int rank = 0;
    int minRank = 0;
    int maxRank = 0;
    int value220 = -1;

    void NewGame();
    PlayerDataInf *getPlayer(int i) { return &players[i]; }
    int getDifficulty() { return difficulty; }
    void setRank(int n) { difficulty = n; }
    bool isShownFPS() { return false; }
    std::uint64_t getScore() { return players[0].GetScore(); }
    int getPlayerIndex();
    DATA_VALUE(Continues, continues, 0, 9)
    DATA_SET(CounterTotal, totalFrames, 0, 999999999)
    DATA_ADD(CounterTotal, totalFrames, 0, 999999999)
    DATA_VALUE(CounterStage, stageFrames, 0, 999999999)
    DATA_GET(Stage, stage, 0, 999)
    void setStageNumber(int n) { stage = n; }
    void setStage(int n) {
        g_Stage = &g_Stages[n];
        stage = n;
    }
    void nextStage() {
        if (stage < 7)
            ++stage;
        g_Stage = &g_Stages[stage];
    }
    void resetStage() {
        stage = startStage;
        g_Stage = &g_Stages[stage];
    }
    DATA_VALUE(StartStage, startStage, 0, 999)
    DATA_VALUE(Step, step, 0, 999)
    DATA_VALUE(StageCard, stageCard, -1, 9999)
    DATA_GET(TotalMisses, totalMisses, 0, 99999)
    DATA_ADD(TotalMisses, totalMisses, 0, 99999)
    void setInitialMinRank(int n) { minRank = n; }
    void setInitialMaxRank(int n) { maxRank = n; }
    int getMinRank() { return minRank; }
    void setPointFactor(float n) {
        rank = int(n * 100.0f);
        if (rank >= maxRank)
            rank = maxRank;
        else if (rank < minRank)
            rank = minRank;
    }
};

#undef DATA_GET
#undef DATA_SET
#undef DATA_ADD
#undef DATA_VALUE
#undef DATA_CHARGE

unsigned getLifeRequirement();
extern unsigned g_LifeRequirements[];
extern unsigned g_ExtraLifeRequirements[];
