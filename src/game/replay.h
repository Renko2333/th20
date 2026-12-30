#pragma once
#include "playdata.h"
#include "../core/task.h"
#include "../core/config.h"
#include <array>
#include <ctime>

struct ReplayFileHeaderInf {
    static constexpr unsigned Signature = 'r02t';
    static constexpr unsigned short Version = 1;

    ReplayFileHeaderInf() {}
    unsigned signature = Signature;
    unsigned short version = Version;
    unsigned char state6 = 0, state7 = 0, state8 = 0;
    int userOffset = 0, state10 = 256, state14 = 0;
    unsigned char state18 = 0, state19 = 0;
    unsigned char state1a[2] = {};
    int fileHeaderSize = 0, dataHeaderSize = 0, stageHeaderSize = 0;
    int compressedSize = 0, originalSize = 0;
};

struct ReplayUserInf {
    enum { Info, Comment };
    static constexpr unsigned Signature = 'RESU';

    unsigned signature;
    int size;
    unsigned char type;
    void Init() { signature = Signature; }
};

struct ReplayDataHeaderInf {
    ReplayDataHeaderInf() {}
    char name[9] = {};
    unsigned char state9 = 0;
    struct {
        unsigned char practice : 1 = 0;
        unsigned char spellPractice : 1 = 0;
    } flags;
    unsigned char stateB[1] = {};
    std::time_t date = 0;
    std::uint64_t score = 0;
    ConfigInf config;
    float slow = 0;
    int stageCount = 0, character = 0;
    int stones[STONE_SLOT_COUNT] = {0,8,8,8};
    bool enabled[STONE_SLOT_COUNT] = {false,false,false,false};
    int difficulty = 1, lastStage = 0, continues = 0, card = 0;
};

struct ReplayStageDataHeaderInf {
    ReplayStageDataHeaderInf() {}
    int stage = 0;
    unsigned seed = 0;
    int frameCount = 0, size = 0;
    PlayerPoint point = {0,0};
    int focused = 0;
    int cardTimes[20] = {};
    struct { PlayDataInf play; } start;
    struct { unsigned showDifficulty : 1 = 0; } flags;
};

struct ReplayFrameDataInf {
    static constexpr unsigned short End = 0xffff;
    unsigned short keys = 0, press = 0, release = 0;
};

class ReplayRecDataInf {
public:
    static constexpr int Capacity = 36000, FpsInterval = 30;
    std::array<ReplayFrameDataInf,Capacity> frames;
    std::array<unsigned char,Capacity> speeds = {};
    ReplayFrameDataInf *frame = nullptr;
    unsigned char *speed = nullptr;
    LinkInf<ReplayRecDataInf *> link;
    ReplayRecDataInf() {
        frame = &frames[0];
        speed = &speeds[0];
        link.InitData(this);
    }
    ~ReplayRecDataInf() { link.Cut(); }
    int getFrameCount() { return int(frame-&frames[0]); }
    int getSizeKeys() { return int((frame-&frames[0])*sizeof(ReplayFrameDataInf)); }
    int getSizeFPS() { return int(speed-&speeds[0]); }
    int getSize() { return int((frame-&frames[0])*sizeof(ReplayFrameDataInf)+(speed-&speeds[0])); }
    int WriteSpeed(unsigned char value);
    int WriteFrame(unsigned short keys, unsigned short press, unsigned short release);
};

struct ReplayPlayInf {
    ReplayFrameDataInf *frames = nullptr, *frame = nullptr;
    unsigned char *speeds = nullptr, *speed = nullptr;
    ReplayStageDataHeaderInf *header = nullptr;
    int index = 0;
    LinkInf<ReplayPlayInf *> link;
    ReplayPlayInf() { link.InitData(this); }
    ~ReplayPlayInf() { link.Cut(); }
    void Sync();
    void Start();
};

class ReplayInf : public TaskInf {
public:
    ReplayMode mode = REPLAY_RECORD;
    int fastForwarding = 0;
    ReplayFileHeaderInf *file = nullptr;
    ReplayDataHeaderInf *header = nullptr;
    std::array<ReplayStageDataHeaderInf *,8> recorded = {nullptr};
    LinkInf<ReplayRecDataInf *> blocks[8];
    LinkInf<ReplayRecDataInf *> *current = nullptr;
    int totalBlocks = 0;
    std::array<ReplayPlayInf,8> stages;
    ReplayFrameDataInf *loaded = nullptr;
    unsigned char fps = 0;
    int frame = 0;
    funcChainInf *calc2 = nullptr;
    int stage = 0;
    struct { unsigned saved : 1 = 0; unsigned ended : 1 = 0; } playFlags;
    char filename[256] = {};

    ReplayInf() {}
    int Init(ReplayMode mode, const char *path);
    int Save(const char *path, const char *name, int slot, int finish);
    int Load(const char *path);
    int CalcSummary(int cleared);
    void setStage();
    int CalcRecord();
    int CalcPlay();
    int CalcSkip();
    int Draw();
    const char *getUserNo();
    const char *getFilename() { return filename; }
    ReplayDataHeaderInf *GetHeader() { return header; }
    ~ReplayInf() override;
    void Play() override;
    void Stop() override;
    void clearBlocks(int index);
    LinkInf<ReplayRecDataInf *> *newBlock(int index) {
        auto block = NEW_OBJECT(ReplayRecDataInf);
        blocks[index].InsertTail(&block->link);
        ++totalBlocks;
        return &block->link;
    }
    static int calcRecordFunc(void *p);
    static int calcPlayFunc(void *p);
    static int calcSkipFunc(void *p);
    static int drawFunc(void *p);
    int isStopped() { return playFlags.ended; }
    void setPlaybackEnd() { playFlags.ended = 1; }
    void resetPlayback();
    int isPlaying() { return mode == REPLAY_PLAYBACK; }
    ReplayStageDataHeaderInf *getRecord(int index) { return recorded[index]; }
    ReplayStageDataHeaderInf *getStage(int index) { return stages[index].header; }
};

constexpr int REPLAY_PAGE_SIZE = 25;
constexpr int REPLAY_PAGE_COUNT = 3;

extern ReplayInf *g_Replay;

extern char g_ReplayPath[256];
ReplayInf *startReplay(ReplayMode mode, const char *path);
ReplayInf *startReadReplay(const char *name);
