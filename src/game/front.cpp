#include "core/stdafx.h"
#include "front.h"
#include "stageclear.h"
#include "../core/grpfont.h"
#include "../core/pad.h"
#include "card.h"
#include "bullet.h"
#include "laser.h"
#include "enemy.h"
#include "field.h"
#include "../core/geometry.h"
#include "../core/sound.h"
#include "pause.h"
#include "ascii.h"
#include "game.h"
#include "mother.h"
#include "player.h"
#include "../core/thread.h"
#include "stagedata.h"
#include "stonemenu.h"
#include "../core/filectrl.h"
#include "../core/log.h"

static ThreadInf frontThread;
static MessageTable *savedMessages;
static int frontLoaded;

FrontInf::FrontInf()
{
    DebugPrint("initialize FrontInf\n");
    g_Front = this;
}

int FrontInf::Init()
{
    while (!frontLoaded)
    {
        Sleep(10);
    }
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_FRONT, "fronttr.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    if (LoadStage())
    {
        return -1;
    }
    calc = createCalcFuncStop(42, calcFunc, this);
    draw = createDrawFuncStop(58, drawFunc, this);
    drawField = createDrawFuncStop(52, drawFieldFunc, this);
    return 0;
}

int FrontInf::LoadStage()
{
    if (!(logo = g_Sprt->preloadAnim(SPRT_GROUP_STAGE_LOGO, g_Stage->logo)))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    if (savedMessages)
    {
        messageData = savedMessages;
        DebugPrint("%s load Skip\n",
                   g_Stage->messages[g_GameData.getCharacter() * MAIN_STONE_COUNT +
                                     g_GameData.getWeaponType()]);
        savedMessages = nullptr;
    }
    else
    {
        messageData = (MessageTable *)fileLoad(
            getDataPath(g_Stage->messages[g_GameData.getCharacter() * MAIN_STONE_COUNT +
                                          g_GameData.getWeaponType()]),
            nullptr, 0);
        if (!messageData)
        {
            g_Log.addLog("データが壊れています\r\n");
            return -1;
        }
    }
    timer = 0;
    score = g_GameData.getSumScore();
    countdown.seconds = -1;
    countdown.previous = -1;
    return 0;
}

static int LoadFront(void *)
{
    if (!g_Sprt->readAnim(SPRT_GROUP_FRONT, "front.anm"))
    {
        g_Log.addLog("データが壊れています\r\n");
        return 1;
    }
    frontLoaded = 1;
    return 0;
}

int LoadAllFront()
{
    LoadFront(nullptr);
    return 0;
}

int UnloadTextures()
{
    frontThread.Join();
    g_Sprt->deleteSprtGroup(SPRT_GROUP_FRONT);
    return 0;
}

FrontInf::~FrontInf()
{
    DebugPrint("shutdown FrontInf\n");
    ReleaseStage();
    getUpgradeMenu()->Erase();
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Func->deleteFunc(drawField);
    calc = nullptr;
    idF8.setErase();
    id110.setErase();
    for (int i = 0; i < 10; ++i)
    {
        bonusDigits[i].setErase();
    }
    cardTimeDigits[0].setErase();
    cardTimeDigits[1].setErase();
    g_Sprt->setEraseGroup(SPRT_GROUP_FRONT, false);
    g_Front = nullptr;
}

void FrontInf::UnloadStage()
{
    if (isMessage())
    {
        DELETE_OBJECT(message);
        message = nullptr;
    }
    if (!g_GameData.isState0() && !g_GameData.hasFlag4())
    {
        g_Sprt->deleteSprtGroup(SPRT_GROUP_STAGE_LOGO);
        logo = nullptr;
        FREE_OBJECT(messageData);
        messageData = nullptr;
    }
}

void FrontInf::ReleaseStage()
{
    if (!g_GameData.isState0() && !g_GameData.hasFlag4())
    {
        g_Sprt->deleteSprtGroup(SPRT_GROUP_STAGE_LOGO);
    }
    else
    {
        g_Sprt->setEraseGroup(SPRT_GROUP_STAGE_LOGO, false);
    }
    logo = nullptr;
    if (isMessage())
    {
        DELETE_OBJECT(message);
        message = nullptr;
    }
    if (!g_GameData.isState0() && !g_GameData.hasFlag4())
    {
        FREE_OBJECT(messageData);
        messageData = nullptr;
        savedMessages = nullptr;
    }
    else
    {
        savedMessages = messageData;
    }
    if (calc)
    {
        calc->resetFuncActive();
    }
    notices[0].setErase();
    notices[1].setErase();
    bossName.setErase();
    for (int i = 0; i < MaxMarks; ++i)
    {
        marks[i] = 0;
    }
    for (int i = 0; i < 10; ++i)
    {
        bonusDigits[i].setErase();
    }
    setMarkCount(0);
    bars[0].active = 0;
    bars[1].active = 0;
    bars[2].active = 0;
    flags.dirty = 7;
}

void FrontInf::Play()
{
    TaskInf::Play();
    if (drawField)
    {
        drawField->setFuncActive();
    }
    if (id13c == 0)
    {
        id13c = group->sprtNewFront("front", 0);
    }
    if (!lifeIcons[0])
    {
        for (int i = 0; i < 7; ++i)
        {
            lives[i] = group->sprtNewFront("front", 32 + i, -1, &lifeIcons[i]);
        }
        for (int i = 0; i < 7; ++i)
        {
            bombs[i] = group->sprtNewFront("front", 40 + i, -1, &bombIcons[i]);
        }
        for (int i = 0; i < TimeDigits; ++i)
        {
            cardTimeDigits[i] = g_Ascii->getSprtGroup()->sprtNew(nullptr, 2 + i, -1,
                                                       &cardTimeSprites[i]);
            cardTimeSprites[i]->setHidden();
            cardTimeSprites[i]->flags.origin = 0;
        }
    }
    setLives(getCharaData(0)->getLife(), getCharaData(0)->getLifePieces(),
             getCharaData(0)->getLifeLimit());
    setBombs(getCharaData(0)->getBombCount(), getCharaData(0)->getBombPieces(),
             getCharaData(0)->getBombLimit());
    if (g_Mother.getMode() != SCENE_MODE8 && !g_GameData.hasFlag5() &&
        !g_GameData.isSpellPractice())
    {
        logo->sprtNew(nullptr, 1);
    }
    if (g_GameData.hasFlag5())
    {
        group->sprtNew("front", 110);
    }
    if (id90 == 0)
    {
        id90 = group->sprtNew("front", 100);
    }
    if ((g_GameData.getStage() == 1 && !g_Game->isReplay() &&
         !g_GameData.getContinues()) ||
        flags.bit13)
    {
        auto id = group->sprtNew("front", 57);
        FVector pos;
        pos.x = 0;
        pos.y = getPlayer(0)->getItemLine() * 2 - 80;
        pos.z = 0;
        id.setOrigin(pos);
        flags.bit13 = 0;
    }
    if (isGameStart())
    {
        idF8 = group->sprtNew("front", g_GameData.getDifficulty() + 69);
        idF8.sendInterrupt3();
        getUpgradeMenu()->Show(StoneMenuInf::InGame);
    }
    idFC = group->sprtNew("front", g_GameData.getDifficulty() + 75);
    id100 = group->sprtNew("front", g_GameData.getCharaType() + 101);
    setMarkCount(0);
    bars[0].active = 0;
    bars[1].active = 0;
    bars[2].active = 0;
    eraseNotice();
}

void FrontInf::eraseNotice()
{
    if (id104 != 0)
    {
        id104.sendInterrupt1();
        id104 = 0;
    }
}

int FrontInf::calcFunc(void *p)
{
    return static_cast<FrontInf *>(p)->Calc();
}

int FrontInf::drawFieldFunc(void *p)
{
    return static_cast<FrontInf *>(p)->DrawField();
}

int FrontInf::drawFunc(void *p)
{
    return static_cast<FrontInf *>(p)->DrawFront();
}

MsgInf::MsgInf(MsgCommand *source)
{
    time = 0;
    scriptTime = 0;
    stateC8 = 0;
    wait = 0;
    data = source;
    text1 = g_Ascii->getScreenGroup()->sprtNew("text", 20);
    text2 = g_Ascii->getScreenGroup()->sprtNew("text", 20);
    text2.sendInterruptNowVariant(0);
    text1.getSprt()->state578 = 21;
    text1.getSprt()->state579 = 21;
    text2.getSprt()->state578 = 21;
    text2.getSprt()->state579 = 21;
    ruby1 = g_Ascii->getScreenGroup()->sprtNew("text", 21);
    ruby2 = g_Ascii->getScreenGroup()->sprtNew("text", 21);
    ruby2.sendInterruptNowVariant(0);
    ruby1.getSprt()->state578 = 21;
    ruby1.getSprt()->state579 = 21;
    ruby2.getSprt()->state578 = 21;
    ruby2.getSprt()->state579 = 21;
    text1.getSprt()->flags.noTextOutline = 0;
    text2.getSprt()->flags.noTextOutline = 0;
    ruby1.getSprt()->flags.noTextOutline = 0;
    ruby2.getSprt()->flags.noTextOutline = 0;
    SprtCalcFunc follow = [](SprtInf *sprite) {
        g_Front->getLastMessage()->setLinePosition(sprite);
        return 0;
    };
    text1.getSprt()->setCalcFunc(follow);
    text2.getSprt()->setCalcFunc(follow);
    ruby1.getSprt()->setCalcFunc(follow);
    ruby2.getSprt()->setCalcFunc(follow);
    textLine = 0;
    state10c = 0;
    textColors[0] = 0;
    textColors[1] = 0;
    textColors[2] = 0;
    textColors[3] = 0;
    speaker = 0;
    positions[0] = FVector(16, 0, 0);
    positions[1] = FVector(16, 0, 0);
    positions[2] = FVector(16, 0, 0);
    positions[3] = FVector(16, 0, 0);
    getBullet(0)->BreakAll(0);
    getLaser(0)->BreakAll(0, 0);
    getEnemy(0)->Break();
    position.x = 384;
    position.y = 640;
    position.z = 0;
    bubbleWidth = 320;
    flags.skipPressed = 0;
    inputDelay = 0;
}

MsgInf::~MsgInf()
{
    for (int i = 0; i < STAGE_ACTOR_COUNT; ++i)
    {
        faces[i].setErase();
        portraits[i].setErase();
    }
    id54.setErase();
    text1.setErase();
    text2.setErase();
    ruby1.setErase();
    ruby2.setErase();
    nameSprite.setErase();
    bubble.setErase();
}

void MsgInf::setDisplay()
{
    for (int i = 0; i < STAGE_ACTOR_COUNT; ++i)
    {
        faces[i].setDraw();
        portraits[i].setDraw();
    }
    id54.setDraw();
    text1.setDraw();
    text2.setDraw();
    ruby1.setDraw();
    ruby2.setDraw();
    nameSprite.setDraw();
    id70.setDraw();
    bubble.setDraw();
}

void MsgInf::setLinesHidden()
{
    for (int i = 0; i < STAGE_ACTOR_COUNT; ++i)
    {
        faces[i].setHidden();
        portraits[i].setHidden();
    }
    id54.setHidden();
    text1.setHidden();
    text2.setHidden();
    ruby1.setHidden();
    ruby2.setHidden();
    nameSprite.setHidden();
    id70.setHidden();
    bubble.setHidden();
}

FrontInf *FrontInf::start()
{
    auto front = NEW_OBJECT(FrontInf);
    if (front->Init())
    {
        goto error;
    }
    return front;
error:
    if (front)
    {
        DELETE_OBJECT(front);
    }
    return nullptr;
}

int FrontInf::Calc()
{
    if (flags.bit8)
    {
        timer2++;
    }
    if (flags.state11)
    {
        timer2++;
        if (flags.state11 == 1 && timer2 >= 90)
        {
            if (value120 > 0)
            {
                if (!(timer2 % 4))
                {
                    g_Sound.Play(39, 0);
                }
                value120 -= 1;
                state12c += state130;
            }
            else
            {
                if (timer2 != 90)
                {
                    g_Sound.Play(47, 0);
                }
                value120 = value124;
                state130 = 0;
                state12c = state128;
                flags.state11 = 2;
            }
        }
        if (timer2 >= state1b8)
        {
            FinishBonus();
            flags.state11 = 0;
        }
    }
    if (showCardTime && !cardTimePanel.isAlive())
    {
        showCardTime = 0;
    }

    if (getEnemy(0) && countdown.seconds >= 0 && getEnemy(0)->getBoss(0) &&
        !getEnemy(0)->hideTimer() && !isMessage() && !g_Game->isState16())
    {
        cardTimeSprites[0]->setDraw();
        cardTimeSprites[1]->setDraw();
        if (flags.timerState == TimerNormal)
        {
            if ((!getCard(0)->isUnder() &&
                 getPlayer(0)->getPosition().y < 128) ||
                (getCard(0)->isUnder() &&
                 getPlayer(0)->getPosition().y > FIELD_HEIGHT - 128))
            {
                flags.timerState = TimerNear;
                cardTimeSprites[0]->sendInterrupt5();
                cardTimeSprites[1]->sendInterrupt5();
            }
        }
        else if (flags.timerState == TimerNear)
        {
            if ((!getCard(0)->isUnder() &&
                 getPlayer(0)->getPosition().y < 160) ||
                (getCard(0)->isUnder() &&
                 getPlayer(0)->getPosition().y > FIELD_HEIGHT - 160))
            {
                cardTimeSprites[0]->sendInterruptEnd();
                cardTimeSprites[1]->sendInterruptEnd();
                flags.timerState = TimerNormal;
            }
        }
        else
        {
            if (getCard(0)->isActive())
            {
                cardTimeSprites[0]->sendAnimInterrupt2();
                cardTimeSprites[1]->sendAnimInterrupt2();
            }
            else
            {
                cardTimeSprites[0]->sendAnimInterrupt3();
                cardTimeSprites[1]->sendAnimInterrupt3();
            }
            cardTimeSprites[0]->sendInterruptEndNow();
            cardTimeSprites[1]->sendInterruptEndNow();
            flags.timerState = TimerNormal;
        }
        if (countdown.seconds < countdown.previous)
        {
            if (countdown.seconds < 2)
            {
                cardTimeSprites[0]->sendInterrupt(9);
                cardTimeSprites[1]->sendInterrupt(9);
                g_Sound.Play(12, 0);
            }
            else if (countdown.seconds < 5)
            {
                cardTimeSprites[0]->sendInterrupt(8);
                cardTimeSprites[1]->sendInterrupt(8);
                g_Sound.Play(11, 0);
            }
        }
        else if (countdown.seconds > countdown.previous)
        {
            cardTimeSprites[0]->sendInterrupt(7);
            cardTimeSprites[1]->sendInterrupt(7);
        }
        if (countdown.seconds != countdown.previous)
        {
            cardTimeSprites[0]->changeSprite(countdown.seconds / 10 + 239);
            cardTimeSprites[1]->changeSprite(countdown.seconds % 10 + 239);
        }
        countdown.previous = countdown.seconds;
    }
    else
    {
        cardTimeSprites[0]->setHidden();
        cardTimeSprites[1]->setHidden();
        flags.timerState = TimerHidden;
    }

    if (getEnemy(0) && !getEnemy(0)->hideTimer())
    {
        FVector pos, offset, point;
        SprtInf *sprite;
        for (int i = 0; i < VisibleBars; ++i)
        {
            auto boss = getEnemy(0)->getBoss(i);
            if (!boss)
            {
                bars[i].fill = 0;
                bars[i].gauges[0].fraction = 0;
                bars[i].gauges[1].fraction = 0;
                bars[i].gauges[2].fraction = 0;
                bars[i].gauges[3].fraction = 0;
                if (bars[i].active)
                {
                    for (int j = 0; j < BarSprites; ++j)
                    {
                        bars[i].sprites[j].setErase();
                    }
                    bars[i].active = 0;
                }
                if (!i)
                {
                    bossName.setErase();
                }
                continue;
            }
            if (boss->getHP()->getHP() >= 100000 || boss->isNoBar() ||
                isMessage())
            {
                if (bars[i].active)
                {
                    for (int j = 0; j < BarSprites; ++j)
                    {
                        bars[i].sprites[j].setErase();
                    }
                    bars[i].active = 0;
                }
                continue;
            }
            auto life = boss->getHP();
            bars[i].life = life->getHP();
            bars[i].target = float(bars[i].life) / life->GetMaxLife();
            if (bars[i].fill < bars[i].target)
            {
                bars[i].fill += .025f;
            }
            if (bars[i].fill > bars[i].target)
            {
                bars[i].fill = bars[i].target;
            }

            if (!bars[i].active)
            {
                bars[i].sprites[0] = getSprtGroup()->sprtNew("front", 374);
                bars[i].sprites[1] = getSprtGroup()->sprtNew("front", 375);
                bars[i].sprites[2] = getSprtGroup()->sprtNew("front", 376);
                bars[i].sprites[3] = getSprtGroup()->sprtNew("front", 377);
                bars[i].sprites[4] = getSprtGroup()->sprtNew("front", 377);
                bars[i].sprites[5] = getSprtGroup()->sprtNew("front", 377);
                bars[i].sprites[6] = getSprtGroup()->sprtNew("front", 377);
                bars[i].active = 1;
            }
            sprtNewName();
            sprite = bars[i].sprites[0].getSprt();
            sprite->setRotateX(-bars[i].fill * (PI * 2));
            pos = boss->getPosition();
            pos.x *= 2;
            pos.y *= 2;
            sprite->setWorld(pos);
            sprite = bars[i].sprites[1].getSprt();
            sprite->setWorld(pos);
            sprite = bars[i].sprites[2].getSprt();
            sprite->setWorld(pos);
            offset.x = 0;
            offset.y = 56.f * 2;
            offset.z = 0;
            point.z = 0;
            for (int j = 0; j < GaugeCount; ++j)
            {
                sprite = bars[i].sprites[j + FirstGaugeSprite].getSprt();
                if (bars[i].gauges[j].fraction == 0 ||
                    bars[i].gauges[j].fraction >= bars[i].fill)
                {
                    sprite->setHidden();
                    continue;
                }
                sprite->setDraw();
                float fraction = bars[i].gauges[j].fraction;
                float angle = normalizeAngle(-(PI * 2) / 2 - PI * 2 * fraction);
                sprite->setRotateZ(angle);
                rotatePointXY(point, offset, angle);
                point += pos;
                sprite->setWorld(point);
            }
            if (bars[i].dimmed)
            {
                if (getDistanceSqPos(getEnemy(0)->getBoss(i)->getPosition(),
                                     getPlayer(0)->getPosition()) >= 96.f * 96)
                {
                    for (int j = 0; j < BarSprites; ++j)
                    {
                        bars[i].sprites[j].sendInterrupt2();
                    }
                    bars[i].dimmed = 0;
                }
            }
            else
            {
                if (getDistanceSqPos(getEnemy(0)->getBoss(i)->getPosition(),
                                     getPlayer(0)->getPosition()) < 80.f * 80)
                {
                    for (int j = 0; j < BarSprites; ++j)
                    {
                        bars[i].sprites[j].sendInterrupt3();
                    }
                    bars[i].dimmed = 1;
                }
            }
        }
    }
    for (int i = 0; i < MaxMarks; ++i)
    {
        if (i < markCount)
        {
            if (marks[i] == 0)
            {
                marks[i] = group->sprtNew("front", i + 58);
            }
        }
        else
        {
            if (marks[i] != 0)
            {
                marks[i].sendInterrupt1();
                marks[i] = 0;
            }
        }
    }
    if (isMessage() && message->Calc())
    {
        DELETE_OBJECT(message);
    }
    if (getEnemy(0))
    {
        auto boss = getEnemy(0)->getBoss(0);
        if (boss && boss->hasMarker() && boss->isVisibleBar())
        {
            auto marker = id90.getSprt();
            marker->setDraw();
            if (getCard(0)->isActive())
            {
                if (!flags.state1)
                {
                    if (boss->getHP()->GetValue() < 2000)
                    {
                        marker->sendInterrupt(7);
                        flags.state1 = 1;
                    }
                }
                else if (flags.state1 == 1)
                {
                    if (boss->getHP()->GetValue() < 1000)
                    {
                        marker->sendInterrupt(8);
                        flags.state1 = 2;
                    }
                }
                else if (flags.state1 == 2)
                {
                    if (boss->getHP()->GetValue() < 400)
                    {
                        marker->sendInterrupt(9);
                        flags.state1 = 3;
                    }
                }
                else if (flags.state1 == 3)
                {
                    if (boss->getHP()->GetValue() > 400)
                    {
                        marker->sendInterrupt(10);
                        flags.state1 = 0;
                    }
                }
            }
            else
            {
                if (!flags.state1)
                {
                    if (boss->getHP()->GetValue() < 700)
                    {
                        marker->sendInterrupt(7);
                        flags.state1 = 1;
                    }
                }
                else if (flags.state1 == 1)
                {
                    if (boss->getHP()->GetValue() < 400)
                    {
                        marker->sendInterrupt(8);
                        flags.state1 = 2;
                    }
                }
                else if (flags.state1 == 2)
                {
                    if (boss->getHP()->GetValue() < 200)
                    {
                        marker->sendInterrupt(9);
                        flags.state1 = 3;
                    }
                }
                else if (flags.state1 == 3)
                {
                    if (boss->getHP()->GetValue() > 200)
                    {
                        marker->sendInterrupt(10);
                        flags.state1 = 0;
                    }
                }
            }
            marker->getOrigin().x = (boss->getPosition().x + 32 + 192) * 2;
            marker->getOrigin().y = 960;
            float distance =
                fabsf(boss->getPosition().x - getPlayer(0)->getPosition().x);
            if (distance >= 64.0)
            {
                marker->setRGBA_A(255);
            }
            else
            {
                marker->setRGBA_A(BYTE(191 * distance / 64) + 64);
            }
            if (boss->getPosition().x < -192 || boss->getPosition().x > 192)
            {
                marker->setRGBA_A(0);
            }
        }
        else
        {
            id90.setHidden();
        }
    }
    timer++;
    return FUNC_NEXT;
}

int FrontInf::DrawFront()
{
    g_Mother.setCamera(4);
    getPlayer(0)->getAttackState()->Draw();
    return FUNC_NEXT;
}

void FrontInf::startBonus(Bonus result, int value)
{
    switch (result)
    {
    case CardCaptured: {
        notices[0].setErase();
        notices[0] = group->sprtNew("front", 49);
        int n = value;
        int divisor = 10000000;
        int visible = 0;
        for (int i = 0; i < 8; ++i)
        {
            bonusDigits[i].setErase();
            bonusDigits[i] = g_Ascii->getSprtGroup()->sprtNew(nullptr, i + 4);
            if (n / divisor)
            {
                visible = 1;
            }
            bonusDigits[i].changeSprite(n / divisor + 239);
            if (!visible)
            {
                bonusDigits[i].setHidden();
            }
            else
            {
                bonusDigits[i].setDraw();
            }
            n %= divisor;
            divisor /= 10;
        }
        bonusDigits[8].setErase();
        if (value >= 1000000)
        {
            bonusDigits[8] = g_Ascii->getSprtGroup()->sprtNew(nullptr, 12);
            bonusDigits[8].changeSprite(253);
        }
        bonusDigits[9].setErase();
        if (value >= 1000)
        {
            bonusDigits[9] = g_Ascii->getSprtGroup()->sprtNew(nullptr, 13);
            bonusDigits[9].changeSprite(253);
        }
        showCardTime = 1;
        cardTimePanel = group->sprtNew("front", 84);
        break;
    }
    case CardFailed:
        notices[0].setErase();
        notices[0] = group->sprtNew("front", 50);
        showCardTime = 1;
        cardTimePanel = group->sprtNew("front", 84);
        break;
    case FullPower:
        notices[1].setErase();
        notices[1] = group->sprtNew("front", 51);
        break;
    case HighScore:
        notices[1].setErase();
        notices[1] = group->sprtNew("front", 52);
        break;
    case Extend:
        notices[1].setErase();
        notices[1] = group->sprtNew("front", 53);
        break;
    case Bonus6:
        notices[0].setErase();
        notices[0] = group->sprtNew("front", 54);
        break;
    }
}

void FrontInf::CalcScore()
{
    if (g_GameData.getSumScore() < unsigned(score))
    {
        score = g_GameData.getSumScore();
    }
    if (g_GameData.getSumScore() >= unsigned(score))
    {
        std::uint64_t step = (g_GameData.getSumScore() - score) / 32;
        if (step >= 578910)
        {
            step = 578910;
        }
        else if (!step)
        {
            step = 1;
        }
        if (scoreStep < step)
        {
            scoreStep = step;
        }
        if (scoreStep > int(g_GameData.getSumScore()) - score)
        {
            scoreStep = int(g_GameData.getSumScore()) - score;
        }
        score += scoreStep;
        if (score >= int(g_GameData.getSumScore()))
        {
            scoreStep = 0;
        }
    }
    if (int(g_GameData.getHiScore()) < score)
    {
        g_GameData.setHiScore(score);
        g_GameData.setHiDigit(g_GameData.getContinues());
        g_GameData.setHiScoreFlag();
        if (!g_GameData.isHighScore())
        {
            g_Front->startBonus(HighScore, 0);
        }
    }
}

int FrontInf::DrawField()
{
    if (showCardTime)
    {
        FVector pos(224, 144, 0);
        auto sprite = cardTimePanel.getSprt();
        if (!getCard(0))
        {
            showCardTime = 0;
            cardTimePanel.setErase();
        }
        else if (!sprite)
        {
            showCardTime = 0;
        }
        else
        {
            g_Ascii->setAlpha(sprite->getRGB().a);
            g_Ascii->setLayer(2);
            g_Ascii->setStyle(4);
            int seconds = getCard(0)->GetFrames() / 60;
            if (seconds >= 1000)
            {
                seconds = 999;
            }
            g_Ascii->Printf(pos, "%3d.", seconds);
            g_Ascii->setScale(.6f, .6f);
            pos.x += 44;
            pos.y += 6;
            g_Ascii->Printf(pos, "%.2ds",
                            getCard(0)->GetFrames() % 60 * 100 / 60);
            pos.x = 224;
            pos.y = 160;
            g_Ascii->setColor(0xff808080);
            g_Ascii->setAlpha(sprite->getRGB().a);
            g_Ascii->setScale(1, 1);
            int sec, fraction;
            getCard(0)->getCardTime(&sec, &fraction);
            g_Ascii->Printf(pos, "%3d.", sec);
            g_Ascii->setScale(.6f, .6f);
            pos.x += 44;
            pos.y += 6;
            g_Ascii->Printf(pos, "%.2ds", fraction);
            g_Ascii->setScale(1, 1);
            g_Ascii->setAlpha(255);
            g_Ascii->setStyle(0);
            g_Ascii->setLayer(0);
            g_Ascii->setColor(0xffffffff);
        }
    }
    g_Ascii->setStyle(10);
    g_Ascii->setColor(0xff000000);
    g_Ascii->setBackColor(0xffffffff);
    g_Ascii->setLayer(3);
    FVector pos(620, 42, 0);
    g_Ascii->setColor(0xff707070);
    g_Ascii->setBackColor(0x80ffffff);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    std::uint64_t high = g_GameData.getHiScore();
    std::uint64_t digit = g_GameData.getHiDigit();
    g_Ascii->setAnchor(2, 1);
    g_Ascii->PrintfFast(pos, int(high), int(digit));
    pos.y = 64;
    g_Ascii->setColor(0xff001080);
    g_Ascii->setBackColor(0xd0ffffff);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    g_Ascii->PrintfFast(pos, unsigned(score), g_GameData.getContinues());
    g_Ascii->setAnchor(1, 1);
    float shift;
    if (getLifeRequirement() >= 100)
    {
        shift = 7;
    }
    else
    {
        shift = 0;
    }
    pos = FVector{576 - shift, 120, 0};
    g_Ascii->setScale(.6f, .6f);
    g_Ascii->setColor(0xff000000);
    g_Ascii->setBackColor(0xffffffff);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    if (getLifeRequirement() < 999999)
    {
        g_Ascii->PrintfFast(pos, getCharaData(0)->getLifePieces(), 3, ' ');
        pos.x += 21;
        g_Ascii->PrintfFast(pos, "/", getLifeRequirement());
    }
    else
    {
        g_Ascii->Printf(pos, "-/-");
    }
    pos = FVector(576, 158, 0);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    g_Ascii->setScale(.6f, .6f);
    g_Ascii->PrintfFast(pos, getCharaData(0)->getBombPieces(), 3, ' ');
    pos.x += 21;
    g_Ascii->PrintfFast(pos, "/", 3);
    g_Ascii->setScale(1, 1);
    pos = FVector(540, 182, 0);
    g_Ascii->setColor(0xff800000);
    g_Ascii->setBackColor(0x80ffd0d0);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    g_Ascii->PrintfFast(pos, getCharaData(0)->getMainPower(), ".");
    g_Ascii->setScale(.6f, .6f);
    pos.x += 20;
    pos.y += 7;
    g_Ascii->PrintfFast(pos,
                        getCharaData(0)->getPower() %
                            getCharaData(0)->getPowerBase() * 100 /
                            getCharaData(0)->getPowerBase(),
                        2, '0');
    g_Ascii->setScale(1, 1);
    pos.y -= 7;
    pos.x += 14;
    g_Ascii->PrintfFast(
        pos, "/",
        getCharaData(0)->getPowerMax() / getCharaData(0)->getPowerBase(), ".");
    pos.x += 32;
    pos.y += 7;
    g_Ascii->setScale(.6f, .6f);
    g_Ascii->PrintfFast(pos, "00");
    g_Ascii->setScale(1, 1);
    g_Ascii->setAnchor(2, 1);
    g_Ascii->setColor(0xff701070);
    g_Ascii->setBackColor(0x80f0c0f0);
    g_Ascii->setAlpha(lifeIcons[0]->getRGB().a);
    g_Ascii->setAlphaShadow(lifeIcons[0]->getRGB().a);
    pos = FVector(608, 204, 0);
    g_Ascii->PrintfFast(
        pos, getCharaData(0)->getTally() / getCharaData(0)->getTallyUnit(),
        ".");
    g_Ascii->setScale(.6f, .6f);
    pos.x += 12;
    pos.y += 7;
    g_Ascii->PrintfFast(pos,
                        getCharaData(0)->getTally() %
                            getCharaData(0)->getTallyUnit() * 100 /
                            getCharaData(0)->getTallyUnit(),
                        2, '0');
    g_Ascii->setScale(1, 1);
    pos.y -= 7;
    pos.x += 14;
    g_Ascii->setAnchor(1, 1);
    g_Ascii->setScale(1, 1);
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    g_Ascii->setAlpha(255);
    g_Ascii->setStyle(0);
    g_Ascii->setLayer(0);
    if (getEnemy(0) && countdown.seconds >= 0 && getEnemy(0)->getBoss(0) &&
        !getEnemy(0)->hideTimer() && !isMessage() && !g_Pause->isPaused() &&
        !g_Game->isState16())
    {
        FVector at(cardTimeSprites[0]->getPosition().x + 16,
                   cardTimeSprites[0]->getPosition().y - 7, 0);
        g_Ascii->setColor(cardTimeSprites[0]->getColor());
        g_Ascii->setStyle(4);
        g_Ascii->setLayer(2);
        g_Ascii->Printf(at, ".");
        at.x += 8;
        at.y += 6;
        g_Ascii->setScale(.6f, .6f);
        g_Ascii->Printf(at, "%.2d", countdown.hundredths);
        g_Ascii->setScale(1, 1);
        g_Ascii->setColor(0xffffffff);
        g_Ascii->setLayer(0);
        g_Ascii->setStyle(0);
    }
    return FUNC_NEXT;
}

void FrontInf::FinishBonus()
{
    id118.sendInterrupt1();
    flags.state11 = 1;
    timer2 = 0;
}

void FrontInf::setBonusDraw()
{
    id118.setDraw();
}

void FrontInf::setBonusHidden()
{
    id118.setHidden();
}

void FrontInf::sprtNewName()
{
    if (!bossName.hasSprt())
    {
        int script = 150;
        if (g_GameData.getPhase() >= 41)
        {
            if (g_Stage->actors[0].nameIndex >= 0)
            {
                script += g_Stage->actors[0].nameIndex;
            }
            else
            {
                script = -1;
            }
        }
        else
        {
            if (g_Stage->actors[1].nameIndex >= 0)
            {
                script += g_Stage->actors[1].nameIndex;
            }
            else
            {
                script = -1;
            }
        }
        if (script >= 0)
        {
            bossName = group->sprtNew(nullptr, script);
        }
    }
}

int SjisLeadByte(unsigned char c)
{
    if ((c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc))
        return 1;
    else
        return 0;
}

const char *dialogText(const char *text)
{
    static BYTE buffer[256];
    int length = 0;
    BYTE mask = 0x77;
    BYTE step = 7;
    BYTE c;
    do {
        c = *text ^ mask;
        buffer[length++] = c;
        ++text;
        mask = mask + step;
        step += 0x10;
    } while (c);

    int i = 0;
    while (buffer[i]) {
        if (SjisLeadByte(buffer[i]))
            ++i;
        else if (buffer[i] == '_')
            buffer[i] = ' ';
        ++i;
    }
    return reinterpret_cast<const char *>(buffer);
}

void FrontInf::startMessage(int index)
{
    __asm {
        finit
    }
    if (index == -1 || index == -3) {
        int track = index == -1 ? 1 : 0;
        if (g_GameData.isSpellPractice() && !g_Game->isReplay()) {
            char name[256];
            strcpy_s(name,256,g_Stage->music[track]);
            char *ext = name+strlen(name);
            ext[0] = '.';
            ext[1] = 'w';
            ext[2] = 'a';
            ext[3] = 'v';
            ext[4] = 0;
            if (!strcmp(g_Sound.getLastName(),name))
                return;
        }
        g_Mother.MusicPlay(track,g_Stage->musicIndex[track]);
        g_Front->getSprtGroupLogo()->sprtNew(nullptr,track+1);
    } else if (index == -2) {
        if (getCard(0)->isTimeOver())
            g_Pause->OpenGameOver();
        else
            g_Game->StageEnd();
    } else {
        if (isMessage()) {
            DELETE_OBJECT(message);
            message = nullptr;
        }
        message = NEW_OBJECT(MsgInf, (MsgCommand *)(messageData->entries[index].offset + std::uintptr_t(messageData)));
        message->number = index;
    }
}

int MsgInf::Anim()
{
    if (signalTime > 0)
        --signalTime;
    if (inputDelay <= 0) {
        if (PAD_ACTION(0,PAD_SKIP) || PAD_ACTION(0,PAD_SHOT))
            flags.skipPressed = 1;
    } else {
        --inputDelay;
        flags.skipPressed = 0;
    }
    if (flags.allowSkip && flags.skipPressed && (PAD_HOLD_FRAMES(0,PAD_SKIP_BIT) >= 20 || PAD_HOLD_FRAMES(0,PAD_SHOT_BIT) >= 20))
        scriptTime = data->time;
    while (scriptTime.Get() >= data->time) {
        switch (data->command) {
        case Stop:
            return -1;
        case UseMincho:
            flags.useMincho = 1;
            break;
        case TextFirst:
            g_Ascii->addTask([this,sprite=text1.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0,flags.useMincho ? 13 : 4,0,0,nullptr,
                                  [this]() { text1.sendInterrupt2(); },dialogText(data->text));
            });
            break;
        case TextSecond:
            g_Ascii->addTask([this,sprite=text2.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0,flags.useMincho ? 13 : 4,0,0,nullptr,
                                  [this]() { text2.sendInterrupt2(); },dialogText(data->text));
            });
            break;
        case SetPosition:
            position.x = data->f[0]*2;
            position.y = data->f[1]*2;
            break;
        case ShowLine:
            if (textLine == 0) {
                if (state10c == 0) {
                    bubbleWidth = 0;
                    text1.sendInterruptNow3();
                    text2.sendInterruptNow3();
                    ruby1.sendInterruptNow3();
                    ruby2.sendInterruptNow3();
                }
                std::pmr::string text(dialogText(data->text));
                if (text[0] == '|') {
                    int x = atoi(&text[1]);
                    char *p = strchr(&text[1],',');
                    int spacing = atoi(&p[1]);
                    p = strchr(&p[1],',');
                    std::pmr::string ruby(&p[1]);
                    g_Ascii->addTask([this,ruby,x,spacing,sprite=ruby1.getSprt()]() {
                        setOutlineScale(.5f);
                        g_Sprt->Text(sprite,0,0x20ffffff,18,x,spacing,nullptr,
                                          [this]() { ruby1.sendAnimInterrupt2(); },ruby.c_str());
                        std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
                        ruby1.setOrigin(position);
                    });
                } else {
                    float width = (text.length()*8/16*16-24)*2.f;
                    bubbleWidth = width > bubbleWidth ? width : bubbleWidth;
                    sprtNewMessage(position.x,position.y,bubbleWidth,flags.bubbleType*3+speaker);
                    setSize(bubbleWidth,flags.bubbleType*2+speaker);
                    g_Ascii->addTask([this,text,sprite=text1.getSprt()]() {
                        setOutlineScale(.6f);
                        g_Sprt->Text(sprite,textColors[speaker],0x20000000,flags.useMincho ? 13 : 4,0,0,nullptr,
                                          [this]() { text1.sendAnimInterrupt2(); },text.c_str());
                    });
                    switch (speaker) {
                    case 0:
                        text1.setOrigin(position);
                        break;
                    case 1:
                    case 2:
                        text1.setOrigin(position);
                        ruby1.setOrigin(position);
                        text2.setOrigin(position);
                        ruby2.setOrigin(position);
                        break;
                    }
                    ++textLine;
                }
            } else {
                std::pmr::string text(dialogText(data->text));
                if (text[0] == '|') {
                    int x = atoi(&text[1]);
                    char *p = strchr(&text[1],',');
                    int spacing = atoi(&p[1]);
                    p = strchr(&p[1],',');
                    std::pmr::string ruby(&p[1]);
                    g_Ascii->addTask([this,ruby,x,spacing,sprite=ruby2.getSprt()]() {
                        setOutlineScale(.6f);
                        g_Sprt->Text(sprite,0,0x20ffffff,18,x,spacing,nullptr,
                                          [this]() { ruby2.sendAnimInterrupt2(); },ruby.c_str());
                        std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
                        ruby2.setOrigin(position);
                    });
                } else {
                    float width = (text.length()*8/16*16-24)*2.f;
                    bubbleWidth = width > bubbleWidth ? width : bubbleWidth;
                    sprtNewMessage(position.x,position.y,bubbleWidth,speaker+flags.bubbleType*3+24);
                    setSize(bubbleWidth,flags.bubbleType*2+speaker+8);
                    g_Ascii->addTask([this,text,sprite=text2.getSprt()]() {
                        setOutlineScale(.6f);
                        g_Sprt->Text(sprite,textColors[speaker],0x20000000,flags.useMincho ? 13 : 4,0,0,nullptr,
                                          [this]() { text2.sendAnimInterrupt2(); textLine = 0; state10c = 0; },text.c_str());
                    });
                    switch (speaker) {
                    case 0:
                        text1.setOrigin(position);
                        break;
                    case 1:
                    case 2:
                        text1.setOrigin(position);
                        ruby1.setOrigin(position);
                        text2.setOrigin(position);
                        ruby2.setOrigin(position);
                        break;
                    }
                }
            }
            break;
        case ClearText:
            eraseBubble();
            g_Ascii->addTask([this,sprite=text1.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0x20ffffff,11,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=text2.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0x20ffffff,11,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=ruby1.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0x20ffffff,18,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=ruby2.getSprt()]() {
                g_Sprt->Text(sprite,textColors[speaker],0x20ffffff,18,0,0,nullptr,[]() {},"                                                                     ");
            });
            text1.sendInterruptNow3();
            text2.sendInterruptNow3();
            ruby1.sendInterruptNow3();
            ruby2.sendInterruptNow3();
            break;
            break;
        case CreateFace: {
            int i = data->i[0];
            if (i == 0) {
                static int scripts[] = {66,77};
                faces[i] = getPlayer(0)->getSprtGroup()->sprtNew(nullptr,scripts[g_GameData.getCharacter()]);
                faces[i].sendInterruptNowVariant(i+getCharaData(0)->GetMainStone()/2*10+10);
            } else
                faces[i] = getEnemy(0)->getSprtGroup(g_Stage->actors[i].portrait[0])->sprtNew(nullptr,g_Stage->actors[i].portrait[1]);
            break;
        }
        case CreatePortrait: {
            int i = data->i[0];
            portraits[i] = getEnemy(0)->getSprtGroup(g_Stage->actors[i].portrait[0])->sprtNew(nullptr,g_Stage->actors[i].portrait[1]);
            state138 = 0;
            break;
        }
        case SecondPortrait:
            portraits[1] = getEnemy(0)->getSprtGroup(g_Stage->actors[1].portrait[0])->sprtNew(nullptr,g_Stage->actors[1].portrait[1]);
            state138 = 0;
            break;
        case TextOffset:
            text1.getSprt()->getOffset().y = float(data->i[0]);
            text2.getSprt()->getOffset().y = float(data->i[0]);
            ruby1.getSprt()->getOffset().y = float(data->i[0]);
            ruby2.getSprt()->getOffset().y = float(data->i[0]);
            break;
        case FaceEvent:
            faces[0].sendInterrupt(7);
            faces[1].sendInterrupt(7);
            break;
        case PortraitEvent:
            portraits[0].sendInterrupt(7);
            portraits[1].sendInterrupt(7);
            break;
        case RemoveFace:
            faces[data->i[0]].sendInterrupt1();
            faces[data->i[0]] = 0;
            break;
        case RemovePortrait:
            portraits[data->i[0]].sendInterrupt1();
            portraits[data->i[0]] = 0;
            nameSprite.sendInterrupt1();
            break;
        case EraseText:
            g_Ascii->addTask([this,sprite=text1.getSprt()]() {
                g_Sprt->Text(sprite,0,0x20ffffff,11,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=text2.getSprt()]() {
                g_Sprt->Text(sprite,0,0x20ffffff,11,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=ruby1.getSprt()]() {
                g_Sprt->Text(sprite,0,0x20ffffff,18,0,0,nullptr,[]() {},"                                                                     ");
            });
            g_Ascii->addTask([this,sprite=ruby2.getSprt()]() {
                g_Sprt->Text(sprite,0,0x20ffffff,18,0,0,nullptr,[]() {},"                                                                     ");
            });
            text1.sendInterrupt1();
            text2.sendInterrupt1();
            ruby1.sendInterrupt1();
            ruby2.sendInterrupt1();
            eraseBubble();
            break;
        case DimPortrait:
            if (data->i[0] == 0)
                faces[data->i[1]].sendInterruptNow3();
            else
                portraits[data->i[1]].sendInterruptNow3();
            break;
        case LightPortrait:
            if (data->i[0] == 0)
                faces[data->i[1]].sendAnimInterrupt2();
            else
                portraits[data->i[1]].sendAnimInterrupt2();
            break;
        case FaceSpeaker:
            for (int i = 0; i < STAGE_ACTOR_COUNT; ++i) {
                portraits[i].sendInterruptNow3();
                if (i == data->i[0])
                    faces[data->i[0]].sendAnimInterrupt2();
                else
                    faces[i].sendInterruptNow3();
            }
            id54.sendInterrupt2();
            speaker = 0;
            text1.getSprt()->getOffset().y = 0;
            text2.getSprt()->getOffset().y = 0;
            ruby1.getSprt()->getOffset().y = 0;
            ruby2.getSprt()->getOffset().y = 0;
            textLine = 0;
            state10c = 0;
            flags.useMincho = 0;
            break;
        case PortraitSpeaker:
            for (int i = 0; i < STAGE_ACTOR_COUNT; ++i) {
                faces[i].sendInterruptNow3();
                if (i == data->i[0])
                    portraits[data->i[0]].sendAnimInterrupt2();
                else
                    portraits[i].sendInterruptNow3();
            }
            id54.sendInterrupt3();
            speaker = 1;
            text1.getSprt()->getOffset().y = 0;
            text2.getSprt()->getOffset().y = 0;
            ruby1.getSprt()->getOffset().y = 0;
            ruby2.getSprt()->getOffset().y = 0;
            textLine = 0;
            state10c = 0;
            flags.useMincho = 0;
            break;
        case SetSpeaker:
            id54.sendInterrupt3();
            speaker = data->i[0];
            text1.getSprt()->getOffset().y = 0;
            text2.getSprt()->getOffset().y = 0;
            ruby1.getSprt()->getOffset().y = 0;
            ruby2.getSprt()->getOffset().y = 0;
            textLine = 0;
            state10c = 0;
            flags.useMincho = 0;
            break;
        case NoSpeaker:
            for (int i = 0; i < STAGE_ACTOR_COUNT; ++i) {
                faces[i].sendInterruptNow3();
                portraits[i].sendInterruptNow3();
            }
            id54.sendInterrupt3();
            speaker = 2;
            text1.getSprt()->getOffset().y = 0;
            text2.getSprt()->getOffset().y = 0;
            ruby1.getSprt()->getOffset().y = 0;
            ruby2.getSprt()->getOffset().y = 0;
            textLine = 0;
            state10c = 0;
            flags.useMincho = 0;
            break;
        case EnableSkip:
            flags.allowSkip = data->text[0];
            break;
        case ChangeFace:
            faces[data->i[1]].sendInterruptNowVariant(data->i[0]+10+getCharaData(0)->GetMainStone()/2*10);
            break;
        case ChangePortrait:
            portraits[data->i[1]].sendInterruptNowVariant(data->i[0]+10);
            break;
        case Wait:
            if (wait.Get() <= 0)
                wait = data->i[0];
            wait--;
            if ((PAD_ACTION(0,PAD_CONFIRM) || wait.Get() <= 0) && inputDelay <= 0) {
                if (wait.Get() <= 0)
                    inputDelay = 40;
                g_Sound.Play(0,0);
                wait = 0;
                textLine = 0;
                state10c = 0;
                break;
            }
            if (flags.allowSkip && flags.skipPressed && (PAD_HOLD_FRAMES(0,PAD_SKIP_BIT) >= 20 || PAD_HOLD_FRAMES(0,PAD_SHOT_BIT) >= 20)) {
                wait = 0;
                textLine = 0;
                state10c = 0;
                break;
            }
            goto positionText;
        case Signal:
            signalTime = 1;
            break;
        case BossMusic:
            g_Mother.MusicPlay(1,g_Stage->musicIndex[1]);
            g_Front->getSprtGroupLogo()->sprtNew(nullptr,2);
            getGamePlayData()->setCounterStage(0);
            break;
        case ShowName: {
            int i = data->i[0];
            nameSprite = getEnemy(0)->getSprtGroup(g_Stage->actors[i].name[0])->sprtNew(nullptr,g_Stage->actors[i].name[1]);
            g_Front->sprtNewName();
            break;
        }
        case StageClear:
            startStageClear(0);
            break;
        case FadeMusic:
            if (g_GameData.getStage() == 6)
                g_Mother.MusicFade(2);
            else
                g_Mother.MusicFade(8);
            break;
        case Fade:
            g_Mother.MusicFade(data->f[0]);
            break;
        case BubbleType:
            flags.bubbleType = data->i[0];
            break;
        case ShowNotice:
            g_Front->sprtNewNotice();
            break;
        case SetGameFlag17:
            g_Game->turnOnFlag17();
            data = NEXT_MSG_COMMAND(data);
            return 0;
        }
        data = NEXT_MSG_COMMAND(data);
    }
    scriptTime++;
positionText:
    if (auto part = bubble.getChild(bubbleStyle+166,0)) {
        FVector pos;
        part->getScreenVector(pos);
        pos.x *= 2/g_Main.scale;
        pos.y *= 2/g_Main.scale;
        if (speaker == 1) {
            if (part->getSprtScaleW() < 1)
                pos.x += (part->getSprtScaleW()+.125f)*32-6;
            else
                pos.x += 1.f*32-6;
        } else if (speaker == 0)
            pos.x -= 36;
        else if (speaker == 2)
            pos.x += (part->getSprtScaleW()+.125f)*16-6;
        text1.setOrigin(pos);
        ruby1.setOrigin(pos);
        text2.setOrigin(pos);
        ruby2.setOrigin(pos);
    }
    return 0;
}

int MsgInf::Calc()
{
    if (Anim())
        return 1;
    time++;
    return 0;
}

void MsgInf::setLinePosition(SprtInf *sprite)
{
    if (auto part = bubble.getChild(bubbleStyle + 166, 0))
    {
        FVector pos;
        part->getScreenVector(pos);
        pos.x *= 2 / g_Main.scale;
        pos.y *= 2 / g_Main.scale;
        if (speaker == 1)
        {
            if (part->getSprtScaleW() < 1)
            {
                pos.x += (part->getSprtScaleW() + .125f) * 32 - 8;
            }
            else
            {
                pos.x += 1.f * 32 - 8;
            }
        }
        else if (speaker == 0)
        {
            pos.x -= 36;
        }
        else if (speaker == 2)
        {
            pos.x += (part->getSprtScaleW() + .125f) * 16 - 8;
        }
        sprite->setWorld(pos);
    }
}

void MsgInf::sprtNewMessage(float x, float y, float width, int style)
{
    eraseBubble();
    FVector pos(x, y, 0);
    bubble = g_Front->getSprtGroup()->sprtNew("front", 270 + style, pos, 0, -1,
                                            nullptr);
    int i = 0;
    SprtInf *part;
    do
    {
        part = bubble.getChild(-1, i);
        if (part)
        {
            part->getParams().f0 = width;
        }
        ++i;
    } while (part);
    bubbleStyle = style;
}

void MsgInf::setSize(float width, int)
{
    int i = 0;
    SprtInf *part;
    do
    {
        part = bubble.getChild(-1, i);
        if (part)
        {
            part->getParams().f0 = width + 16;
        }
        ++i;
    } while (part);
}

void FrontInf::startLogo()
{
    if (g_Mother.getMode() != SCENE_MODE8 && !g_GameData.hasFlag5())
        logo->sprtNew(nullptr,0);
}

void FrontInf::setLives(int n, int pieces, int limit)
{
    static constexpr int variants[] = {0,1,2};
    if (!lifeIcons[0])
        return;
    FVector pos(0,0,0);
    pos.x = (7-limit) * 28.0f;
    int i;
    for (i = 0; i < MaxIcons; ++i)
        lifeIcons[i]->setWorld(pos);
    for (i = 0; i < n; ++i)
        lifeIcons[i]->sendInterrupt2();
    if (i < limit) {
        lifeIcons[i]->sendInterrupt7(variants[pieces]);
        ++i;
    }
    for (; i < limit; ++i)
        lifeIcons[i]->sendInterrupt3();
    for (; i < MaxIcons; ++i)
        lifeIcons[i]->sendInterrupt5();
}

void FrontInf::setBombs(int n, int pieces, int limit)
{
    static constexpr int variants[] = {0,1,2};
    if (!bombIcons[0])
        return;
    FVector pos(0,0,0);
    pos.x = (7-limit) * 28.0f;
    int i;
    for (i = 0; i < MaxIcons; ++i)
        bombIcons[i]->setWorld(pos);
    for (i = 0; i < n; ++i)
        bombIcons[i]->sendInterrupt2();
    if (i < limit) {
        bombIcons[i]->sendInterrupt7(variants[pieces]);
        ++i;
    }
    for (; i < limit; ++i)
        bombIcons[i]->sendInterrupt3();
    for (; i < MaxIcons; ++i)
        bombIcons[i]->sendInterrupt5();
}

void FrontInf::OnStageEnd()
{
    score = g_GameData.getSumScore();
    if (g_GameData.getHiScore() < unsigned(score))
        g_GameData.setHiScore(score);
}
