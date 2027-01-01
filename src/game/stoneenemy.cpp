#include "core/stdafx.h"
#include "enemy.h"
#include "stoneenemy.h"
#include "stonedata.h"
#include "front.h"
#include "ascii.h"
#include "scenes.h"
#include "../core/random.h"
#include "bullet.h"
#include "laser.h"

StoneEnemyCtrlInf *g_StoneEnemy;

StoneEnemyCtrlInf::~StoneEnemyCtrlInf()
{
    for (auto item : enemies)
    {
        DELETE_OBJECT_NO_CLEAR(item->getData());
    }
}

StoneColor StoneEnemyCtrlInf::getStoneType()
{
    if (isActive() && enemies.getTop())
    {
        return enemies.getTop()->getData()->color;
    }
    else
    {
        int high = -1;
        StoneColor result = STONE_COLOR_RED;

        if (getCharaData(0)->getStonePowerRed() > high)
        {
            high = getCharaData(0)->getStonePowerRed();
            result = STONE_COLOR_RED;
        }

        if (getCharaData(0)->getStonePowerBlue() > high)
        {
            high = getCharaData(0)->getStonePowerBlue();
            result = STONE_COLOR_BLUE;
        }

        if (getCharaData(0)->getStonePowerYellow() > high)
        {
            high = getCharaData(0)->getStonePowerYellow();
            result = STONE_COLOR_YELLOW;
        }

        if (getCharaData(0)->getStonePowerGreen() > high)
        {
            result = STONE_COLOR_GREEN;
        }

        return result;
    }
}

StoneEnemyCtrlInf *getStoneEnemy()
{
    return g_StoneEnemy;
}

void startStoneEnemy()
{
    g_StoneEnemy = NEW_OBJECT(StoneEnemyCtrlInf);
}
void endStoneEnemy()
{
    DELETE_OBJECT(g_StoneEnemy);
}

void StoneEnemyCtrlInf::New(EnemyID id, int color)
{
    auto stone = NEW_OBJECT(StoneEnemyInf);
    enemies.Insert(&stone->link);
    stone->Start(id,color);
}

void StoneEnemyCtrlInf::Calc()
{
    if (g_GameData.isSpellPractice())
        getCharaData(0)->setStonePower(0);
    if (getEnemy(0) && getEnemy(0)->hasBoss() && !isActive() && !g_Front->isMessage()) {
        if (timer2%3 <= 1)
            getCharaData(0)->addStonePower(1);
        timer2++;
    }
    if (!isActive() && getCharaData(0)->getStonePower() >= getCharaData(0)->getStonePowerPool() &&
        !g_Front->isMessage() && !g_StageClear) {
        EnemySpawnInf info;
        StoneColor index = STONE_COLOR_RED;
        int high = -1;
        int level = 0;
        if (getCharaData(0)->getStoneSelected() >= 0) {
            index = StoneColor(getCharaData(0)->getStoneSelected());
            switch (index) {
            default:
            case STONE_COLOR_RED: level = getCharaData(0)->getStoneRankRed(); break;
            case STONE_COLOR_BLUE: level = getCharaData(0)->getStoneRankBlue(); break;
            case STONE_COLOR_YELLOW: level = getCharaData(0)->getStoneRankYellow(); break;
            case STONE_COLOR_GREEN: level = getCharaData(0)->getStoneRankGreen(); break;
            }
            getCharaData(0)->setStoneSelected(-1);
        } else {
            if (getCharaData(0)->getStonePowerRed() > high) {
                high = getCharaData(0)->getStonePowerRed();
                level = getCharaData(0)->getStoneRankRed();
                index = STONE_COLOR_RED;
            }
            if (getCharaData(0)->getStonePowerBlue() > high) {
                high = getCharaData(0)->getStonePowerBlue();
                level = getCharaData(0)->getStoneRankBlue();
                index = STONE_COLOR_BLUE;
            }
            if (getCharaData(0)->getStonePowerYellow() > high) {
                high = getCharaData(0)->getStonePowerYellow();
                level = getCharaData(0)->getStoneRankYellow();
                index = STONE_COLOR_YELLOW;
            }
            if (getCharaData(0)->getStonePowerGreen() > high) {
                high = getCharaData(0)->getStonePowerGreen();
                level = getCharaData(0)->getStoneRankGreen();
                index = STONE_COLOR_GREEN;
            }
        }
        info.position = FVector{g_GameRandom.GetRandSigned()*144,120,0};
        info.life = stoneLife[index][level];
        active = true;
        getEnemy(0)->Spawn(stoneSub[index],info);
        switch (index) {
        case STONE_COLOR_RED: getCharaData(0)->setStonePowerRed(0); break;
        case STONE_COLOR_BLUE: getCharaData(0)->setStonePowerBlue(0); break;
        case STONE_COLOR_YELLOW: getCharaData(0)->setStonePowerYellow(0); break;
        case STONE_COLOR_GREEN: getCharaData(0)->setStonePowerGreen(0); break;
        }
        getCharaData(0)->subStonePower(getCharaData(0)->getStonePowerPool()/3);
        timer = 0;
        change.start(60,4,1,0);
        alpha.start(120,4,255,0);
        change2.start(1320,5,1,0);
    }
    int count = 0;
    for (auto item : enemies) {
        ++count;
        if (item->getData()->Calc()) {
            item->getData()->Finish();
            active = false;
        }
    }
    if (isActive()) {
        if (timer > 10 && !count)
            active = false;
        getCharaData(0)->setStonePower(int(getCharaData(0)->getStonePowerPool()*change2));
        timer++;
        change.Update();
        alpha.Update();
        change2.Update();
        if (!change2.isRunning() || timer >= 1800) {
            active = false;
            timer = 0;
            for (auto item : enemies)
                item->getData()->Finish();
        }
    }
}

void StoneEnemyCtrlInf::Draw()
{
    if (isActive() && enemies.getTop() && timer < 200) {
        auto stone = enemies.getTop()->getData();
        DWORD colors[STONE_COLOR_COUNT] = {0xffff4040,0xff4040ff,0xffffff00,0xff40ff40};
        g_Ascii->setAnchor(0,0);
        g_Ascii->setStyle(12);
        if (timer%8 <= 5)
            g_Ascii->setColor(colors[stone->color]);
        else
            g_Ascii->setColor(0xffffffff);
        FVector pos(224,160,0);
        FVector enemy = getEnemy(0)->getEnemy(stone->GetEnemyID().getID())->getPosition();
        pos.x = enemy.x < -112 ? -112 : enemy.x > 112 ? 112 : enemy.x;
        pos.x += 224;
        g_Ascii->PrintfFast(pos,"Wonder Stone Appeared!");
        pos.y += 16;
        g_Ascii->PrintfFast(pos,"Level ",stone->level+1);
        pos.y -= 16;
        float scale = change;
        static constexpr float middle = echoRate(1);
        static constexpr float last = echoRate(2);
        g_Ascii->setAttr(1);
        g_Ascii->setScale(scale+1,scale+1);
        g_Ascii->setAlpha(alpha);
        g_Ascii->PrintfFast(pos,"Wonder Stone Appeared!");
        pos.y += 16;
        g_Ascii->PrintfFast(pos,"Level ",stone->level+1);
        pos.y -= 16;
        g_Ascii->setScale(scale*middle+1,scale*middle+1);
        g_Ascii->PrintfFast(pos,"Wonder Stone Appeared!");
        pos.y += 16;
        g_Ascii->PrintfFast(pos,"Level ",stone->level+1);
        pos.y -= 16;
        g_Ascii->setScale(scale*last+1,scale*last+1);
        g_Ascii->PrintfFast(pos,"Wonder Stone Appeared!");
        pos.y += 16;
        g_Ascii->PrintfFast(pos,"Level ",stone->level+1);
        pos.y -= 16;
        g_Ascii->reset();
    }
}

void StoneEnemyInf::Start(EnemyID id, int index)
{
    enemy = id;
    timer = 0;
    color = StoneColor(index);
    effect = getEnemy(0)->getSprtGroup(EnemyCtrlInf::FirstScriptGroup)->sprtNew("enemy",index+319,FVector(0,0,0));
    EffectParam param;
    param.position = enemy.getPosition();
    param.angle = 0;
    param.turn = .06f;
    param.radius = 128;
    DWORD colors[STONE_COLOR_COUNT] = {0xffff0000,0xff0000ff,0xffffff00,0xff00ff00};
    param.color = colors[index];
    getEffect(0)->New(11,&param,nullptr);
    effect.setUserData(this);
    effect.setCalcFunc([](SprtInf *spr) {
        spr->setWorld(((StoneEnemyInf *)spr->userData)->GetEnemyID().getPosition());
        return 0;
    });
    auto actor = id.getEnemy();
    EnemySpawnInf info;
    info.position = FVector(0,0,0);
    if (actor)
        info.params = *actor->getScriptParams();
    info.parent = id;
    int levels[STONE_COLOR_COUNT] = {
        getCharaData(0)->getStoneRankRed(),getCharaData(0)->getStoneRankBlue(),
        getCharaData(0)->getStoneRankYellow(),getCharaData(0)->getStoneRankGreen()
    };
    level = levels[index];
    actor = getEnemy(0)->Spawn(stoneAttack[index][level],info,actor);
    switch (getCharaData(0)->getStoneCountSum()%3) {
    case 0: actor->getRewards()->SetItem(ITEM_BOMB_PIECE); break;
    case 1: actor->getRewards()->SetItem(ITEM_BOMB_PIECE); break;
    case 2: actor->getRewards()->SetItem(ITEM_LIFE_PIECE); break;
    }
    switch (level) {
    case 0:
        actor->getRewards()->setNumber(ITEM_POWER,30);
        actor->getRewards()->setNumber(ITEM_POINT,30);
        actor->getRewards()->setPositionRange(64,64);
        break;
    case 1:
        actor->getRewards()->setNumber(ITEM_POWER,33);
        actor->getRewards()->setNumber(ITEM_POINT,33);
        actor->getRewards()->setPositionRange(80,80);
        break;
    case 2:
        actor->getRewards()->setNumber(ITEM_POWER,36);
        actor->getRewards()->setNumber(ITEM_POINT,36);
        actor->getRewards()->setPositionRange(88,88);
        break;
    case 3:
        actor->getRewards()->setNumber(ITEM_POWER,39);
        actor->getRewards()->setNumber(ITEM_POINT,39);
        actor->getRewards()->setPositionRange(96,96);
        break;
    default:
    case 4:
        actor->getRewards()->setNumber(ITEM_POWER,42);
        actor->getRewards()->setNumber(ITEM_POINT,42);
        actor->getRewards()->setPositionRange(112,112);
        break;
    }
    switch (index) {
    case STONE_COLOR_RED: getCharaData(0)->addStoneCountRed(1); break;
    case STONE_COLOR_BLUE: getCharaData(0)->addStoneCountBlue(1); break;
    case STONE_COLOR_YELLOW: getCharaData(0)->addStoneCountYellow(1); break;
    case STONE_COLOR_GREEN: getCharaData(0)->addStoneCountGreen(1); break;
    }
    getCharaData(0)->addStoneCountSum(1);
    actor->setCallback([this](EnemyInf *source) {
        getBullet(0)->BreakArea(source->getPosition(),320,0,99999,0);
        getLaser(0)->BreakCircle(source->getPosition(),320,0,1);
        switch (color) {
        case STONE_COLOR_RED: getCharaData(0)->addStoneRankRed(1); break;
        case STONE_COLOR_BLUE: getCharaData(0)->addStoneRankBlue(1); break;
        case STONE_COLOR_YELLOW: getCharaData(0)->addStoneRankYellow(1); break;
        case STONE_COLOR_GREEN: getCharaData(0)->addStoneRankGreen(1); break;
        }

        if (getCharaData(0)->getStonePower() >= getCharaData(0)->getStonePowerPool()/2)
            getCharaData(0)->setStonePower(getCharaData(0)->getStonePowerPool()/2);
        getCharaData(0)->addStonePowerPool(150);
        return 0;
    });
}

int StoneEnemyInf::Calc()
{
    if (!enemy.getEnemy())
        return 1;
    if (timer > 60) {
        EffectParam param;
        param.color = stoneColors[color];
        param.color.rgba.r -= g_GameRandom.Rand()%64;
        param.color.rgba.g -= g_GameRandom.Rand()%64;
        param.color.rgba.b -= g_GameRandom.Rand()%64;
        param.position = enemy.getPosition();
        getEffect(0)->New(10,&param,nullptr);
    }
    timer++;
    return 0;
}

void StoneEnemyInf::Finish()
{
    link.Cut();
    effect.setErase();
    DELETE_OBJECT_NO_CLEAR(this);
}
