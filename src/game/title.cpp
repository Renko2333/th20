#include "core/stdafx.h"
#include "title.h"
#include "mother.h"
#include "ascii.h"
#include "ending.h"
#include "game.h"
#include "loading.h"
#include "front.h"
#include "stone.h"
#include "carddata.h"
#include "replay.h"
#include "scoretext.h"
#include "stonemenu.h"
#include "weaponstone.h"
#include "score.h"
#include "effect.h"
#include "notice.h"
#include "gallery.h"
#include "help.h"
#include "option.h"
#include "../core/angle.h"
#include "../core/input.h"
#include "../core/filectrl.h"
#include "../core/screen.h"
#include "../core/log.h"
#include "../core/main.h"
#include "../core/sound.h"
#include <algorithm>
#include <filesystem>
#include <sstream>
#include <ctime>

TitleInf *g_Title;

TitleMode g_TitleMode;
static int lastReplay, lastGallery;
static int galleryPlayer, galleryStone;
static int lastStage = -1;
static int lastCardStage = -1, lastCardSlot = -1, lastCardGroup = -1;
static int lastDifficulty = 1;

TitleInf::TitleInf()
{
    DebugPrint("initialize TitleInf\n");
    g_Title = this;
}

void TitleInf::sprtNew(int i)
{
    sprites[i] = group->sprtNew("title", i);
}

int TitleInf::Init()
{
    calc = createCalcFuncStop(11, calcFunc, this);
    draw = createDrawFuncStop(89, drawFunc, this);
    if (!(group = g_Sprt->readAnim(SPRT_GROUP_TITLE, "title.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    if (!(group2 = g_Sprt->readAnim(SPRT_GROUP_TITLE_V, "title_v.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    select.setLoop(1);
    return 0;
}

TitleInf::~TitleInf()
{
    DebugPrint("shutdown TitleInf\n");
    worker.Join();
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_TITLE);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_TITLE_V);
    for (auto &replay : replays)
    {
        DeleteTask(replay);
    }
    logo.sendInterrupt1();
    DELETE_OBJECT(mesh);
    g_Input->InitDevices();
    g_Title = nullptr;
}

void TitleInf::Play()
{
    g_Input->InitDevices();
    calc->setFuncActive();
    draw->setFuncActive();
    g_Main.waitIndex = FRAME_WAIT_MENU;
}

DWORD WINAPI TitleInf::LoadThread(TitleInf *)
{
    if (g_Title->Init())
    {
        goto error;
    }
    while (!g_Sprt->isLoaded())
    {
        Sleep(1);
    }
    if (g_Loading)
    {
        while (g_Loading->getCount() < 180)
        {
            if (g_Mother.flags.closing)
            {
                break;
            }
            Sleep(16);
        }
        g_Loading->closeLogo();
    }
    g_Title->calc->setFuncActive();
    g_Main.waitIndex = FRAME_WAIT_MENU;
    return 0;
error:
    g_Mother.setScreenMode(SCENE_EXIT);
    return 0;
}

int TitleInf::calcFunc(void *p)
{
    return static_cast<TitleInf *>(p)->Calc();
}

int TitleInf::drawFunc(void *p)
{
    return static_cast<TitleInf *>(p)->Draw();
}

void TitleInf::setState(State next)
{
    previous = state;
    state = next;
    sub = 0;
    timer = 0;
}

void TitleInf::setMenu(int next)
{
    sub = next;
    timer = 0;
}

int TitleInf::isExist(int i)
{
    return g_Sprt->getSprt(sprites[i]) ? 1 : 0;
}

void TitleInf::sendInterrupt1(int i)
{
    g_Sprt->sendInterrupt(sprites[i], 1);
    sprites[i] = 0;
}

void TitleInf::setErase(int i)
{
    g_Sprt->setErase(sprites[i]);
}

void TitleInf::selectItem(int i)
{
    g_Sprt->sendInterruptNow(sprites[i], 2);
}

void TitleInf::sendInterrupt3(int i)
{
    g_Sprt->sendInterruptNow(sprites[i], 3);
}

void TitleInf::sendInterrupt(int i, int event)
{
    g_Sprt->sendInterrupt(sprites[i], event);
}

void TitleInf::sendInterruptNow(int i, int event)
{
    g_Sprt->sendInterruptNow(sprites[i], event);
}

int TitleInf::SelectCard(int n)
{
    for (int i = 0; i < SpellSlotCount; ++i)
    {
        if (i == n)
        {
            if (labels[i].hasSprt())
            {
                labels[i].sendInterrupt2();
            }
            if (cards[i] >= 0)
            {
                selectItem(g_CardDifficulty[cards[i]] + 127);
            }
        }
        else
        {
            if (labels[i].hasSprt())
            {
                labels[i].sendInterrupt3();
            }
            if (cards[i] >= 0)
            {
                sendInterrupt3(g_CardDifficulty[cards[i]] + 127);
            }
        }
    }
    return 0;
}

TitleInf *startTitle()
{
    auto title = NEW_OBJECT(TitleInf);
    g_Main.waitIndex = FRAME_WAIT_DEFAULT;
    title->worker.Start(TitleInf::LoadThread, title);
    return title;
}

static int GetKeyInput(BYTE *keys)
{
    memset(keys, 0, 256);

    if (g_Main.active)
    {
        HRESULT hr = g_Input->getDInputKeyboard()->GetDeviceState(256, keys);
        if (hr == DIERR_INPUTLOST)
        {
            g_Input->getDInputKeyboard()->Acquire();
        }
        else if (hr)
        {
            g_Input->getDInputKeyboard()->Acquire();
        }
        return 1;
    }
    return 0;
}

int TitleInf::Calc()
{
    static const char *demoFiles[] = {
        "demo/demo1.rpy",
        "demo/demo2.rpy",
        "demo/demo3.rpy",
        "demo/demo4.rpy"};

    if (g_Ending)
    {
        if (g_Ending->isEnd())
        {
            DeleteTask(g_Ending);
            g_Mother.MusicLoad(0, "th20_01");
            g_Mother.MusicPlay(0, 0);
        }

        return FUNC_NEXT;
    }

    if (state == MainMenu)
    {
        g_GameData.incrementDemoCount();

        if (PAD_KEY(0, PAD_GAME_MASK))
        {
            g_GameData.setDemoCount(0);
        }

        if (g_GameData.getDemoCount() >= 1800)
        {
            g_GameData.setDemoEnabled(1);
            g_GameData.setStateFlag6(0);
            strcpy_s(g_ReplayPath, 256, demoFiles[g_GameData.getDemoIndex()]);
            auto replay = startReadReplay(g_ReplayPath);
            g_GameData.setDemoIndex((g_GameData.getDemoIndex() + 1) % 4);
            int stage = 0;

            for (stage = 0; stage < 8; ++stage)
            {
                if (replay->getStage(stage))
                {
                    break;
                }
            }

            g_GameData.setStage(stage);
            g_Mother.setScene(SCENE_REPLAY);
            auto header = replay->GetHeader();
            g_GameData.setCharacter(header->character);
            getCharaData(0)->SetMainStone(header->stones[0]);
            getCharaData(0)->SetNormalStone(header->stones[1]);
            getCharaData(0)->SetFocusedStone(header->stones[2]);
            getCharaData(0)->SetAttackStone(header->stones[3]);
            g_GameData.setLastDifficulty(g_GameData.getDifficulty());
            g_GameData.setRank(header->difficulty);
            DeleteTask(replay);
            g_TitleMode = TITLE_MODE_MAIN;
            g_GameData.setDemoCount(0);
        }
    }

    if (flags.startBgm)
    {
        ++musicDelay;

        if ((g_TitleMode == TITLE_MODE_MAIN && musicDelay >= 30) || g_TitleMode != TITLE_MODE_MAIN)
        {
            g_Mother.MusicStop();
            g_Sound.resetName();
            g_Mother.MusicLoad(0, "th20_01");
            g_Mother.MusicPlay(0, 0);
            flags.startBgm = 0;
            musicDelay = 0;
        }
    }

    switch (state)
    {
        case Initialize:
        {
            g_CancelScreen = 0;
            g_ExtraGalleryMode = -1;
            {
                std::random_device random;
                g_GameRandom.Init(random());
                g_EffectRandom.Init(random());
                getUpgradeMenu()->Play();
            }

            DELETE_OBJECT(mesh);
            g_Sprt->setEraseGroup(SPRT_GROUP_FRONT, false);
            g_Sprt->setEraseGroup(SPRT_GROUP_BULLET, false);
            g_Sprt->setEraseGroup(SPRT_GROUP_ASCII, false);
            g_Sprt->setEraseGroup(SPRT_GROUP_TEXT, false);
            g_Ascii->HideLoading();
            SetMesh();

            if (g_TitleMode == TITLE_MODE_RANKING)
            {
                select.SetCount(TITLE_COUNT);
                select = TITLE_START;
                select.push();
                setState(Ranking);
                g_TitleMode = TITLE_MODE_MAIN;
                draw->setFuncActive();
                goto ranking;
            }

            if (!g_GameData.hasFlag5())
            {
                flags.startBgm = 1;
                musicDelay = 0;
            }
            else
            {
                flags.startBgm = 0;
                g_GameData.setRank(g_GameData.getSavedDifficulty());
            }

            g_GameData.setDemoEnabled(0);

            if (g_TitleMode == TITLE_MODE_FIRST)
            {
                flags.first = 1;
            }
            else
            {
                flags.first = 0;
            }

            if (g_TitleMode == TITLE_MODE_FIRST)
            {
                setState(MainMenu);
                g_TitleMode = TITLE_MODE_MAIN;
            }
            else if (g_TitleMode == TITLE_MODE_MAIN)
            {
                if (g_GameData.getDifficulty() == 4)
                {
                    select = TITLE_EXTRA;
                }

                setState(MainMenu);
                goto mainMenu;
            }
            else if (g_TitleMode == TITLE_MODE_REPLAY)
            {
                g_GameData.setMode(GameDataInf::Normal);
                select.SetCount(TITLE_COUNT);
                select = TITLE_REPLAY;
                select.push();
                setState(ReplayList);
                g_TitleMode = TITLE_MODE_MAIN;
                draw->setFuncActive();
                goto replayMenu;
            }
            else if (g_TitleMode == TITLE_MODE_GALLERY)
            {
                g_GameData.setMode(GameDataInf::Normal);
                select.SetCount(TITLE_COUNT);
                select = TITLE_PLAYER_DATA;
                select.push();
                select.SetCount(10);
                select = Trophies;
                select.push();
                g_GameData.setCharacter(galleryPlayer);
                g_GameData.setWeaponType(galleryStone);
                g_Score->setStone(
                    0,
                    getCharaData(0)->getCharacter(),
                    g_GameData.getWeaponType());
                screenNew(SCREEN_HOLD, 30, 0, 0, 0);
                sprtNew(0);
                sendInterrupt3(0);
                setState(TrophyList);
                g_TitleMode = TITLE_MODE_MAIN;
                draw->setFuncActive();
                goto gallery;
            }
            else if (g_TitleMode == TITLE_MODE_SPELL_PRACTICE)
            {
                screenNew(SCREEN_HOLD, 30, 0, 0, 0);
                sprtNew(0);
                sendInterrupt3(0);
                setState(ChoosePlayer);
                draw->setFuncActive();
                goto character;
            }
            else if (g_TitleMode == TITLE_MODE_PRACTICE)
            {
                screenNew(SCREEN_HOLD, 30, 0, 0, 0);
                sprtNew(0);
                sendInterrupt3(0);
                setState(ChooseRank);
                draw->setFuncActive();
                goto difficulty;
            }
        }

        case MainMenu:
        {
        mainMenu:
            draw->setFuncActive();
            SelectTitle();
            break;
        }

        case Options:
        {
            SelectOption();
            break;
        }

        case LeaveTitle:
        {
            g_Mother.setScreenMode(SCENE_EXIT);
            g_Mother.MusicStop();
            break;
        }

        case StopMusic9:
        {
            g_Mother.MusicStop();
            break;
        }

        case ChooseRank:
        {
        difficulty:
            SelectRank();
            break;
        }

        case ChoosePlayer:
        {
        character:
            SelectPlayer();
            break;
        }

        case ChooseWeapon:
        {
            SelectWeapon();
            break;
        }

        case StageList:
        {
            SelectStageList();
            break;
        }

        case MusicRoom:
        {
            SelectMusic();
            break;
        }

        case StageGroup:
        {
            SelectStageGroup();
            break;
        }

        case SpellGroup:
        {
            SelectSpellStage();
            break;
        }

        case SpellCard:
        {
            SelectSpellCard();
            break;
        }

        case ReplayList:
        {
        replayMenu:
            SelectReplay();
            break;
        }

        case StopMusic13:
        {
            g_Mother.MusicStop();
            break;
        }

        case RecordMenu:
        {
            SelectResultPlayer();
            break;
        }

        case Records:
        {
            SelectResult();
            break;
        }

        case Help:
        {
            SelectHelp();
            break;
        }

        case Ranking:
        {
        ranking:
            SelectRanking();
            break;
        }

        case SaveReplay:
        {
            SelectSave();
            break;
        }

        case TrophyList:
        {
        gallery:
            SelectTrophy();
            break;
        }

        case Finished:
        {
            Finish();
        }
    }

    timer++;

    if (shakeTime > 0)
    {
        shakeTime--;
    }

    if (flashTime > 0)
    {
        flashTime--;
    }

    return FUNC_NEXT;
}

int TitleInf::Draw()
{
    if (g_Ending)
    {
        return FUNC_NEXT;
    }

    switch (state)
    {
        case MainMenu:
        {
            SelectTitleDraw();
            break;
        }

        case ReplayList:
        {
            SelectReplayDraw();
            break;
        }

        case Records:
        {
            SelectResultDraw();
            break;
        }

        case Ranking:
        {
            SelectRankingDraw();
            break;
        }

        case SaveReplay:
        {
            SelectSaveDraw();
            break;
        }

        case StageList:
        {
            SelectStageListDraw();
            break;
        }

        case MusicRoom:
        {
            SelectMusicDraw();
            break;
        }

        case SpellGroup:
        case SpellCard:
        {
            SelectSpellStageDraw();
            break;
        }

        case TrophyList:
        {
            SelectTrophyDraw();
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectOption()
{
    FVector pos(140, 80, 0);

    switch (sub)
    {
        case 0:
        {
            startOption(pos);
            sub = 1;
            timer = 0;
            break;
        }

        case 1:
        {
            if (!g_Option)
            {
                setState(MainMenu);
                selectItem(0);
            }
        }
    }

    return 0;
}

int TitleInf::SelectHelp()
{
    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            sprtNew(45);
            startHelp();
            sub = 1;
            timer = 0;
            g_Help->setXOffset(192);
            break;
        }

        case 1:
        {
            if (g_Help->isFinished())
            {
                logo.sendInterrupt1();
                logo = 0;
                sendInterrupt1(45);
                setState(MainMenu);
                DeleteTask(g_Help);
            }
        }
    }

    return 0;
}

int TitleInf::SelectTitleDraw()
{
    static const char *const mainMenuNames[TITLE_COUNT] = {
        "Game Start",
        "Extra Start",
        "Practice",
        "Spell Practice",
        "Replay",
        "Player Data",
        "Music Room",
        "Option",
        "Manual",
        "Quit"};

    switch (sub)
    {
        case 2:
        case 3:
        case 4:
        {
            FVector pos(186, 230, 0);
            FVector saved;
            g_Ascii->setStyle(7);
            g_Ascii->setAnchor(0, 1);
            g_Ascii->setShadow(0);

            for (int i = 0; i < TITLE_COUNT; ++i)
            {
                saved = pos;
                ApplyMenuColor(pos, i, select, flashTime.Get(), shakeTime.Get());
                g_Ascii->Printf(pos, mainMenuNames[i]);
                pos = saved;
                pos.y += 23;
            }

            g_Ascii->setAnchor(1, 1);
            g_Ascii->setStyle(0);
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
        }
    }

    return 0;
}

int TitleInf::SelectStageListDraw()
{
    switch (sub)
    {
        case 2:
        case 3:
        {
            FVector pos(80, 80, 0);
            g_Ascii->setStyle(7);

            if (timer >= 10 || sub == 3)
            {
                pos.x = 330;
                pos.y = 170;

                for (int i = 1; i < 7; i++)
                {
                    if (select == i - 1)
                    {
                        if (g_Score->getPlayerTable()
                                ->stageScore[g_GameData.getDifficulty()][i - 1]
                                .isStageOpen())
                        {
                            if (sub != 3 || timer % 4 < 2)
                            {
                                g_Ascii->setColor(0xffffff00);
                            }
                            else
                            {
                                g_Ascii->setColor(0xff000000);
                            }
                        }
                        else
                        {
                            g_Ascii->setColor(0xffdfdfdf);
                        }
                    }
                    else
                    {
                        g_Ascii->setColor(0xff808080);
                    }

                    if (!g_Score->getPlayerTable()
                             ->stageScore[g_GameData.getDifficulty()][i - 1]
                             .isStageOpen())
                    {
                        g_Ascii->Printf(pos, "%s", g_StageNames[i]);
                        pos.x += 144;
                        g_Ascii->Printf(pos, "---------");
                        pos.x -= 144;
                    }
                    else
                    {
                        g_Ascii->Printf(pos, "%s", g_StageNames[i]);
                        pos.x += 144;
                        g_Ascii->Printf(
                            pos,
                            "%.7d0",
                            g_Score->getPlayerTable()
                                ->stageScore[g_GameData.getDifficulty()][i - 1]
                                .score);
                        pos.x -= 144;
                    }

                    pos.y += 34;
                }
            }

            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
            g_Ascii->setStyle(0);
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectTitle()
{
    switch (sub)
    {
        case 0:
        {
            logo.sendInterrupt1();
            logo = 0;
            select.SetCount(TITLE_COUNT);
            select.setLoop(1);

            if (!g_Score->isExtra())
            {
                select.addDisabled(TITLE_EXTRA);
            }

            if (g_GameData.isSpellPractice())
            {
                select = TITLE_SPELL_PRACTICE;
                g_GameData.setMode(GameDataInf::Normal);
            }
            else if (g_GameData.isPractice())
            {
                select = TITLE_PRACTICE;
                g_GameData.setMode(GameDataInf::Normal);
            }

            setMenu(1);

            if (flags.first)
            {
                sprtNew(0);
                sprtNew(31);
                flags.first = 0;
            }
            else
            {
                if (!isExist(0))
                {
                    sprtNew(0);
                    selectItem(0);
                }

                if (!isExist(31))
                {
                    sprtNew(31);
                    selectItem(31);
                }

                if (previous != Options)
                {
                    selectItem(0);
                }

                timer = 120;
            }
        }

        case 1:
        {
            if (timer == 120 && !cursor.isAlive())
            {
                cursor = group2->sprtNew(nullptr, 0);
            }

            if (timer > 130)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            if (!g_Notice)
            {
                if (g_Score->isNoticeReady())
                {
                    int notice = g_Score->getNotice();
                    startNotice(notice);
                    break;
                }
            }
            else
            {
                if (g_Notice->IsFinished())
                {
                    DeleteTask(g_Notice);
                }
                else
                {
                    break;
                }
            }

            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                shakeTime = 8;
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                if (select.Get() == TITLE_QUIT)
                {
                    goto quit;
                }
                else
                {
                    g_Sound.Play(9, 0);
                    select = TITLE_QUIT;
                }
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                flashTime = 30;

                switch (select.Get())
                {
                    case TITLE_START:
                    case TITLE_EXTRA:
                    case TITLE_PRACTICE:
                    case TITLE_SPELL_PRACTICE:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_REPLAY:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_PLAYER_DATA:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_MUSIC:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_MANUAL:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_OPTION:
                    {
                        g_Sound.Play(7, 0);
                        sendInterrupt1(31);
                        cursor.sendInterrupt1();
                        setMenu(4);
                        break;
                    }

                    case TITLE_QUIT:
                    {
                    quit:
                        g_Sound.Play(9, 0);
                        setMenu(4);
                    }
                }
            }

            break;
        }

        case 4:
        {
            if (timer >= 20)
            {
                switch (select.Get())
                {
                    case TITLE_START:
                    {
                        g_GameData.setMode(GameDataInf::Normal);
                        sendInterrupt3(0);
                        setState(ChooseRank);
                        select.push();
                        select = lastDifficulty;
                        g_GameData.setRank(lastDifficulty);
                        break;
                    }

                    case TITLE_EXTRA:
                    {
                        g_GameData.setMode(GameDataInf::Normal);
                        sendInterrupt3(0);
                        setState(ChooseRank);
                        select.push();
                        g_GameData.setRank(4);
                        select = 0;
                        break;
                    }

                    case TITLE_PRACTICE:
                    {
                        g_GameData.setMode(GameDataInf::StagePractice);
                        sendInterrupt3(0);
                        select.push();
                        select = lastDifficulty;
                        g_GameData.setRank(lastDifficulty);
                        setState(ChooseRank);
                        break;
                    }

                    case TITLE_SPELL_PRACTICE:
                    {
                        g_GameData.setMode(GameDataInf::SpellPractice);
                        sendInterrupt3(0);
                        setState(ChoosePlayer);
                        select.push();
                        select = selection.character;
                        g_GameData.setCharacter(selection.character);
                        break;
                    }

                    case TITLE_REPLAY:
                    {
                        sendInterrupt3(0);
                        setState(ReplayList);
                        select.push();
                        break;
                    }

                    case TITLE_PLAYER_DATA:
                    {
                        sendInterrupt3(0);
                        setState(RecordMenu);
                        select.push();
                        select = 0;
                        break;
                    }

                    case TITLE_MUSIC:
                    {
                        sendInterrupt3(0);
                        setState(MusicRoom);
                        select.push();
                        break;
                    }

                    case TITLE_OPTION:
                    {
                        sendInterrupt3(0);
                        setState(Options);
                        select.push();
                        break;
                    }

                    case TITLE_MANUAL:
                    {
                        sendInterrupt3(0);
                        setState(Help);
                        select.push();
                        break;
                    }

                    case TITLE_QUIT:
                    {
                        setState(LeaveTitle);
                    }
                }
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectResultPlayer()
{
    int menu = 78;

    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            select.SetCount(RecordViewCount);
            select.setLoop(1);
            sendInterrupt1(menu);
            sprtNew(menu);
            sendInterrupt3(menu);
            sendInterrupt(menu, short(select + 7));
            sprtNew(46);
            setMenu(1);
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP) || PAD_REPEAT(0, PAD_LEFT))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN) || PAD_REPEAT(0, PAD_RIGHT))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select + 7));
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                sendInterrupt1(menu);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                sendInterrupt(menu, 6);

                if (g_GameData.getDifficulty() < 4)
                {
                    getChild(menu, select.Get() + 48).sendInterrupt(2);
                }
                else
                {
                    getChild(menu, 52).sendInterrupt(2);
                }

                setMenu(3);
                g_Sound.Play(7, 0);
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 14)
            {
                sendInterrupt1(46);

                switch (select.Get())
                {
                    case Trophies:
                    {
                        setState(TrophyList);
                        break;
                    }

                    default:
                    {
                        setState(Records);
                    }
                }

                select.push();
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(46);
                setState(MainMenu);
                logo.sendInterrupt1();
                logo = 0;
                setState(MainMenu);
                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectStageList()
{
    switch (sub)
    {
        case 0:
        {
            select.SetCount(6);
            select = lastStage;
            sprtNew(43);
            setMenu(1);

            if (g_TitleMode == TITLE_MODE_PRACTICE)
            {
                g_TitleMode = TITLE_MODE_MAIN;
            }
        }

        case 1:
        {
            if (timer > 10)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                lastStage = select.Get();
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (!g_Score->getPlayerTable()
                         ->stageScore[g_GameData.getDifficulty()][select.Get()]
                         .isStageOpen())
                {
                    g_Sound.Play(16, 0);
                    break;
                }
                else
                {
                    setMenu(3);
                    g_Sound.Play(7, 0);
                    g_Sound.Play(50, 0);
                }

                lastStage = select.Get();
                int lives = 0;
                g_GameData.setPracticeLives(0);

                if (!GetKeyInput(selection.keys))
                {
                    if (selection.keys['1'] & 0x80)
                    {
                        lives = 1;
                    }
                    else if (selection.keys['2'] & 0x80)
                    {
                        lives = 2;
                    }
                    else if (selection.keys['3'] & 0x80)
                    {
                        lives = 3;
                    }
                    else if (selection.keys['4'] & 0x80)
                    {
                        lives = 4;
                    }
                    else if (selection.keys['5'] & 0x80)
                    {
                        lives = 5;
                    }
                    else if (selection.keys['6'] & 0x80)
                    {
                        lives = 6;
                    }
                    else if (selection.keys['7'] & 0x80)
                    {
                        lives = 7;
                    }
                    else if (selection.keys['8'] & 0x80)
                    {
                        lives = 8;
                    }
                    else if (selection.keys['9'] & 0x80)
                    {
                        lives = 9;
                    }
                }
                else
                {
                    if (selection.keys[DIK_1] & 0x80)
                    {
                        lives = 1;
                    }
                    else if (selection.keys[DIK_2] & 0x80)
                    {
                        lives = 2;
                    }
                    else if (selection.keys[DIK_3] & 0x80)
                    {
                        lives = 3;
                    }
                    else if (selection.keys[DIK_4] & 0x80)
                    {
                        lives = 4;
                    }
                    else if (selection.keys[DIK_5] & 0x80)
                    {
                        lives = 5;
                    }
                    else if (selection.keys[DIK_6] & 0x80)
                    {
                        lives = 6;
                    }
                    else if (selection.keys[DIK_7] & 0x80)
                    {
                        lives = 7;
                    }
                    else if (selection.keys[DIK_8] & 0x80)
                    {
                        lives = 8;
                    }
                    else if (selection.keys[DIK_9] & 0x80)
                    {
                        lives = 9;
                    }
                }

                g_GameData.setPracticeLives(lives);
                g_Mother.MusicFade(.05f);
                break;
            }

            break;
        }

        case 3:
        {
            if (!getEffect(0)->IsLoaded())
            {
                timer--;
                return FUNC_NEXT;
            }

            if (timer == 10)
            {
                g_Ascii->ShowLoading(480, 392);
                g_Mother.spriteID = getEffect(0)->NewFront(0, nullptr);
                g_Mother.spriteID.sendInterrupt7(0);
            }

            if (timer >= 40)
            {
                select.push();
                setState(LeaveTitle);
                g_GameData.setStage(select.Get() + 1);
                g_ExtraGalleryMode = -1;
                g_Mother.setScene(SCENE_GAME);
                g_TitleMode = TITLE_MODE_PRACTICE;
                lastStage = select.Get();
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(43);
                setState(ChooseWeapon);
                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectRank()
{
    int menu = g_GameData.getDifficulty() < 4 ? 58 : 59;

    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            select.SetCount(g_GameData.getDifficulty() < 4 ? 4 : 1);
            select.setLoop(0);
            sendInterrupt1(menu);
            sprtNew(menu);
            sendInterrupt3(menu);
            sendInterrupt(menu, short(select + 7 + 6));

            if (g_TitleMode == TITLE_MODE_PRACTICE)
            {
                select = g_GameData.getDifficulty();
                sendInterrupt3(menu);
                sendInterruptNow(menu, short(select + 7));
                sendInterruptNow(menu, 6);
                getChild(menu, select.Get() + 48).sendInterrupt(2);
                goto character;
            }

            sprtNew(34);
            setMenu(1);

            if (g_GameData.getDifficulty() < 4)
            {
                if (!g_Score->isClearAllPlayers(0))
                {
                    getChild(menu, 17).setHidden();
                }

                if (!g_Score->isClearAllPlayers(1))
                {
                    getChild(menu, 18).setHidden();
                }

                if (!g_Score->isClearAllPlayers(2))
                {
                    getChild(menu, 19).setHidden();
                }

                if (!g_Score->isClearAllPlayers(3))
                {
                    getChild(menu, 20).setHidden();
                }
            }
            else
            {
                if (!g_Score->isClearAllPlayers(4))
                {
                    getChild(menu, 21).setHidden();
                }
            }
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            if (g_GameData.getDifficulty() < 4)
            {
                select.setPrevious();

                if (PAD_REPEAT(0, PAD_UP) || PAD_REPEAT(0, PAD_LEFT))
                {
                    select--;
                }

                if (PAD_REPEAT(0, PAD_DOWN) || PAD_REPEAT(0, PAD_RIGHT))
                {
                    select++;
                }

                if (select.Passed())
                {
                    g_Sound.Play(10, 0);
                    sendInterrupt3(menu);
                    sendInterrupt(menu, short(select + 7));
                }
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                sendInterrupt1(menu);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                sendInterrupt(menu, 6);

                if (g_GameData.getDifficulty() < 4)
                {
                    getChild(menu, select.Get() + 48).sendInterrupt(2);
                }
                else
                {
                    getChild(menu, 52).sendInterrupt(2);
                }

                setMenu(3);
                g_Sound.Play(7, 0);
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 14)
            {
                sendInterrupt1(34);
            character:
                setState(ChoosePlayer);

                if (g_GameData.getDifficulty() < 4)
                {
                    g_GameData.setRank(select.Get());
                    lastDifficulty = g_GameData.getDifficulty();
                }

                select.push();
                select.setLoop(1);
                select.SetCount(2);
                select = selection.character;
                g_GameData.setCharacter(selection.character);
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(34);

                if (g_GameData.isPractice())
                {
                    lastDifficulty = select.Get();
                    g_GameData.setRank(lastDifficulty);
                    setState(MainMenu);
                    logo.sendInterrupt1();
                    logo = 0;
                    setState(MainMenu);
                }
                else if (g_GameData.getDifficulty() < 4)
                {
                    setState(MainMenu);
                    g_GameData.setRank(select.Get());
                    lastDifficulty = select.Get();
                }
                else
                {
                    g_GameData.setRank(lastDifficulty);
                    setState(MainMenu);
                    logo.sendInterrupt1();
                    logo = 0;
                    setState(MainMenu);
                }

                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectPlayer()
{
    int menu = g_GameData.getDifficulty() == 4 ? 14 : 12;

    switch (sub)
    {
        case 0:
        {
            select.SetCount(CHARACTER_COUNT);

            if (g_GameData.getDifficulty() == 4)
            {
                if (!g_Score->isExtraOpen(select.Get()))
                {
                    for (auto i : CharacterType{})
                    {
                        if (g_Score->isExtraOpen(i))
                        {
                            select = i;
                            break;
                        }
                    }
                }

                for (auto i : CharacterType{})
                {
                    if (!g_Score->isExtraOpen(i))
                    {
                        select.addDisabled(i);
                    }
                }
            }

            if (!isExist(35))
            {
                sprtNew(35);
            }

            if (!isExist(menu))
            {
                sendInterrupt1(menu);
                sprtNew(menu);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select.Get() + 7));
            }
            else
            {
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select.Get() + 7));
            }

            setMenu(1);

            if (!g_Score->isClearAll(g_GameData.getDifficulty(), 0))
            {
                getChild(menu, 15).setHidden();
            }
            else
            {
                getChild(menu, 15).setDraw();
            }

            if (!g_Score->isClearAll(g_GameData.getDifficulty(), 1))
            {
                getChild(menu, 16).setHidden();
            }
            else
            {
                getChild(menu, 16).setDraw();
            }

            if (g_TitleMode == TITLE_MODE_PRACTICE || g_TitleMode == TITLE_MODE_SPELL_PRACTICE)
            {
                select = g_GameData.getCharacter();
                sendInterruptNow(menu, short(select.Get() + 7));
                getChild(menu, select.Get() + 6).sendInterrupt(6);
                getChild(menu, select.Get() + 8).sendInterrupt(6);
                getChild(menu, 4).sendInterrupt(6);
                getChild(menu, 5).sendInterrupt(6);
                goto stones;
            }
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
                getChild(menu, 6).sendInterruptNowVariant(
                    g_Score->getSelectedStone(0, 0) / 2 + 30);
                getChild(menu, 7).sendInterruptNowVariant(
                    g_Score->getSelectedStone(0, 1) / 2 + 30);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_LEFT))
            {
                g_Sound.Play(10, 0);
                sendInterruptNow(menu, short(select.Get() + 25));
                select--;
                sendInterrupt(menu, short(select.Get() + 13));
            }

            if (PAD_REPEAT(0, PAD_RIGHT))
            {
                g_Sound.Play(10, 0);
                sendInterruptNow(menu, short(select.Get() + 19));
                select++;
                sendInterrupt(menu, short(select.Get() + 7));
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                getChild(menu, select.Get() + 6).sendInterrupt(6);
                getChild(menu, select.Get() + 8).sendInterrupt(6);
                getChild(menu, 4).sendInterrupt(6);
                getChild(menu, 5).sendInterrupt(6);
                g_Sound.Play(7, 0);
                setMenu(3);
                break;
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 14)
            {
            stones:
                g_Score->Save();
                setState(ChooseWeapon);
                g_GameData.setCharacter(select.Get());
                selection.character = g_GameData.getCharacter();
                select.push();
                select.setLoop(1);
                select.SetCount(9);
                select = selection.stone;
                getWeaponStone(0)->setMain(
                    g_GameData.getCharacter(),
                    g_Score->getSelectedStone(0, g_GameData.getCharacter()));
                getWeaponStone(0)->setWide(
                    g_GameData.getCharacter(),
                    g_Score->getSelectedStone(1, g_GameData.getCharacter()));
                getWeaponStone(0)->setNarrow(
                    g_GameData.getCharacter(),
                    g_Score->getSelectedStone(2, g_GameData.getCharacter()));
                getWeaponStone(0)->setSpecial(
                    g_GameData.getCharacter(),
                    g_Score->getSelectedStone(3, g_GameData.getCharacter()));
                getChild(menu, 15).setHidden();
                getChild(menu, 16).setHidden();
                sendInterrupt(menu, 6);
                sendInterrupt1(35);
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                g_Score->Save();

                if (!g_GameData.isSpellPractice())
                {
                    sendInterrupt1(menu);
                    sendInterrupt1(35);
                    setState(ChooseRank);
                    g_GameData.setCharacter(select.Get());
                    select.pop();
                    selection.character = g_GameData.getCharacter();
                }
                else
                {
                    sendInterrupt1(menu);
                    sendInterrupt1(35);
                    setState(MainMenu);
                    g_GameData.setCharacter(select.Get());
                    select.pop();
                    selection.character = g_GameData.getCharacter();
                }
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectWeapon()
{
    int menu = g_GameData.getDifficulty() == 4 ? 14 : 12;
    int stone = 13;

    switch (sub)
    {
        case 0:
        {
            select.SetCount(3);
            sprtNew(stone);

            for (auto i : StoneType{})
            {
                if (!g_Score->isClear(
                        g_GameData.getDifficulty(),
                        g_GameData.getCharacter(),
                        i))
                {
                    getChild(stone, i + 22).setHidden();
                }
            }

            mainStone = -1;
            stoneState = -1;

            if (g_TitleMode == TITLE_MODE_PRACTICE || g_TitleMode == TITLE_MODE_SPELL_PRACTICE)
            {
                goto practice;
            }

            getUpgradeMenu()->Show(StoneMenuInf::SelectEquipment);
            sub = 1;
        }

        case 1:
        {
            if (timer > 30)
            {
                sprtNew(36);
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            if (getUpgradeMenu()->isAlternate() != stoneState)
            {
                stoneState = getUpgradeMenu()->isAlternate();

                switch (getUpgradeMenu()->isAlternate())
                {
                    case StoneMenuInf::MainList:
                    {
                        sendInterruptNow(stone, short(mainStone + 37));
                        break;
                    }

                    case StoneMenuInf::MainSlot:
                    {
                        sendInterruptNow(stone, short(mainStone + 7));
                        break;
                    }

                    case StoneMenuInf::NoPreview:
                    {
                        sendInterrupt3(stone);
                    }
                }
            }

            if (getCharaData(0)->GetMainStone() != mainStone)
            {
                sendInterrupt3(stone);

                if (getUpgradeMenu()->isAlternate() && mainStone > 0)
                {
                    sendInterruptNow(stone, short(mainStone + 17));
                }

                mainStone = getCharaData(0)->GetMainStone();

                switch (getUpgradeMenu()->isAlternate())
                {
                    case StoneMenuInf::MainList:
                    {
                        sendInterruptNow(stone, short(mainStone + 37));
                        break;
                    }

                    case StoneMenuInf::MainSlot:
                    {
                        sendInterruptNow(stone, short(mainStone + 7));
                        break;
                    }
                }

                getChild(menu, getCharaData(0)->getCharacter() + 6)
                    .sendInterrupt7(mainStone / 2 + 30);
            }

            if (getUpgradeMenu()->isFinished())
            {
                setMenu(3);
                break;
            }

            if (!getUpgradeMenu()->isDisplayed())
            {
                setMenu(4);
            }

            break;
        }

        case 3:
        {
            if (!getEffect(0)->IsLoaded())
            {
                timer--;
                return FUNC_NEXT;
            }

            if (timer == 10)
            {
                if (!g_GameData.isPractice())
                {
                    g_Ascii->ShowLoading(480, 392);
                    g_Mother.spriteID = getEffect(0)->NewFront(0, nullptr);
                    g_Mother.spriteID.sendInterrupt7(0);
                    g_Mother.MusicFade(.05f);
                }
                else
                {
                practice:
                    getChild(menu, getCharaData(0)->getCharacter() + 6)
                        .sendInterrupt7(g_GameData.getWeaponType() / 2 + 30);
                    select.push();
                    sendInterrupt1(36);

                    if (!g_GameData.isSpellPractice())
                    {
                        setState(StageList);
                    }
                    else
                    {
                        setState(StageGroup);
                    }
                }
            }

            if (timer >= 40)
            {
                g_GameData.setWeaponType(select.Get());
                selection.stone = g_GameData.getWeaponType();
                select.push();
                g_GameData.setStageCard(-1);
                setState(LeaveTitle);

                if (g_GameData.getDifficulty() < 4)
                {
                    g_GameData.setStage(1);
                }
                else
                {
                    g_GameData.setStage(7);
                }

                g_ExtraGalleryMode = -1;
                g_Mother.setScene(SCENE_GAME);
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                for (auto i : StoneType{})
                {
                    getChild(stone, i + 22).setHidden();
                }

                selection.stone = g_GameData.getWeaponType();
                sendInterrupt1(stone);
                getChild(menu, getCharaData(0)->getCharacter() + 6)
                    .sendInterrupt7(g_GameData.getWeaponType() / 2 + 30);
                sendInterrupt1(36);
                setState(ChoosePlayer);
                select.pop();
                g_Score->Save();
            }
        }
    }

    return FUNC_NEXT;
}

void TitleInf::LoadReplays()
{
    char filename[64];

    for (int i = 1; i <= REPLAY_PAGE_SIZE; ++i)
    {
        sprintf_s(filename, 64, "th20_%.2d.rpy", i);
        replays[i - 1] = startReadReplay(filename);

        if (flags.cancelReplays)
        {
            break;
        }
    }
    {
        std::filesystem::path path(g_Main.dataPath);
        path /= "replay";
        path /= "th20_ud????.rpy";
        std::string file = path.string();
        const char *pathName = file.c_str();
        wchar_t wide[4096];
        char narrow[4096];
        MultiByteToWideChar(932, 0, pathName, -1, wide, sizeof(wide));
        WIN32_FIND_DATA found;
        HANDLE h = FindFirstFile(wide, &found);

        if (h != INVALID_HANDLE_VALUE)
        {
            for (int i = REPLAY_PAGE_SIZE; i < REPLAY_PAGE_SIZE * REPLAY_PAGE_COUNT; ++i)
            {
                WideCharToMultiByte(
                    932,
                    0,
                    found.cFileName,
                    -1,
                    narrow,
                    4096,
                    nullptr,
                    nullptr);
                path = narrow;
                path = path.filename();
                file = path.string();
                pathName = file.c_str();
                replays[i] = startReadReplay(pathName);

                if (flags.cancelReplays)
                {
                    break;
                }

                if (!FindNextFile(h, &found))
                {
                    break;
                }
            }
        }

        FindClose(h);
    }

    flags.replaysReady = 1;
    flags.cancelReplays = 0;
}

int TitleInf::ReplayThread(void *)
{
    g_Title->LoadReplays();
    return 0;
}

int TitleInf::SelectReplay()
{
    switch (sub)
    {
        case 0:
        {
            select.SetCount(REPLAY_PAGE_SIZE);
            select = lastReplay % REPLAY_PAGE_SIZE;
            page.SetCount(REPLAY_PAGE_COUNT);
            page = lastReplay / REPLAY_PAGE_SIZE;
            page.setLoop(1);
            lastReplay = 0;

            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            sprtNew(38);
            setMenu(1);
            replays.fill(nullptr);
            state5734 = 0;
            flags.replaysReady = 0;
            flags.cancelReplays = 0;
            worker.Start(ReplayThread, this);

            if (!isExist(0))
            {
                sprtNew(0);
                sendInterrupt3(0);
            }
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();
            page.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (PAD_REPEAT(0, PAD_LEFT))
            {
                page--;
            }

            if (PAD_REPEAT(0, PAD_RIGHT))
            {
                page++;
            }

            if (page.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(5);
                g_Sound.Play(9, 0);
                flags.cancelReplays = 1;
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (replays[select.Get() + page.Get() * REPLAY_PAGE_SIZE])
                {
                    setMenu(4);
                    replaySlot = select.Get() + page.Get() * REPLAY_PAGE_SIZE;
                    select.push();
                    g_Sound.Play(7, 0);
                    select.SetCount(7);
                    select = 0;

                    for (int i = 0; i < 7; ++i)
                    {
                        if (!replays[replaySlot]->getStage(i + 1))
                        {
                            select.addDisabled(i);
                        }
                    }

                    select--;
                    select++;
                    auto header = replays[replaySlot]->GetHeader();

                    if (header->flags.spellPractice == 1)
                    {
                        goto play;
                    }
                }

                break;
            }

            break;
        }

        case 4:
        {
            if (timer < 15)
            {
                break;
            }

            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                select.pop();
                select.SetCount(REPLAY_PAGE_SIZE);
                select.resetDisabled();
                setMenu(2);
                g_Sound.Play(9, 0);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
            play:
                replayStage = select.Get();
                setMenu(3);
                flags.cancelReplays = 1;
                g_Sound.Play(50, 0);
                g_Mother.MusicFade(0.05f);
            }

            break;
        }

        case 3:
        {
            if (!getEffect(0)->IsLoaded())
            {
                timer--;
                return FUNC_NEXT;
            }

            if (timer == 2)
            {
                g_Mother.spriteID = getEffect(0)->NewFront(0, nullptr);
                g_Mother.spriteID.sendInterrupt7(0);
                g_Ascii->ShowLoading(480, 392);
            }

            if (timer >= 32 && flags.replaysReady)
            {
                setState(LeaveTitle);
                g_GameData.setStage(replayStage + 1);
                g_Mother.setScene(SCENE_REPLAY);
                strcpy_s(g_ReplayPath, 256, replays[replaySlot]->getFilename());
                auto header = replays[replaySlot]->GetHeader();
                g_GameData.setCharacter(header->character);
                getCharaData(0)->SetMainStone(header->stones[0]);
                getCharaData(0)->SetNormalStone(header->stones[1]);
                getCharaData(0)->SetFocusedStone(header->stones[2]);
                getCharaData(0)->SetAttackStone(header->stones[3]);
                g_GameData.setRank(header->difficulty);

                if (header->flags.spellPractice == 1)
                {
                    g_GameData.setMode(GameDataInf::SpellPractice);
                    g_GameData.setStageCard(header->card);
                }
                else
                {
                    g_GameData.setMode(GameDataInf::Normal);
                    g_GameData.setStageCard(-1);
                }

                g_TitleMode = TITLE_MODE_REPLAY;
                lastReplay = replaySlot;
            }

            break;
        }

        case 5:
        {
            if (timer >= 6 && flags.replaysReady)
            {
                for (int i = 0; i < ReplayCapacity; ++i)
                {
                    DeleteTask(replays[i]);
                }

                replays.fill(nullptr);
                sendInterrupt1(38);
                logo.sendInterrupt1();
                logo = 0;
                setState(MainMenu);
                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectReplayDraw()
{
    static const char *replayFormats[] = {
        "No.%.2d %s %.2d/%.2d/%.2d %.2d:%.2d %s %s %s %s %2.1f%%",
        "No.%.2d -------- --/--/-- --:-- ------ ------- ------- --- ---%%",
        "%s  %s %.2d/%.2d/%.2d %.2d:%.2d %s %s %s%s %s %2.1f%%",
        "User  -------- --/--/-- --:-- ------ ------- ------- --- ---%%",
        "No.%.2d %s %.2d/%.2d/%.2d %.2d:%.2d %s %s SpellPr %3d %2.1f%%"};

    switch (sub)
    {
        case 2:
        {
            FVector pos(32, 80, 0);
            g_Ascii->setShadow(1);

            for (int i = page.Get()*REPLAY_PAGE_SIZE; i < page.Get()*REPLAY_PAGE_SIZE+REPLAY_PAGE_SIZE; ++i)
            {
                if (select == i % REPLAY_PAGE_SIZE)
                {
                    g_Ascii->setColor(0xffffff00);
                }
                else
                {
                    g_Ascii->setColor(0xff808080);
                }

                if (replays[i])
                {
                    auto header = replays[i]->GetHeader();
                    std::tm date = {};
                    localtime_s(&date, &header->date);

                    if (page.Get() == 0)
                    {
                        if (!header->flags.spellPractice)
                        {
                            g_Ascii->Printf(
                                pos,
                                replayFormats[0],
                                i + 1,
                                header->name,
                                date.tm_year % 100,
                                date.tm_mon + 1,
                                date.tm_mday,
                                date.tm_hour,
                                date.tm_min,
                                g_CharacterNames[header->character],
                                g_StoneNames[header->stones[0]],
                                g_DifficultyNames[header->difficulty],
                                g_ReplayStageNames[header->lastStage],
                                header->slow);
                        }
                        else
                        {
                            g_Ascii->Printf(
                                pos,
                                replayFormats[4],
                                i + 1,
                                header->name,
                                date.tm_year % 100,
                                date.tm_mon + 1,
                                date.tm_mday,
                                date.tm_hour,
                                date.tm_min,
                                g_CharacterNames[header->character],
                                g_StoneNames[header->stones[0]],
                                header->card + 1,
                                header->slow);
                        }
                    }
                    else
                    {
                        g_Ascii->Printf(
                            pos,
                            replayFormats[2],
                            replays[i]->getUserNo(),
                            header->name,
                            date.tm_year % 100,
                            date.tm_mon + 1,
                            date.tm_mday,
                            date.tm_hour,
                            date.tm_min,
                            g_CharacterNames[header->character],
                            g_StoneNames[header->stones[0]],
                            g_DifficultyNames[header->difficulty],
                            g_ReplayStageNames[header->lastStage],
                            header->slow);
                    }
                }
                else
                {
                    g_Ascii->Printf(
                        pos,
                        replayFormats[page.Get() == 0 ? 1 : 3],
                        i + 1);
                }

                pos.y += 15;
            }

            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
            break;
        }

        case 4:
        {
            FVector pos(32, 80, 0);
            auto header = replays[replaySlot]->GetHeader();

            if (timer < 10)
            {
                pos.y =
                    replaySlot % REPLAY_PAGE_SIZE * 15 * (10 - timer.GetFloat()) / 10 + 80;
            }

            g_Ascii->setShadow(1);
            {
                std::tm date = {};
                localtime_s(&date, &header->date);

                if (page.Get() == 0)
                {
                    if (!header->flags.spellPractice)
                    {
                        g_Ascii->Printf(
                            pos,
                            replayFormats[0],
                            replaySlot + 1,
                            header->name,
                            date.tm_year % 100,
                            date.tm_mon + 1,
                            date.tm_mday,
                            date.tm_hour,
                            date.tm_min,
                            g_CharacterNames[header->character],
                            g_StoneNames[header->stones[0]],
                            g_DifficultyNames[header->difficulty],
                            g_ReplayStageNames[header->lastStage],
                            header->slow);
                    }
                    else
                    {
                        g_Ascii->Printf(
                            pos,
                            replayFormats[4],
                            replaySlot + 1,
                            header->name,
                            date.tm_year % 100,
                            date.tm_mon + 1,
                            date.tm_mday,
                            date.tm_hour,
                            date.tm_min,
                            g_CharacterNames[header->character],
                            g_StoneNames[header->stones[0]],
                            header->card + 1,
                            header->slow);
                    }
                }
                else
                {
                    g_Ascii->Printf(
                        pos,
                        replayFormats[2],
                        replays[replaySlot]->getUserNo(),
                        header->name,
                        date.tm_year % 100,
                        date.tm_mon + 1,
                        date.tm_mday,
                        date.tm_hour,
                        date.tm_min,
                        g_CharacterNames[header->character],
                        g_StoneNames[header->stones[0]],
                        g_DifficultyNames[header->difficulty],
                        g_ReplayStageNames[header->lastStage],
                        header->slow);
                }
            }

            if (timer >= 10)
            {
                pos.x = 220;
                pos.y = 128;

                for (int i = 1; i < 8; ++i)
                {
                    if (select == i - 1)
                    {
                        g_Ascii->setColor(0xffffff00);
                    }
                    else
                    {
                        g_Ascii->setColor(0xff808080);
                    }

                    if (!replays[replaySlot]->getStage(i))
                    {
                        g_Ascii->Printf(pos, "%s  ---------", g_StageNames[i]);
                    }
                    else if (i < 7 && replays[replaySlot]->getStage(i + 1))
                    {
                        auto stage = replays[replaySlot]->getStage(i + 1);
                        g_Ascii->Printf(
                            pos,
                            "%s  %8llu%d",
                            g_StageNames[i],
                            stage->start.play.getScore(),
                            stage->start.play.getContinues());
                    }
                    else if (replays[replaySlot]->getStage(i))
                    {
                        g_Ascii->Printf(
                            pos,
                            "%s  %8llu%d",
                            g_StageNames[i],
                            header->score,
                            header->continues);
                    }

                    pos.y += 18;
                }
            }

            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
        }
    }

    return FUNC_NEXT;
}

void ScoreInf::AllOpenPractice()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));

    for (int i = 0; i < CARD_COUNT; ++i)
    {
        getCurrent()->cards[i].addTry(0);
    }

    for (auto player : CharacterType{})
    {
        for (auto stone : StoneType{})
        {
            getCharaTable(player, stone)->cleared = 1;

            for (int i = 0; i < 6; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    getCharaTable(player, stone)->stageScore[i][j].reached = 1;
                }
            }
        }
    }

    setUpdated();
}

int TitleInf::SelectResult()
{
    switch (sub)
    {
        case 0:
        {
            getUpgradeMenu()->Show(StoneMenuInf::RecordMarker);
            getUpgradeMenu()->setMenuMarker(0);
            recordMode = RecordView(select.Get());

            if (recordMode == SpellHistory)
            {
                page.SetCount((getCardCount(recordDifficulty.Get()) + (CardsPerPage - 1)) / CardsPerPage);
                page = 0;
                page.setLoop(1);
            }

            select.SetCount(CHARACTER_COUNT * MAIN_STONE_COUNT);
            select = 0;
            recordDifficulty.SetCount(5);
            recordDifficulty = 1;
            recordDifficulty.setLoop(1);
            setMenu(1);
            sprtNew(72);
            sprtNew(recordDifficulty.Get() + 64);
            sprtNew(73);
            sprtNew(74);
            sprtNew(75);
            sprtNew(76);
            sprtNew(69);
            sprtNew(70);
            sprtNew(71);
            sprtNew(39);
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();
            recordDifficulty.setPrevious();
            page.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                recordDifficulty--;
                selectItem(75);
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                recordDifficulty++;
                selectItem(76);
            }

            if (recordDifficulty.Passed())
            {
                g_Sound.Play(10, 0);
                sendInterrupt1(recordDifficulty.GetPrevious() + 64);
                sprtNew(recordDifficulty.Get() + 64);

                if (recordMode == SpellHistory)
                {
                    page = 0;
                    UpdateRecords();
                }

                page.SetCount((getCardCount(recordDifficulty.Get()) + (CardsPerPage - 1)) / CardsPerPage);
            }

            if (PAD_REPEAT(0, PAD_LEFT))
            {
                select--;
                selectItem(73);
            }

            if (PAD_REPEAT(0, PAD_RIGHT))
            {
                select++;
                selectItem(74);
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                getUpgradeMenu()->setMenuMarker(select % MAIN_STONE_COUNT);
                sendInterruptNow(72, select / 2 + 37);
                timer = 0;

                if (recordMode == SpellHistory)
                {
                    UpdateRecords();
                }
            }

            if (recordMode == SpellHistory && PAD_PRESS(0, PAD_CONFIRM))
            {
                page++;
                UpdateRecords();
                g_Sound.Play(7, 0);
            }

            if (recordDifficulty.Get() == 3 && select.Get() == 7)
            {
                static BYTE pressed[256], previousKeys[256], keys[256];
                static unsigned step;
                static int frames;
                static const int command[] = {
                    DIK_C,
                    DIK_L,
                    DIK_A,
                    DIK_S,
                    DIK_S,
                    DIK_I,
                    DIK_C,
                    DIK_L,
                    DIK_A,
                    DIK_G,
                    DIK_E,
                    DIK_R};
                if (PAD_PRESS(0, PAD_MENU))
                {
                    step = 0;
                    frames = 0;
                }

                memcpy(previousKeys, keys, 256);
                int type = GetKeyInput(keys);

                if (type == 2)
                {
                    memset(pressed, 0, 256);
                    pressed[DIK_A] = keys['A'];
                    pressed[DIK_B] = keys['B'];
                    pressed[DIK_C] = keys['C'];
                    pressed[DIK_D] = keys['D'];
                    pressed[DIK_E] = keys['E'];
                    pressed[DIK_F] = keys['F'];
                    pressed[DIK_G] = keys['G'];
                    pressed[DIK_H] = keys['H'];
                    pressed[DIK_I] = keys['I'];
                    pressed[DIK_J] = keys['J'];
                    pressed[DIK_K] = keys['K'];
                    pressed[DIK_L] = keys['L'];
                    pressed[DIK_M] = keys['M'];
                    pressed[DIK_N] = keys['N'];
                    pressed[DIK_O] = keys['O'];
                    pressed[DIK_P] = keys['P'];
                    pressed[DIK_Q] = keys['Q'];
                    pressed[DIK_R] = keys['R'];
                    pressed[DIK_S] = keys['S'];
                    pressed[DIK_T] = keys['T'];
                    pressed[DIK_U] = keys['U'];
                    pressed[DIK_V] = keys['V'];
                    pressed[DIK_W] = keys['W'];
                    pressed[DIK_X] = keys['X'];
                    pressed[DIK_Y] = keys['Y'];
                    pressed[DIK_Z] = keys['Z'];
                    memcpy(keys, pressed, 256);
                    type = 1;
                }

                if (type == 1)
                {
                    for (int i = 0; i < 256; ++i)
                    {
                        pressed[i] = (keys[i] ^ previousKeys[i]) & keys[i];
                    }

                    if (step >= _countof(command))
                    {
                        g_Score->AllOpenPractice();
                        g_Sound.Play(17, 0);
                        step = 0;
                    }
                    else if (pressed[command[step]] & 0x80)
                    {
                        ++step;
                        frames = 0;
                    }
                    else
                    {
                        BYTE any = 0;

                        for (int i = 0; i < 57; ++i)
                        {
                            any |= pressed[i];
                        }

                        if (any & 0x80)
                        {
                            step = 0;
                        }
                    }
                }
                ++frames;

                if (frames > 300)
                {
                    step = 0;
                    frames = 0;
                }
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(3);
                g_Sound.Play(9, 0);
                sendInterrupt1(recordDifficulty.Get() + 64);
                sendInterrupt1(73);
                sendInterrupt1(74);
                sendInterrupt1(75);
                sendInterrupt1(76);
                sendInterrupt1(69);
                sendInterrupt1(70);
                sendInterrupt1(71);
                sendInterrupt1(77);
                sendInterrupt1(72);

                for (int i = 0; i < 10; ++i)
                {
                    labels[i].sendInterrupt1();
                }

                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 6)
            {
                getUpgradeMenu()->End();
                sendInterrupt1(39);
                setState(RecordMenu);
                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectResultDraw()
{
    switch (sub)
    {
        case 2:
        {
            {
                g_Ascii->setColor2(0xffffffff);
                g_Ascii->setBackColor(0xff000000);
                g_Ascii->setFont(4);
                g_Ascii->setAnchor(0, 1);
                g_Ascii->JPrintf(
                    FVector(320, 80, 0),
                    g_CharacterNamesJ[select / MAIN_STONE_COUNT]);
                g_Ascii->JPrintf(
                    FVector(320, 96, 0),
                    getUpgradeMenu()->getName(select % MAIN_STONE_COUNT));
                g_Ascii->reset();
            }

            FVector pos(48, 176, 0);
            int difficulty = recordDifficulty.Get();
            auto table = g_Score->getCharaTable(select / MAIN_STONE_COUNT, select % MAIN_STONE_COUNT);

            if (recordMode == HighScores)
            {
                g_Ascii->setShadow(1);

                if (page.Get() == 0)
                {
                    std::tm date;

                    for (int i = 0; i < CharaScoreInf::BestCount; ++i)
                    {
                        int b = 255 - i * 16;
                        g_Ascii->setColor(0xffffff00 | b);
                        auto entry = &table->best[difficulty][i];

                        if (entry->date)
                        {
                            localtime_s(&date, &entry->date);
                            g_Ascii->Printf(
                                pos,
                                "%2d  %s  %9llu%d  %.4d/%.2d/%.2d %.2d:%.2d  "
                                "%s  %2.1f%%",
                                i + 1,
                                entry->name,
                                entry->score,
                                entry->continues,
                                date.tm_year + 1900,
                                date.tm_mon + 1,
                                date.tm_mday,
                                date.tm_hour,
                                date.tm_min,
                                g_StageNames[entry->stage],
                                entry->slow);
                        }
                        else
                        {
                            g_Ascii->Printf(
                                pos,
                                "%2d  %s  %9llu%d  ----/--/-- --:--  Stage -  "
                                "---%%",
                                i + 1,
                                entry->name,
                                entry->score,
                                entry->continues,
                                entry->slow);
                        }

                        pos.y += 18;
                    }
                }
            }
            else
            {
                int id = 0;
                int j = 0;

                while (j < page.Get() * CardsPerPage)
                {
                    if (g_CardDifficulty[id] == recordDifficulty.Get())
                    {
                        ++j;
                    }
                    ++id;
                }

                const char *digits[] = {
                    "０",
                    "１",
                    "２",
                    "３",
                    "４",
                    "５",
                    "６",
                    "７",
                    "８",
                    "９"};
                g_Ascii->setColor2(0xffffffff);
                g_Ascii->setBackColor(0xff000000);
                g_Ascii->setFont(4);
                g_Ascii->setAnchor(0, 1);
                pos.x = 256;

                for (int i = 0; i < CardsPerPage; ++i)
                {
                    int b = 255 - i * 16;
                    g_Ascii->setColor2(0xffffff00 | b);

                    while (id < CARD_COUNT && g_CardDifficulty[id] != recordDifficulty.Get())
                    {
                        ++id;
                    }

                    if (id >= CARD_COUNT)
                    {
                        break;
                    }

                    if (g_Score->getCurrent()->cards[id].attempts[0])
                    {
                        char text[165];
                        strcpy_s(
                            text,
                            165,
                            g_Score->getCurrent()->cards[id].name);
                        for (j = int(strlen(text)); j < 42; j += 2)
                        {
                            strcpy_s(&text[j], 165 - j, "　");
                        }

                        text[j] = 0;
                        g_Ascii->JPrintf(
                            pos,
                            "No.%s%s%s   %s",
                            (id + 1) / 100 ? digits[(id + 1) / 100] : "　",
                            (id + 1) / 10 % 10 == 0 && (id + 1) / 100 == 0
                                ? "　"
                                : digits[(id + 1) / 10 % 10],
                            digits[(id + 1) % 10],
                            text);
                        if (timer >= i)
                        {
                            g_Ascii->JPrintf(
                                FVector(pos.x + 300, pos.y, 0),
                                "%4d/%4d",
                                table->cards[id].captures[0],
                                table->cards[id].attempts[0]);
                        }
                    }
                    else
                    {
                        g_Ascii->JPrintf(
                            pos,
                            "No.%s%s%s   "
                            "？？？？？？？？？？？？？？？？？？？？？",
                            (id + 1) / 100 ? digits[(id + 1) / 100] : "　",
                            (id + 1) / 10 % 10 == 0 && (id + 1) / 100 == 0
                                ? "　"
                                : digits[(id + 1) / 10 % 10],
                            digits[(id + 1) % 10],
                            table->cards[id].captures[0],
                            table->cards[id].attempts[0]);
                        if (timer >= i)
                        {
                            g_Ascii->JPrintf(
                                FVector(pos.x + 300, pos.y, 0),
                                "%4d/%4d",
                                table->cards[id].captures[0],
                                table->cards[id].attempts[0]);
                        }
                    }
                    ++id;
                    pos.y += 18;
                }
            }

            g_Ascii->setColor(0xffffffff);
            pos.x = 328;
            pos.y = 378;
            g_Ascii->Printf(pos, "    %5d", table->playCount);
            pos.y += 18;
            auto seconds = table->total / 100;
            auto minutes = seconds / 60;
            auto hours = minutes / 60;
            g_Ascii->Printf(
                pos,
                "%3lld:%.2lld:%.2lld",
                hours,
                minutes % 60,
                seconds % 60);
            pos.y += 18;
            g_Ascii->Printf(pos, "    %5d", table->clearCount[difficulty]);
            pos.y += 18;
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectRanking()
{
    switch (sub)
    {
        case 0:
        {
            select.SetCount(30);
            g_Mother.MusicLoad(0, "th128_08");
            g_Mother.MusicPlay(0, 17);

            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            sprtNew(41);
            setMenu(1);
            getUpgradeMenu()->Show(StoneMenuInf::RecordMarker);
            getUpgradeMenu()->setMenuMarker(getCharaData(0)->GetMainStone());
            sprtNew(72);
            sendInterruptNow(
                72,
                getCharaData(0)->getCharacter() * 4 +
                    getCharaData(0)->GetMainStone() / 2 + 37);
            sprtNew(g_GameData.getDifficulty() + 64);

            if (!isExist(0))
            {
                sprtNew(0);
                sendInterrupt3(0);
            }

            int index = g_Score
                            ->getCharaTable(
                                g_GameData.getCharacter(),
                                g_GameData.getWeaponType())
                            ->Insert();
            g_GameData.setStage(0);

            if (index >= 0)
            {
                timer = 0;
                select.setLoop(1);
                select = index;
                nameKeys = 0;
                nameKeys.SetCount(int(strlen(g_NameChars)));
                nameKeys.setLoop(1);
                strcpy_s(name, 10, g_Score->getScoreSystem()->name);

                if (strcmp(name, "        "))
                {
                    nameKeys--;
                }

                int i;

                for (i = 8; i > 0; --i)
                {
                    if (name[i - 1] != ' ')
                    {
                        break;
                    }
                }

                namePos = i;
                noRank = 0;
            }
            else
            {
                select = -1;
                noRank = 1;
            }
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            if (!noRank)
            {
                nameKeys.setPrevious();

                if (PAD_REPEAT(0, PAD_UP))
                {
                    nameKeys -= 13;
                }

                if (PAD_REPEAT(0, PAD_DOWN))
                {
                    nameKeys += 13;
                }

                if (PAD_REPEAT(0, PAD_LEFT))
                {
                    if (nameKeys.Get() % 13)
                    {
                        nameKeys--;
                    }
                    else
                    {
                        nameKeys += 12;
                    }
                }

                if (PAD_REPEAT(0, PAD_RIGHT))
                {
                    if (nameKeys.Get() % 13 != 12)
                    {
                        nameKeys++;
                    }
                    else
                    {
                        nameKeys -= 12;
                    }
                }

                if (nameKeys.Passed())
                {
                    g_Sound.Play(10, 0);
                }
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (!noRank)
                {
                    int length = int(strlen(g_NameChars));

                    if (nameKeys < length - 3)
                    {
                        if (namePos < 8)
                        {
                            char c = g_NameChars[nameKeys.Get()];
                            name[namePos] = c;
                            ++namePos;

                            if (namePos >= 8)
                            {
                                nameKeys = length - 1;
                            }
                        }
                        else
                        {
                            char c = g_NameChars[nameKeys.Get()];
                            name[namePos - 1] = c;
                        }
                    }
                    else if (nameKeys == length - 3)
                    {
                        if (namePos < 8)
                        {
                            name[namePos] = ' ';
                            ++namePos;

                            if (namePos >= 8)
                            {
                                nameKeys = length - 1;
                            }
                        }
                        else
                        {
                            name[namePos - 1] = ' ';
                        }
                    }
                    else if (nameKeys == length - 2)
                    {
                        if (!namePos)
                        {
                            break;
                        }
                        --namePos;
                        name[namePos] = ' ';
                    }
                    else if (nameKeys == length - 1)
                    {
                        strcpy_s(
                            g_Score->getPlayerTable()
                                ->best[g_GameData.getDifficulty()][select.Get()]
                                .name,
                            10,
                            name);
                        strcpy_s(g_Score->getScoreSystem()->name, 10, name);
                        setMenu(3);
                    }

                    g_Sound.Play(7, 0);
                }
                else
                {
                    setMenu(3);
                    g_Sound.Play(7, 0);
                }
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                if (!noRank)
                {
                    if (namePos)
                    {
                        g_Sound.Play(9, 0);
                        --namePos;
                        name[namePos] = ' ';
                    }
                }
                else
                {
                    setMenu(3);
                    g_Sound.Play(7, 0);
                }
            }

            break;
        }

        case 3:
        {
            if (timer >= 6)
            {
                getUpgradeMenu()->End();
                sendInterrupt1(41);
                sendInterrupt1(g_GameData.getCharaType() + 60);
                sendInterrupt1(g_GameData.getDifficulty() + 64);
                sendInterrupt1(72);

                if (!g_GameData.getContinues())
                {
                    setState(SaveReplay);
                }
                else
                {
                    DeleteTask(g_Replay);
                    logo.sendInterrupt1();
                    logo = 0;
                    select.pop();
                    setState(MainMenu);
                    g_Mother.MusicLoad(0, "th20_01");
                    g_Mother.MusicPlay(0, 0);
                }
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectRankingDraw()
{
    switch (sub)
    {
        case 2:
        {
            {
                g_Ascii->setColor2(0xffffffff);
                g_Ascii->setBackColor(0xff000000);
                g_Ascii->setFont(4);
                g_Ascii->setAnchor(0, 1);
                g_Ascii->JPrintf(
                    FVector(320, 80, 0),
                    g_CharacterNamesJ[getCharaData(0)->getCharacter()]);
                g_Ascii->JPrintf(
                    FVector(320, 96, 0),
                    getUpgradeMenu()->getName(getCharaData(0)->GetMainStone()));
                g_Ascii->reset();
            }

            FVector pos(56, 160, 0);
            int difficulty = g_GameData.getDifficulty();
            g_Ascii->setShadow(1);
            std::tm date;

            for (int i = 0; i < CharaScoreInf::BestCount; ++i)
            {
                if (noRank)
                {
                    int b = 255 - i * 16;
                    g_Ascii->setColor(0xffffff00 | b);
                }
                else if (select.Get() != i)
                {
                    g_Ascii->setColor(0xff808040);
                }
                else
                {
                    g_Ascii->setColor(0xffffffff);
                }

                auto entry = &g_Score
                                  ->getCharaTable(
                                      g_GameData.getCharacter(),
                                      g_GameData.getWeaponType())
                                  ->best[difficulty][i];
                if (entry->date)
                {
                    localtime_s(&date, &entry->date);
                    g_Ascii->Printf(
                        pos,
                        "%2d  %s  %9llu%d  %.4d/%.2d/%.2d %.2d:%.2d  %s  "
                        "%2.1f%%",
                        i + 1,
                        entry->name,
                        entry->score,
                        entry->continues,
                        date.tm_year + 1900,
                        date.tm_mon + 1,
                        date.tm_mday,
                        date.tm_hour,
                        date.tm_min,
                        g_StageNames[entry->stage],
                        entry->slow);
                }
                else
                {
                    g_Ascii->Printf(
                        pos,
                        "%2d  %s  %9llu%d  ----/--/-- --:--  Stage -  ---%%",
                        i + 1,
                        entry->name,
                        entry->score,
                        entry->continues,
                        entry->slow);
                }

                pos.y += 18;
            }

            if (!noRank)
            {
                int length = int(strlen(g_NameChars));
                FVector input(92, select.Get() * 18.f + 160, 0);
                g_Ascii->setColor(0xffffffff);
                g_Ascii->Printf(input, "%s", name);
                input.x += namePos * 9;

                if (namePos == 8)
                {
                    input.x -= 9;
                }

                g_Ascii->setColor(0xffffff00);
                g_Ascii->Printf(input, "_");
                g_Ascii->setColor(0xffffffff);
                input.x = 48;
                FVector key(212, 360, 0);

                for (int i = 0; i < length; ++i)
                {
                    if (nameKeys == i)
                    {
                        g_Ascii->setColor(0xffffff00);
                    }
                    else
                    {
                        g_Ascii->setColor(0xff808080);
                    }

                    if (i < length - 3)
                    {
                        g_Ascii->Printf(key, "%c", g_NameChars[i]);
                    }
                    else
                    {
                        g_Ascii->Printf(
                            key,
                            "%c",
                            i == length - 3   ? 0x81
                            : i == length - 2 ? 0x7f
                                              : 0x80);
                    }

                    if (i % 13 == 12)
                    {
                        key.x = 320.f - 108;
                        key.y += 16;
                    }
                    else
                    {
                        key.x += 18;
                    }
                }

                g_Ascii->setColor(0xffffffff);
                g_Ascii->setShadow(0);
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectSave()
{
    switch (sub)
    {
        case 0:
        {
            select.SetCount(REPLAY_PAGE_SIZE);
            select.setLoop(1);
            select = 0;
            g_GameData.setStage(8);

            for (int i = 1; i <= REPLAY_PAGE_SIZE; ++i)
            {
                char filename[64];
                sprintf_s(filename, 64, "th20_%.2d.rpy", i);
                replays[i - 1] = startReadReplay(filename);
            }

            if (!isExist(0))
            {
                sprtNew(0);
                sendInterrupt3(0);
            }

            sprtNew(42);
            setMenu(1);
        }

        case 1:
        {
            if (timer > 6)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                replaySlot = select.Get();
                nameKeys = 0;
                nameKeys.SetCount(int(strlen(g_NameChars)));
                nameKeys.setLoop(1);
                g_Replay->CalcSummary(1);
                strcpy_s(name, 10, g_Score->getScoreSystem()->name);
                namePos = 0;

                if (strcmp(name, "        "))
                {
                    nameKeys--;
                }

                int i;

                for (i = 8; i > 0; --i)
                {
                    if (name[i - 1] != ' ')
                    {
                        break;
                    }
                }

                namePos = i;
                g_Sound.Play(7, 0);
                setMenu(3);
            }

            break;
        }

        case 3:
        {
            nameKeys.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                nameKeys -= 13;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                nameKeys += 13;
            }

            if (PAD_REPEAT(0, PAD_LEFT))
            {
                if (nameKeys.Get() % 13)
                {
                    nameKeys--;
                }
                else
                {
                    nameKeys += 12;
                }
            }

            if (PAD_REPEAT(0, PAD_RIGHT))
            {
                if (nameKeys.Get() % 13 != 12)
                {
                    nameKeys++;
                }
                else
                {
                    nameKeys -= 12;
                }
            }

            if (nameKeys.Passed())
            {
                g_Sound.Play(10, 0);
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                int length = int(strlen(g_NameChars));

                if (nameKeys < length - 3)
                {
                    if (namePos < 8)
                    {
                        char c = g_NameChars[nameKeys.Get()];
                        name[namePos] = c;
                        ++namePos;

                        if (namePos >= 8)
                        {
                            nameKeys = length - 1;
                        }
                    }
                    else
                    {
                        char c = g_NameChars[nameKeys.Get()];
                        name[namePos - 1] = c;
                    }
                }
                else if (nameKeys == length - 3)
                {
                    if (namePos < 8)
                    {
                        name[namePos] = ' ';
                        ++namePos;

                        if (namePos >= 8)
                        {
                            nameKeys = length - 1;
                        }
                    }
                    else
                    {
                        name[namePos - 1] = ' ';
                    }
                }
                else if (nameKeys == length - 2)
                {
                    if (!namePos)
                    {
                        break;
                    }
                    --namePos;
                    name[namePos] = ' ';
                }
                else if (nameKeys == length - 1)
                {
                    g_Sound.Play(17, 0);
                    char filename[64];
                    sprintf_s(filename, 64, "th20_%.2d.rpy", select.Get() + 1);
                    DeleteTask(replays[select.Get()]);
                    g_Replay->Save(filename, name, 1, 0);
                    replays[select.Get()] = startReadReplay(filename);
                    strcpy_s(g_Score->getScoreSystem()->name, 10, name);
                    setMenu(2);
                }

                g_Sound.Play(7, 0);
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                if (namePos)
                {
                    g_Sound.Play(9, 0);
                    --namePos;
                    name[namePos] = ' ';
                }
                else
                {
                    setMenu(2);
                }
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(42);
                logo.sendInterrupt1();
                logo = 0;
                setState(MainMenu);
                select.pop();
                DeleteTask(g_Replay);
                g_Mother.MusicLoad(0, "th20_01");
                g_Mother.MusicPlay(0, 0);

                for (int i = 0; i < REPLAY_PAGE_SIZE; ++i)
                {
                    DeleteTask(replays[i]);
                }

                replays.fill(nullptr);
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectSaveDraw()
{
    switch (sub)
    {
        case 2:
        {
            FVector pos(58, 80, 0);
            g_Ascii->setShadow(1);

            for (int i = 0; i < REPLAY_PAGE_SIZE; ++i)
            {
                if (select == i)
                {
                    g_Ascii->setColor(0xffffff00);
                }
                else
                {
                    g_Ascii->setColor(0xff808080);
                }

                if (replays[i])
                {
                    auto header = replays[i]->GetHeader();
                    std::tm date = {};
                    localtime_s(&date, &header->date);
                    g_Ascii->Printf(
                        pos,
                        "No.%.2d %s %.2d/%.2d/%.2d %.2d:%.2d %s %s %s %2.1f%%",
                        i + 1,
                        header->name,
                        date.tm_year % 100,
                        date.tm_mon + 1,
                        date.tm_mday,
                        date.tm_hour,
                        date.tm_min,
                        g_CharacterNames[header->character],
                        g_StoneNames[header->stones[0]],
                        g_DifficultyNames[header->difficulty],
                        g_ReplayStageNames[header->lastStage],
                        header->slow);
                }
                else
                {
                    g_Ascii->Printf(
                        pos,
                        "No.%.2d -------- --/--/-- --:-- ------ ------- "
                        "------- --- ---%%",
                        i + 1);
                }

                pos.y += 15;
            }

            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
            break;
        }

        case 3:
        {
            int index = replaySlot;
            FVector pos(58, 240, 0);

            if (timer < 10)
            {
                pos.y = (replaySlot * 15 + 80 - 240.f) *
                            (10 - timer.GetFloat()) / 10 +
                        240;
            }

            auto header = g_Replay->GetHeader();
            std::tm date;
            localtime_s(&date, &header->date);
            g_Ascii->Printf(
                pos,
                "No.%.2d %s %.2d/%.2d/%.2d %.2d:%.2d %s %s %s %2.1f%%",
                index + 1,
                "        ",
                date.tm_year % 100,
                date.tm_mon + 1,
                date.tm_mday,
                date.tm_hour,
                date.tm_min,
                g_CharacterNames[header->character * STONE_TYPE_COUNT + header->stones[STONE_MAIN]],
                g_DifficultyNames[header->difficulty],
                g_ReplayStageNames[8],
                header->slow);
            if (timer >= 10)
            {
                int length = int(strlen(g_NameChars));
                FVector input(112, 240, 0);
                g_Ascii->setColor(0xffffffff);
                g_Ascii->Printf(input, "%s", name);
                input.x += namePos * 9;

                if (namePos == 8)
                {
                    input.x -= 9;
                }

                g_Ascii->setColor(0xffffff00);
                g_Ascii->Printf(input, "_");
                g_Ascii->setColor(0xffffffff);
                input.x = 48;
                FVector key(212, 360, 0);

                for (int i = 0; i < length; ++i)
                {
                    if (nameKeys == i)
                    {
                        g_Ascii->setColor(0xffffff00);
                    }
                    else
                    {
                        g_Ascii->setColor(0xff808080);
                    }

                    if (i < length - 3)
                    {
                        g_Ascii->Printf(key, "%c", g_NameChars[i]);
                    }
                    else
                    {
                        g_Ascii->Printf(
                            key,
                            "%c",
                            i == length - 3   ? 0x81
                            : i == length - 2 ? 0x7f
                                              : 0x80);
                    }

                    if (i % 13 == 12)
                    {
                        key.x = 320.f - 108;
                        key.y += 16;
                    }
                    else
                    {
                        key.x += 18;
                    }
                }

                g_Ascii->setColor(0xffffffff);
            }

            g_Ascii->setColor(0xffffffff);
            g_Ascii->setShadow(0);
        }
    }

    return FUNC_NEXT;
}

int TitleInf::LoadTrackComments(void *)
{
    auto data = (char *)fileLoad("musiccmt.txt", nullptr, 0);
    std::pmr::string text(data);
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    text.erase(std::remove(text.begin(), text.end(), '\f'), text.end());
    std::istringstream stream(text);
    std::pmr::string line;
    int n = 0;

    while (std::getline(stream, line))
    {
        if (!line.length() || line[0] == '#')
        {
            continue;
        }
        else if (line[0] == '\\')
        {
            break;
        }
        else if (line[0] == '@')
        {
            strcpy_s(trackNames[n], 64, line.substr(1).c_str());
            std::getline(stream, line);
            strcpy_s(titles[n], 66, line.c_str());

            for (int i = 0; i < 8; ++i)
            {
                std::getline(stream, line);
                strcpy_s(comments[n][i], 66, line.c_str());
            }
            ++n;
        }
    }

    FREE_OBJECT(data);
    select.SetCount(n);
    select = 0;
    firstTrack = 0;
    tracks = n;
    commentsReady = true;
    return 0;
}

int TitleInf::SelectMusic()
{
    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            sprtNew(40);
            commentsReady = false;
            {
                worker.Start(this, &TitleInf::LoadTrackComments, nullptr);
                commentLines = 0;
                commentTrack = 0;
                confirming = 0;
                setMenu(1);
            }
        }

        case 1:
        {
            timer = -1;

            if (commentsReady)
            {
                sub = 2;
            }
            else
            {
                return FUNC_NEXT;
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (!confirming)
            {
                if (PAD_REPEAT(0, PAD_UP))
                {
                    select--;
                }

                if (PAD_REPEAT(0, PAD_DOWN))
                {
                    select++;
                }

                if (select.Passed())
                {
                    int scroll = 0;
                    g_Sound.Play(10, 0);

                    if (select.Get() < firstTrack)
                    {
                        firstTrack = select.Get();
                        scroll = 1;
                    }
                    else if (select.Get() >= firstTrack + 10)
                    {
                        firstTrack = select.Get() - 9;
                        scroll = 1;
                    }
                }
            }
            else if (
                PAD_REPEAT(0, PAD_UP) || PAD_REPEAT(0, PAD_DOWN) ||
                PAD_REPEAT(0, PAD_CANCEL))
            {
                commentTrack = previousTrack;
                commentLines = 0;
                g_Mother.MusicLoad(0, trackNames[commentTrack]);
                g_Mother.MusicPlay(0, 0);
                confirming = 0;
            }

            if (commentLines < 8)
            {
                ++commentLines;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                for (int i = 0; i < 8; ++i)
                {
                    icons[i].sendInterrupt(3);
                }

                previousTrack = commentTrack;
                commentTrack = select.Get();
                commentLines = 0;

                if (g_Score->getScoreSystem()->unlocked[commentTrack] ||
                    confirming)
                {
                    g_Mother.MusicLoad(0, trackNames[select.Get()]);
                    g_Mother.MusicPlay(0, 0);
                    confirming = 0;
                }
                else
                {
                    g_Mother.MusicStop();
                    confirming = 1;
                }

                break;
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                for (int i = 0; i < tracks; ++i)
                {
                    entries[i].sendInterrupt1();
                }

                for (int i = 0; i < 8; ++i)
                {
                    icons[i].sendInterrupt1();
                }

                g_Sound.Play(9, 0);
                setMenu(3);
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 10)
            {
                sendInterrupt1(40);
                logo.sendInterrupt1();
                logo = 0;
                setState(MainMenu);
                g_Mother.MusicLoad(0, "th20_01");
                g_Mother.MusicPlay(0, 0);
                select.pop();
            }
        }
    }

    return 0;
}

int TitleInf::SelectMusicDraw()
{
    static const char *musicWarning[] = {
        "　",
        "　　＊＊選択した曲はまだゲーム中で再生されていません＊＊",
        " ",
        "　　　　曲のコメントがネタバレになる恐れがあります。",
        "　　　　　　　　　それでも再生しますか？",
        "　",
        "　　　再生したい方は、もう一度決定ボタンを押してください。",
        "　　　再生したくない方は、カーソルを移動してください。"};

    switch (sub)
    {
        case 1:
        case 2:
        {
            FVector pos(64, 96, 0);
            g_Ascii->setColor2(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
            g_Ascii->setFont(5);

            for (int i = 0; i < (timer > 10 ? 10 : timer.Get()); ++i)
            {
                int n = firstTrack + i;

                if (n >= tracks)
                {
                    break;
                }

                if (select == n)
                {
                    g_Ascii->setColor(0xffffff00);
                }
                else
                {
                    g_Ascii->setColor(0xffb0b0b0);
                }

                if (g_Score->getScoreSystem()->unlocked[n])
                {
                    g_Ascii->JPrintf(pos, titles[n]);
                }
                else
                {
                    g_Ascii->JPrintf(
                        pos,
                        "No.%2d  ？？？？？？？？？？？",
                        n + 1);
                }

                pos.y += 20;
            }

            g_Ascii->setBackColor(0xff000000);
            g_Ascii->setColor(0xffffffff);
            pos.x = 112;
            pos.y = 320;
            g_Ascii->setFont(4);

            for (int i = 0; i < commentLines; ++i)
            {
                if (g_Score->getScoreSystem()->unlocked[commentTrack] ||
                    !confirming)
                {
                    g_Ascii->JPrintf(pos, comments[commentTrack][i]);
                }
                else
                {
                    g_Ascii->JPrintf(pos, musicWarning[i]);
                }

                pos.y += 18;
            }

            g_Ascii->setColor2(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
            g_Ascii->setFont(2);
        }
    }

    return 0;
}

inline int TitleInf::isUnlocked(int stage, int groupIndex)
{
    for (int i = 0; i < CARD_GROUP_SIZE; ++i)
    {
        if (g_PracticeCards[stage][groupIndex][i] < 0)
        {
            break;
        }

        if (g_Score->getCurrent()
                ->cards[g_PracticeCards[stage][groupIndex][i]]
                .attempts[0])
        {
            return 1;
        }
    }

    return 0;
}

int TitleInf::SelectCardInfo(
    int stage,
    int groupIndex,
    SpellSlots &numbers,
    int selected)
{
    int id = 0;

    for (int i = 0; i < SpellSlotCount; ++i)
    {
        numbers[i] = EmptySlot;
    }

    if (timer < 2)
    {
        for (int i = 0; i < 7; ++i)
        {
            setErase(127 + i);
        }

        if (stage != 6)
        {
            for (int i = 0; i < 4; ++i)
            {
                sprtNew(127 + i);
                sendInterrupt3(127 + i);
            }
        }
        else
        {
            sprtNew(131);
            sendInterrupt3(131);
        }
    }

    char text[193];
    int length = 0;
    int last = 0;
    FVector pos(220, 168, 0);

    for (int i = 0; i < CARD_GROUP_SIZE; ++i)
    {
        id = g_PracticeCards[stage][groupIndex][i];

        if (id < 0)
        {
            break;
        }

        int slot;

        if (stage == 6)
        {
            slot = g_CardDifficulty[id] == 4 ? 0 : 1;
        }
        else
        {
            slot = g_CardDifficulty[id] >= 5 ? 4 : g_CardDifficulty[id];
        }

        if (g_Score->getCurrent()->cards[id].attempts[0])
        {
            numbers[slot] = id;
            strcpy_s(text, 193, g_Score->getCurrent()->cards[id].name);

            for (length = int(strlen(text)); length < 42; ++length)
            {
                text[length] = ' ';
            }

            text[length] = 0;

            if (selected == i)
            {
                g_Ascii->setColor(0xffffff00);
            }
            else
            {
                g_Ascii->setColor(0xff808080);
            }

            if (!g_Score->getPlayerTable()->cards[id].attempts[0] &&
                !g_Score->getPlayerTable()->cards[id].attempts[1])
            {
                if (selected == i)
                {
                    g_Ascii->setColor(0xff808040);
                }
                else
                {
                    g_Ascii->setColor(0xff404040);
                }
            }

            g_Ascii->setFont(4);
            g_Ascii->JPrintf(pos, " No.%3d  %s", id + 1, text);

            if (selected == i &&
                !g_Score->getPlayerTable()->cards[id].attempts[0] &&
                !g_Score->getPlayerTable()->cards[id].attempts[1])
            {
                g_Ascii->setColor(0xffffffff);
                g_Ascii->setFont(4);
                g_Ascii->JPrintf(
                    FVector(236, 380, 0),
                    "本編でプレイしてないので選択できません");
            }
        }
        else
        {
            numbers[slot] = HiddenCard;
            g_Ascii->setColor(0xff404040);
            g_Ascii->setFont(4);
            g_Ascii->JPrintf(pos, " No.%3d  ？？？？？？？？？？？", id + 1);
        }

        pos.y += 46;

        if (last < slot)
        {
            last = slot;
        }
    }

    g_Ascii->reset();
    return 0;
}

int TitleInf::SelectStageGroup()
{
    enum
    {
        menu = 85
    };

    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            select.SetCount(7);
            select.resetDisabled();
            sendInterruptNow(12, 47);

            if (!isExist(menu))
            {
                sprtNew(menu);
            }

            setMenu(1);

            if (g_TitleMode == TITLE_MODE_SPELL_PRACTICE)
            {
                select = lastCardStage;
                lastCardStage = -1;
                sendInterrupt3(menu);
                sendInterruptNow(menu, short(select + 7));
                sendInterruptNow(menu, 6);
                sendInterrupt3(136);
                goto stage;
            }

            sprtNew(44);
        }

        case 1:
        {
            if (timer > 10)
            {
                setMenu(2);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select + 7));
                sendInterrupt3(136);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select + 7));
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                lastStage = select.Get();
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                sendInterrupt(menu, 6);
                setMenu(3);
                g_Sound.Play(7, 0);
                lastStage = select.Get();
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 20)
            {
            stage:
                sendInterrupt1(44);
                setState(SpellGroup);
                cardStage = select.Get();
                select.push();
                select = 0;
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(44);
                sendInterrupt1(menu);
                sendInterruptNow(12, 48);
                setState(ChooseWeapon);
                select.pop();
            }
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectSpellStage()
{
    enum
    {
        menu = 86
    };
    int count[] = {3, 3, 4, 4, 4, 7, 13};

    switch (sub)
    {
        case 0:
        {
            select.SetCount(count[cardStage]);
            select.resetDisabled();

            if (!isExist(37))
            {
                sprtNew(37);
            }

            if (!isExist(menu))
            {
                sprtNew(menu);
            }

            setMenu(1);

            for (int i = 0; i < MAX_CARD_GROUPS - count[cardStage]; ++i)
            {
                sendInterruptNow(menu, short(32 - i + 7));
            }

            if (g_TitleMode == TITLE_MODE_SPELL_PRACTICE)
            {
                select = lastCardGroup;
                lastCardGroup = -1;
                sendInterrupt3(menu);
                sendInterruptNow(menu, short(select + 7));
                sendInterruptNow(menu, 6);
                goto card;
            }
        }

        case 1:
        {
            if (timer > 10)
            {
                setMenu(2);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select + 7));
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                sendInterrupt3(menu);
                sendInterrupt(menu, short(select + 7));
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (!isUnlocked(cardStage, select.Get()))
                {
                    g_Sound.Play(16, 0);
                    break;
                }

                sendInterrupt(menu, 6);
                setMenu(3);
                g_Sound.Play(7, 0);
                break;
            }

            break;
        }

        case 3:
        {
            if (timer >= 14)
            {
            card:
                setState(SpellCard);
                cardGroup = select.Get();
                select.push();
                sendInterrupt1(37);
                select = 0;
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                for (int i = 0; i < SpellSlotCount; ++i)
                {
                    labels[i].sendInterrupt1();
                }

                for (int i = 0; i < 7; ++i)
                {
                    setErase(i + 127);
                }

                sendInterrupt1(37);
                sendInterrupt1(menu);
                sendInterrupt1(85);
                setState(StageGroup);
                select.pop();
                return FUNC_NEXT;
            }
        }
    }

    SelectCardInfo(cardStage, select.Get(), cards, -1);
    return FUNC_NEXT;
}

int TitleInf::SelectSpellCard()
{
    switch (sub)
    {
        case 0:
        {
            select.SetCount(SpellSlotCount);
            select = 0;

            if (lastCardSlot >= 0)
            {
                select = lastCardSlot;
                lastCardSlot = -1;
            }

            g_TitleMode = TITLE_MODE_MAIN;
            SelectCard(select.Get());
            setMenu(1);
        }

        case 1:
        {
            if (timer > 10)
            {
                setMenu(2);
            }

            break;
        }

        case 2:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select--;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select++;
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);
                SelectCard(select.Get());
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(4);
                g_Sound.Play(9, 0);
                break;
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (!g_Score->getPlayerTable()
                         ->cards[cards[select.Get()]]
                         .attempts[0] &&
                    !g_Score->getPlayerTable()
                         ->cards[cards[select.Get()]]
                         .attempts[1])
                {
                    g_Sound.Play(16, 0);
                    break;
                }

                labels[select.Get()].sendInterrupt(6);
                setMenu(3);
                g_Sound.Play(7, 0);
                g_Mother.MusicFade(0.05f);
                g_Sound.Play(50, 0);
                break;
            }

            break;
        }

        case 3:
        {
            if (!getEffect(0)->IsLoaded())
            {
                timer--;
                return FUNC_NEXT;
            }

            if (timer == 10)
            {
                g_Ascii->ShowLoading(480, 392);
                g_Mother.spriteID = getEffect(0)->NewFront(0, nullptr);
                g_Mother.spriteID.sendInterrupt7(0);
            }

            if (timer >= 40)
            {
                select.push();
                setState(LeaveTitle);
                g_GameData.setStage(cardStage + 1);
                g_GameData.setStageCard(cards[select.Get()]);
                g_GameData.setRank(g_CardDifficulty[cards[select.Get()]]);
                g_Mother.setScene(SCENE_GAME);
                g_TitleMode = TITLE_MODE_SPELL_PRACTICE;
                lastCardStage = cardStage;
                lastCardGroup = cardGroup;
                lastCardSlot = select.Get();
            }

            break;
        }

        case 4:
        {
            if (timer >= 6)
            {
                sendInterrupt1(86);
                setState(SpellGroup);
                select.resetDisabled();
                select.pop();
                return FUNC_NEXT;
            }
        }
    }

    SelectCardInfo(cardStage, cardGroup, cards, select.Get());

    for (int i = 0; i < SpellSlotCount; ++i)
    {
        if (cards[i] < 0)
        {
            select.addDisabled(i);
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectSpellStageDraw()
{
    switch (sub)
    {
        case 3:
        {
            if (state == SpellCard)
            {
                break;
            }
        }

        case 1:
        case 2:
        {
            FVector pos(330, 191, 0);
            g_Ascii->setStyle(2);
            g_Ascii->setShadow(1);

            for (int i = 0; i < 5; ++i)
            {
                int id = cards[i];

                if (id > -1)
                {
                    if (state == SpellCard && i == select.Get())
                    {
                        if (g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .captures[1])
                        {
                            g_Ascii->setColor(0xff90d0ff);
                        }
                        else
                        {
                            g_Ascii->setColor(0xffb0b0b0);
                        }
                    }
                    else
                    {
                        if (g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .captures[1])
                        {
                            g_Ascii->setColor(0xff60a0c0);
                        }
                        else
                        {
                            g_Ascii->setColor(0xff404040);
                        }
                    }

                    if (g_Score->getCurrent()->cards[id].attempts[0] ||
                        g_Score->getCurrent()->cards[id].attempts[1])
                    {
                        g_Ascii->Printf(
                            pos,
                            "SCORE %8llu0  %4d/%4d",
                            g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .score,
                            g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .captures[1],
                            g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .attempts[1]);
                        if (g_Score
                                ->getCharaTable(
                                    g_GameData.getCharacter(),
                                    g_GameData.getWeaponType())
                                ->cards[id]
                                .captures[0])
                        {
                            g_Ascii->setColor(0xff206060);
                        }
                        else
                        {
                            g_Ascii->setColor(0xff404040);
                        }

                        pos.y += 10;

                        if (g_CardDifficulty[id] <= 4)
                        {
                            g_Ascii->Printf(
                                pos,
                                "GAME MODE        %4d/%4d",
                                g_Score
                                    ->getCharaTable(
                                        g_GameData.getCharacter(),
                                        g_GameData.getWeaponType())
                                    ->cards[id]
                                    .captures[0],
                                g_Score
                                    ->getCharaTable(
                                        g_GameData.getCharacter(),
                                        g_GameData.getWeaponType())
                                    ->cards[id]
                                    .attempts[0]);
                        }

                        pos.y -= 10;
                    }
                    else
                    {
                        g_Ascii->Printf(pos, "SCORE        00  ----/----");
                    }
                }

                pos.y += 44;
            }

            g_Ascii->setStyle(0);
            g_Ascii->setShadow(0);
            g_Ascii->setColor(0xffffffff);
        }
    }

    return FUNC_NEXT;
}

int TitleInf::SelectTrophy()
{
    switch (sub)
    {
        case 0:
        {
            if (logo == 0)
            {
                logo = g_Ascii->getSprtGroup()->sprtNew(nullptr, 19);
            }

            setMenu(1);
            select.SetCount(TROPHY_COUNT);
            select.setLoop(1);
            select = lastGallery;
            sprtNew(47);

            if (getTrophyTitle(select.Get()))
            {
                galleryTime = 0;
                galleryIndex = select.Get();
            }

            break;
        }

        case 1:
        {
            select.setPrevious();

            if (PAD_REPEAT(0, PAD_UP))
            {
                select -= 10;
            }

            if (PAD_REPEAT(0, PAD_DOWN))
            {
                select += 10;
            }

            if (PAD_REPEAT(0, PAD_LEFT))
            {
                if (select.Get() % 10 == 0)
                {
                    select += 9;
                }
                else
                {
                    select--;
                }
            }

            if (PAD_REPEAT(0, PAD_RIGHT))
            {
                if (select.Get() % 10 == 9)
                {
                    select -= 9;
                }
                else
                {
                    select++;
                }
            }

            if (select.Passed())
            {
                g_Sound.Play(10, 0);

                if (getTrophyTitle(select.Get()))
                {
                    galleryTime = 0;
                    galleryIndex = select.Get();
                }
            }

            if (PAD_PRESS(0, PAD_CONFIRM))
            {
                if (select <= ENDING_COUNT - 1)
                {
                    if (g_Score->isTrophy(select.Get()))
                    {
                        g_EndingIndex = select.Get();
                        g_Sound.Play(7, 0);
                        g_Mother.MusicFade(0.5f);
                        startEnding();
                        return FUNC_NEXT;
                    }
                }
                else if (select <= TROPHY_NO_CONTINUE - 1)
                {
                    if (g_Score->isTrophy(select.Get()))
                    {
                        g_Sound.Play(7, 0);
                        g_Mother.MusicFade(0.5f);
                        setMenu(2);
                        break;
                    }
                }
            }

            if (PAD_PRESS(0, PAD_CANCEL))
            {
                setMenu(3);
                g_Sound.Play(9, 0);
                sendInterrupt1(47);
            }

            if (select.Get() == 13)
            {
                static BYTE pressed[256], previousKeys[256], keys[256];
                static unsigned step;
                static int frames;
                static const int command[] =
                    {DIK_S, DIK_U, DIK_P, DIK_E, DIK_R, DIK_D, DIK_R, DIK_Y};
                if (PAD_PRESS(0, PAD_MENU))
                {
                    step = 0;
                    frames = 0;
                }

                memcpy(previousKeys, keys, 256);
                int type = GetKeyInput(keys);

                if (type == 2)
                {
                    memset(pressed, 0, 256);
                    pressed[DIK_A] = keys['A'];
                    pressed[DIK_B] = keys['B'];
                    pressed[DIK_C] = keys['C'];
                    pressed[DIK_D] = keys['D'];
                    pressed[DIK_E] = keys['E'];
                    pressed[DIK_F] = keys['F'];
                    pressed[DIK_G] = keys['G'];
                    pressed[DIK_H] = keys['H'];
                    pressed[DIK_I] = keys['I'];
                    pressed[DIK_J] = keys['J'];
                    pressed[DIK_K] = keys['K'];
                    pressed[DIK_L] = keys['L'];
                    pressed[DIK_M] = keys['M'];
                    pressed[DIK_N] = keys['N'];
                    pressed[DIK_O] = keys['O'];
                    pressed[DIK_P] = keys['P'];
                    pressed[DIK_Q] = keys['Q'];
                    pressed[DIK_R] = keys['R'];
                    pressed[DIK_S] = keys['S'];
                    pressed[DIK_T] = keys['T'];
                    pressed[DIK_U] = keys['U'];
                    pressed[DIK_V] = keys['V'];
                    pressed[DIK_W] = keys['W'];
                    pressed[DIK_X] = keys['X'];
                    pressed[DIK_Y] = keys['Y'];
                    pressed[DIK_Z] = keys['Z'];
                    memcpy(keys, pressed, 256);
                    type = 1;
                }

                if (type == 1)
                {
                    for (int i = 0; i < 256; ++i)
                    {
                        pressed[i] = (keys[i] ^ previousKeys[i]) & keys[i];
                    }

                    if (step >= _countof(command))
                    {
                        g_Score->AllOpenPractice();
                        g_Sound.Play(17, 0);
                        step = 0;
                    }
                    else if (pressed[command[step]] & 0x80)
                    {
                        ++step;
                        frames = 0;
                    }
                    else
                    {
                        BYTE any = 0;

                        for (int i = 0; i < 57; ++i)
                        {
                            any |= pressed[i];
                        }

                        if (any & 0x80)
                        {
                            step = 0;
                        }
                    }
                }
                ++frames;

                if (frames > 300)
                {
                    step = 0;
                    frames = 0;
                }
            }

            break;
        }

        case 2:
        {
            if (!getEffect(0)->IsLoaded())
            {
                timer--;
                return FUNC_NEXT;
            }

            if (timer == 10)
            {
                g_Ascii->ShowLoading(480, 392);
                g_Mother.spriteID = getEffect(0)->NewFront(0, nullptr);
                g_Mother.spriteID.sendInterrupt7(0);
            }

            if (timer >= 40)
            {
                g_TitleMode = TITLE_MODE_GALLERY;
                galleryPlayer = g_GameData.getCharacter();
                galleryStone = g_GameData.getWeaponType();
                g_GameData.setCharacter((select - TROPHY_EXTRA) / MAIN_STONE_COUNT);
                g_GameData.setWeaponType((select - TROPHY_EXTRA) % MAIN_STONE_COUNT);
                g_Score->setStone(
                    0,
                    getCharaData(0)->getCharacter(),
                    g_GameData.getWeaponType());
                g_GameData.setStageCard(-1);
                g_ExtraGalleryMode = 1;
                g_GameData.setStage(7);
                setState(LeaveTitle);
                lastGallery = select.Get();
                g_Mother.setScene(SCENE_GAME);
            }

            break;
        }

        case 3:
        {
            if (timer >= 20)
            {
                lastGallery = select.Get();
                setState(RecordMenu);
                select.pop();
            }
        }
    }
    ++galleryTime;
    return FUNC_NEXT;
}

int TitleInf::SelectTrophyDraw()
{
    switch (sub)
    {
        case 1:
        {
            FVector pos(130, 120, 0), start;
            g_Ascii->setStyle(4);
            g_Ascii->setShadow(1);
            start = pos;

            for (int i = 0; i < TROPHY_COUNT; ++i)
            {
                if (select == i)
                {
                    g_Ascii->setColor(0xffffffff);
                }
                else
                {
                    g_Ascii->setColor(0xff707070);
                }

                if (g_Score->isTrophy(i))
                {
                    g_Ascii->PrintfFast(pos, i + 1, 2, ' ');
                }
                else
                {
                    g_Ascii->PrintfFast(pos, "--");
                }

                if (i % 10 == 9)
                {
                    pos.x = start.x;
                    pos.y += 34;
                }
                else
                {
                    pos.x += 38;
                }
            }

            g_Ascii->setStyle(0);
            g_Ascii->setShadow(0);
            int unlocked = g_Score->isTrophy(galleryIndex) ? 1 : 0;
            g_Ascii->setColor2(0xffffffff);

            if (unlocked)
            {
                g_Ascii->setColor(0xffffffff);
            }
            else
            {
                g_Ascii->setColor(0xff808080);
            }

            g_Ascii->setBackColor(0xff000000);
            g_Ascii->setFont(5);
            g_Ascii->setAnchor(0, 1);

            if (unlocked)
            {
                g_Ascii->JPrintf(
                    FVector(320, 340, 0),
                    "%s",
                    getTrophyTitle(galleryIndex));
            }
            else
            {
                g_Ascii->JPrintf(
                    FVector(320, 340, 0),
                    "？？？？？？？？？？？？");
            }

            g_Ascii->JPrintf(
                FVector(320, 370, 0),
                "%s",
                getTrophyLine(galleryIndex, unlocked, 0));
            g_Ascii->JPrintf(
                FVector(320, 400, 0),
                "%s",
                getTrophyLine(galleryIndex, unlocked, 1));
            g_Ascii->JPrintf(
                FVector(320, 430, 0),
                "%s",
                getTrophyLine(galleryIndex, unlocked, 2));
            g_Ascii->reset();
        }
    }

    return FUNC_NEXT;
}

void TitleInf::CalcMesh()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));

    if (mesh)
    {
        auto vertex = mesh->vertices;
        auto point = mesh->sourcePoints;
        mesh->FitScreen(0, 0, float(g_Main.width), float(g_Main.height));
        FVector delta;
        FVector center(
            g_Mother.camera[2].offsetX + g_Main.width / 2.f,
            g_Mother.camera[2].offsetY + g_Main.height / 2.f,
            0);
        Radian phase;
        float radius = 1000;
        float amplitude = 30;

        for (int i = 0; i < mesh->cols; ++i)
        {
            for (int j = 0; j < mesh->rows; ++j)
            {
                float diagonal = vertex->position.x - vertex->position.y;
                float level = std::abs(wave - diagonal);

                if (level > radius)
                {
                    level = 0;
                }
                else
                {
                    level = (radius - level) / radius;
                }

                float t = (wave - diagonal) / 40;
                phase = PI * 2 * t / 60;
                float dx = -sinf(phase);
                float dy = -cosf(phase);

                if (i != 0 && i != mesh->cols - 1 && j != 0 &&
                    j != mesh->rows - 1)
                {
                    delta.x = dx * amplitude * level;
                    delta.y = dy * amplitude * level;
                    vertex->position += delta;
                }

                t = -dx + dy;
                auto shade = [](int channel, float strength, float light) {
                    float value = float(channel);
                    value -= value * light / 1.f * strength;
                    int n = int(value);

                    if (n < 0)
                    {
                        n = 0;
                    }
                    else if (n > 255)
                    {
                        n = 255;
                    }

                    return BYTE(n);
                };
                vertex->rgba.r = shade(color.r, level, t);
                vertex->rgba.g = shade(color.g, level, t);
                vertex->rgba.b = shade(color.b, level, t);
                vertex->rgba.a = BYTE(color.a);
                ++point;
                ++vertex;
            }
        }

        wave += 8;

        if (wave > 3000)
        {
            wave -= (g_EffectRandom.Rand() % 1000) + 4000.f;
        }

        mesh->buildVertices();
    }
}

void TitleInf::SetMesh()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    DELETE_OBJECT(mesh);
    mesh = nullptr;
    mesh = NEW_OBJECT(RenderMeshInf, 64, 48, RenderMeshInf::FullScreen, 0);
    mesh->FitScreen(0, 0, float(g_Main.width), float(g_Main.height));
    angle = 0;
    mesh->setCalcFunc([](SprtInf *) {
        g_Title->CalcMesh();
        return 0;
    });
    color = 0xffd0d0d0;
    wave = -3000;
}
