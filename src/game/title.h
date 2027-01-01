#pragma once
#include "../core/sprtlib.h"
#include "../core/task.h"
#include "select.h"
#include "scenes.h"

class RenderMeshInf;
class ReplayInf;

struct TitleColor {
    int b = 0, g = 0, r = 0, a = 0;
    void operator=(DWORD color) {
        a = (color & 0xff000000) >> 24;
        r = (color & 0xff0000) >> 16;
        g = (color & 0xff00) >> 8;
        b = color & 0xff;
    }
};

class TitleInf : public TaskInf {
    enum TitleItem {
        TITLE_START, TITLE_EXTRA, TITLE_PRACTICE, TITLE_SPELL_PRACTICE, TITLE_REPLAY,
        TITLE_PLAYER_DATA, TITLE_MUSIC, TITLE_OPTION, TITLE_MANUAL, TITLE_QUIT, TITLE_COUNT
    };

    static constexpr int SpellSlotCount = 5;
    using SpellSlots = int[SpellSlotCount];
    enum { EmptySlot = -2, HiddenCard = -1 };

    struct Selection {
        int character, stone;
        BYTE keys[256];
    };
    inline static Selection selection;

public:
    SprtGroupInf *group = nullptr, *group2 = nullptr;
    enum State {
        Initialize, MainMenu, LeaveTitle, Options,
        ChooseRank = 5, ChoosePlayer, ChooseWeapon, StageList, StopMusic9,
        RecordMenu, Records, ReplayList, StopMusic13, MusicRoom, Ranking, SaveReplay,
        Help, StageGroup, SpellGroup, SpellCard, TrophyList = 23, Finished
    };
    State state = Initialize, previous = Initialize;
    int sub = 0;
    CursorInf select, select2;
    CursorInf recordDifficulty, page;
    CTimer timer;
    std::array<SprtID,139> sprites;
    SprtID logo;
    std::array<SprtID,16> labels;
    std::array<SprtID,32> entries;
    std::array<SprtID,8> icons;
    SprtID cursor;
    std::atomic<bool> commentsReady = false;
    int tracks = 0, commentLines = 0, commentTrack = 0, previousTrack = 0, confirming = 0;
    char trackNames[32][64] = {};
    char titles[32][66] = {};
    char comments[32][8][66] = {};
    int firstTrack = 0;
    char name[10] = {};
    int namePos = 0, noRank = 0;
    CursorInf nameKeys;
    int state5734 = 0, replaySlot = 0, replayStage = 0;
    static constexpr int ReplayCapacity = 100;
    std::array<ReplayInf *,ReplayCapacity> replays = {nullptr};
    int musicDelay = 0;
    struct {
        unsigned startBgm : 1 = 0;
        unsigned first : 1 = 0;
        unsigned cancelReplays : 1 = 0;
        unsigned replaysReady : 1 = 0;
    } flags;
    int cardStage = 0, cardGroup = 0, state58e0 = 0;
    SpellSlots cards = {};
    enum RecordView { HighScores, SpellHistory, Trophies, RecordViewCount };
    static constexpr int CardsPerPage = 10;
    RecordView recordMode = HighScores;
    int galleryTime = 0, galleryIndex = 0;
    CTimer shakeTime, flashTime;
    RenderMeshInf *mesh = nullptr;
    Radian angle;
    float wave = 0;
    TitleColor color, color2, color3;
    int mainStone = -1, stoneState = -1;
    ThreadInf worker;

    void SetMesh();
    void CalcMesh();

    TitleInf();
    ~TitleInf() override;
    void Play() override;
    virtual int size() { return sizeof(TitleInf); }
    int Init();
    static DWORD WINAPI LoadThread(TitleInf *title);
    int Calc();
    int Draw();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    void setState(State next);
    void setMenu(int next);
    int isExist(int i);
    void sprtNew(int i);
    void sendInterrupt1(int i);
    void setErase(int i);
    void selectItem(int i);
    void sendInterrupt3(int i);
    void sendInterrupt(int i,int event);
    void sendInterruptNow(int i,int event);
    SprtID getChild(int i,int id) { return sprites[i].getChildID(id,0); }

    int LoadTrackComments(void *);
    void LoadReplays();
    static int ReplayThread(void *);
    int SelectCard(int n);
    int isUnlocked(int stage, int groupIndex);
    int SelectCardInfo(int stage, int groupIndex, SpellSlots &numbers, int selected);
    int SelectTitle();
    int SelectOption();
    int SelectRank();
    int SelectPlayer();
    int SelectWeapon();
    int SelectStageList();
    int SelectReplay();
    int SelectResultPlayer();
    int SelectSave();
    int SelectRanking();
    int SelectResult();
    int UpdateRecords() { return 0; }
    int Finish() { return 0; }
    int SelectMusic();
    int SelectHelp();
    int SelectStageGroup();
    int SelectSpellStage();
    int SelectSpellCard();
    int SelectTrophy();
    int SelectTitleDraw();
    int SelectStageListDraw();
    int SelectResultDraw();
    int SelectReplayDraw();
    int SelectMusicDraw();
    int SelectRankingDraw();
    int SelectSaveDraw();
    int SelectSpellStageDraw();
    int SelectTrophyDraw();
};
