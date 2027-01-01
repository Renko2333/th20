#include "core/stdafx.h"
#include "item.h"
#include "bullet.h"
#include "field.h"
#include "weaponstone.h"
#include "game.h"
#include "front.h"
#include "smallscore.h"
#include "stoneenemy.h"
#include "stonemenu.h"
#include "bomb.h"
#include "../core/geometry.h"
#include <cstring>
#include "../core/main.h"
#include "../core/random.h"
#include "../core/sound.h"

constexpr float ITEM_WIDTH = 0.f;
constexpr float ITEM_HEIGHT = 0.f;

ItemInf::ItemInf() noexcept
{
    DebugPrint("initialize ItemInf\n");
}

ItemInf::~ItemInf()
{
    DebugPrint("shutdown ItemInf\n");

    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Func->deleteFunc(draw2);
}

void ItemInf::Play()
{
    if (calc)
        calc->setFuncActive();
    if (draw)
        draw->setFuncActive();
    if (draw2)
        draw2->setFuncActive();
}

int ItemInf::Init(int index)
{
    g_GameData.GetSlot(index)->SetItem(this);
    setSlot(index);

    calc = createCalcFuncStop(39, calcFunc, this);
    draw = createDrawFuncStop(35, drawFunc, this);
    draw2 = createDrawFuncStop(19, drawFunc2, this);

    Reset();
    return 0;
}

int ItemInf::calcFunc(void *p)
{
    if (g_Game && g_Game->isPaused())
        return FUNC_NEXT;
    if (g_Game && g_Game->state.bit11)
        return FUNC_NEXT;
    return static_cast<ItemInf *>(p)->Calc();
}

int ItemInf::drawFunc(void *p)
{
    if (g_Game && g_Game->isLoading())
        return FUNC_NEXT;
    return static_cast<ItemInf *>(p)->Draw(1);
}

int ItemInf::drawFunc2(void *p)
{
    if (g_Game && g_Game->isLoading())
        return FUNC_NEXT;
    return static_cast<ItemInf *>(p)->Draw(0);
}

void endItem(int index)
{
    g_GameData.GetSlot(index)->deleteItem();
}

int ItemDataInf::NewEffect()
{
    if (type == ITEM_LIFE_PIECE || type == ITEM_BOMB_PIECE || type == ITEM_BOMB_PIECE_ALT || type == ITEM_LIFE || type == ITEM_BOMB) {
        slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",94,position,0,-1,nullptr);
        if (type == ITEM_LIFE_PIECE || type == ITEM_LIFE)
            g_Sound.Play(74,0);
        else
            g_Sound.Play(48,0);
    } else if (type == ITEM_POWER || type == ITEM_POINT) {
        slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",94,position,0,-1,nullptr);
        if (sound >= 0) {
            g_Sound.Play(sound,0);
        }
    }
    return 0;
}

void ItemInf::NewWithSpread(const FVector &pos, int n, ItemType type)
{
    while (n > 0) {
        New(type, pos, 0xffffffff, g_GameRandom.GetRandSigned(PI/180*10)-PI/2, 2);
        --n;
    }
}

ItemInf *startItem(int index)
{
    auto items = NEW_OBJECT(ItemInf);
    if (!items)
        return nullptr;
    if (items->Init(index))
        goto error;
    return items;
error:
    if (items)
    {
        DELETE_OBJECT(items);
    }
    return nullptr;
}

ItemDataInf *ItemInf::New(ItemType type, const FVector &pos, DWORD color, float angle, float speed,
                          int delay, int mode, int sound)
{
    if (type == ITEM_POWER && getCharaData(0)->hasPowerRepeat()) {
        ++duplicates;
        int period = 10;
        if (getCharaData(0)->isAttackEnabled())
            period = 14;
        if (duplicates % period == period - 1) {
            getWeaponStone(0)->getStoneAttack()->setStoneAttack(true);
            New(type, FVector(g_GameRandom.GetRandSigned()*16+pos.x,g_GameRandom.GetRandSigned()*16+pos.y,0),
                color, angle, speed, delay+16, mode, sound);
        }
    }
    if (type >= ITEM_TYPE_COUNT)
        return nullptr;
    ++created;
    if (type == ITEM_RED || type == ITEM_BLUE || type == ITEM_YELLOW ||
        type == ITEM_GREEN || type == ITEM_RANDOM_STONE) {
        auto item = (ItemDataInf *)smallFree.getTop();
        if (item) {
            item->state38 = state74;
            item->link.Cut();
            live.InsertFirst(&item->link);
            if (count >= 1024)
                item->delay = created%32 + 16;
            else if (count >= 512)
                item->delay = created%16 + 8;
            else if (count >= 256)
                item->delay = created%8 + 4;
            else
                item->delay = created%4;
            item->state = ItemDataInf::StoneWait;
            item->type = type;
            item->aboveTop = 0;
            item->position = pos;
            item->position.z = 0;
            setSpeedXY(item->velocity,angle,speed);
            item->velocity.z = 0;
            item->time = 0;
            item->angle = angle;
            item->speed = speed;
            item->mode = mode;
            item->sound = sound;
            item->setSlot(player);
        }
        return item;
    } else {
        if (type == ITEM_POINT_METER) {
            meter += getGamePlayData()->getDifficulty() + 1;
            if (meter < 10)
                return nullptr;
            meter = 0;
            type = ITEM_POINT;
        }
        auto item = free.getTop()->getData();
        if (item) {
            item->link.Cut();
            live.InsertFirst(&item->link);
            item->state = ItemDataInf::Falling;
            item->position = pos;
            item->position.z = 0;
            if (item->position.x <= -192)
                item->position.x = -192;
            else if (item->position.x >= 192)
                item->position.x = 192;
            if (type == ITEM_BOMB_PIECE_ALT)
                type = ITEM_BOMB_PIECE;
            setSpeedXY(item->velocity,angle,speed);
            item->velocity.z = 0;
            item->time = 0;
            item->speed = 0;
            item->collectSpeed = 0;
            item->delay = delay;
            item->type = type;
            item->sound = sound;
            item->setSlot(player);
            if (!delay)
                item->NewEffect();
            item->aboveTop = 0;
            {
                slot->getBullet()->group->initSprite(&item->sprite,g_ItemScript[type][0]);
                slot->getBullet()->group->initSprite(&item->indicator,g_ItemScript[type][1]);
                item->effect = 0;
                item->sprite.setColor(color);
            }
            item->mode = mode;
        }
        return item;
    }
}

void ItemDataInf::Delete()
{
    state = Free;
    effect.setErase();
    link.Cut();
    freeList->InsertFirst(&link);
}

int ItemDataInf::NewStone()
{
    state = StoneRise;
    if (type == ITEM_RANDOM_STONE) {
        if (g_GameRandom.Rand()%8 <= 4)
            type = ItemType(getCharaData(0)->getStone(g_GameRandom.Rand()%4)/2 + ITEM_RED);
        else
            type = ItemType(g_GameRandom.Rand()%4 + ITEM_RED);
    }
    switch (type) {
    case ITEM_RED:
        getUpgradeMenu()->getSprtGroup()->initSprite(&sprite,37);
        break;
    case ITEM_BLUE:
        getUpgradeMenu()->getSprtGroup()->initSprite(&sprite,38);
        break;
    case ITEM_YELLOW:
        getUpgradeMenu()->getSprtGroup()->initSprite(&sprite,39);
        break;
    case ITEM_GREEN:
        getUpgradeMenu()->getSprtGroup()->initSprite(&sprite,40);
        break;
    }
    sprite.setWorld(position);
    indicator.setEraseFlag();
    return 0;
}

int ItemInf::Draw(int pass)
{
    g_Sprt->setCamera(pass == 1 ? LAYER_INGAME_ENTITY_START : LAYER_INGAME_ENEMY_START,player);
    for (auto item : live) {
        if (!(**item)->state)
            continue;
        if (!(**item)->sprite.isVisible())
            continue;
        if ((**item)->delay > 0)
            continue;
        if (!pass)
            continue;

        (**item)->sprite.world = (**item)->position;
        (**item)->indicator.world = (**item)->position;
        if ((**item)->sprite.getPositionY() < -8) {
            if ((**item)->indicator.isVisible()) {
                float y = (**item)->indicator.getPositionY()+8;
                (**item)->indicator.setPositionY(8);
                if (y >= 32)
                    (**item)->indicator.setRGBA_A(255);
                else
                    (**item)->indicator.setRGBA_A(BYTE(y/32*255));
                (**item)->indicator.draw();
            }
            (**item)->aboveTop = 1;
        } else {
            (**item)->sprite.draw();
            (**item)->aboveTop = 0;
        }
    }
    return FUNC_NEXT;
}

void ItemDataInf::getPoint()
{
    int score;
    int value = getCharaData(0)->getPointLimit()/2 +
                getCharaData(0)->getTally()*getCharaData(0)->getPointLimit()/getCharaData(0)->getTallyUnit();
    float y = position.y;
    if (y <= getPlayer(0)->getItemLine() || state == AutoCollect) {
        score = value;
        score -= score%10;
        if (score <= 0)
            score = 10;
        getSmallScore(0)->New(position,score,0xffffff00);
    } else {
        score = value*9/10-value*9/10*int(y-getPlayer(0)->getItemLine())/450;
        score -= score%10;
        if (score <= 0)
            score = 10;
        getSmallScore(0)->New(position,score,0xffffffff);
    }
    getCharaData(0)->addScore(score);
    getCharaData(0)->addPoint(1);
}

void ItemDataInf::grantPower()
{
    int score;
    float y = getPlayer(0)->getPosition().y;
    if (getCharaData(0)->getPower() >= getCharaData(0)->getPowerMax()) {
        if (y <= getPlayer(0)->getItemLine() || state == AutoCollect) {
            score = getCharaData(0)->getPointLimit();
            score -= score%10;
            if (score <= 0)
                score = 10;
        } else {
            score = getCharaData(0)->getPointLimit()*9/10-
                    getCharaData(0)->getPointLimit()*9/10*(int(y)-int(getPlayer(0)->getItemLine()))/450;
            score -= score%10;
            if (score <= 0)
                score = 10;
        }
        getSmallScore(0)->New(position,score,0xffffffff);
    } else {
        score = 100;
        if (int up = getCharaData(0)->addPower(1)) {
            getPlayer(0)->OptionCalc(-1);
            getSmallScore(0)->New(position,-1,0xffffff40);
            g_Sound.Play(13,position.x);
        }
    }
    g_GameData.addScore(score);
}

void ItemDataInf::grantPowerLarge()
{
    int score;
    if (slot->getData()->getPower() >= slot->getData()->getPowerMax()) {
        score = 20000;
        g_GameData.addScore(score);
        slot->getSmallScore()->New(position,score,0xff808080);
        g_Sound.Play(13,position.x);
    } else {
        score = 100;
        if (int up = slot->getData()->addPower(slot->getData()->getPowerBase())) {
            slot->getPlayer()->OptionCalc(-1);
            g_Sound.Play(13,position.x);
            slot->getSmallScore()->New(position,-1,0xffffff40);
        }
    }
    g_GameData.addScore(score);
}

void ItemDataInf::gainFullPower()
{
    if (getCharaData(0)->getPower() >= getCharaData(0)->getPowerMax()) {
        int score = getCharaData(0)->getPointLimit();
        score -= score%10;
        if (score <= 0)
            score = 10;
        getSmallScore(0)->New(position,score,0xff40ff40);
        g_GameData.addScore(score);
    }
    if (int up = getCharaData(0)->addPower(getCharaData(0)->getPowerMax())) {
        getPlayer(0)->OptionCalc(-1);
        getSmallScore(0)->New(position,-1,0xffffff40);
        g_Sound.Play(13,position.x);
    }
}

int ItemInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    count = 0;
    updatedCount = 0;
    for (auto item : live) {
        if (!(**item)->state)
            continue;
        if ((**item)->state == ItemDataInf::StoneWait) {
            --(**item)->delay;
            if ((**item)->delay < 0)
                (**item)->NewStone();
            continue;
        } else if ((**item)->state == ItemDataInf::Falling) {
            if ((**item)->delay > 0) {
                --(**item)->delay;
                if ((**item)->delay <= 0)
                    (**item)->NewEffect();
                continue;
            }
            if ((slot->getPlayer()->GetState() != PlayerInf::Dying && slot->getPlayer()->GetState() != PlayerInf::HitPending &&
                 slot->getPlayer()->getPosition().y < slot->getPlayer()->getItemLine()) ||
                slot->getBombInf()->hasBombStarted(60) || g_Front->isMessage()) {
                (**item)->collectSpeed = slot->getPlayer()->getCollectSpeed();
                (**item)->state = ItemDataInf::AutoCollect;
                goto collect;
            } else {
                (**item)->position += (**item)->velocity*g_GameSpeed.Get()*moveRate;
                (**item)->velocity.y += g_GameSpeed.Get()*.03f*moveRate;
                if ((**item)->time >= 32) {
                    // No action on the result survives in this build.
                }
                if ((**item)->velocity.y >= 0)
                    (**item)->velocity.x = 0;
                if ((**item)->velocity.y > 2)
                    (**item)->velocity.y = 2;
                if ((**item)->position.y > FIELD_TOP+FIELD_HEIGHT+8 ||
                    fabsf((**item)->position.x) >= FIELD_WIDTH/2+8) {
                    (**item)->Delete();
                    continue;
                }
            }
        } else if ((**item)->state == ItemDataInf::StoneRise) {
            (**item)->position += (**item)->velocity*g_GameSpeed.Get();
            (**item)->velocity.y += g_GameSpeed.Get()*.03f;
            if ((**item)->velocity.y >= 0)
                (**item)->state = ItemDataInf::Falling;
            if ((**item)->position.y > FIELD_TOP+FIELD_HEIGHT+8 ||
                fabsf((**item)->position.x) >= FIELD_WIDTH/2+8) {
                (**item)->Delete();
                continue;
            }
        } else if ((**item)->state == ItemDataInf::AutoCollect) {
collect:
            float angle = slot->getPlayer()->getAim((**item)->position);
            setSpeedXY((**item)->velocity,angle,(**item)->collectSpeed);
            (**item)->position += (**item)->velocity*g_GameSpeed.Get();
            if ((**item)->collectSpeed < 12)
                (**item)->collectSpeed += .2f;
            if (slot->getPlayer()->GetState() == PlayerInf::HitPending) {
                (**item)->state = ItemDataInf::Falling;
                (**item)->velocity.x = 0;
                (**item)->velocity.y = 0;
            }
        } else if ((**item)->state == ItemDataInf::Attracted) {
            if ((slot->getPlayer()->GetState() != PlayerInf::Dying && slot->getPlayer()->GetState() != PlayerInf::HitPending &&
                 slot->getPlayer()->getPosition().y < slot->getPlayer()->getItemLine()) ||
                slot->getBombInf()->hasBombStarted(60) || g_Front->isMessage()) {
                (**item)->collectSpeed = slot->getPlayer()->getCollectSpeed();
                (**item)->state = ItemDataInf::AutoCollect;
                goto collect;
            }
            float angle = slot->getPlayer()->getAim((**item)->position);
            setSpeedXY((**item)->velocity,angle,(**item)->collectSpeed);
            (**item)->position += (**item)->velocity*g_GameSpeed.Get();
            if ((**item)->collectSpeed < 12)
                (**item)->collectSpeed += .2f;
            if (slot->getPlayer()->GetState() == PlayerInf::HitPending) {
                (**item)->state = ItemDataInf::Falling;
                (**item)->velocity.x = 0;
                (**item)->velocity.y = 0;
            }
        }
        if (slot->getPlayer()->GetState() != PlayerInf::Dying) {
            // The old rectangular bounds are still computed before the circular test.
            FVector lo, hi;
            lo.x = (**item)->position.x - ITEM_WIDTH/2;
            lo.y = (**item)->position.y - ITEM_HEIGHT/2;
            hi.x = (**item)->position.x + ITEM_WIDTH/2;
            hi.y = (**item)->position.y + ITEM_HEIGHT/2;
            if (getDistanceSqPos(slot->getPlayer()->getPosition(),(**item)->position) <
                slot->getPlayer()->getCollectRadius()*slot->getPlayer()->getCollectRadius() ||
                (collectAtPoint && getDistanceSqPos(collectPoint,(**item)->position) < 256)) {
                switch ((**item)->type) {
                case ITEM_POINT:
                case ITEM_POINT_METER:
                    (**item)->getPoint();
                    break;
                case ITEM_FULL_POWER:
                    (**item)->gainFullPower();
                    break;
                case ITEM_POWER:
                    (**item)->grantPower();
                    break;
                case ITEM_POWER_LARGE:
                    (**item)->grantPowerLarge();
                    break;
                case ITEM_BOMB_PIECE:
                    getCharaData(0)->addBombPieces(1);
                    break;
                case ITEM_BOMB:
                    getCharaData(0)->addBomb(1);
                    break;
                case ITEM_LIFE_PIECE:
                    getCharaData(0)->addLifePieces(1);
                    break;
                case ITEM_LIFE:
                    getCharaData(0)->extend();
                    break;
                case ITEM_RED:
                case ITEM_RANDOM_STONE:
                    getWeaponStone(0)->addPower(1);
                    getCharaData(0)->addTally(1);
                    if (!getStoneEnemy()->isActive()) {
                        getCharaData(0)->addStonePower(1);
                        getCharaData(0)->addChargeRed(10);
                    }
                    break;
                case ITEM_BLUE:
                    getWeaponStone(0)->addPower(1);
                    getCharaData(0)->addTally(1);
                    if (!getStoneEnemy()->isActive()) {
                        getCharaData(0)->addStonePower(1);
                        getCharaData(0)->addChargeBlue(10);
                    }
                    break;
                case ITEM_YELLOW:
                    getWeaponStone(0)->addPower(1);
                    getCharaData(0)->addTally(1);
                    if (!getStoneEnemy()->isActive()) {
                        getCharaData(0)->addStonePower(1);
                        getCharaData(0)->addChargeYellow(10);
                    }
                    break;
                case ITEM_GREEN:
                    getWeaponStone(0)->addPower(1);
                    getCharaData(0)->addTally(1);
                    if (!getStoneEnemy()->isActive()) {
                        getCharaData(0)->addStonePower(1);
                        getCharaData(0)->addChargeGreen(10);
                    }
                    break;
                }
                g_Sound.Play(37,(**item)->position.x);
                (**item)->Delete();
                continue;
            } else if ((**item)->state != ItemDataInf::Attracted &&
                       (**item)->state != ItemDataInf::AutoCollect &&
                       (**item)->state != ItemDataInf::StoneRise &&
                       getDistanceSqPos(slot->getPlayer()->getPosition(),(**item)->position) <
                       slot->getPlayer()->getAttractRadius()*slot->getPlayer()->getAttractRadius()) {
                (**item)->collectSpeed = slot->getPlayer()->getCollectSpeed()/3;
                (**item)->state = ItemDataInf::Attracted;
            }
        }
        if ((**item)->sprite.isVisible())
            (**item)->sprite.anim();
        if ((**item)->indicator.isVisible())
            (**item)->indicator.anim();
        (**item)->effect.setOrigin((**item)->position);
        (**item)->time++;
        ++updatedCount;
    }
    if (moveRate < 1)
        setMoveRate(moveRate+.1f);
    collectAtPoint = 0;
    return FUNC_NEXT;
}
