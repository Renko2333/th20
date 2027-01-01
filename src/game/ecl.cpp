#include "core/stdafx.h"
#include "enemy.h"
#include "game.h"
#include "mother.h"
#include "front.h"
#include "smallscore.h"
#include "card.h"
#include "background.h"
#include "bullet.h"
#include "item.h"
#include "laser.h"
#include "../core/screen.h"
#include "player.h"
#include "stoneenemy.h"
#include "weaponstone.h"
#include "../core/sound.h"
#include "../core/random.h"
#include "../core/geometry.h"
#include "../core/input.h"

static int sharedValues[4];
using EnemyUpdate = int (EnemyDataInf::*)();
using EnemyDamage = int (EnemyDataInf::*)(int);
using EnemyContact = void (EnemyDataInf::*)();
static EnemyUpdate const enemyUpdates[] = {nullptr, &EnemyDataInf::SlowField,
                                           &EnemyDataInf::ResetField};
static EnemyDamage const enemyDamage[] = {nullptr};
static EnemyContact const enemyContacts[] = {nullptr};

void EnemyItemInf::Drop(const FVector &pos, bool bomb)
{
    if (alternate && !bomb)
        ::getItem(player)->New(alternate, pos, -1, -PI / 2, 2.2f, 0, 0, -1);
    else if (item)
        ::getItem(player)->New(item, pos, -1, -PI / 2, 2.2f, 0, 0, -1);
    CreateItems(pos);
    item = ITEM_NONE;
}

int EnemyCtrlInf::getNum()
{
    int total = 0;
    for (auto item : live)
        if (!item->getData()->isNoBar())
            ++total;
    return total;
}

int EnemyCtrlInf::getNumMarked()
{
    int total = 0;
    for (auto item : live)
        if (item->getData()->data.flags.bit60)
            ++total;
    return total;
}

bool EnemyCtrlInf::hasBoss()
{
    if (std::any_of(stage.bosses.begin(), stage.bosses.end(),
                    [](unsigned id) { return id != 0; }))
        return true;
    return false;
}

EnemyInf *EnemyCtrlInf::getBossFirst()
{
    auto found = std::ranges::find_if(
        stage.bosses, [](EnemyID id) { return id.getID() != 0; });
    return found->getEnemy();
}

SprtGroupInf *EnemyInf::getSprtGroup(int index)
{
    return slot->getEnemy()->getSprtGroup(index);
}

unsigned EnemyInf::getPlayerKey(unsigned mask)
{
    int pad = g_Input->getInputIndex(player);
    return PAD_HELD(pad, mask);
}

int *EnemyInf::findIntVar(int id)
{
    switch (id)
    {
    case -9985: return &data.params.i0;
    case -9984: return &data.params.i1;
    case -9983: return &data.params.i2;
    case -9982: return &data.params.i3;
    case -9949: return &slot->getEnemy()->stage.lifeLost;
    case -9948: return &slot->getEnemy()->stage.bombs;
    case -9947: return &slot->getEnemy()->stage.state40;
    case -9943:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.i0
                   : &data.params.i0;
    case -9942:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.i1
                   : &data.params.i1;
    case -9941:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.i2
                   : &data.params.i2;
    case -9940:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.i3
                   : &data.params.i3;
    case -9926: return &slot->getEnemy()->stage.params.i0;
    case -9925: return &slot->getEnemy()->stage.params.i1;
    case -9924: return &slot->getEnemy()->stage.params.i2;
    case -9923: return &slot->getEnemy()->stage.params.i3;
    case -9895: return &sharedValues[0];
    case -9894: return &sharedValues[1];
    case -9893: return &sharedValues[2];
    case -9892: return &sharedValues[3];
    default: return nullptr;
    }
}

float *EnemyInf::findFloatVar(int id)
{
    switch (id)
    {
    case -9981: return &data.params.f0;
    case -9980: return &data.params.f1;
    case -9979: return &data.params.f2;
    case -9978: return &data.params.f3;
    case -9935: return &data.params.f4;
    case -9934: return &data.params.f5;
    case -9933: return &data.params.f6;
    case -9932: return &data.params.f7;
    case -9939:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.f0
                   : &data.params.f0;
    case -9938:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.f1
                   : &data.params.f1;
    case -9937:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.f2
                   : &data.params.f2;
    case -9936:
        return slot->getEnemy()->getBoss(0)
                   ? &slot->getEnemy()->getBoss(0)->data.params.f3
                   : &data.params.f3;
    case -9922: return &slot->getEnemy()->stage.params.f0;
    case -9921: return &slot->getEnemy()->stage.params.f1;
    case -9920: return &slot->getEnemy()->stage.params.f2;
    case -9919: return &slot->getEnemy()->stage.params.f3;
    case -9918: return &slot->getEnemy()->stage.params.f4;
    case -9917: return &slot->getEnemy()->stage.params.f5;
    case -9916: return &slot->getEnemy()->stage.params.f6;
    case -9915: return &slot->getEnemy()->stage.params.f7;
    case -9995: return &data.motions[0].move.getPosition().x;
    case -9994: return &data.motions[0].move.getPosition().y;
    case -9993: return &data.motions[1].move.getPosition().x;
    case -9992: return &data.motions[1].move.getPosition().y;
    default: return nullptr;
    }
}

int EnemyInf::getValueInt(int id)
{
    switch (id)
    {
    case -10000: return int(g_GameRandom.Rand() & 0x7fffffff);
    case -9999: return int(g_GameRandom.GetRandFloat());
    case -9987: return int(g_GameRandom.GetRandSigned());
    case -9878: return g_GameRandom.Rand() % 2 ? -1 : 1;
    case -9997: return int(getPosition().x);
    case -9996: return int(getPosition().y);
    case -9995: return int(data.motions[0].move.GetX());
    case -9994: return int(data.motions[0].move.getPositionY());
    case -9993: return int(data.motions[1].move.GetX());
    case -9992: return int(data.motions[1].move.getPositionY());
    case -9991: return int(slot->getPlayer()->getPosition().x);
    case -9990: return int(slot->getPlayer()->getPosition().y);
    case -9988: return data.time.Get();
    case -9986: return data.flags.timedOut;
    case -9977: return int(data.absolute.GetX() - data.previous.GetX());
    case -9976:
        return int(data.absolute.getPositionY() - data.previous.getPositionY());
    case -9975: return int(data.motions[0].move.getVelocityX());
    case -9974: return int(data.motions[0].move.getVelocityY());
    case -9973: return int(data.motions[1].move.getVelocityX());
    case -9972: return int(data.motions[1].move.getVelocityY());
    case -9971: return int(float(data.motions[0].move.GetAngle()));
    case -9970: return int(float(data.motions[1].move.GetAngle()));
    case -9958: return int(data.absolute.VelocityAngle());
    case -9969: return int(data.motions[0].move.getSpeed());
    case -9968: return int(data.motions[1].move.getSpeed());
    case -9967: return int(data.motions[0].move.getRadius());
    case -9966: return int(data.motions[1].move.getRadius());
    case -9965: return int(slot->getPlayer()->getPosition().x);
    case -9964: return int(slot->getPlayer()->getPosition().y);
    case -9963: return int(slot->getEnemy()->getBoss(0)->getPosition().x);
    case -9962: return int(slot->getEnemy()->getBoss(0)->getPosition().y);
    case -9961: return data.sprites[0].sprite.getSprt()->getAnimScriptID();
    case -9959: return data.difficulty;
    case -9885: return g_GameData.getDifficulty();
    case -9954: return data.life.getHP();
    case -9953: return g_GameData.getDifficulty() == 0 ? 1 : 0;
    case -9952: return g_GameData.getDifficulty() == 1 ? 1 : 0;
    case -9951: return g_GameData.getDifficulty() == 2 ? 1 : 0;
    case -9950: return g_GameData.getDifficulty() == 3 ? 1 : 0;
    case -9949: return slot->getEnemy()->getLifeLost();
    case -9948: return slot->getEnemy()->getBombCount();
    case -9947: return slot->getEnemy()->getField40();
    case -9946: return slot->getEnemy()->getEnemyCount();
    case -9908: return slot->getEnemy()->getNum();
    case -9889: return slot->getEnemy()->getNumMarked();
    case -9945: return slot->getData()->getCharaType();
    case -9944:
        return int(
            getDistancePos(getPosition(), slot->getPlayer()->getPosition()));
    case -9874:
        return !getEnemy(0)->hasBoss()
                   ? -1
                   : int(getDistancePos(
                         getPosition(),
                         getEnemy(0)->getBossFirst()->getPosition()));
    case -9931: return slot->getEnemy()->getLastID();
    case -9930: return slot->getData()->getPower();
    case -9927: return !g_Game->isReplay() && isGameStart();
    case -9943:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.i0
                   : 0;
    case -9942:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.i1
                   : 0;
    case -9941:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.i2
                   : 0;
    case -9940:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.i3
                   : 0;
    case -9939:
        return slot->getEnemy()->getBoss(0)
                   ? int(slot->getEnemy()->getBoss(0)->data.params.f0)
                   : 0;
    case -9938:
        return slot->getEnemy()->getBoss(0)
                   ? int(slot->getEnemy()->getBoss(0)->data.params.f1)
                   : 0;
    case -9937:
        return slot->getEnemy()->getBoss(0)
                   ? int(slot->getEnemy()->getBoss(0)->data.params.f2)
                   : 0;
    case -9936:
        return slot->getEnemy()->getBoss(0)
                   ? int(slot->getEnemy()->getBoss(0)->data.params.f3)
                   : 0;
    case -9911:
        return slot->getEnemy()->getBoss(0)
                   ? int(slot->getEnemy()
                             ->getBoss(0)
                             ->data.absolute.VelocityAngle())
                   : 0;
    case -9910:
        return slot->getEnemy()->getBoss(0) ? int(slot->getEnemy()
                                                      ->getBoss(0)
                                                      ->data.motions[0]
                                                      .move.getSpeed())
                                            : 0;
    case -9909: return data.parent.getID();
    case -9985: return data.params.i0;
    case -9984: return data.params.i1;
    case -9983: return data.params.i2;
    case -9982: return data.params.i3;
    case -9981: return int(data.params.f0);
    case -9980: return int(data.params.f1);
    case -9979: return int(data.params.f2);
    case -9978: return int(data.params.f3);
    case -9935: return int(data.params.f4);
    case -9934: return int(data.params.f5);
    case -9933: return int(data.params.f6);
    case -9932: return int(data.params.f7);
    case -9926: return slot->getEnemy()->stage.params.i0;
    case -9925: return slot->getEnemy()->stage.params.i1;
    case -9924: return slot->getEnemy()->stage.params.i2;
    case -9923: return slot->getEnemy()->stage.params.i3;
    case -9922: return int(slot->getEnemy()->stage.params.f0);
    case -9921: return int(slot->getEnemy()->stage.params.f1);
    case -9920: return int(slot->getEnemy()->stage.params.f2);
    case -9919: return int(slot->getEnemy()->stage.params.f3);
    case -9918: return int(slot->getEnemy()->stage.params.f4);
    case -9917: return int(slot->getEnemy()->stage.params.f5);
    case -9916: return int(slot->getEnemy()->stage.params.f6);
    case -9915: return int(slot->getEnemy()->stage.params.f7);
    case -9914: return data.id.getID();
    case -9907: return g_GameData.getStageCard();
    case -9957: return 1;
    case -9906: return data.flags.mirrored;
    case -9905: return g_GameData.getPhase();
    case -9904: return getGamePlayData()->getTotalMisses();
    case -9899: return g_ExtraGalleryMode;
    case -9898: return slot->getBullet()->getNumUsed();
    case -9897: return 0;
    case -9896: return slot->getEnemy()->stateE0;
    case -9895: return sharedValues[0];
    case -9894: return sharedValues[1];
    case -9893: return sharedValues[2];
    case -9892: return sharedValues[3]; break;
    case -9887: return slot->getEnemy()->stage.state30;
    case -9886: return slot->getEnemy()->stage.state34;
    case -9884: return int(getPlayer(1 - player)->getPosition().x);
    case -9883: return int(getPlayer(1 - player)->getPosition().y);
    case -9882: return player;
    case -9881: return getCharaData(0)->getStonePower();
    case -9880: return getCharaData(0)->GetMainStone() / 2;
    case -9879: return data.flags.inField;
    case -9877: return getBullet(0)->getNumUsed();
    case -9876: return getCard(0)->isActive();
    case -9875: return getEnemy(0)->hasBoss();
    }
    return 0;
}

float EnemyInf::getValueFloat(int id)
{
    switch (id)
    {
    case -10000: return float(g_GameRandom.Rand() & 0x7fffffff);
    case -9999: return g_GameRandom.GetRandFloat();
    case -9987: return g_GameRandom.GetRandSigned();
    case -9878: return g_GameRandom.Rand() % 2 ? -1.f : 1.f;
    case -9998: return g_GameRandom.GetRandSigned() * PI;
    case -9997: return getPosition().x;
    case -9996: return getPosition().y;
    case -9995: return data.motions[0].move.GetX();
    case -9994: return data.motions[0].move.getPositionY();
    case -9993: return data.motions[1].move.GetX();
    case -9992: return data.motions[1].move.getPositionY();
    case -9991: return slot->getPlayer()->getPosition().x;
    case -9990: return slot->getPlayer()->getPosition().y;
    case -9989: return slot->getPlayer()->getAim(getPosition());
    case -9988: return data.time.GetFloat();
    case -9986: return float(data.flags.timedOut);
    case -9985: return float(data.params.i0);
    case -9984: return float(data.params.i1);
    case -9983: return float(data.params.i2);
    case -9982: return float(data.params.i3);
    case -9981: return data.params.f0;
    case -9980: return data.params.f1;
    case -9979: return data.params.f2;
    case -9978: return data.params.f3;
    case -9935: return data.params.f4;
    case -9934: return data.params.f5;
    case -9933: return data.params.f6;
    case -9932: return data.params.f7;
    case -9943:
        return slot->getEnemy()->getBoss(0)
                   ? float(slot->getEnemy()->getBoss(0)->data.params.i0)
                   : 0.f;
    case -9942:
        return slot->getEnemy()->getBoss(0)
                   ? float(slot->getEnemy()->getBoss(0)->data.params.i1)
                   : 0.f;
    case -9941:
        return slot->getEnemy()->getBoss(0)
                   ? float(slot->getEnemy()->getBoss(0)->data.params.i2)
                   : 0.f;
    case -9940:
        return slot->getEnemy()->getBoss(0)
                   ? float(slot->getEnemy()->getBoss(0)->data.params.i3)
                   : 0.f;
    case -9939:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.f0
                   : 0.f;
    case -9938:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.f1
                   : 0.f;
    case -9937:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.f2
                   : 0.f;
    case -9936:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.params.f3
                   : 0.f;
    case -9911:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->data.absolute.VelocityAngle()
                   : 0.f;
    case -9910:
        return slot->getEnemy()->getBoss(0) ? slot->getEnemy()
                                                  ->getBoss(0)
                                                  ->data.motions[0]
                                                  .move.getSpeed()
                                            : 0.f;
    case -9977: return data.absolute.GetX() - data.previous.GetX();
    case -9976:
        return data.absolute.getPositionY() - data.previous.getPositionY();
    case -9975: return data.motions[0].move.getVelocityX();
    case -9974: return data.motions[0].move.getVelocityY();
    case -9973: return data.motions[1].move.getVelocityX();
    case -9972: return data.motions[1].move.getVelocityY();
    case -9971: return float(data.motions[0].move.GetAngle());
    case -9970: return float(data.motions[1].move.GetAngle());
    case -9958: return data.absolute.VelocityAngle();
    case -9969: return data.motions[0].move.getSpeed();
    case -9968: return data.motions[1].move.getSpeed();
    case -9967: return data.motions[0].move.getRadius();
    case -9966: return data.motions[1].move.getRadius();
    case -9965: return slot->getPlayer()->getPosition().x;
    case -9964: return slot->getPlayer()->getPosition().y;
    case -9963:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->getPosition().x
                   : 0.f;
    case -9962:
        return slot->getEnemy()->getBoss(0)
                   ? slot->getEnemy()->getBoss(0)->getPosition().y
                   : 128.f;
    case -9959: return float(data.difficulty);
    case -9885: return float(g_GameData.getDifficulty());
    case -9957: return 1;
    case -9956:
        return slot->getPlayer()->getAim(data.motions[0].move.getPosition());
    case -9955:
        return slot->getPlayer()->getAim(data.motions[1].move.getPosition());
    case -9954: return float(data.life.getHP());
    case -9953: return g_GameData.getDifficulty() == 0 ? 1.f : 0.f;
    case -9952: return g_GameData.getDifficulty() == 1 ? 1.f : 0.f;
    case -9951: return g_GameData.getDifficulty() == 2 ? 1.f : 0.f;
    case -9950: return g_GameData.getDifficulty() == 3 ? 1.f : 0.f;
    case -9949: return float(slot->getEnemy()->getLifeLost());
    case -9948: return float(slot->getEnemy()->getBombCount());
    case -9947: return float(slot->getEnemy()->getField40());
    case -9946: return float(slot->getEnemy()->getEnemyCount());
    case -9908: return float(slot->getEnemy()->getNum());
    case -9945: return float(slot->getData()->getCharaType());
    case -9944:
        return getDistancePos(getPosition(), slot->getPlayer()->getPosition());
    case -9874:
        return !getEnemy(0)->hasBoss()
                   ? -1.f
                   : getDistancePos(getPosition(),
                                    getEnemy(0)->getBossFirst()->getPosition());
    case -9931: return float(slot->getEnemy()->getLastID());
    case -9930: return float(slot->getData()->getPower());
    case -9927: return float(!g_Game->isReplay()) && isGameStart();
    case -9909: return float(data.parent.getID());
    case -9926: return float(slot->getEnemy()->stage.params.i0);
    case -9925: return float(slot->getEnemy()->stage.params.i1);
    case -9924: return float(slot->getEnemy()->stage.params.i2);
    case -9923: return float(slot->getEnemy()->stage.params.i3);
    case -9922: return slot->getEnemy()->stage.params.f0;
    case -9921: return slot->getEnemy()->stage.params.f1;
    case -9920: return slot->getEnemy()->stage.params.f2;
    case -9919: return slot->getEnemy()->stage.params.f3;
    case -9918: return slot->getEnemy()->stage.params.f4;
    case -9917: return slot->getEnemy()->stage.params.f5;
    case -9916: return slot->getEnemy()->stage.params.f6;
    case -9915: return slot->getEnemy()->stage.params.f7;
    case -9914: return float(data.id.getID());
    case -9907: return float(g_GameData.getStageCard());
    case -9906: return float(data.flags.mirrored);
    case -9905: return float(g_GameData.getPhase());
    case -9899: return float(g_ExtraGalleryMode);
    case -9898: return float(slot->getBullet()->getNumUsed());
    case -9887: return float(slot->getEnemy()->stage.state30);
    case -9886: return float(slot->getEnemy()->stage.state34);
    case -9884: return getPlayer(1 - player)->getPosition().x;
    case -9883: return getPlayer(1 - player)->getPosition().y;
    case -9882: return float(player);
    case -9881: return float(getCharaData(0)->getStonePower());
    case -9880: return float(getCharaData(0)->GetMainStone()) / 2;
    case -9879: return float(data.flags.inField);
    case -9877: return float(getBullet(0)->getNumUsed());
    case -9876: return float(getCard(0)->isActive());
    case -9875: return float(getEnemy(0)->hasBoss());
    }
    return 0;
}

int EnemyDataInf::ExecAnim()
{
    unsigned i = getValueI(0);
    int script = getValueI(1);
    if (sprites.size() < i + 1)
        sprites.resize(i + 1);
    sprites[i].sprite.setErase();
    if (script >= 0)
    {
        sprites[i].sprite =
            slot->getEnemy()
                ->getSprtGroup(spriteGroup)
                ->startSprt(nullptr, getValueI(1), layer + 7);
        if (!i)
        {
            mainScript = getValueI(1);
            mainGroup = spriteGroup;
        }
        auto spr = sprites[i].sprite.getSprt();
        if (!i)
        {
            spriteSize.x = spr->getSprtHeight();
            spriteSize.y = spr->getSprtWidth();
        }
        if (flags.script.hidden)
            sprites[i].sprite.setHidden();
    }
    return 0;
}

void EnemyDataInf::ExecAnimCommand()
{
    auto cmd = owner->getOp();
    unsigned i = getValueI(0);
    if (sprites.size() < i + 1)
        sprites.resize(i + 1);
    auto spr = sprites[i].sprite.getSprt();
    if (!spr)
        return;
    switch (cmd->code)
    {
    case 319:
        spr->setRotateZ(getValueF(1));
        break;
    case 329:
        spr->setScale(getValueF(1), getValueF(2));
        break;
    case 335:
        spr->setScale2(getValueF(1), getValueF(2));
        break;
    case 330:
        spr->setInterpScale(getValueI(1), getValueI(2), getValueF(3),
                            getValueF(4));
        break;
    case 325:
        spr->setRGB(BYTE(getValueI(1)), BYTE(getValueI(2)), BYTE(getValueI(3)));
        break;
    case 326: {
        RGBColor color;
        color.r = BYTE(getValueI(3));
        color.g = BYTE(getValueI(4));
        color.b = BYTE(getValueI(5));
        spr->setInterpColor(getValueI(1), getValueI(2), color);
        break;
    }
    case 327:
        spr->setRGBA_A(BYTE(getValueI(1)));
        break;
    case 328:
        spr->setInterpAlpha(getValueI(1), getValueI(2), BYTE(getValueI(3)));
        break;
    case 331:
        spr->setRGBA_A2(BYTE(getValueI(1)));
        break;
    case 332:
        spr->setInterpAlpha2(getValueI(1), getValueI(2), BYTE(getValueI(3)));
        break;
    case 333: {
        float x = getValueF(3);
        float y = getValueF(4);
        spr->setInterpPosition(getValueI(1), getValueI(2), spr->getOrigin(),
                               {x, y, 0});
        break;
    }
    case 336:
        spr->setPriority(getValueI(1));
        break;
    case 337:
        spr->setBlendMode(getValueI(1));
        break;
    }
}

int EnemyDataInf::ExecEnemy()
{
    if (slot->getEnemy()->getEnemyCount() >= slot->getEnemy()->GetLimit())
        return 0;
    const auto *cmd = owner->getOp();
    int first = (cmd->i[0] + 4) / 4;
    EnemySpawnInf info;
    info.position.x = getValueF(1, cmd->f[first]);
    info.position.y = getValueF(2, cmd->f[first + 1]);
    if (cmd->code == 300 || cmd->code == 309 || cmd->code == 321 ||
        cmd->code == 311 || cmd->code == 304)
    {
        info.position.x += absolute.GetX();
        info.position.y += absolute.getPositionY();
    }
    if (cmd->code == 311 || cmd->code == 304 || cmd->code == 312 ||
        cmd->code == 305)
        info.mirror = 1;
    if (flags.mirrored)
    {
        info.position.x *= -1;
        info.mirror ^= 1;
    }
    info.life = getValueI(3, cmd->i[first + 2]);
    info.value = getValueI(4, cmd->i[first + 3]);
    info.item = ItemType(getValueI(5, cmd->i[first + 4]));
    info.params = params;
    info.parent = owner->getID();
    slot->getEnemy()->Spawn((const char *)&cmd->i[1], info,
                            flags.linkChildren ? owner : nullptr);
    return 0;
}

int EnemyDataInf::SlowField()
{
    auto spr = sprites[0].sprite.getSprt();
    float w = spr->getSprtScaleW();
    float h = spr->getSprtScaleH();
    float angle = spr->getSprtAngle();
    for (auto item : slot->getBullet()->getList())
    {
        auto bullet = item->getData();
        if (isHitRectCircle(getPosition().x, getPosition().y, w, h, angle,
                            bullet->getPosition().x, bullet->getPosition().y,
                            6))
        {
            bullet->setVelocityScale(params.f0);
            bullet->GetSprite()->setColor(0xffa05000);
            bullet->setNoCancel();
        }
    }
    if (isHitRectCircle(getPosition().x, getPosition().y, w, h, angle,
                        slot->getPlayer()->getPosition().x,
                        slot->getPlayer()->getPosition().y, 10))
        getPlayer(0)->setBombSpeed(params.f0);
    return 0;
}

int EnemyDataInf::ResetField()
{
    for (auto item : slot->getBullet()->getList())
    {
        auto bullet = item->getData();
        bullet->setVelocityScale(1);
        bullet->GetSprite()->setColor(0xffffffff);
        bullet->resetProtection();
    }
    getPlayer(0)->setBombSpeed(1);
    return 0;
}

std::pair<EtamaEmitterInf *, EtamaArgInf *> EnemyDataInf::getEtamaEdit(
    unsigned index)
{
    DebugAllocator<EtamaArgInf> allocator;
    if (unsigned(std::distance(emitters.begin(), emitters.end())) <
        index + 1)
        emitters.resize(index + 1);
    auto it = emitters.begin();
    std::advance(it, index);
    auto shot = &*it;
    if (shot->pattern == nullptr || shot->pattern.use_count() > 1)
    {
        if (shot->pattern != nullptr)
            shot->pattern = std::allocate_shared<EtamaArgInf>(
                allocator, *shot->pattern.get());
        else
            shot->pattern = std::allocate_shared<EtamaArgInf>(allocator);
    }
    auto arg = shot->pattern.get();
    return {shot, arg};
}

std::pair<EtamaEmitterInf *, EtamaArgInf *> EnemyDataInf::getEtamaRead(
    unsigned index)
{
    DebugAllocator<EtamaArgInf> allocator;
    if (unsigned(std::distance(emitters.begin(), emitters.end())) <
        index + 1)
        emitters.resize(index + 1);
    auto it = emitters.begin();
    std::advance(it, index);
    auto shot = &*it;
    if (shot->pattern == nullptr)
        shot->pattern = std::allocate_shared<EtamaArgInf>(allocator);
    auto arg = shot->pattern.get();
    return {shot, arg};
}

int EnemyInf::Exec()
{
    return data.Exec();
}

int EnemyDataInf::Exec()
{
    auto cmd = owner->getOp();
    int arg0;
    switch (cmd->code)
    {
    case 309:
    case 310:
    case 311:
    case 312:
        if (slot->getEnemy()->getBoss(0))
            break;
        [[fallthrough]];
    case 300:
    case 301:
    case 304:
    case 305:
    case 321:
        ExecEnemy();
        break;
    case 341:
        flags.linkChildren = 1;
        break;
    case 342:
        flags.linkChildren = 0;
        break;
    case 343:
        flags.followParent = getValueI(0);
        break;
    case 302:
        spriteGroup = getValueI(0);
        break;
    case 424:
        flags.mirrored = getValueI(0);
        break;
    case 623:
        slot->getEnemy()->setHideTimer(getValueI(0));
        break;
    case 546:
        layer = getValueI(0);
        break;
    case 547:
        hitSound = getValueI(0);
        break;
    case 630:
        arg0 = getValueI(0);
        g_GameData.addScore(arg0);
        slot->getSmallScore()->New(getPosition(), arg0, 0xffffffff);
        break;
    case 303:
        ExecAnim();
        break;
    case 320:
        arg0 = getValueI(0);
        sprites[arg0].offset.x = getValueF(1);
        sprites[arg0].offset.y = getValueF(2);
        sprites[arg0].offset.z = 0;
        break;
    case 319:
    case 325:
    case 326:
    case 327:
    case 328:
    case 329:
    case 330:
    case 331:
    case 332:
    case 333:
    case 335:
    case 336:
    case 337:
        ExecAnimCommand();
        break;
    case 560:
        if (owner->Die())
            return 1;
        break;
    case 323:
        deathGroup = getValueI(0);
        deathScript = getValueI(1);
        break;
    case 555:
        if (deathSound >= 0)
            g_Sound.Play(deathSound, absolute.GetX());
        if (deathScript >= 0)
        {
            float angle;
            if (getDistanceSqPos(offset, getPosition()) < .2f * .2f)
                angle = -PI / 2;
            else
                angle = getRelativeAngle(offset, getPosition());
            slot->getEnemy()
                ->getSprtGroup(deathGroup)
                ->sprtNew(nullptr, deathScript, getPosition(), angle,
                          LAYER_INGAME_EFFECT_DEATH_START, nullptr);
        }
        break;
    case 322:
        sprites[getValueI(0)].index = getValueI(1);
        break;
    case 548:
        g_Front->startLogo();
        break;
    case 338: {
        FVector pos(getValueF(2), getValueF(3), 0);
        pos += getPosition();
        slot->getEffect()->addSprite(slot->getEnemy()
                                         ->getSprtGroup(getValueI(0))
                                         ->startSprt(nullptr, getValueI(1),
                                                     pos, getValueF(4), -1,
                                                     nullptr));
        break;
    }
    case 307:
        slot->getEffect()->addSprite(slot->getEnemy()
                                         ->getSprtGroup(getValueI(0))
                                         ->startSprt(nullptr, getValueI(1),
                                                     getPosition(), 0, -1,
                                                     nullptr));
        break;
    case 314:
        slot->getEffect()->addSprite(slot->getEnemy()
                                         ->getSprtGroup(getValueI(0))
                                         ->sprtNew(nullptr, getValueI(1),
                                                   getPosition(), 0, -1,
                                                   nullptr));
        break;
    case 308: {
        int group = getValueI(0);
        auto effect = slot->getEnemy()->getSprtGroup(group)->startSprt(
            nullptr, getValueI(1));
        slot->getEffect()->addSprite(effect);
        break;
    }
    case 339: {
        int group = getValueI(0);
        auto effect = slot->getEnemy()->getSprtGroup(group)->startSprt(
            nullptr, getValueI(1));
        slot->getEffect()->addSprite(effect);
        auto spr = effect.getSprt();
        for (int i = 0; i < getValueI(2); ++i)
            spr->anim();
        break;
    }
    case 315: {
        SprtID effect;
        effect = slot->getEnemy()
                     ->getSprtGroup(getValueI(0))
                     ->startSprt(nullptr, getValueI(1), getPosition(), 0, -1,
                                 nullptr);
        if (auto spr = effect.getSprt())
        {
            spr->setWorld(getPosition());
            spr->setRotateZ(getValueF(2));
        }
        slot->getEffect()->addSprite(effect);
        break;
    }
    case 334:
        slot->getEffect()->RegisterEffect(getValueI(0), &getPosition(),
                                          nullptr);
        break;
    case 306: {
        unsigned i = getValueI(0);
        int script = getValueI(1);
        if (sprites.size() < i + 1)
            sprites.resize(i + 1);
        sprites[i].sprite.setErase();
        sprites[i].sprite = slot->getEnemy()
                                ->getSprtGroup(spriteGroup)
                                ->startSprt(nullptr, script, layer + 7);
        auto spr = sprites[i].sprite.getSprt();
        if (!i)
        {
            spriteSize.x = spr->getSprtHeight();
            spriteSize.y = spr->getSprtWidth();
        }
        if (flags.script.hidden)
            sprites[i].sprite.setHidden();
        if (!i)
        {
            flags.directional = 1;
            directionScript = script;
            facing = 0;
            mainScript = script;
            mainGroup = spriteGroup;
        }
        break;
    }
    case 318:
        sprites[0].sprite.setErase();
        sprites[0].sprite =
            slot->getEnemy()
                ->getSprtGroup(spriteGroup)
                ->startSprt(nullptr, directionScript, layer + 7);
        facing = 0;
        mainScript = directionScript;
        mainGroup = spriteGroup;
        flags.directional = 0;
        break;
    case 313: {
        unsigned i = getValueI(0);
        if (sprites.size() < i + 1)
            sprites.resize(i + 1);
        sprites[i].sprite.setErase();
        sprites[i].sprite =
            slot->getEnemy()
                ->getSprtGroup(spriteGroup)
                ->startSprt(nullptr, directionScript + 5, layer + 7);
        auto spr = sprites[i].sprite.getSprt();
        if (!i)
        {
            spriteSize.x = spr->getSprtHeight();
            spriteSize.y = spr->getSprtWidth();
        }
        if (flags.script.hidden)
            sprites[i].sprite.setHidden();
        break;
    }
    case 316: {
        unsigned i = getValueI(0);
        int shift = getValueI(1);
        if (sprites.size() < i + 1)
            sprites.resize(i + 1);
        sprites[i].sprite.setErase();
        if (shift >= 0)
            sprites[i].sprite =
                slot->getEnemy()
                    ->getSprtGroup(spriteGroup)
                    ->startSprt(nullptr, directionScript + 5 + shift,
                                     layer + 7);
        else
            sprites[i].sprite =
                slot->getEnemy()
                    ->getSprtGroup(spriteGroup)
                    ->startSprt(nullptr, directionScript, layer + 7);
        auto spr = sprites[i].sprite.getSprt();
        if (!i)
        {
            spriteSize.x = spr->getSprtHeight();
            spriteSize.y = spr->getSprtWidth();
        }
        if (flags.script.hidden)
            sprites[i].sprite.setHidden();
        break;
    }
    case 317: {
        unsigned index = getValueI(0);
        sprites[index].sprite.sendInterrupt(short(getValueI(1)));
        break;
    }
    case 427:
        for (int i = 0; i < int(motions.size()) - 1; ++i)
            motions[0].move, getPosition() += motions[i + 1].move,
                getPosition();
        motions.resize(1);
        motions[0].move.SetPosition(zeroVector);
        motions[0].move.setVelocity(zeroVector);
        motions[0].move.setLinear();
        break;
    case 448:
        motionIndex = getValueI(0);
        break;
    case 400:
    case 402: {
        unsigned index = cmd->code == 400 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float x = getValueF(0);
        float y = getValueF(1);
        if (x > -999999.)
            move.SetX(x);
        if (y > -999999.)
            move.setPosY(y);
        move.setLinear();
        RunMoveSum();
        break;
    }
    case 416:
    case 417: {
        unsigned index = cmd->code == 416 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        move.getPosition().x += getValueF(0);
        move.getPosition().y += getValueF(1);
        move.getPosition().z += getValueF(2);
        RunMoveSum();
        break;
    }
    case 401:
    case 403:
    case 436:
    case 437: {
        unsigned index = cmd->code != 401 && cmd->code != 436 ? 1 : motionIndex;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &change = motions[index].motion;
        float x = getValueF(2);
        float y = getValueF(3);
        if (getValueI(0) <= 0)
        {
            change.Init();
            break;
        }
        if (cmd->code == 436 || cmd->code == 437)
        {
            if (!isMirror())
                x = move.GetX() + x;
            else
                x = move.GetX() - x;
            y = move.getPositionY() + y;
        }
        change.setLength(getValueI(0));
        change.setStartSpeed(zeroVector);
        change.setDestSpeed(zeroVector);
        change.setType(getValueI(1));
        change.setStart(move.getPosition());
        FVector target(x > -999999. ? x : move.GetX(),
                       y > -999999. ? y : move.getPositionY(), 0);
        change.setDest(target);
        change.start();
        move.setLinear();
        break;
    }
    case 434:
    case 435:
    case 438:
    case 439: {
        unsigned index = cmd->code != 434 && cmd->code != 438 ? 1 : motionIndex;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &change = motions[index].motion;
        float x = getValueF(3);
        float y = getValueF(4);
        if (getValueI(0) <= 0)
        {
            change.Init();
            break;
        }
        if (cmd->code == 438 || cmd->code == 439)
        {
            if (!isMirror())
                x = move.GetX() + x;
            else
                x = move.GetX() - x;
            y = move.getPositionY() + y;
        }
        change.setLength(getValueI(0));
        change.setStartSpeed(zeroVector);
        change.setDestSpeed(zeroVector);
        change.setType(0, getValueI(1));
        change.setType(1, getValueI(2));
        change.setStart(move.getPosition());
        FVector target(x > -999999. ? x : move.GetX(),
                       y > -999999. ? y : move.getPositionY(), 0);
        change.setDest(target);
        change.start();
        move.setLinear();
        break;
    }
    case 425:
    case 426: {
        unsigned index = cmd->code == 425 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &change = motions[index].motion;
        float x = getValueF(3);
        float y = getValueF(4);
        FVector begin, end;
        begin.x = getValueF(1);
        begin.y = getValueF(2);
        begin.z = 0;
        end.x = getValueF(5);
        end.y = getValueF(6);
        end.z = 0;
        change.setLength(getValueI(0));
        change.setStartSpeed(begin);
        change.setDestSpeed(end);
        change.setType(INTERP_HERMITE);
        change.setStart(move.getPosition());
        FVector target(x > -999999. ? x : move.GetX(),
                       y > -999999. ? y : move.getPositionY(), 0);
        change.setDest(target);
        change.start();
        move.setLinear();
        break;
    }
    case 404:
    case 406:
    case 428:
    case 430: {
        unsigned index = cmd->code != 404 && cmd->code != 428 ? 1 : motionIndex;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float angle = getValueF(0);
        float speed = getValueF(1);
        if (angle > -999999.)
        {
            if (isMirror() && (cmd->code == 404 || cmd->code == 406))
                angle =
                    normalizeAngle(-normalizeAngle(angle - PI / 2) + PI / 2);
            move.setRotation(angle);
        }
        if (speed > -999999.)
            move.setSpeed(speed);
        move.setLinear();
        break;
    }
    case 405:
    case 407:
    case 429:
    case 431: {
        unsigned index = cmd->code != 405 && cmd->code != 429 ? 1 : motionIndex;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &angle = motions[index].angle;
        auto &speed = motions[index].speed;
        float a = getValueF(2);
        float v = getValueF(3);
        Vector2 to;
        if (getValueI(0) <= 0)
        {
            angle.Init();
            speed.Init();
            break;
        }
        int mode = getValueI(1);
        if (mode != INTERP_ADD)
        {
            to.x =
                a > -999999.
                    ? isMirror() && (cmd->code == 405 || cmd->code == 407)
                          ? normalizeAngle(-normalizeAngle(a - PI / 2) + PI / 2)
                          : a
                    : float(move.GetAngle());
            to.y = v > -999999. ? v : move.getSpeed();
        }
        else
        {
            to.x = a > -999999.
                       ? isMirror() && (cmd->code == 405 || cmd->code == 407)
                             ? -a
                             : a
                       : 0;
            to.y = v > -999999. ? v : 0;
        }
        Vector2 from(move.GetAngle(), move.getSpeed());
        if (fabsf(from.x - to.x) >= PI)
        {
            if (to.x > from.x)
                from.x += PI * 2;
            else
                to.x += PI * 2;
        }
        int frames = getValueI(0);
        angle.start(frames, mode, from.x, to.x);
        speed.start(frames, mode, from.y, to.y);
        move.setLinear();
        break;
    }
    case 440:
    case 442: {
        unsigned index = cmd->code == 440 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float angle = getValueF(0);
        if (isMirror())
            angle = normalizeAngle(-normalizeAngle(angle - PI / 2) + PI / 2);
        move.setRotation(angle);
        move.setLinear();
        break;
    }
    case 441:
    case 443: {
        unsigned index = cmd->code == 441 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &change = motions[index].angle;
        float angle = getValueF(2);
        if (getValueI(0) <= 0)
        {
            change.Init();
            break;
        }
        int mode = getValueI(1);
        if (mode != INTERP_ADD)
            angle = angle > -999999.
                        ? isMirror() && (cmd->code == 441 || cmd->code == 443)
                              ? normalizeAngle(-normalizeAngle(angle - PI / 2) +
                                               PI / 2)
                              : angle
                        : float(move.GetAngle());
        else
            angle = angle > -999999.
                        ? isMirror() && (cmd->code == 441 || cmd->code == 443)
                              ? -angle
                              : angle
                        : 0;
        float start = move.GetAngle();
        angle = subAngle(angle, start) + start;
        change.start(getValueI(0), mode, start, angle);
        move.setLinear();
        break;
    }
    case 444:
    case 446: {
        unsigned index = cmd->code == 444 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float speed = getValueF(0);
        if (speed > -999999.)
            move.setSpeed(speed);
        move.setLinear();
        break;
    }
    case 445:
    case 447: {
        unsigned index = cmd->code == 445 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &change = motions[index].speed;
        float speed = getValueF(2);
        float start = move.getSpeed();
        if (getValueI(0) <= 0)
        {
            change.Init();
            break;
        }
        int mode = getValueI(1);
        if (mode != INTERP_ADD)
            speed = speed > -999999. ? speed : move.getSpeed();
        else
            speed = speed > -999999. ? speed : 0;
        change.start(getValueI(0), mode, start, speed);
        move.setLinear();
        break;
    }
    case 408:
    case 410: {
        unsigned index = cmd->code == 408 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float angle = getValueF(0);
        float angularSpeed = getValueF(1);
        float radius = getValueF(2);
        float radialSpeed = getValueF(3);
        if (!move.isCircle())
            move.setVelocity(move.getPosition());
        if (angle > -999999.)
            move.setRotation(angle);
        if (angularSpeed > -999999.)
            move.setSpeed(angularSpeed);
        if (radius > -999999.)
            move.setRadius(radius);
        if (radialSpeed > -999999.)
            move.setRadialSpeed(radialSpeed);
        move.setCircle();
        move.UpdatePositionFromCenter();
        RunMoveSum();
        break;
    }
    case 409:
    case 411: {
        unsigned index = cmd->code == 409 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &speed = motions[index].speed;
        auto &orbit = motions[index].orbit;
        float angularSpeed = getValueF(2);
        float radius = getValueF(3);
        float radialSpeed = getValueF(4);
        Vector2 speedTo(0, angularSpeed > -999999. ? angularSpeed : move.getSpeed());
        Vector2 speedFrom(0, move.getSpeed());
        Vector2 to(radius > -999999. ? radius : move.getRadius(),
                   radialSpeed > -999999. ? radialSpeed : move.getRadialSpeed());
        Vector2 from(move.getRadius(), move.getRadialSpeed());
        int frames = getValueI(0);
        int mode = getValueI(1);
        if (frames <= 0)
        {
            speed.Init();
            orbit.Init();
            break;
        }
        speed.setLength(frames);
        speed.setStartSpeed(0);
        speed.setDestSpeed(0);
        speed.setType(mode);
        speed.setStart(speedFrom.y);
        speed.setDest(speedTo.y);
        speed.start();
        orbit.setLength(frames);
        orbit.setStartSpeed(zeroVector2);
        orbit.setDestSpeed(zeroVector2);
        orbit.setType(mode);
        orbit.setStart(from);
        orbit.setDest(to);
        orbit.start();
        move.setCircle();
        move.UpdatePositionFromCenter();
        RunMoveSum();
        break;
    }
    case 418:
    case 419: {
        unsigned index = cmd->code == 418 ? 0 : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float x = getValueF(0);
        float y = getValueF(1);
        if (x > -999999.)
            move.setVectorX(x);
        if (y > -999999.)
            move.setVectorY(y);
        move.UpdatePositionFromCenter();
        RunMoveSum();
        break;
    }
    case 420:
    case 422: {
        unsigned index = cmd->code == 420 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        float angle = getValueF(0);
        float angularSpeed = getValueF(1);
        float radius = getValueF(2);
        float radialSpeed = getValueF(3);
        float axis = getValueF(4);
        float aspect = getValueF(5);
        if (!move.isCircle())
            move.setVelocity(move.getPosition());
        if (angle > -999999.)
            move.setRotation(angle);
        if (angularSpeed > -999999.)
            move.setSpeed(angularSpeed);
        if (radius > -999999.)
            move.setRadius(radius);
        if (radialSpeed > -999999.)
            move.setRadialSpeed(radialSpeed);
        if (axis > -999999.)
            move.setEllipseAngle(axis);
        if (aspect > -999999.)
            move.SetAspect(aspect);
        move.setCircle();
        move.setEllipseMode();
        move.UpdatePositionFromCenter();
        RunMoveSum();
        break;
    }
    case 421:
    case 423: {
        unsigned index = cmd->code == 421 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &speed = motions[index].speed;
        auto &orbit = motions[index].orbit;
        auto &ellipse = motions[index].ellipse;
        float angularSpeed = getValueF(2);
        float radius = getValueF(3);
        float radialSpeed = getValueF(4);
        float axis = getValueF(5);
        float aspect = getValueF(6);
        Vector2 speedTo(0, angularSpeed > -999999. ? angularSpeed : move.getSpeed());
        Vector2 speedFrom(0, move.getSpeed());
        Vector2 to(radius > -999999. ? radius : move.getRadius(),
                   radialSpeed > -999999. ? radialSpeed : move.getRadialSpeed());
        Vector2 from(move.getRadius(), move.getRadialSpeed());
        Vector2 axesTo(axis > -999999. ? axis : move.getEllipseAngle(),
                       aspect > -999999. ? aspect : move.getEllipseAspect());
        Vector2 axesFrom(move.getEllipseAngle(), move.getEllipseAspect());
        int frames = getValueI(0);
        int mode = getValueI(1);
        if (frames <= 0)
        {
            speed.Init();
            orbit.Init();
            ellipse.Init();
            break;
        }
        speed.setLength(frames);
        speed.setStartSpeed(0);
        speed.setDestSpeed(0);
        speed.setType(mode);
        speed.setStart(speedFrom.y);
        speed.setDest(speedTo.y);
        speed.start();
        orbit.setLength(frames);
        orbit.setStartSpeed(zeroVector2);
        orbit.setDestSpeed(zeroVector2);
        orbit.setType(mode);
        orbit.setStart(from);
        orbit.setDest(to);
        orbit.start();
        ellipse.setLength(frames);
        ellipse.setStartSpeed(zeroVector2);
        ellipse.setDestSpeed(zeroVector2);
        ellipse.setType(mode);
        ellipse.setStart(axesFrom);
        ellipse.setDest(axesTo);
        ellipse.start();
        move.setVelocity(move.getPosition());
        move.setCircle();
        move.setEllipseMode();
        move.UpdatePositionFromCenter();
        RunMoveSum();
        break;
    }
    case 412:
    case 413: {
        unsigned index = cmd->code == 412 ? motionIndex : 1;
        if (index >= motions.size())
            motions.resize(index + 1);
        auto &move = motions[index].move;
        auto &angle = motions[index].angle;
        auto &speed = motions[index].speed;
        Vector2 to;
        float a;
        if (getPosition().x < range.x - range.z / 4)
        {
            a = g_GameRandom.GetRandAngle() / 3;
        }
        else if (getPosition().x > range.z / 4 + range.x)
        {
            a = normalizeAngle(g_GameRandom.GetRandAngle() / 3 + PI);
        }
        else if (getPosition().x < slot->getPlayer()->getPosition().x)
        {
            a = g_GameRandom.GetRandAngle() / 4;
            if (!(g_GameRandom.RandWord() % 3))
                a += PI;
        }
        else
        {
            a = g_GameRandom.GetRandAngle() / 4;
            if (g_GameRandom.RandWord() % 3)
                a += PI;
        }
        if (getPosition().y < range.y - range.w / 4)
            a = fabsf(a);
        else if (getPosition().y > range.w / 4 + range.y)
            a = -fabsf(a);
        if (fabsf(a + PI / 2) < .05f)
        {
            if (a < -PI / 2)
                a = -PI / 2 - .05f;
            else
                a = -PI / 2 + .05f;
        }
        else if (fabsf(a - PI / 2) < .05)
        {
            if (a < PI / 2)
                a = PI / 2 - .05f;
            else
                a = PI / 2 + .05f;
        }
        int mode = getValueI(1);
        if (mode != INTERP_ADD)
        {
            to.x = a;
            to.y = 0;
        }
        else
        {
            to.x = a;
            to.y = 0;
        }
        Vector2 from(a, getValueF(2));
        angle.setLength(getValueI(0));
        angle.setType(mode);
        angle.setStartSpeed(0);
        angle.setDestSpeed(0);
        angle.setStart(from.x);
        angle.setDest(to.x);
        angle.start();
        speed.setLength(getValueI(0));
        angle.setType(mode);
        speed.setStartSpeed(0);
        speed.setDestSpeed(0);
        speed.setStart(from.y);
        speed.setDest(to.y);
        speed.start();
        move.setLinear();
        break;
    }
    case 414:
        if (motions.size() <= 0)
            motions.resize(1);
        motions[0].move.SetPosition(
            slot->getEnemy()->getBoss(0)->getPosition());
        break;
    case 415:
        if (motions.size() <= 1)
            motions.resize(2);
        motions[1].move.SetPosition(
            slot->getEnemy()->getBoss(0)->getPosition());
        break;
    case 432:
        if (motions.size() <= 0)
            motions.resize(1);
        motions[0].move.SetPosition(
            slot->getEnemy()->getEnemy(getValueI(0))->getPosition());
        break;
    case 433:
        if (motions.size() <= 1)
            motions.resize(2);
        motions[1].move.SetPosition(
            slot->getEnemy()->getEnemy(getValueI(0))->getPosition());
        break;
    case 504:
        flags.limited = 1;
        range.x = getValueF(0);
        range.y = getValueF(1);
        range.z = getValueF(2);
        range.w = getValueF(3);
        break;
    case 505:
        flags.limited = 0;
        break;
    case 526:
        noBulletRangeSq = getValueF(0);
        noBulletRangeSq *= noBulletRangeSq;
        break;
    case 527: {
        float value = getValueF(1);
        g_Front->setTargetGauge(bossIndex, getValueI(0),
                                value / getHP()->GetMaxLife(), getValueI(2));
        break;
    }
    case 624:
        onUpdate = enemyUpdates[getValueI(0)];
        state2d8 = 0;
        break;
    case 631:
        onUpdate = enemyUpdates[getValueI(0)];
        state2d8 = 1;
        break;
    case 625:
        onDamage = enemyDamage[getValueI(0)];
        break;
    case 626:
        onContact = enemyContacts[getValueI(0)];
        break;
    case 629:
        (this->*enemyUpdates[getValueI(0)])();
        break;
    case 500:
        size.x = getValueF(0);
        size.y = getValueF(1);
        if (!phase.weight)
        {
            phase.weight = 1;
            slot->getData()->addPhaseTotal(phase.weight);
        }
        break;
    case 501:
        hitSize.x = getValueF(0);
        hitSize.y = getValueF(1);
        break;
    case 563:
        if (!phase.weight)
        {
            phase.weight = getValueI(0);
            if (phase.weight > 0)
                slot->getData()->addPhaseTotal(phase.weight);
        }
        else if (phase.weight == 1)
        {
            phase.weight = getValueI(0);
            slot->getData()->addPhaseTotal(phase.weight - 1);
        }
        break;
    case 564:
        if (phase.weight && phase.step == g_GameData.getPhase())
        {
            slot->getData()->addPhaseCount(phase.weight);
            phase.weight = 0;
        }
        break;
    case 557:
        flags.script.rectangular = getValueI(0);
        break;
    case 558:
        spriteAngle = getValueF(0);
        break;
    case 559:
        bombDamageRate = getValueF(0);
        break;
    case 502: {
        int mask = getValueI(0);
        flags.script.noCollision |= mask & 0x1 ? 1 : 0;
        flags.script.noContact |= mask & 0x2 ? 1 : 0;
        flags.script.keepX |= mask & 0x4 ? 1 : 0;
        flags.script.keepY |= mask & 0x8 ? 1 : 0;
        flags.script.invulnerable |= mask & 0x10 ? 1 : 0;
        flags.script.hidden |= mask & 0x20 ? 1 : 0;
        flags.script.bit6 |= mask & 0x40 ? 1 : 0;
        flags.script.keepAlive |= mask & 0x80 ? 1 : 0;
        flags.script.forceRemove |= mask & 0x100 ? 1 : 0;
        flags.script.graze |= mask & 0x200 ? 1 : 0;
        flags.script.protectedEnemy |= mask & 0x400 ? 1 : 0;
        flags.script.dieOnBomb |= mask & 0x800 ? 1 : 0;
        flags.script.rectangular |= mask & 0x1000 ? 1 : 0;
        flags.script.noFlash |= mask & 0x2000 ? 1 : 0;
        if (flags.script.hidden)
            for (auto &entry : sprites)
                entry.sprite.setHidden();
        break;
    }
    case 503: {
        int mask = getValueI(0);
        flags.script.noCollision &= !(mask & 0x1) ? 1 : 0;
        flags.script.noContact &= !(mask & 0x2) ? 1 : 0;
        flags.script.keepX &= !(mask & 0x4) ? 1 : 0;
        flags.script.keepY &= !(mask & 0x8) ? 1 : 0;
        flags.script.invulnerable &= !(mask & 0x10) ? 1 : 0;
        flags.script.hidden &= !(mask & 0x20) ? 1 : 0;
        flags.script.bit6 &= !(mask & 0x40) ? 1 : 0;
        flags.script.keepAlive &= !(mask & 0x80) ? 1 : 0;
        flags.script.forceRemove &= !(mask & 0x100) ? 1 : 0;
        flags.script.graze &= !(mask & 0x200) ? 1 : 0;
        flags.script.protectedEnemy &= !(mask & 0x400) ? 1 : 0;
        flags.script.dieOnBomb &= !(mask & 0x800) ? 1 : 0;
        flags.script.rectangular &= !(mask & 0x1000) ? 1 : 0;
        flags.script.noFlash &= !(mask & 0x2000) ? 1 : 0;
        if (!flags.script.hidden)
            for (auto &entry : sprites)
                entry.sprite.setDraw();
        break;
    }
    case 506:
        drops.InitCounts();
        break;
    case 507: {
        int item = getValueI(0);
        drops.setNumber(item, getValueI(1));
        break;
    }
    case 572:
        drops.setItemAlternate(getValueI(0));
        break;
    case 567: {
        int item = getValueI(0);
        drops.setNumTimed(item, getValueI(1));
        break;
    }
    case 568:
        drops.setItemTime(getValueI(0));
        break;
    case 508:
        drops.setPositionRange(getValueF(0), getValueF(1));
        break;
    case 509:
        if (!g_GameData.isSpellPractice())
            drops.Drop(getPosition(), owner->isUnderBomb());
        break;
    case 556:
        drops.Drop(getPosition(), owner->isUnderBomb());
        break;
    case 510: {
        ItemType item = ItemType(getValueI(0));
        drops.SetItem(item);
        break;
    }
    case 511: {
        int value = getValueI(0);
        life = value;
        life.SetMaxLife(life.getHP());
        life.setHitValue(life.getHP());
        if (flags.boss)
            flags.highLife = 1;
        life.setDamageBase(life.getHP());
        break;
    }
    case 566:
        life = getValueI(0);
        life.setDamageBase(life.getHP());
        break;
    case 512: {
        int index = getValueI(0);
        slot->getEnemy()->setHideTimer(0);
        if (index < 0)
        {
            if (flags.boss)
                slot->getEnemy()->setBoss(bossIndex, nullptr);
            flags.boss = 0;
        }
        else
        {
            flags.boss = 1;
            slot->getEnemy()->setBoss(index, owner);
            bossIndex = index;
        }
        break;
    }
    case 515:
        damageDelay = getValueI(0);
        break;
    case 535:
        contactDelay = getValueI(0);
        break;
    case 525:
        slot->getEnemy()->Break();
        break;
    case 545:
        slot->getEnemy()->Break(getValueI(0));
        break;
    case 565:
        slot->getEnemy()->BreakNoScript();
        break;
    case 573:
        slot->getEnemy()->BreakNormal();
        break;
    case 529:
        switch (difficulty)
        {
        case 0:
            *findIntArg(0) = getValueI(1);
            break;
        case 1:
            *findIntArg(0) = getValueI(2);
            break;
        case 2:
            *findIntArg(0) = getValueI(3);
            break;
        default:
        case 3:
            *findIntArg(0) = getValueI(4);
            break;
        }
        break;
    case 530:
        switch (difficulty)
        {
        case 0:
            *findFloatArg(0) = getValueF(1);
            break;
        case 1:
            *findFloatArg(0) = getValueF(2);
            break;
        case 2:
            *findFloatArg(0) = getValueF(3);
            break;
        default:
        case 3:
            *findFloatArg(0) = getValueF(4);
            break;
        }
        break;
    case 570:
        switch (difficulty)
        {
        case 0:
            *findIntArg(0) = getValueI(1);
            break;
        case 1:
            *findIntArg(0) = getValueI(2);
            break;
        case 2:
            *findIntArg(0) = getValueI(3);
            break;
        case 3:
            *findIntArg(0) = getValueI(4);
            break;
        case 4:
            *findIntArg(0) = getValueI(5);
            break;
        case 5:
            *findIntArg(0) = getValueI(6);
            break;
        case 6:
            *findIntArg(0) = getValueI(7);
            break;
        default:
        case 7:
            *findIntArg(0) = getValueI(8);
            break;
        }
        break;
    case 571:
        switch (difficulty)
        {
        case 0:
            *findFloatArg(0) = getValueF(1);
            break;
        case 1:
            *findFloatArg(0) = getValueF(2);
            break;
        case 2:
            *findFloatArg(0) = getValueF(3);
            break;
        case 3:
            *findFloatArg(0) = getValueF(4);
            break;
        case 4:
            *findFloatArg(0) = getValueF(5);
            break;
        case 5:
            *findFloatArg(0) = getValueF(6);
            break;
        case 6:
            *findFloatArg(0) = getValueF(7);
            break;
        default:
        case 7:
            *findFloatArg(0) = getValueF(8);
            break;
        }
        break;
    case 600: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        emitter->shot = EtamaFireInf();
        *arg = EtamaArgInf();
        emitter->origin.x = 0;
        emitter->origin.y = 0;
        emitter->offset.x = 0;
        emitter->offset.y = 0;
        emitter->offset.z = 0;
        emitter->nextStep = 0;
        break;
    }
    case 614: {
        unsigned dest = getValueI(0);
        unsigned src = getValueI(1);
        if (unsigned(std::distance(emitters.begin(), emitters.end())) <
            dest + 1)
            emitters.resize(dest + 1);
        if (unsigned(std::distance(emitters.begin(), emitters.end())) <
            src + 1)
            emitters.resize(src + 1);
        auto it = emitters.begin();
        std::advance(it, dest);
        auto out = it;
        it = emitters.begin();
        std::advance(it, src);
        *out = *it;
        break;
    }
    case 601: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        if (emitter->offset.z > .9f)
        {
            emitter->shot.position = emitter->offset + emitter->origin;
            emitter->shot.position.z = 0;
        }
        else
        {
            emitter->shot.position = absolute.getPosition() + emitter->origin;
        }
        slot->getBullet()->setNoBulletRangeSq(noBulletRangeSq);
        slot->getBullet()->Make(&emitter->shot, emitter->pattern);
        slot->getBullet()->setNoBulletRangeSq(0);
        break;
    }
    case 602: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->shot.type = getValueI(1);
        emitter->shot.color = getValueI(2);
        break;
    }
    case 603: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->origin.x = getValueF(1);
        emitter->origin.y = getValueF(2);
        break;
    }
    case 618: {
        int index = getValueI(0);
        float angle = getValueF(1);
        float radius = getValueF(2);
        auto [emitter, arg] = getEtamaRead(index);
        FVector pos;
        setSpeedXY(pos, angle, radius);
        emitter->origin.x = pos.x;
        emitter->origin.y = pos.y;
        break;
    }
    case 619: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        arg->radius = getValueF(1);
        break;
    }
    case 620: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->offset.x = getValueF(1);
        emitter->offset.y = getValueF(2);
        if (emitter->offset.x < -990.f)
            emitter->offset.z = 0;
        else
            emitter->offset.z = 1;
        break;
    }
    case 604: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->shot.angle = normalizeAngle(getValueF(1));
        emitter->shot.step = normalizeAngle(getValueF(2));
        break;
    }
    case 605: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->shot.speed = getValueF(1);
        emitter->shot.speed2 = getValueF(2);
        break;
    }
    case 606: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaRead(emitterIndex);
        emitter->shot.count = short(getValueI(1));
        emitter->shot.layers = short(getValueI(2));
        break;
    }
    case 607: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        arg->mode = EtamaFireMode(getValueI(1));
        break;
    }
    case 608: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        arg->sound = getValueI(1);
        arg->sound2 = getValueI(2);
        break;
    }
    case 609:
    case 610:
    case 611:
    case 612: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        int i = cmd->code == 611 || cmd->code == 612 ? 1 : 2;
        unsigned index = cmd->code == 611 || cmd->code == 612
                             ? emitter->nextStep : getValueI(1);
        if (arg->steps.size() < index + 1)
            arg->steps.resize(index + 1);
        arg->steps[index].flags = getValueI(i++);
        arg->steps[index].type = EtamaCommand(getValueI(i++));
        arg->steps[index].i0 = getValueI(i++);
        arg->steps[index].i1 = getValueI(i++);
        if (cmd->code == 610 || cmd->code == 612)
        {
            arg->steps[index].i2 = getValueI(i++);
            arg->steps[index].i3 = getValueI(i++);
        }
        arg->steps[index].f0 = getValueF(i++);
        arg->steps[index].f1 = getValueF(i++);
        if (cmd->code == 610 || cmd->code == 612)
        {
            arg->steps[index].f2 = getValueF(i++);
            arg->steps[index].f3 = getValueF(i++);
        }
        if (cmd->code == 611 || cmd->code == 612)
            ++emitter->nextStep;
        else
            emitter->nextStep = index + 1;
        break;
    }
    case 633: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        --emitter->nextStep;
        if (emitter->nextStep < 0)
            emitter->nextStep = 0;
        break;
    }
    case 632: {
        int index = getValueI(0);
        unsigned step = getValueI(1);
        auto [emitter, arg] = getEtamaEdit(index);
        if (arg->steps.size() < step + 1)
            arg->steps.resize(step + 1);
        arg->steps[step].script = (const char *)&cmd->i[3];
        break;
    }
    case 700: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        emitter->shot.position.x = getValueF(1);
        emitter->shot.position.y = getValueF(2);
        emitter->shot.position.z = getValueF(3);
        arg->width = getValueF(4);
        break;
    }
    case 701: {
        int emitterIndex = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(emitterIndex);
        arg->laserParam = getValueI(1);
        arg->expandTime = getValueI(2);
        arg->activeTime = getValueI(3);
        arg->shrinkTime = getValueI(4);
        arg->laserFlags = getValueI(5);
        break;
    }
    case 513:
        time = 0;
        break;
    case 514: {
        auto sub = (const char *)&cmd->i[4];
        if (g_GameData.isSpellPractice() && flags.boss)
        {
            if (!bossIndex)
            {
                if (g_GameData.getStage() == 7 && g_GameData.getPhase() < 41)
                    owner->setInterrupt(getValueI(0), 0, getValueI(2),
                                        "MBossDead");
                else
                    owner->setInterrupt(getValueI(0), 0, getValueI(2),
                                        "BossDead");
                owner->setInterruptTime(getValueI(0), "BossEscapeSpell");
            }
            else
            {
                if (g_GameData.getStage() == 7 && g_GameData.getPhase() < 41)
                    owner->setInterrupt(getValueI(0), 0, getValueI(2),
                                        "MBossBDead");
                else
                    owner->setInterrupt(getValueI(0), 0, getValueI(2),
                                        "BossDead");
                owner->setInterruptTime(getValueI(0), "BossEscapeSpell");
            }
        }
        else
        {
            int limit = getValueI(1);
            owner->setInterrupt(getValueI(0), limit, getValueI(2), sub);
        }
        break;
    }
    case 521: {
        auto sub = (const char *)&cmd->i[2];
        owner->setInterruptTime(getValueI(0), sub);
        break;
    }
    case 550:
        deathSub = owner->GetResource()->findSub((const char *)&cmd->i[1]);
        break;
    case 613:
        slot->getBullet()->BreakAll(0);
        slot->getLaser()->BreakAll(1, 0);
        break;
    case 516:
        g_Sound.Play(getValueI(0), getPosition().x);
        break;
    case 517:
        screenNew(SCREEN_SHAKE_LINEAR, getValueI(0), getValueI(1), getValueI(2), 0, 0, 0);
        break;
    case 518: {
        g_Front->startMessage(getValueI(0));
    }
        slot->getBullet()->BreakAll(0);
        slot->getLaser()->BreakAll(0, 0);
        slot->getEnemy()->Break();
        break;
    case 519:
        if (g_Front->isMessage() && !g_Front->getMessageResult())
            return -1;
        break;
    case 520:
        if (slot->getEnemy()->getBoss(0) || slot->getEnemy()->getBoss(1) ||
            slot->getEnemy()->getBoss(2))
            return -1;
        break;
    case 552:
        flags.mirrored = getValueI(0);
        break;
    case 522:
    case 528:
    case 531:
    case 532:
    case 533: {
        char title[128] = {};
        auto text = (char *)&cmd->i[4];
        BYTE mask = 0x77;
        BYTE delta = 7;
        for (int i = 0; i < cmd->i[3]; ++i)
        {
            title[i] = char(*text ^ mask);
            ++text;
            mask = mask + delta;
            delta += 16;
        }
        int number = getValueI(0);
        switch (cmd->code)
        {
        case 531:
            number += g_GameData.getDifficulty();
            break;
        case 532:
            number += g_GameData.getDifficulty() - 1;
            break;
        case 533:
            number += g_GameData.getDifficulty() - 2;
            break;
        }
        slot->getCard()->Start(number, title, getValueI(1), getValueI(2));
        life.setDamageScale(1);
        life.setDamageBase(life.getHP());
        time = 0;
        break;
    }
    case 562:
        life.setDamageScale(getValueI(0));
        break;
    case 523:
        slot->getCard()->End();
        life.setDamageScale(0);
        break;
    case 536:
        slot->getCard()->NoDecay();
        break;
    case 537:
        slot->getCard()->NoBonus();
        break;
    case 561:
        slot->getCard()->setTextBottom(getValueI(0));
        break;
    case 538:
        flags.noTarget = getValueI(0);
        break;
    case 702: {
        LaserLineParam laser;
        int index = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(index);
        laser.steps = arg->steps;
        if (emitter->offset.z > .9f)
        {
            laser.position = emitter->offset + emitter->origin;
            laser.position.z = 0;
        }
        else
            laser.position = getPosition() + emitter->origin;
        laser.type = emitter->shot.type;
        laser.color = emitter->shot.color;
        laser.angle = normalizeAngle(emitter->shot.angle);
        laser.speed = emitter->shot.speed;
        laser.initialLength = emitter->shot.laser.initialLength;
        laser.length = emitter->shot.laser.length;
        laser.maxDistance = emitter->shot.laser.maxDistance;
        laser.width = arg->width;
        laser.flags = arg->laserFlags;
        laser.state.active = 1;
        laser.sound = arg->sound;
        laser.sound2 = arg->sound2;
        laser.radius = arg->radius;
        laser.player = player;
        slot->getLaser()->New(LASER_LINE, &laser);
    }
    break;
    case 703: {
        LaserInfiniteParam laser;
        int *result = nullptr;
        int index = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(index);
        laser.steps = arg->steps;
        if (emitter->offset.z > .9f)
        {
            laser.position = emitter->offset + emitter->origin;
            laser.position.z = 0;
        }
        else
            laser.position = getPosition() + emitter->origin;
        laser.type = emitter->shot.type;
        laser.color = emitter->shot.color;
        laser.angle = normalizeAngle(emitter->shot.angle);
        laser.speed = emitter->shot.speed;
        laser.initialLength = emitter->shot.laser.initialLength;
        laser.length = emitter->shot.laser.length;
        laser.width = arg->width;
        laser.delay = arg->laserParam;
        laser.expandTime = arg->expandTime;
        laser.activeTime = arg->activeTime;
        laser.shrinkTime = arg->shrinkTime;
        laser.flags = arg->laserFlags;
        laser.state.active = 1;
        laser.sound = arg->sound;
        laser.sound2 = arg->sound2;
        laser.radius = arg->radius;
        laser.id = getValueI(1);
        laser.player = player;
        int created = slot->getLaser()->New(LASER_INFINITE, &laser);
        if (result)
            *result = created;
    }
    break;
    case 713: {
        LaserBeamParam laser;
        int *result = nullptr;
        int index = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(index);
        laser.steps = arg->steps;
        if (emitter->offset.z > .9f)
        {
            laser.position = emitter->offset + emitter->origin;
            laser.position.z = 0;
        }
        else
            laser.position = getPosition() + emitter->origin;
        laser.color = emitter->shot.color;
        laser.angle = normalizeAngle(emitter->shot.angle);
        laser.flags = arg->laserParam;
        laser.width = arg->width;
        laser.length = emitter->shot.laser.maxDistance;
        laser.radius = arg->radius;
        laser.id = getValueI(1);
        laser.player = player;
        int created = slot->getLaser()->New(LASER_BEAM, &laser);
        if (result)
            *result = created;
    }
    break;
    case 711: {
        LaserCurveParam laser;
        int index = getValueI(0);
        auto [emitter, arg] = getEtamaEdit(index);
        laser.steps = arg->steps;
        if (emitter->offset.z > .9f)
        {
            laser.position = emitter->offset + emitter->origin;
            laser.position.z = 0;
        }
        else
            laser.position = getPosition() + emitter->origin;
        laser.type = emitter->shot.type;
        laser.color = emitter->shot.color;
        laser.angle = normalizeAngle(emitter->shot.angle);
        laser.speed = emitter->shot.speed;
        laser.width = arg->width;
        laser.count = arg->laserParam;
        laser.flags.active = 1;
        laser.sound = arg->sound;
        laser.sound2 = arg->sound2;
        laser.radius = arg->radius;
        laser.player = player;
        slot->getLaser()->New(LASER_CURVE, &laser);
    }
    break;
    case 710:
        while (auto laser = slot->getLaser()->getLaser(getValueI(0)))
        {
            laser->BreakAll(0, 0);
            laser->setID(0);
        }
        break;
    case 704: {
        auto laser = slot->getLaser()->getLaser(getValueI(0));
        FVector pos;
        pos.x = getValueF(1);
        pos.y = getValueF(2);
        if (laser)
        {
            pos.z = 0;
            laser->setPosition(pos);
        }
        break;
    }
    case 705: {
        auto laser =
            (LaserInfiniteInf *)slot->getLaser()->getLaser(getValueI(0));
        FVector pos;
        pos.x = getValueF(1);
        pos.y = getValueF(2);
        if (laser)
        {
            pos.z = 0;
            laser->setPositionOffset(pos);
        }
        break;
    }
    case 706:
        if (auto laser = slot->getLaser()->getLaser(getValueI(0)))
            laser->setSpeed(getValueF(1));
        break;
    case 707:
        if (auto laser = slot->getLaser()->getLaser(getValueI(0)))
            laser->setWidth(getValueF(1));
        break;
    case 708:
        if (auto laser = slot->getLaser()->getLaser(getValueI(0)))
            laser->setRotation(getValueF(1));
        break;
    case 709:
        if (auto laser =
                (LaserInfiniteInf *)slot->getLaser()->getLaser(getValueI(0)))
            laser->setRotationOffset(getValueF(1));
        break;
    case 714:
        if (auto laser = slot->getLaser()->getLaser(getValueI(0)))
            laser->setBeam(getValueI(1));
        break;
    case 615: {
        float radius = getValueF(0);
        slot->getBullet()->BreakCircle(getPosition(), radius, 0);
        slot->getLaser()->BreakCircle(getPosition(), radius, 0, 1);
        break;
    }
    case 712: {
        FVector extent;
        extent.x = getValueF(0);
        extent.y = getValueF(1);
        auto spr = sprites[0].sprite.getSprt();
        slot->getBullet()->BreakArea(getPosition(), extent, spr->getSprtAngle(),
                                     1, 0);
        break;
    }
    case 616: {
        float radius = getValueF(0);
        slot->getBullet()->BreakCircle(getPosition(), radius, 0);
        slot->getLaser()->BreakCircle(getPosition(), radius, 0, 1);
        break;
    }
    case 627: {
        float radius = getValueF(0);
        slot->getBullet()->BreakArea(getPosition(), radius, 0, 99999, 0);
        slot->getLaser()->BreakCircle(getPosition(), radius, 0, 1);
        break;
    }
    case 628: {
        float radius = getValueF(0);
        slot->getBullet()->BreakArea(getPosition(), radius, 0, 99999, 0);
        slot->getLaser()->BreakCircle(getPosition(), radius, 0, 1);
        break;
    }
    case 575:
        getPlayer(0)->setDeathClear(getValueI(0));
        break;
    case 524: {
        int section = getValueI(0);
        g_Game->setStep(section);
        phase.step = section;
        phase.weight = 0;
        break;
    }
    case 534:
        g_Front->setMarkCount(getValueI(0));
        break;
    case 539:
        slot->getLaser()->FinishAll();
        break;
    case 540:
        flags.reactToBomb = getValueI(0);
        bombScript = getValueI(1);
        savedDirectionScript = directionScript;
        flags.bombActive = 0;
        flags.script.noCollision = 0;
        break;
    case 553:
        slot->getEnemy()->setEnemyLimit(getValueI(0));
        break;
    case 541:
        g_GameSpeed = getValueF(0);
        break;
    case 617:
        *findFloatArg(0) =
            atan2f(slot->getPlayer()->getPosition().y - getValueF(2),
                   slot->getPlayer()->getPosition().x - getValueF(1));
        break;
    case 542: {
        int easy = getValueI(0);
        int normal = getValueI(1);
        int hard = getValueI(2);
        int lunatic = getValueI(3);
        owner->subTime(g_GameData.getDifficulty() == 0   ? float(easy)
                       : g_GameData.getDifficulty() == 1 ? float(normal)
                       : g_GameData.getDifficulty() == 2 ? float(hard)
                                                         : float(lunatic));
        break;
    }
    case 621:
        DELETE_OBJECT(render);
        render = NEW_OBJECT(EnemyDataInf::BossRenderInf);
        render->mesh = nullptr;
        render->targetRadius = getValueF(0);
        render->radius = 16;
        render->color = getValueI(1);
        render->phaseX = 0;
        render->phaseY = 0;
        if (render->targetRadius > 0)
            render->mesh = NEW_OBJECT(RenderMeshInf, 17, 17, RenderMeshInf::Playfield, player);
        break;
    case 622:
        g_BackGround->scriptJump(getValueI(0));
        break;
    case 551: {
        EffectColor color;
        int frames = getValueI(0);
        int mode = getValueI(1);
        color = getValueI(2);
        FogInf fog(getValueF(3), getValueF(4), color.rgba.b, color.rgba.g,
                   color.rgba.r, color.rgba.a);
        g_BackGround->setInterpCameraFog(frames, mode, fog);
        break;
    }
    case 543:
        flags.flashMagenta = getValueI(0);
        break;
    case 544:
        tag = getValueI(0);
        break;
    case 549:
        *findIntArg(0) = slot->getEnemy()->isEnemy(getValueI(1));
        break;
    case 801: {
        auto enemy = slot->getEnemy()->getEnemy(getValueI(2));
        *findFloatArg(0) = enemy->getPosition().x;
        *findFloatArg(1) = enemy->getPosition().y;
        break;
    }
    case 802: {
        unsigned index = getValueI(0);
        for (int i = 0; i < 3; ++i)
        {
            auto boss = slot->getEnemy()->getBoss(i);
            if (i == bossIndex || !boss)
                continue;
            if (boss->getData()->interrupts[index].life >= 0 &&
                boss->getData()->interrupts[index].lifeSub)
            {
                boss->KillThreads();
                boss->InitScript();
                boss->Start(boss->getData()->interrupts[index].lifeSub);
            }
        }
        break;
    }
    case 800: {
        auto enemy = slot->getEnemy()->getEnemy(getValueI(0));
        auto sub = (const char *)&cmd->i[2];
        if (enemy)
        {
            enemy->KillThreads();
            enemy->InitScript();
            enemy->Start(sub);
        }
        break;
    }
    case 344:
        *findIntArg(0) = slot->getEnemy()->getEnemy(getValueI(1)) ? 1 : 0;
        break;
    case 324: {
        auto enemy = slot->getEnemy()->getEnemy(getValueI(2));
        if (enemy)
        {
            *findFloatArg(0) = enemy->getPosition().x;
            *findFloatArg(1) = enemy->getPosition().y;
        }
        else
        {
            *findFloatArg(0) = getPosition().x;
            *findFloatArg(1) = getPosition().y;
        }
        break;
    }
    case 554:
        slot->getBullet()->setPosition(getValueF(0), getValueF(1));
        break;
    case 340:
        if (auto enemy = slot->getEnemy()->getEnemy(getValueI(0)))
            enemy->FreeParent();
        break;
    case 1001:
        getStoneEnemy()->New(getID(), getValueI(0));
        flags.weak = 1;
        flags.stoneColor = StoneColor(getValueI(0));
        break;
    case 1002:
        slot->getEnemy()->stateE0 = getValueI(0);
        break;
    case 1003:
        points = getValueI(0);
        break;
    case 574:
        if (!flags.inField)
            owner->subTime(1);
        break;
    }
    return 0;
}
