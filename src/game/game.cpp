#include "core/stdafx.h"
#include "game.h"
#include "../core/memory.h"
#include "../core/screen.h"
#include "../core/sound.h"
#include "front.h"
#include "enemy.h"
#include "mother.h"
#include "score.h"
#include "replay.h"
#include "pause.h"
#include "ascii.h"
#include "background.h"
#include "hit.h"
#include "laser.h"
#include "item.h"
#include "card.h"
#include "bomb.h"
#include "smallscore.h"
#include "stoneenemy.h"
#include "weaponstone.h"
#include "stonemenu.h"
#include "scenes.h"
#include "fps.h"
#include "gallery.h"
#include "../core/pad.h"

char g_ReplayPath[256];
static char gamePath[MAX_PATH];
extern int continueLimit[];
extern int minRank[];
extern int maxRank[];

static int isContinuing()
{
    return !isGameStart() ? 1 : 0;
}

const char *getDataPath(const char *filename)
{
    strcpy_s(gamePath, MAX_PATH, "");
    strcat_s(gamePath, MAX_PATH, filename);
    return gamePath;
}

void PlayDataInf::NewGame()
{
    value210 = 0;
    totalMisses = 0;
    for (int i = 0; i < PLAYER_SLOT_COUNT; i++)
        players[i].NewGame(i);
}

void PlayerDataInf::NewGame(int player)
{
    setSlotIndex(player);
    setPower(0);
    setPowerMax(400);
    setPowerBase(100);
    setBombDefault(2);
    setBombCount(getBombDefault());
    setBombPieces(0);
    setLifePieces(0);
    setExtendCount(0);
    setGrazes(0);
    setStrikeGauge(0);
    setStrikeGaugeLimit(100);
    setStrikeGaugeLevel(1);
    setInputFocusBonus(0);
    setWideShotBonus(0);
    setStrikeGaugeBonus(0);
    setPowerRepeat(0);
    setTimeBonus(0);
    setExtraGrazeAttack(0);
    setTally(0);
    setPoint(0);
    setPointLimit(10000);
    setTallyUnit(5000);
    setStoneBonus(0);
    setStonePower(0);
    setStonePowerRed(0);
    setStonePowerBlue(0);
    setStonePowerYellow(0);
    setStonePowerGreen(0);
    setStonePowerPool(0);
    setStoneRankRed(0);
    setStoneRankBlue(0);
    setStoneRankYellow(0);
    setStoneRankGreen(0);
    setStoneCountRed(0);
    setStoneCountBlue(0);
    setStoneCountYellow(0);
    setStoneCountGreen(0);
    setStoneCountSum(0);
}

void PlayerSlotInf::deletePlayer()
{
    if (player)
    {
        DELETE_OBJECT(player);
    }
}

void PlayerSlotInf::deleteEnemy()
{
    if (enemy)
    {
        DELETE_OBJECT(enemy);
    }
}

void PlayerSlotInf::deleteBullet()
{
    if (bullet)
    {
        DELETE_OBJECT(bullet);
    }
}

void PlayerSlotInf::deleteLaser()
{
    if (laser)
    {
        DELETE_OBJECT(laser);
    }
}

void PlayerSlotInf::deleteItem()
{
    if (item)
    {
        DELETE_OBJECT(item);
    }
}

void PlayerSlotInf::deleteBomb()
{
    if (bomb)
    {
        DELETE_OBJECT(bomb);
    }
}

void PlayerSlotInf::deleteCard()
{
    if (card)
    {
        DELETE_OBJECT(card);
    }
}

void PlayerSlotInf::deleteSmallScore()
{
    if (smallScore)
    {
        DELETE_OBJECT(smallScore);
    }
}

void PlayerSlotInf::deleteHit()
{
    if (hit)
    {
        DELETE_OBJECT(hit);
    }
}

void PlayerSlotInf::deleteEffect()
{
    if (effect)
    {
        DELETE_OBJECT(effect);
    }
}

void PlayerSlotInf::deleteWeaponStone()
{
    if (weaponStone)
    {
        DELETE_OBJECT(weaponStone);
    }
}

void GameDataInf::initTime()
{
    if (!g_Game->isReplay())
        timeStart = g_Main.getTime();
}

void GameDataInf::addPlayTime()
{
    if (!g_Game->isReplay() && g_Mother.getMode() != SCENE_NONE && g_Mother.getMode() != SCENE_EXIT)
    {
        double elapsed = g_Main.getTime() - timeStart;
        if (elapsed >= 0)
        {
            g_Score->getScoreSystem()->addSessionTime(std::uint64_t(elapsed * 100));
            g_Score->getPlayerTable()->addRecordTime(std::uint64_t(elapsed * 100));
        }
        timeStart = g_Main.getTime();
    }
}

int GameDataInf::getEnding()
{
    if (!g_GameData.getContinues())
        ending = getCharaData(0)->getCharacter() * MAIN_STONE_COUNT + getCharaData(0)->GetMainStone();
    else
        ending = getCharaData(0)->getCharacter() + ENDING_CONTINUE;
    return ending;
}

GameInf::GameInf() noexcept
{
    DebugPrint("initialize GameTaskInf\n");
}

void GameInf::StageThread(void *)
{
    g_Game->LoadStage();
}

int GameInf::LoadStage()
{
    g_FPS->start(0);
    state30 = 0;
    resetClear();
    ++state30;
    state.loading = 1;
    const char *background;
    while (g_Sprt->request[0].group >= 0)
    {
        if (g_Mother.flags.closing)
        {
            goto error;
        }
        Sleep(1);
    }
    if (isContinuing())
    {
        Sleep(60);
    }
    g_Mother.mainBlit->sendInterrupt(2);
    g_Mother.mainBlit->anim();
    g_GameSpeed = 1;
    g_Game->state.ending = 0;
    g_Game->state.clear = 0;
    setBit23(0);
    getGamePlayData()->setCounterTotal(0);
    getGamePlayData()->setCounterStage(0);
    getCharaData(0)->SetMainType(g_Score->getSelectedStone(0, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetNormalType(g_Score->getSelectedStone(1, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetFocusedType(g_Score->getSelectedStone(2, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetAttackType(g_Score->getSelectedStone(3, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetMainStone(g_Score->getSelectedStone(0, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetNormalStone(g_Score->getSelectedStone(1, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetFocusedStone(g_Score->getSelectedStone(2, getCharaData(0)->getCharacter()));
    getCharaData(0)->SetAttackStone(g_Score->getSelectedStone(3, getCharaData(0)->getCharacter()));
    getWeaponStone(0)->createWeapons(getCharaData(0)->getCharacter());
    g_GameData.GetSlot(0)->SetData(getGamePlayData()->getPlayer(0));
    if (isGameStart())
    {
        g_GameData.credits = continueLimit[g_GameData.getDifficulty()];
        g_GameData.setStartStage(g_Stage->stage);
        getGamePlayData()->NewGame();
        if (g_GameData.getStage() == 7 && g_GameData.getDifficulty() < 4)
        {
            g_GameData.setRank(4);
        }
        if (g_GameData.isSpellPractice())
        {
            g_GameData.setHiScore(
                g_Score
                    ->getCharaTable(g_GameData.getCharacter(),
                                    g_Score->getSelectedStone(0, g_GameData.getCharacter()))
                    ->cards[g_GameData.getStageCard()]
                    .score);
            g_GameData.setHiDigit(0);
        }
        else if (g_GameData.isPractice())
        {
            g_GameData.setHiScore(
                g_Score
                    ->getCharaTable(g_GameData.getCharacter(),
                                    g_Score->getSelectedStone(0, g_GameData.getCharacter()))
                    ->stageScore[g_GameData.getDifficulty()][g_GameData.getStage() - 1]
                    .score);
            g_GameData.setHiDigit(0);
        }
        else
        {
            g_GameData.setHiScore(
                g_Score
                    ->getCharaTable(g_GameData.getCharacter(),
                                    g_Score->getSelectedStone(0, g_GameData.getCharacter()))
                    ->best[g_GameData.getDifficulty()][0]
                    .score);
            g_GameData.setHiDigit(
                g_Score->getPlayerTable()->best[g_GameData.getDifficulty()][0].continues);
        }
        if (!g_GameData.hasFlag4())
        {
            g_GameData.setContinues(0);
        }
        {
            getCharaData(0)->setGrazes(0);
            g_GameData.setScore(0);
            g_GameData.play.NewGame();
            getCharaData(0)->setStrikeGauge(0);
        }
        g_GameData.play.setInitialMinRank(minRank[g_GameData.getDifficulty()] * 100);
        g_GameData.play.setInitialMaxRank(maxRank[g_GameData.getDifficulty()] * 100);
        g_GameData.play.setPointFactor(g_GameData.play.getMinRank() / 100.f);
        if (g_GameData.isSpellPractice())
        {
            getCharaData(0)->setLifeLimit(7);
            getCharaData(0)->setBombLimit(7);
            getCharaData(0)->setLife(0);
            getCharaData(0)->setBombCount(0);
        }
        else if (!g_GameData.isPractice())
        {
            getCharaData(0)->setLifeLimit(7);
            getCharaData(0)->setBombLimit(7);
            getCharaData(0)->setLife(2);
            getCharaData(0)->setBombCount(2);
        }
        else if (!g_GameData.practiceLives)
        {
            getCharaData(0)->setLifeLimit(7);
            getCharaData(0)->setBombLimit(7);
            getCharaData(0)->setLife(7);
        }
        else
        {
            getCharaData(0)->setLife(g_GameData.practiceLives - 1);
            getCharaData(0)->setLifeLimit(7);
        }
        if (!startPlayer(0))
        {
            goto error;
        }
        if (g_GameData.isSpellPractice())
        {
            getCharaData(0)->setPower(getCharaData(0)->getPowerBase() * 4);
        }
        else if (g_GameData.getStage() <= 1)
        {
            getCharaData(0)->setPower(getCharaData(0)->getPowerBase());
        }
        else if (g_GameData.getStage() == 7)
        {
            getCharaData(0)->setPower(getCharaData(0)->getPowerBase());
        }
        else
        {
            getCharaData(0)->setPower(getCharaData(0)->getPowerBase() * 4);
        }
        g_GameData.resetHiScoreFlag();
        if (!isReplay() && g_ExtraGalleryMode < 0 && g_Score->getPlayerTable()->playCount < 9999999)
        {
            g_Score->getPlayerTable()->playCount++;
        }
    }
    else
    {
        if (g_GameData.getSumScore() > g_GameData.getHiScore())
        {
            g_GameData.setHiScore(g_GameData.getSumScore());
        }
    }
    calc = createCalcFuncStop(19, calcFunc, this);
    draw = createDrawFuncStop(2, drawFunc, this);
    config = g_Mother.config;
    g_GameData.setStage(g_Stage->stage);
    background = g_Stage->background;
    if (g_Stage->stage == 4)
    {
        switch (getCharaData(0)->GetMainStone())
        {
        case 0:
        case 1:
            background = "st04b.std";
            break;
        case 2:
        case 3:
            background = "st04d.std";
            break;
        case 4:
        case 5:
            background = "st04c.std";
            break;
        case 6:
        case 7:
            background = "st04a.std";
            break;
        }
    }
    if (!g_GameData.isFlag2())
    {
        if (!startReplay(playMode, g_ReplayPath))
        {
            goto error;
        }
        if (!startBackGround(background, 0))
        {
            goto error;
        }
        if (!FrontInf::start())
        {
            goto error;
        }
        if (!startBullet(0))
        {
            goto error;
        }
        if (!startItem(0))
        {
            goto error;
        }
        if (!startLaser(0))
        {
            goto error;
        }
        if (!startPause())
        {
            goto error;
        }
        if (!startSmallScore(0))
        {
            goto error;
        }
        startStoneEnemy();
    }
    else
    {
        g_Replay->setStage();
        g_Front->LoadStage();
        if (!startBackGround(background, 0))
        {
            goto error;
        }
    }
    if (!g_GameData.isState0() && !g_GameData.hasFlag4())
    {
        if (!startEnemy(0, g_Stage->script))
        {
            goto error;
        }
    }
    else
    {
        getEnemy(0)->Init2(g_Stage->script);
    }
    if (!startBomb(0))
    {
        goto error;
    }
    if (!startCard(0))
    {
        goto error;
    }
    g_Score->Save();
    if (!g_GameData.flags.demoEnabled)
    {
        if (!g_GameData.isSpellPractice())
        {
            g_Mother.MusicStop();
        }
        g_Mother.MusicLoad(0, g_Stage->music[0]);
        g_Mother.MusicLoad(1, g_Stage->music[1]);
    }
    g_FPS->setInitialFPS(0);
    g_FPS->setRealFPS(0);
    time = 0;
    while (g_Sound.commands[0].code)
    {
        Sleep(16);
    }
    getEffect(0)->wait();
    getPlayer(0)->OptionCalc(-1);
    stateF4 = 60;
    g_Mother.CloseTransitionNow();
    state.loading = 0;
    g_GameData.setReset(0);
    g_GameData.setInternal2(0);
    g_GameData.setCarry(0);
    g_Mother.subThread.Finish();
    g_CancelScreen = 0;
    g_DrawFirst = nullptr;
    g_DrawSecond = nullptr;
    g_Mother.mainBlit->sendInterrupt2();
    g_Mother.secondBlit->sendInterrupt2();
    g_Mother.thirdBlit->sendInterrupt2();
    g_Mother.gameBlit->sendInterrupt2();
    if (!g_Game->isReplay() && !g_GameData.isPractice())
    {
        g_Score->getPlayerTable()
            ->stageScore[g_GameData.getDifficulty()][g_GameData.getStage() - 1]
            .reached = 1;
    }
    g_GameData.initTime();
    Play();
    return 0;
error:
    state.loadFailed = 1;
    g_Mother.CloseTransition();
    g_Mother.subThread.Finish();
    Play();
    return -1;
}

GameInf::~GameInf()
{
    DebugPrint("shutdown GameTaskInf\n");
    resetClear();
    if (g_Score)
        g_Score->Save();
    g_GameSpeed = 1;
    g_DrawFirst = nullptr;
    g_DrawSecond = nullptr;
    if (g_Mother.getMode() == SCENE_RESTART || g_Mother.getMode() == SCENE_RESTART_REPLAY) {
        g_Ascii->ShowLoading(480,392);
        if (g_Mother.getMode() == SCENE_RESTART22)
            g_GameData.setInternal1(1);
        g_GameData.setReset(1);
    } else if (g_Mother.getMode() == SCENE_TITLE) {
        g_Ascii->ShowLoading(480,392);
        DebugPrint(" Goto Title\n");
    } else if (g_Mother.getMode() == SCENE_RANKING) {
        g_Ascii->ShowLoading(480,392);
        DebugPrint(" Goto Title\n");
    } else if (g_Mother.getMode() == SCENE_CONTINUE) {
        g_Ascii->ShowLoading(480,392);
        DebugPrint(" Continue\n");
        if (getGamePlayData()->getStartStage() != getGamePlayData()->getStage()) {
            g_GameData.UseContinue();
            g_GameData.setCarry(1);
        }
        g_GameData.setReset(1);
    } else if (g_Mother.getMode() == SCENE_ENDING) {
    }
    if (!g_GameData.isFlag2()) {
        if (g_Mother.getMode() != SCENE_ENDING && g_Mother.getMode() != SCENE_RANKING)
            DeleteTask(g_Replay);
        DeleteTask(g_BackGround);
        DeleteTask(g_BackGround2);
        DeleteTask(g_Pause);
        DeleteTask(g_Front);
        endPlayer(0);
        endBullet(0);
        endItem(0);
        endLaser(0);
        endSmallScore(0);
        endStoneEnemy();
    } else {
        g_Front->UnloadStage();
        DeleteTask(g_BackGround2);
        g_BackGround2 = g_BackGround;
        getPause()->Stop();
        getBullet(0)->Stop();
        g_Replay->Stop();
        getItem(0)->Reset();
    }
    if (!g_GameData.isState0() && !g_GameData.hasFlag4())
        endEnemy(0);
    else
        getEnemy(0)->Shutdown();
    getEffect(0)->AllDelete();
    endBomb(0);
    endCard(0);
    getWeaponStone(0)->End();
    getWeaponStone(0)->Stop();
    getUpgradeMenu()->Stop();
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Game = nullptr;
    if ((!g_GameData.isSpellPractice() || !g_GameData.isState0()) &&
        !g_GameData.isFlag2() && !g_GameData.flags.demoEnabled) {
        g_Mother.MusicStop();
        g_Sound.resetName();
    }
    g_Sound.AllStopSE();
    if (g_GameData.isState0())
        g_Mother.clearColor = 0;
    else
        g_Mother.clearColor = 0xff000000;
    DeleteTask(g_StageClear);
}

GameInf *GameInf::start(ReplayMode mode)
{
    auto game = NEW_OBJECT(GameInf);
    g_Main.waitIndex = FRAME_WAIT_DEFAULT;
    g_Mother.GetDevice()->EvictManagedResources();
    g_Game = game;
    game->playMode = mode;
    game->state.loading = 1;
    getWeaponStone(0)->Stop();
    getUpgradeMenu()->Stop();
    g_Mother.StartSubThread(StageThread,nullptr);
    return game;
}

void GameInf::end(void *game)
{
    auto p = static_cast<GameInf *>(game);
    g_Main.waitIndex = FRAME_WAIT_DEFAULT;
    if (p) {
        DELETE_OBJECT(p);
    }
}

int GameInf::isStageEmpty()
{
    return getEnemy(0) && getEnemy(0)->getEnemyCount() ? 0 : 1;
}

int GameInf::InitStage()
{
    state.started = 1;
    if (state.loadFailed) {
        g_Mother.SyncCloseSubThread();
        g_Mother.setScreenMode(SCENE_EXIT);
        return 1;
    }
    g_BackGround->Play();
    if (g_BackGround2) {
        g_BackGround2->startFadeOut();
        g_BackGround->startFadeIn();
        state.changing = 1;
        g_Front->requestFade();
    } else {
        state.changing = 0;
        getBullet(0)->ResetPool();
        getPlayer(0)->Reset();
        getItem(0)->Reset();
        getEnemy(0)->Shutdown();
        getLaser(0)->Reset();
        getGamePlayData()->setCounterTotal(0);
        getGamePlayData()->setCounterStage(0);
        if (g_Replay)
            g_Replay->Play();
        EnemySpawnInf info;
        {
            const char *name = "main";
            getEnemy(0)->Spawn(name,info);
        }
        getFront()->Play();
        getPause()->Play();
        for (int i = 0; i < 1; ++i) {
            getHit(0)->Play();
            getPlayer(0)->Play();
            getBullet(0)->Play();
            getEnemy(0)->Play();
            getItem(0)->Play();
            getLaser(0)->Play();
            getBombInf(0)->Play();
            getSmallScore(0)->Play();
            getCard(0)->Play();
            getEffect(0)->Play();
        }
        if (!g_GameData.isSpellPractice() && !g_GameData.flags.demoEnabled)
            g_Mother.MusicPlay(0,g_Stage->musicIndex[0]);
        g_GameData.setReset(0);
        g_GameData.setInternal1(0);
        g_Ascii->loading.sendInterrupt1();
        g_Ascii->HideLoading();
        g_Mother.spriteID.sendInterrupt1();
        getWeaponStone(0)->Play();
        getUpgradeMenu()->Play();
    }
    return 0;
}

int GameInf::NextStage()
{
    if (state.changing) {
        state.changing = 0;
        getBullet(0)->ResetPool();
        getPlayer(0)->Reset();
        getItem(0)->Reset();
        getEnemy(0)->Shutdown();
        getLaser(0)->Reset();
        g_Replay->Play();
        EnemySpawnInf info;
        getEnemy(0)->Spawn("main",info);
        getFront()->Play();
        getPause()->Play();
        getPlayer(0)->Play();
        getBullet(0)->Play();
        getEnemy(0)->Play();
        getItem(0)->Play();
        getLaser(0)->Play();
        getEffect(0)->Play();
        getBombInf(0)->Play();
        getSmallScore(0)->Play();
        getCard(0)->Play();
        getWeaponStone(0)->Play();
        getUpgradeMenu()->Play();
        g_Mother.MusicStop();
        g_Mother.MusicPlay(0,g_Stage->musicIndex[0]);
        g_Ascii->HideLoading();
        time = 0;
    }
    return 0;
}

int GameInf::StageEnd()
{
    if (g_Game->isReplay() &&
        (g_GameData.getStage() == 7 || !g_Replay->getStage(g_GameData.getStage()+1))) {
        g_Pause->OpenReplayEnd();
        return 0;
    }
    getPlayer(0)->clearPlayer();
    if (g_GameData.isPractice()) {
        if (g_Game->isReplay())
            g_Pause->OpenReplayEnd();
        else {
            if (g_GameData.isSpellPractice())
                g_Score->getPlayerTable()->cards[g_GameData.getStageCard()].setScoreValue(g_GameData.getSumScore()/10);
            if (!g_Game->isReplay() && !g_GameData.isSpellPractice())
                g_Score->getPlayerTable()->stageScore[g_GameData.getDifficulty()][g_GameData.getStage()-1].cleared = 1;
            g_Pause->OpenClear();
        }
    } else if (g_GameData.getStage() == 6) {
        setActiveEnding();
        g_Front->setDone();
        g_GameData.addPlayTime();
        if (!g_GameData.getContinues())
            startTrophy(TROPHY_NO_CONTINUE + g_GameData.getDifficulty());
        if (!getGamePlayData()->getTotalMisses()) {
            startTrophy(TROPHY_NO_MISS);
            if (g_GameData.getDifficulty() == 3)
                startTrophy(TROPHY_NO_MISS_LUNATIC);
        }
        if (g_Score->getStoneCount(getCharaData(0)->GetMainStone()) < 9) {
            g_Score->setItemNotice(getCharaData(0)->GetMainStone() + NOTICE_STONE);
            g_Score->addStone(getCharaData(0)->GetMainStone());
        }
        if (!g_Game->isReplay()) {
            if (g_Score->getPlayerTable()->clearCount[g_GameData.getDifficulty()] < 99999)
                g_Score->getPlayerTable()->clearCount[g_GameData.getDifficulty()]++;
            if (!g_GameData.getContinues()) {
                if (g_Score->getPlayerTable()->noContinue[g_GameData.getDifficulty()] < 99999)
                    g_Score->getPlayerTable()->noContinue[g_GameData.getDifficulty()]++;
                if (g_GameData.getDifficulty() >= 1) {
                    g_Score->getPlayerTable()->cleared = 1;
                    if (!g_Score->isNotice(
                        NOTICE_EXTRA + getCharaData(0)->getCharacter() * MAIN_STONE_COUNT +
                        getCharaData(0)->GetMainStone()))
                        g_Score->setItemNotice(
                            NOTICE_EXTRA + getCharaData(0)->getCharacter() * MAIN_STONE_COUNT +
                            getCharaData(0)->GetMainStone());
                }
            }
        }
    } else if (g_GameData.getStage() == 7) {
        g_Front->setDone();
        if (g_ExtraGalleryMode >= 0) {
            g_Mother.setScreenMode(SCENE_TITLE);
            g_ExtraGalleryMode = -1;
            return 0;
        }
        startTrophy(TROPHY_EXTRA + g_GameData.getCharacter()*MAIN_STONE_COUNT + getCharaData(0)->GetMainStone());
        if (g_Score->getStoneCount(getCharaData(0)->GetMainStone()) < 9) {
            g_Score->setItemNotice(getCharaData(0)->GetMainStone() + NOTICE_STONE);
            g_Score->addStone(getCharaData(0)->GetMainStone());
        }
        if (!getGamePlayData()->getTotalMisses()) {
            // Stage 6 awards trophies here. The extra stage still reads and bounds the count.
        }
        if (!g_Game->isReplay()) {
            if (g_Score->getPlayerTable()->clearCount[g_GameData.getDifficulty()] < 99999)
                g_Score->getPlayerTable()->clearCount[g_GameData.getDifficulty()]++;
            if (!g_GameData.getContinues()) {
                if (g_Score->getPlayerTable()->noContinue[g_GameData.getDifficulty()] < 99999)
                    g_Score->getPlayerTable()->noContinue[g_GameData.getDifficulty()]++;
                g_Score->getPlayerTable()->extraCleared = 1;
            }
        }
        g_GameData.addPlayTime();
        setActiveEnding();
    } else {
        if (!g_Game->isReplay()) {
            if (!g_Game->isReplay())
                g_Score->getPlayerTable()->stageScore[g_GameData.getDifficulty()][g_GameData.getStage()-1].cleared = 1;
        }
        g_Mother.setScene(SCENE_NEXT_STAGE);
        getGamePlayData()->nextStage();
        g_GameData.setInternal2(1);
    }
    return 0;
}

int GameInf::Calc()
{
    ++state30;
    getGamePlayData()->addCounterStage(1);
    if (g_Mother.flags.closing)
        return FUNC_REMOVE;
    if (isBlocked()) {
        if (state.suspended)
            return FUNC_RETURN_ONE;
        ++endingFrames;
        if (isReplay() && endingFrames == 120)
            g_Pause->OpenReplayEnd();
        if (!isReplay() && endingFrames == 180)
            screenNew(SCREEN_FADE_OUT_ALL,60,0,0,0,103);
        if (!isReplay() && endingFrames >= 240) {
            if (g_GameData.getDifficulty() != 4)
                g_Mother.setScreenMode(SCENE_ENDING);
            else
                g_Mother.setScreenMode(SCENE_RANKING);
        }
    }
    if (time == 0) {
        if (InitStage())
            return FUNC_NEXT;
    } else if (time == 30)
        NextStage();
    if (g_BackGround2 && g_BackGround2->isComplete())
        DeleteTask(g_BackGround2);
    if (time == 5)
        g_Main.waitIndex = FRAME_WAIT_GAME;
    if (state.loading) {
        state.bit8 = 1;
        return FUNC_NEXT;
    }
    if (g_GameData.flags.demoEnabled) {
        if (PAD_KEY(0,PAD_MENU) || state.suspended || state.bit5 || state.clear)
            g_Mother.setScreenMode(SCENE_TITLE);
        if (time == 3540)
            screenNew(SCREEN_FADE_OUT_ALL,60,0,0,0,109);
        else if (time == 3600)
            g_Mother.setScreenMode(SCENE_TITLE);
    }
    g_Front->CalcScore();
    if (state.suspended)
        return FUNC_RETURN_ONE;
    if (state.bit5)
        return FUNC_RETURN_ONE;
    g_Mother.mainBlit->anim();
    g_Mother.secondBlit->anim();
    g_Mother.thirdBlit->anim();
    g_Mother.gameBlit->anim();
    getCharaData(0)->Calc();
    getGamePlayData()->addCounterTotal(0);
    getGamePlayData()->addCounterStage(0);
    if (g_CancelScreen)
        --g_CancelScreen;
    time++;
    getGamePlayData()->addCounterTotal(1);
    return FUNC_NEXT;
}

int GameInf::Draw()
{
    g_Sprt->resetStats();
    if (state.loading)
        return FUNC_NEXT;
    return FUNC_NEXT;
}
