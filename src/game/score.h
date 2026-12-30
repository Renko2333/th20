#pragma once
#include "../core/thread.h"
#include "../core/main.h"
#include "../core/random.h"
#include "playdata.h"
#include "stone.h"
#include "gallery.h"
#include <cstdint>
#include <ctime>

// Field names are provisional where the only evidence is the constructor.
struct ScoreChunkInf {
    unsigned short type = 0;
    unsigned short version = {};
    unsigned chunkChecksum = 0;
    int size = 0;
    unsigned getSum(int length);
};

struct HighScoreEntry {
    std::uint64_t score = 0;
    signed char stage = 0, continues = 0;
    char name[10] = {};
    std::time_t date = 0;
    float slow = 0;
};

struct CardRecord {
    char name[192] = {};
    int captures[2] = {};
    int attempts[2] = {};
    int number = 0, difficulty = 0;
    std::uint64_t score = 0;
    void setScoreValue(std::uint64_t n) { if (score < n*10) score = n*10; }
    void addCapture(int type) { if (captures[type] < 99999) ++captures[type]; }
    void addTry(int type) { if (attempts[type] < 99999) ++attempts[type]; }
};

struct ScoreStageInf {
    std::uint64_t score = 0;
    signed char cleared = 0, reached = 0;
    BYTE stateA[2] = {};
    bool isStageOpen() { return reached || cleared; }
};

struct CharaScoreInf : public ScoreChunkInf {
    // Stored difficulty rows include entries beyond the five selectable difficulties.
    static constexpr int DifficultyCount = 7;
    static constexpr int BestCount = 10;

    int player = 0;
    int stone = 0;
    HighScoreEntry best[DifficultyCount][BestCount] = {0};
    std::array<CardRecord,123> cards = {0};
    int playCount = 0;
    std::uint64_t total = 0;
    std::array<int, DifficultyCount> clearCount = {};
    std::array<int, DifficultyCount> noContinue = {};
    int cleared = 0, extraCleared = 0;
    ScoreStageInf stageScore[DifficultyCount][9];
    void Init();
    int Insert();
    void InsertPractice();
    void addRecordTime(std::uint64_t ticks) { total += ticks; }
};

struct ScoreSystemInf : public ScoreChunkInf {
    char name[10];
    std::array<char,32> endings = {};
    std::array<BYTE,32> unlocked = {};
    BYTE state56[2] = {};
    BYTE state58[8] = {};
    std::uint64_t playTime = 0;
    std::array<BYTE,TROPHY_CAPACITY> trophies = {};
    std::array<BYTE,64> notices = {};
    int stones[CHARACTER_COUNT][STONE_SLOT_COUNT] = {{0,8,8,8},{1,8,8,8}};
    int extraStones[CHARACTER_COUNT][STONE_SLOT_COUNT] = {{0,8,8,8},{1,8,8,8}};
    std::array<unsigned, STONE_TYPE_COUNT> acquired = {0,0,0,0,0,0,0,0,9};
    std::array<unsigned, STONE_TYPE_COUNT> used = {};
    BYTE change[32] = {};
    BYTE revision = 0;
    BYTE checksum = 0;
    BYTE history[32] = {};

    void Init();
    BYTE calcSum() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        auto p = &state58[0];
        BYTE sum = 0;
        while (std::intptr_t(p) < std::intptr_t(&revision)) {
            sum += *p;
            ++p;
        }
        return sum;
    }
    int check() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        if (checksum != calcSum())
            g_Main.setAbort();
        return 0;
    }
    void setUpdated() {
        checksum = calcSum();
        change[g_EffectRandom.Rand() % 32]++;
        checksum++;
        revision += 2;
        history[g_EffectRandom.Rand() % 32]++;
    }
    void addSessionTime(std::uint64_t ticks) { playTime += ticks; setUpdated(); }
    void addStone(int index) { if (acquired.at(index) < 9) acquired.at(index)++; }
    void addStoneUse(int index) { if (used.at(index) < acquired.at(index)) used.at(index)++; }
    unsigned getStoneCount(int index) { return acquired[index]; }
    unsigned getUsedCount(int index) { return used.at(index); }
    void setStatsUsed(int index, unsigned count) { used.at(index) = count; }
};

struct ScoreFileHeaderInf {
    static constexpr unsigned Signature = '20HT';
    static constexpr int Version = 4;

    unsigned signature;
    int fileSize;
    int version;
    int cardSize;
    int tableSize;
    int systemSize;
    int dataSize;
    int state1c;
    int state20;
    int compressedSize;
    int originalSize;
};

struct ScoreDataInf {
    unsigned fileSize = 0;
    ScoreFileHeaderInf *file = nullptr;
    ScoreChunkInf *data = nullptr;
    CharaScoreInf scores[CHARACTER_COUNT][STONE_TYPE_COUNT];
    CharaScoreInf current;
    ScoreSystemInf system;
};

class ScoreInf {
public:
    ScoreDataInf data;
    ScoreDataInf backup;
    int noticeCount = 0;
    std::array<int,16> notices = {};
    ThreadInf worker;

    int AcquireData(ScoreDataInf *scores);
    int SaveData(const char *file, ScoreDataInf *scores);
    void LoadThread(void *arg);
    void SaveThread(void *arg);

    ScoreInf();
    ~ScoreInf();
    void AllOpenPractice();
    int Restore();
    int Backup();
    int Save();
    ScoreSystemInf *getScoreSystem() { return &data.system; }
    CharaScoreInf *getCurrent() { return &data.current; }
    CharaScoreInf *getPlayerTable();
    int check() { return getScoreSystem()->check(); }
    void setUpdated() { getScoreSystem()->setUpdated(); }
    int hasEnding(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getScoreSystem()->endings.at(index);
    }
    int isTrophy(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getScoreSystem()->trophies.at(index) ? 1 : 0;
    }
    void setTrophy(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        getScoreSystem()->trophies.at(index) = 1;
        setUpdated();
    }
    CharaScoreInf *getCharaTable(int player, int index) {
        if (player < 0 || player >= CHARACTER_COUNT ||
            index < 0 || index >= STONE_TYPE_COUNT)
            return nullptr;
        return &data.scores[player][index];
    }
    bool isCleared(int player, int stone) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getCharaTable(player,stone)->cleared ? true : false;
    }
    int isNoticeReady() { check(); return noticeCount > 0 ? 1 : 0; }
    int getNotice() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        --noticeCount;
        int n = notices.at(noticeCount);
        setUpdated();
        return n;
    }
    bool isExtra() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return isExtraOpen(0) || isExtraOpen(1);
    }
    bool isExtraOpen(int player) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return isCleared(player,0) || isCleared(player,1) || isCleared(player,2) || isCleared(player,3) ||
               isCleared(player,4) || isCleared(player,5) || isCleared(player,6) || isCleared(player,7);
    }
    int isClear(int difficulty, int player, int stone) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getCharaTable(player,stone)->noContinue[difficulty];
    }
    int isClearAll(int difficulty,int player) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return isClear(difficulty,player,0) && isClear(difficulty,player,1) &&
               isClear(difficulty,player,2) && isClear(difficulty,player,3) &&
               isClear(difficulty,player,4) && isClear(difficulty,player,5) &&
               isClear(difficulty,player,6) && isClear(difficulty,player,7);
    }
    bool isClearAllPlayers(int difficulty) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return isClearAll(difficulty,0) && isClearAll(difficulty,1);
    }
    int getStoneCount(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getScoreSystem()->getStoneCount(index);
    }
    unsigned getUsedCount(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getScoreSystem()->getUsedCount(index);
    }
    int getUserStone(int slot, int player) { return getSelectedStone(slot,player); }
    void setStatsUsed(int index, unsigned count) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        getScoreSystem()->setStatsUsed(index,count);
        setUpdated();
    }
    void addStone(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        getScoreSystem()->addStone(index);
        setUpdated();
    }
    int isNotice(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return getScoreSystem()->notices.at(index);
    }
    void setItemNotice(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        notices.at(noticeCount) = index;
        ++noticeCount;
        getScoreSystem()->notices.at(index) = 1;
        setUpdated();
    }
    void addStoneUse(int index) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        getScoreSystem()->addStoneUse(index);
        setUpdated();
    }
    int getSelectedStone(int slot, int player) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        check();
        return g_GameData.getDifficulty() == 4 ? getScoreSystem()->extraStones[player][slot]
                                               : getScoreSystem()->stones[player][slot];
    }
    void setStone(int slot, int player, int stone) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
        if (slot < 0 || slot >= STONE_SLOT_COUNT ||
            player < 0 || player >= CHARACTER_COUNT ||
            stone < 0 || stone >= STONE_TYPE_COUNT)
            return;
        if (g_GameData.getDifficulty() == 4)
            getScoreSystem()->extraStones[player][slot] = stone;
        else
            getScoreSystem()->stones[player][slot] = stone;
        setUpdated();
    }
};

extern ScoreInf *g_Score;
