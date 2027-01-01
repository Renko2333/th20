#include "core/stdafx.h"
#include "../core/sound.h"
#include "pause.h"
#include "game.h"
#include "mother.h"
#include "front.h"
#include "ascii.h"
#include "replay.h"
#include "score.h"
#include "scoretext.h"
#include "help.h"
#include "option.h"
#include "player.h"
#include "../core/pad.h"

PauseInf *g_Pause;

const char *g_NameChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz01"
                          "23456789+-=.,!?@:;[]()_/{}|~^#$%&*   ";
const char *g_CharacterNames[] = {"Reimu ", "Marisa"};
const char *g_CharacterNamesJ[] = {"博麗 霊夢", "霧雨 魔理沙"};

const char *g_StoneNames[] =
{
    "Red    ",
    "Red2   ",
    "Blue   ",
    "Blue2  ",
    "Yellow ",
    "Yellow2",
    "Green  ",
    "Green2 "
};

const char *g_DifficultyNames[] =
    {"Easy   ", "Normal ", "Hard   ", "Lunatic", "Extra  ", "O.D.   "};

static const char *g_ReplayDifficulty[] = {"E ", "N ", "H ", "L ", "EX", "OD"};

const char *g_StageNames[] =
{
    "test   ",
    "Stage 1",
    "Stage 2",
    "Stage 3",
    "Stage 4",
    "Stage 5",
    "Stage 6",
    "Extra  ",
    "Clear  ",
    "ExClear"
};
const char *g_ReplayStageNames[] =
    {"tst", "St1", "St2", "St3", "All", "St4", "St5", "St6", "Ex ", "All", "ExA"};

void PauseInf::RankCheck()
{
    if (g_GameData.isSpellPractice())
    {
        skipName = 1;
        return;
    }
    else if (g_GameData.isPractice())
    {
        g_Score->getPlayerTable()->InsertPractice();
        skipName = 1;
        return;
    }
    if (g_GameData.getStage() == 7 && clearResult)
    {
        g_GameData.setStageNumber(9);
    }
    int index = g_Score->getPlayerTable()->Insert();
    if (g_GameData.getStage() == 9 && clearResult)
    {
        g_GameData.setStageNumber(7);
    }
    if (index >= 0)
    {
        select.SetCount(25);
        select.setLoop(1);
        select = index;
        sub = 0;
        sub.SetCount(int(strlen(g_NameChars)));
        sub.setLoop(1);
        strcpy_s(name, 9, g_Score->getScoreSystem()->name);
        namePos = 0;
        if (strcmp(name, "        "))
        {
            sub--;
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
        skipName = 0;
    }
    else
    {
        skipName = 1;
    }
}

PauseInf::PauseInf()
{
    DebugPrint("initialize PauseInf\n");
    g_Pause = this;
}

PauseInf::~PauseInf()
{
    DebugPrint("shutdown PauseInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    for (int i = 0; i < REPLAY_PAGE_SIZE; ++i)
    {
        DeleteTask(replays[i]);
    }
    g_Pause = nullptr;
}

void PauseInf::setState(State n)
{
    previous = state;
    state = n;
    menu = StartPause;
    timer = 0;
    timer2 = 0;
    select.resetDisabled();
}

void PauseInf::PauseCapture()
{
    cursor.setErase();
    cursor = g_Ascii->getScreenGroup()->sprtNewFront("text", 87);
    auto spr = cursor.getSprt();
    auto tile = spr->getTileData();
    RECT dst, src;
    dst.left = int(tile->x);
    dst.top = int(tile->y);
    dst.right = int(tile->x + tile->width - 1);
    dst.bottom = int(tile->y + tile->height - 1);
    auto camera = &g_Mother.camera[1];
    src.left = camera->deviceViewport.X;
    src.top = camera->deviceViewport.Y;
    src.right = camera->deviceViewport.X + camera->deviceViewport.Width;
    src.bottom = camera->deviceViewport.Y + camera->deviceViewport.Height;
    g_Sprt->copySurface(
        g_Ascii->getScreenGroup()->getID(),
        spr->getTextureNo(),
        g_Mother.compositeSurface,
        &dst,
        &src,
        1);
}

int PauseInf::Init()
{
    calc = createCalcFuncStop(15, calcFunc, this);
    draw = createDrawFuncStop(95, drawFunc, this);
    timer = 0;
    timer2 = 0;
    return 0;
}

void PauseInf::Play()
{
    TaskInf::Play();
}

int PauseInf::calcFunc(void *p)
{
    return static_cast<PauseInf *>(p)->Calc();
}

int PauseInf::drawFunc(void *p)
{
    return static_cast<PauseInf *>(p)->Draw();
}

void PauseInf::End()
{
    g_GameData.initTime();
    cursor.sendInterrupt1();
    sprite.sendInterrupt1();
    g_GameSpeed = savedSpeed;
}

void PauseInf::EndPause()
{
    g_GameData.initTime();
    g_Game->state.suspended = 0;
    g_GameSpeed = savedSpeed;
    if (g_Front->isMessage())
    {
        g_Front->getLastMessage()->setDisplay();
    }
    g_Front->setBonusDraw();
    g_Main.waitIndex = savedWaitIndex;
}

int PauseInf::Calc()
{
    switch (state)
    {
    case Closed:
        if (!g_GameData.hasFlag5() && !g_Game->state.bit16 &&
            g_ExtraGalleryMode < 0 &&
            (PAD_PRESS(0, PAD_PAUSE) || g_Mother.flags.deviceReset) &&
            g_Game->isActive() && g_Game->getCount() >= 30)
        {
            OpenRegular();
        }
        if (g_ExtraGalleryMode >= 0 && PAD_PRESS(0, PAD_PAUSE))
        {
            g_Mother.setScreenMode(SCENE_TITLE);
            g_ExtraGalleryMode = -1;
            return FUNC_NEXT;
        }
        break;
    case Paused:
    case GameOver:
    case Cleared:
        CalcMenu();
    }
    timer++;
    timer2++;
    return FUNC_NEXT;
}

PauseInf *startPause()
{
    auto pause = NEW_OBJECT(PauseInf);
    if (pause->Init())
    {
        goto error;
    }
    return pause;
error:
    if (pause)
    {
        DELETE_OBJECT(pause);
    }
    return nullptr;
}

void PauseInf::OpenRegular()
{
    g_GameData.addPlayTime();
    setState(Paused);
    g_Game->state.suspended = 1;
    group = g_Front->getSprtGroup();
    sprite.setErase();
    if (g_Game->isReplay())
        sprite = group->sprtNewFront("front",145);
    else
        sprite = group->sprtNewFront("front",144);
    sprite.sendInterrupt3();
    g_Sound.AllStopSE();
    g_Sound.Play(14,0);
    if (!g_GameData.isSpellPractice())
        g_Sound.PauseBGM();
    while (g_Sound.Process())
        ;
    PauseCapture();
    savedSpeed = g_GameSpeed.Get();
    g_GameSpeed = 1;
    savedWaitIndex = g_Main.waitIndex;
    g_Main.waitIndex = FRAME_WAIT_DEFAULT;
    if (g_Front->isMessage())
        g_Front->getLastMessage()->setLinesHidden();
    g_Front->setBonusHidden();
    g_Front->sprtHidePair();
    flags.cleared = 0;
}

void PauseInf::DrawName(FVector pos)
{
    int length = int(strlen(g_NameChars));
    g_Ascii->Printf(pos,"%s",name);
    pos.x += namePos*9;
    if (namePos == 8)
        pos.x -= 9;
    g_Ascii->setColor(0xffffff00);
    g_Ascii->Printf(pos,"_");
    g_Ascii->setColor(0xffffffff);
    pos.x = 48;
    FVector key(108,320,0);
    for (int i = 0; i < length; ++i) {
        if (sub == i)
            g_Ascii->setColor(0xffffff00);
        else
            g_Ascii->setColor(0xff808080);
        if (i < length-3)
            g_Ascii->PrintfFast(key,g_NameChars[i]);
        else
            g_Ascii->PrintfFast(key,i == length-3 ? '\x81' : i == length-2 ? '\x7f' : '\x80');
        if (i%13 == 12) {
            key.x = 108;
            key.y += 16;
        } else
            key.x += 18;
    }
    g_Ascii->setColor(0xffffffff);
}

void PauseInf::DrawReplayRow(int index, FVector &pos, ReplayDataHeaderInf *header)
{
    std::tm date = {};
    localtime_s(&date,&header->date);
    if (!header->flags.spellPractice)
        g_Ascii->Printf(pos,"No.%.2d %s %.2d/%.2d/%.2d %s %s %s",index+1,header->name,
            date.tm_year%100,date.tm_mon+1,date.tm_mday,g_CharacterNames[header->character],
            g_ReplayDifficulty[header->difficulty],g_ReplayStageNames[header->lastStage]);
    else
        g_Ascii->Printf(pos,"No.%.2d %s %.2d/%.2d/%.2d %s Sp %3d",index+1,header->name,
            date.tm_year%100,date.tm_mon+1,date.tm_mday,g_CharacterNames[header->character],header->card+1);
}

void PauseInf::DrawReplaySave()
{
    FVector pos(48,64,0);
    int index = select.Get();
    if (timer < 10)
        pos.y = (224-(index*15.f+64))*timer.Get()/10+(index*15.f+64);
    else
        pos.y = 224;
    pos.x += 54;
    DrawName(pos);
    pos.x = 48;
    strcpy_s(g_Replay->GetHeader()->name,9,"        ");
    DrawReplayRow(index,pos,g_Replay->GetHeader());
}

void PauseInf::DrawReplayList()
{
    FVector pos(48,64,0);
    for (int i = 0; i < REPLAY_PAGE_SIZE; ++i) {
        if (select == i)
            g_Ascii->setColor(0xffffff00);
        else
            g_Ascii->setColor(0xff808080);
        if (replays[i])
            DrawReplayRow(i,pos,replays[i]->GetHeader());
        else
            g_Ascii->Printf(pos,"No.%.2d -------- --/--/-- ------ -- St-",i+1);
        pos.y += 15;
    }
    g_Ascii->setStyle(0);
    g_Ascii->setColor(0xffffffff);
}

void PauseInf::DrawScores()
{
    FVector pos(48,64,0);
    int index = select.Get();
    pos.y = 64;
    g_Ascii->Printf(pos,"            Score Ranking!!");
    pos.y = index*18.f+96;
    pos.x += 27;
    if (!skipName)
        DrawName(pos);
    else
        index = -1;
    pos.x = 48;
    pos.y = 96;
    std::tm date = {};
    for (int i = 0; i < CharaScoreInf::BestCount; ++i) {
        if (i == index)
            g_Ascii->setColor(0xffffff00);
        else
            g_Ascii->setColor(0xff808080);
        auto entry = &g_Score->getPlayerTable()->best[g_GameData.getDifficulty()][i];
        if (entry->date) {
            localtime_s(&date,&entry->date);
            g_Ascii->Printf(pos,"%2d %s %9llu%d %.2d/%.2d/%.2d %s",
                i+1,entry->name,entry->score,entry->continues,date.tm_year%100,
                date.tm_mon+1,date.tm_mday,g_StageNames[entry->stage]);
        } else
            g_Ascii->Printf(pos,"%2d %s %9llu%d --/--/-- Stage -",i+1,entry->name,entry->score,entry->continues);
        pos.y += 18;
    }
    g_Ascii->setColor(0xffffffff);
}

int PauseInf::Draw()
{
    g_Ascii->setShadow(1);
    if (cursor.isAlive()) {
        if (auto child = cursor.getChild(92,0))
            g_Mother.thirdBlit->setColor(child->getColor() | 0xff000000);
    }
    switch (state) {
    case Paused:
    case Cleared:
        if (flags.mode == PauseFlags::ReplayList)
            DrawReplayList();
        else if (flags.mode == PauseFlags::ReplayName)
            DrawReplaySave();
        break;
    case GameOver:
        if (menu == EnterScoreName)
            DrawScores();
        if (flags.mode == PauseFlags::ReplayList)
            DrawReplayList();
        else if (flags.mode == PauseFlags::ReplayName)
            DrawReplaySave();
        else if (menu != ViewHelp && menu != ViewOptions && !g_GameData.isSpellPractice()) {
            FVector pos(184,448,0);
            g_Ascii->Printf(pos,"Credit %d",g_GameData.getCredits());
        }
        if (g_GameData.getStage() >= 4 && g_GameData.getStage() <= 6 && !g_GameData.isPractice() &&
            menu == SelectAction && !g_Game->isReplay() && g_Score->getStoneCount(getCharaData(0)->GetMainStone()) < 9) {
            FVector pos(64,400,0);
            g_Ascii->reset();
            g_Ascii->setColor(0xffffff80);
            g_Ascii->setShadow(1);
            g_Ascii->JPrintf(pos,"終了時、追加の異変石を取得可能です");
            g_Ascii->reset();
        }
    }
    g_Ascii->setShadow(0);
    return FUNC_NEXT;
}

void PauseInf::OpenGameOver()
{
    g_GameData.addPlayTime();
    if (g_Game->playMode == REPLAY_PLAYBACK) {
        g_Mother.setScreenMode(SCENE_TITLE);
        return;
    }
    setState(GameOver);
    setMenuSub(StartGameOver);
    g_Game->state.suspended = 1;
    g_Sound.AllStopSE();
    g_Sound.Play(14,0);
    if (!g_GameData.isSpellPractice())
        g_Sound.PauseBGM();
    while (g_Sound.Process())
        ;
    PauseCapture();
    group = g_Front->getSprtGroup();
    if (!g_GameData.isSpellPractice()) {
        strcpy_s(savedSoundName,256,g_Sound.getLastName());
        savedSoundTime = g_Sound.getSoundTime();
        g_Mother.MusicLoad(0,"th128_08");
        g_Mother.MusicPlay(0,0);
    }
    clearResult = 0;
    savedSpeed = g_GameSpeed.Get();
    g_GameSpeed = 1;
    savedWaitIndex = g_Main.waitIndex;
    g_Main.waitIndex = FRAME_WAIT_MENU;
    flags.cleared = 0;
}

void PauseInf::OpenReplayEnd()
{
    if (g_Replay->isStopped())
        return;
    setState(Paused);
    setMenuSub(StartReplayEnd);
    g_Game->state.suspended = 1;
    PauseCapture();
    group = g_Front->getSprtGroup();
    sprite.setErase();
    sprite = group->sprtNewFront("front",146);
    sprite.sendInterrupt3();
    g_Sound.AllStopSE();
    g_Sound.PauseBGM();
    savedSpeed = g_GameSpeed.Get();
    g_GameSpeed = 1;
    savedWaitIndex = g_Main.waitIndex;
    g_Main.waitIndex = FRAME_WAIT_DEFAULT;
    if (g_Front->isMessage())
        g_Front->getLastMessage()->setLinesHidden();
    g_Front->setBonusHidden();
    g_Front->sprtHidePair();
    flags.cleared = 0;
    g_Replay->setPlaybackEnd();
}

void PauseInf::OpenClear()
{
    g_GameData.addPlayTime();
    if (g_Game->playMode == REPLAY_PLAYBACK) {
        g_Mother.setScreenMode(SCENE_TITLE);
        return;
    }
    g_Game->state.suspended = 1;
    setState(Cleared);
    setMenuSub(StartClear);
    if (g_GameData.isSpellPractice())
        setMenuSub(StartSpellClear);
    if (!g_GameData.isPractice() && !g_GameData.isSpellPractice()) {
        cursor = g_Ascii->getScreenGroup()->sprtNewFront("text",87);
        g_Sprt->copyRequest(cursor, int(FIELD_OFFSET_X * g_Main.scale),
                            int(FIELD_TOP * g_Main.scale),
                            int(FIELD_WIDTH * g_Main.scale),
                            int(FIELD_HEIGHT * g_Main.scale));
    }
    group = g_Front->getSprtGroup();
    clearResult = 1;
    savedSpeed = g_GameSpeed.Get();
    g_GameSpeed = 1;
    savedWaitIndex = g_Main.waitIndex;
    g_Main.waitIndex = FRAME_WAIT_MENU;
    if (g_Front->isMessage())
        g_Front->getLastMessage()->setLinesHidden();
    g_Front->setBonusHidden();
    flags.cleared = 1;
}

void PauseInf::CalcMenu()
{
    enum PauseItem {
        PAUSE_RESUME, PAUSE_TITLE, PAUSE_REPLAY, PAUSE_HELP, PAUSE_OPTIONS, PAUSE_RETRY
    };
    switch (menu) {
    case StartPause:
        if (timer >= 10) {
            setMenuSub(SelectAction);
            select.SetCount(6);
            if (g_Game->isReplay()) {
                select.addDisabled(PAUSE_REPLAY);
                select.addDisabled(PAUSE_HELP);
            }
            if (g_GameData.getContinues() > 0) {
                select.addDisabled(PAUSE_REPLAY);
                sprite.sendInterrupt(short(select.Get()+7));
                sprite.getChildID(121).sendInterrupt5();
                sprite.getChildID(127).sendInterrupt5();
                sprite.getChildID(138).sendInterrupt5();
            }
            select.setLoop(1);
            select = PAUSE_RESUME;
            sprite.sendInterrupt(short(select.Get()+7));
            replayEnded = 0;
        }
        break;
    case StartReplayEnd:
        if (timer >= 10) {
            setMenuSub(SelectAction);
            select.SetCount(6);
            select.addDisabled(PAUSE_HELP);
            select.addDisabled(PAUSE_REPLAY);
            select.addDisabled(PAUSE_RESUME);
            select.addDisabled(PAUSE_OPTIONS);
            select.setLoop(1);
            select = PAUSE_TITLE;
            sprite.sendInterrupt(short(select.Get()+7));
            replayEnded = 1;
        }
        break;
    case StartGameOver:
    case StartClear:
    case Result4:
    case StartSpellClear:
        if (timer >= 10) {
            g_Front->OnStageEnd();
            RankCheck();
            if (!skipName) {
                setMenuSub(EnterScoreName);
                sprite.setHidden();
            } else {
showMenu:
                setMenuSub(SelectAction);
                select.SetCount(6);
                select.setLoop(1);
                if (!flags.cleared && !g_GameData.isPractice()) {
                    sprite = group->sprtNewFront("front",147);
                    if (g_GameData.getContinues() > 0)
                        select.addDisabled(PAUSE_REPLAY);
                    if (g_GameData.getCredits() <= 0) {
                        select.addDisabled(PAUSE_RESUME);
                        select = PAUSE_TITLE;
                    } else
                        select = PAUSE_RESUME;
                } else {
                    sprite = group->sprtNewFront("front",148);
                    select.addDisabled(PAUSE_RESUME);
                    select.addDisabled(PAUSE_HELP);
                    select = PAUSE_RESUME;
                    if (!flags.cleared)
                        select = PAUSE_RETRY;
                }
                sprite.sendInterruptNow3();
                sprite.sendInterrupt(short(select.Get()+7));
            }
        }
        break;
    case SelectAction:
        if (timer <= 1 && state == GameOver && g_GameData.getCredits() <= 0)
            select.addDisabled(PAUSE_RESUME);
        select.setPrevious();
        if (PAD_REPEAT(0,PAD_UP))
            select--;
        if (PAD_REPEAT(0,PAD_DOWN))
            select++;
        if (select.Passed()) {
            sprite.sendInterrupt(short(select.Get()+7));
            g_Sound.Play(10,0);
        }
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            g_Sound.Play(7,0);
            switch (select.Get()) {
            case PAUSE_RESUME:
                cursor.sendInterrupt1();
                sprite.sendInterrupt1();
                setMenuSub(FinishMenu);
                break;
            case PAUSE_TITLE:
                sprite.getChildID(120).sendInterrupt6();
                sprite.getChildID(126).sendInterrupt6();
                sprite.getChildID(132).sendInterrupt6();
                sprite.getChildID(135).sendInterrupt6();
                sprite.getChildID(137).sendInterrupt6();
                if (!g_Game->isReplay() && state == Paused)
                    setMenuSub(ConfirmLeave);
                else
                    setMenuSub(FinishMenu);
                break;
            case PAUSE_REPLAY:
                sprite.getChildID(121).sendInterrupt6();
                sprite.getChildID(127).sendInterrupt6();
                sprite.getChildID(138).sendInterrupt6();
                if (state == Paused)
                    setMenuSub(ConfirmSave);
                else
                    setMenuSub(LoadSlots);
                break;
            case PAUSE_HELP:
                sprite.getChildID(122).sendInterrupt6();
                sprite.getChildID(128).sendInterrupt6();
                setMenuSub(ViewHelp);
                break;
            case PAUSE_OPTIONS:
                sprite.getChildID(123).sendInterrupt6();
                sprite.getChildID(129).sendInterrupt6();
                setMenuSub(ViewOptions);
                break;
            case PAUSE_RETRY:
                goto retry;
            }
            timer = 0;
        }
        if (!replayEnded) {
            if (PAD_PRESS(0,PAD_RETRY) && !select.isDisabled(PAUSE_RETRY)) {
retry:
                g_Sound.Play(7,0);
                sprite.getChildID(124).sendInterrupt6();
                select = PAUSE_RETRY;
                if (!g_Game->isReplay() && state == Paused)
                    setMenuSub(ConfirmLeave);
                else {
                    cursor.setErase();
                    setMenuSub(FinishMenu);
                }
                break;
            }
            if (PAD_PRESS(0,PAD_PAUSE)) {
resume:
                cursor.sendInterrupt1();
                sprite.sendInterrupt1();
                select = PAUSE_RESUME;
                setMenuSub(FinishMenu);
                break;
            }
        }
        if (PAD_PRESS(0,0x10000)) {
            g_Sound.Play(7,0);
            sprite.getChildID(120).sendInterrupt6();
            select = PAUSE_TITLE;
            setMenuSub(FinishMenu);
        }
        break;
    case ConfirmLeave:
    case ConfirmSave:
        if (timer < 20)
            break;
        else if (timer == 20) {
            select.push();
            select.SetCount(2);
            select.setLoop(1);
            select = 1;
            sprite.sendInterrupt(14);
        }
        if (timer < 30)
            break;
        else if (timer == 30)
            sprite.sendInterrupt(short(select.Get()+15));
        select.setPrevious();
        if (PAD_REPEAT(0,PAD_UP))
            select--;
        if (PAD_REPEAT(0,PAD_DOWN))
            select++;
        if (select.Passed()) {
            sprite.sendInterrupt(short(select.Get()+15));
            g_Sound.Play(10,0);
        }
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            switch (select.Get()) {
            case 0:
                sprite.getChildID(142).sendInterrupt6();
                if (menu == ConfirmSave)
                    setMenuSub(LoadSlots);
                else
                    setMenuSub(FinishConfirm);
                g_Sound.Play(7,0);
                break;
            case 1:
                sprite.getChildID(143).sendInterrupt6();
                setMenuSub(FinishConfirm);
                g_Sound.Play(9,0);
            }
        }
        if (PAD_PRESS(0,PAD_CANCEL)) {
            g_Sound.Play(9,0);
            switch (select.Get()) {
            case 0:
                select = 1;
                sprite.sendInterrupt(short(select.Get()+15));
                break;
            case 1:
                sprite.getChildID(143).sendInterrupt6();
                setMenuSub(FinishConfirm);
            }
        }
        if (PAD_PRESS(0,PAD_PAUSE) && state == Paused)
            goto resume;
        break;
    case FinishConfirm:
        if (timer >= 20) {
            switch (select.Get()) {
            case 0:
                sprite.sendInterrupt1();
                select.pop();
                setMenuSub(FinishMenu);
                break;
            case 1:
                select.pop();
                if (g_GameData.getContinues() > 0)
                    select.addDisabled(PAUSE_REPLAY);
                sprite.sendInterrupt(short(select.Get()+7));
                setMenuSub(SelectAction);
            }
        }
        break;
    case LoadSlots:
        if (timer >= 20) {
            flags.mode = PauseFlags::ReplayList;
            setMenuSub(SelectSlot);
            sprite.setHidden();
            select.push();
            select.SetCount(REPLAY_PAGE_SIZE);
            select.setLoop(1);
            select = 0;
            for (int i = 1; i <= REPLAY_PAGE_SIZE; ++i) {
                char file[64];
                sprintf_s(file,64,"th20_%.2d.rpy",i);
                replays[i-1] = startReadReplay(file);
            }
        }
        break;
    case EnterReplayName:
    case EnterScoreName:
        if (timer < 10)
            break;
        sub.setPrevious();
        if (PAD_REPEAT(0,PAD_UP))
            sub -= 13;
        if (PAD_REPEAT(0,PAD_DOWN))
            sub += 13;
        if (PAD_REPEAT(0,PAD_LEFT)) {
            if (sub.Get()%13)
                sub--;
            else
                sub += 12;
        }
        if (PAD_REPEAT(0,PAD_RIGHT)) {
            if (sub.Get()%13 != 12)
                sub++;
            else
                sub -= 12;
        }
        if (sub.Passed())
            g_Sound.Play(10,0);
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            int length = int(strlen(g_NameChars));
            if (sub < length-3) {
                if (namePos < 8) {
                    name[namePos] = g_NameChars[sub.Get()];
                    ++namePos;
                    if (namePos >= 8)
                        sub = length-1;
                } else
                    name[namePos-1] = g_NameChars[sub.Get()];
            } else if (sub == length-3) {
                if (namePos < 8) {
                    name[namePos] = ' ';
                    ++namePos;
                    if (namePos >= 8)
                        sub = length-1;
                } else
                    name[namePos-1] = ' ';
            } else if (sub == length-2) {
                if (!namePos)
                    break;
                --namePos;
                name[namePos] = ' ';
                g_Sound.Play(9,0);
                break;
            } else if (sub == length-1) {
                if (menu == EnterReplayName) {
                    flags.mode = PauseFlags::ReplayList;
                    g_Sound.Play(17,0);
                    char file[64];
                    sprintf_s(file,64,"th20_%.2d.rpy",select.Get()+1);
                    DeleteTask(replays[select.Get()]);
                    g_Replay->Save(file,name,0,1);
                    replays[select.Get()] = startReadReplay(file);
                    setMenuSub(SelectSlot);
                    strcpy_s(g_Score->getScoreSystem()->name,10,name);
                } else {
                    g_Sound.Play(7,0);
                    strcpy_s(g_Score->getPlayerTable()->best[g_GameData.getDifficulty()][select.Get()].name,10,name);
                    strcpy_s(g_Score->getScoreSystem()->name,10,name);
                    goto showMenu;
                }
            }
            g_Sound.Play(7,0);
            break;
        }
        if (PAD_PRESS(0,PAD_CANCEL)) {
            g_Sound.Play(9,0);
            if (!namePos) {
                if (menu == EnterReplayName) {
                    flags.mode = PauseFlags::ReplayList;
                    setMenuSub(SelectSlot);
                }
            } else {
                --namePos;
                name[namePos] = ' ';
            }
        }
        break;
    case SelectSlot:
        if (timer < 10)
            break;
        select.setPrevious();
        if (PAD_REPEAT(0,PAD_UP))
            select--;
        if (PAD_REPEAT(0,PAD_DOWN))
            select++;
        if (select.Passed())
            g_Sound.Play(10,0);
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            flags.mode = PauseFlags::ReplayName;
            setMenuSub(EnterReplayName);
            sub = 0;
            sub.SetCount(int(strlen(g_NameChars)));
            sub.setLoop(1);
            if (!clearResult || g_GameData.isPractice())
                g_Replay->CalcSummary(0);
            else
                g_Replay->CalcSummary(1);
            strcpy_s(name,9,g_Score->getScoreSystem()->name);
            namePos = 0;
            if (strcmp(name,"        "))
                sub--;
            int i;
            for (i = 8; i > 0; --i)
                if (name[i-1] != ' ')
                    break;
            namePos = i;
            g_Sound.Play(7,0);
            break;
        }
        if (PAD_PRESS(0,PAD_CANCEL)) {
            flags.mode = PauseFlags::Normal;
            select.pop();
            select.SetCount(6);
            select.setLoop(1);
            sprite.sendInterrupt(short(select.Get()+7));
            for (int i = 0; i < REPLAY_PAGE_SIZE; ++i) {
                DeleteTask(replays[i]);
                replays[i] = nullptr;
            }
            if (state == Paused) {
                setMenuSub(FinishMenu);
                select = PAUSE_TITLE;
            } else {
                setMenuSub(SelectAction);
                sprite.setDraw();
                if (g_GameData.isPractice()) {
                    select.addDisabled(PAUSE_RESUME);
                    select.addDisabled(PAUSE_HELP);
                }
            }
            g_Sound.Play(9,0);
        }
        break;
    case ViewHelp:
        if (timer == 20) {
            sprite.setHidden();
            startHelp();
            g_Help->setXOffset(32);
        }
        if (g_Help && g_Help->isFinished()) {
            DeleteTask(g_Help);
            setMenuSub(SelectAction);
            sprite.setDraw();
        }
        break;
    case ViewOptions:
        if (timer == 20) {
            sprite.setHidden();
            {
                FVector position(52,76,0);
                startOption(position);
                g_Option->SetInGame(1);
            }
        }
        if (timer > 20 && !g_Option) {
            setMenuSub(SelectAction);
            sprite.setDraw();
        }
        break;
    case FinishMenu:
        if (timer >= 12) {
            if (state == Paused)
                EndPause();
            else if (state == GameOver)
                End();
            else if (state == Cleared)
                End();
            switch (select.Get()) {
            case PAUSE_RESUME:
                if (state == Paused) {
                    g_Sound.AllResumeSE();
                    g_Sound.ResumeBGM();
                } else if (state == GameOver) {
                    if (clearResult)
                        g_Mother.setScene(SCENE_RESTART);
                    else if (g_GameData.getStage() == 7)
                        g_Mother.setScene(SCENE_CONTINUE);
                    else {
                        {
                            getCharaData(0)->setLife(2);
                            getCharaData(0)->setLifePieces(0);
                            getCharaData(0)->setBombCount(3);
                            getCharaData(0)->setBombPieces(0);
                            getCharaData(0)->setPower(0);
                            getCharaData(0)->addPower(getCharaData(0)->getPowerBase()*4);
                            getPlayer(0)->OptionCalc(-1);
                            getFront()->setLives(getCharaData(0)->getLife(),getCharaData(0)->getLifePieces(),getCharaData(0)->getLifeLimit());
                            getFront()->setBombs(getCharaData(0)->getBombCount(),getCharaData(0)->getBombPieces(),getCharaData(0)->getBombLimit());
                            g_GameData.UseContinue();
                            g_GameData.setCredits(g_GameData.getCredits()-1);
                            g_GameData.setScore(0);
                        }
                        g_Game->state.suspended = 0;
                        {
                            g_Sound.AllResumeSE();
                            g_Sound.addCommand(2,-1,savedSoundName);
                            while (g_Sound.Process())
                                ;
                            g_Sound.seek(savedSoundTime);
                        }
                        g_GameSpeed = savedSpeed;
                        if (g_Front->isMessage())
                            g_Front->getLastMessage()->setDisplay();
                        g_Front->setBonusDraw();
                        g_Main.waitIndex = savedWaitIndex;
                    }
                }
                break;
            case PAUSE_TITLE:
                g_Mother.getScreenGroup()->sprtNew("text",3);
                cursor.setErase();
                sprite.setErase();
                g_Mother.setScreenMode(SCENE_TITLE);
                if (g_GameData.getStage() >= 4 && g_GameData.getStage() <= 6 && state == GameOver &&
                    !g_GameData.isPractice() && !g_Game->isReplay() &&
                    g_Score->getStoneCount(getCharaData(0)->GetMainStone()) < 9) {
                    g_Score->setItemNotice(getCharaData(0)->GetMainStone() + NOTICE_STONE);
                    g_Score->addStone(getCharaData(0)->GetMainStone());
                }
                break;
            case PAUSE_RETRY:
                g_Mother.getScreenGroup()->sprtNew("text",3);
                cursor.setErase();
                sprite.setErase();
                if (g_Game->isReplay())
                    g_Mother.setScene(SCENE_RESTART_REPLAY);
                else if (g_GameData.isPractice())
                    g_Mother.setScene(SCENE_RESTART);
                else if (g_GameData.getDifficulty() == 4)
                    g_Mother.setScene(SCENE_RESTART);
                else
                    g_Mother.setScene(SCENE_RETRY);
            }
            setState(Closed);
        }
    }
}
