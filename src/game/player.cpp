#include "core/stdafx.h"
#include "player.h"

#include "game.h"
#include "stonemenu.h"
#include "bomb.h"
#include "item.h"
#include "hit.h"
#include "laser.h"
#include "pause.h"
#include "replay.h"
#include "field.h"
#include "ascii.h"
#include "weaponstone.h"
#include "card.h"
#include "front.h"
#include "enemy.h"
#include "stoneenemy.h"

#include "../core/input.h"
#include "../core/log.h"
#include "../core/geometry.h"
#include "../core/random.h"
#include "../core/sound.h"
#include "../core/main.h"
#include "../core/filectrl.h"

#include <format>
#include <memory_resource>

static PlayerShotDataInf *savedShotData;

template <class T> static int PointerInt(T *p)
{
    return (int)p;
}

PlayerShotCtrlInf *PlayerInf::getShots()
{
    return &shots;
}

float PlayerShotCtrlInf::getTargetAngle()
{
    return angle;
}

int PlayerInf::LoadShots(PlayerShotDataInf **out, const char *name)
{
    *out = (PlayerShotDataInf *)fileLoad(name, nullptr, 0);
    if (!*out)
    {
        return -1;
    }

    // Nonnegative entries are byte offsets until they are resolved in place.
    for (int i = 0; i < (*out)->patternCount; ++i)
    {
        if (PointerInt((*out)->patterns[i]) >= 0)
        {
            (*out)->patterns[i] =
                ResolvePointer<ShotDefinitionInf>((*out)->patterns[i], *out);
        }
    }
    return 0;
}

PlayerInf::PlayerInf() noexcept
{
    DebugPrint("initialize PlayerInf\n");
}

int PlayerInf::Init(int index)
{
    g_GameData.GetSlot(index)->setSlot(this);
    setSlot(index);
    g_Sprt->setFieldIndex(index);
    {
        std::pmr::string name;
        name.resize(std::formatted_size("pl00.sht") + 1, 0);

        std::format_to(
            name.begin(),
            "pl{:02}.anm",
            slot->getData()->getCharacter())[0] = 0;
        if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_PLAYER + index, name.c_str())))
        {
            goto error;
        }

        std::format_to(
            name.begin(),
            "pl{:02}.sht",
            slot->getData()->getCharacter())[0] = 0;
        if (LoadShots(&data, name.c_str()))
        {
        error:
            g_Log.addLog("データが壊れています\r\n");
            return -1;
        }
    }
    SetShotGroup(group);
    if (savedShotData)
    {
        data = savedShotData;
        savedShotData = nullptr;
    }
    else
    {
        shots.Init(player);
    }
    calc = createCalcFuncStop(29, calcFunc, this);
    draw = createDrawFuncStop(30, drawFunc, this);
    scripts[0] = 0;
    scripts[1] = 1;
    scripts[2] = 2;
    scripts[3] = 3;
    scripts[4] = 4;
    group->initSprite(&sprite, scripts[0]);
    setPosition(0, 400);
    moveSpeed = int(data->speed * PlayerPoint::Scale);
    slowSpeed = int(data->slow * PlayerPoint::Scale);
    diagonalSpeed = int(data->diagonal * PlayerPoint::Scale);
    slowDiagonalSpeed = int(data->slowDiagonal * PlayerPoint::Scale);
    data->step = 100;
    slot->getData()->setPowerMax(data->levels * data->step);
    slot->getData()->setPowerBase(data->step);
    timer = 0;
    barrierTime = 0;
    timer5 = 0;
    optionRate = 30;
    optionCount = 0;
    moveRate = 1;
    for (auto &option : options)
    {
        option.point.y = -400 * PlayerPoint::Scale;
        option.setSlot(player);
    }
    for (auto &option : subOptions)
    {
        option.point.y = -400 * PlayerPoint::Scale;
        option.setSlot(player);
    }
    setBombStop();
    scaleChange.Init();
    spriteScale = 1;
    action.Init(index);
    return 0;
}

PlayerInf::~PlayerInf()
{
    DebugPrint("shutdown PlayerInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    shots.Clear();
    if (g_GameData.isState0())
    {
        if (!flags.mode)
        {
            g_Sprt->setEraseGroup(SPRT_GROUP_PLAYER + player, false);
            g_Sprt->setEraseGroup(SPRT_GROUP_PLAYER + 1 + player, false);
            if (data)
            {
                FREE_OBJECT(data);
            }
            savedShotData = nullptr;
        }
    }
    else
    {
        if (!flags.mode)
        {
            g_Sprt->deleteSprtGroup(SPRT_GROUP_PLAYER + player);
            g_Sprt->deleteSprtGroup(SPRT_GROUP_PLAYER + 1 + player);
            if (data)
            {
                FREE_OBJECT(data);
            }
            savedShotData = nullptr;
        }
    }
}

void endPlayer(int index)
{
    endHit(index);
    g_GameData.GetSlot(index)->deletePlayer();
}

void PlayerInf::OptionCalc(int level)
{
    g_Sprt->setFieldIndex(player);
    shots.setOptionFlag(1);
    if (level < 0)
    {
        level = slot->getData()->getMainPower();
    }
    int count = slot->getData()->getMainPower();
    PlayerOptionInf *option;
    int i;
    if (slot->getData()->getPower() >= slot->getData()->getPowerMax())
    {
        option = &options[0];
        for (i = 0; i < count; ++i, ++option)
        {
            option->secondary.setErase();
            if (slot->getPlayer()->getSprtGroup())
            {
                option->secondary =
                    slot->getPlayer()->getSprtGroup()->startSprt(
                        nullptr,
                        data->fullPowerScript[
                            getWeaponStone(0)->getOptionType()]);
            }
            option->secondary.getSprt()->getOrigin().y = -999;
        }
    }
    else
    {
        option = &options[0];
        for (i = 0; i < MaxOptions; ++i, ++option)
        {
            option->secondary.sendInterrupt1();
            option->secondary.InitValue();
        }
    }
    if (slot->getPlayer()->getOptionCount() != count)
    {
        option = &options[0];
        for (i = 0; i < count; ++i, ++option)
        {
            option->flags.focused = getPlayer(0)->getFocus();
            option->sprite.setErase();
            option->index = i;
            option->offsets[0].convert(
                *slot->getWeaponStone()->getWidePoint(count, i));
            option->offsets[1].convert(
                *slot->getWeaponStone()->getNarrowPoint(count, i));
            option->point = options[i].targetPoint =
                slot->getPlayer()->getPoint() +
                (slot->getPlayer()->getFocus() ? options[i].offsets[1]
                                               : options[i].offsets[0]);
            option->sprite = slot->getPlayer()->getSprtGroup()->sprtNew(
                nullptr,
                data->optionScript[getWeaponStone(0)->getOptionType()],
                LAYER_PLAYER_OPTION);
            option->sprite.getSprt()->getOrigin().y = -999;
            option->state = 2;
            option->state108 = 0;
            option->flags.bit1 = 0;
            option->state10c = 0;
            getWeaponStone(0)->InitOption(option, i);
        }
        for (; i < MaxOptions; ++i, ++option)
        {
            option->state = 0;
            option->state108 = 0;
            option->sprite.sendInterrupt1();
        }
        optionCount = count;
        slot->getPlayer()->OptionReset(1);
    }
    option = &subOptions[0];
    for (i = 0; i < MaxSubOptions; ++i, ++option)
    {
        option->state = 0;
        option->state108 = 0;
        option->flags.bit1 = 0;
    }
}

float PlayerInf::getAim(const FVector &origin)
{
    float x = getPosition().x - origin.x;
    float y = getPosition().y - origin.y;
    if (y == 0 && x == 0)
    {
        return PI / 2;
    }
    return atan2f(y, x);
}

float PlayerInf::getAimTo(const FVector &pos)
{
    float x = pos.x - getPosition().x;
    float y = pos.y - getPosition().y;
    if (y == 0 && x == 0)
    {
        return PI / 2;
    }
    return atan2f(y, x);
}

int PlayerInf::getAttackLimit()
{
    return getWeaponStone(0)->isStoneActive()
               ? data->damageLimit[getCharaData(0)->GetFocusedStone()][PlayerShotDataInf::StoneAttack]
           : getFocus()
               ? data->damageLimit[getCharaData(0)->GetFocusedStone()][PlayerShotDataInf::Focused]
               : data->damageLimit[getCharaData(0)->GetNormalStone()][PlayerShotDataInf::Normal];
}

void PlayerInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
    OptionCalc(-1);
}

PlayerInf *startPlayer(int index)
{
    auto player = NEW_OBJECT(PlayerInf);
    if (!player)
    {
        return nullptr;
    }
    if (player->Init(index))
    {
        goto error;
    }
    startHit(index);
    return player;
error:
    if (player)
    {
        DELETE_OBJECT(player);
    }
    return nullptr;
}

void PlayerInf::DeathHit()
{
    getEnemy(0)->markBomb();
    slot->getCard()->ResetBonus();
    if (getWeaponStone(0)->getStoneState() == WeaponStoneInf::Attacking) {
        getWeaponStone(0)->setState(WeaponStoneInf::Hit);
        g_Sound.Play(45,0);
        setBarrierTime(4);
    } else {
        if (!flags.state3)
            g_Sound.Play(2,0);
        slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",22,getPosition(),0,-1,nullptr);
        slot->getCard()->ResetBonus();
        timer = 0;
        SetState(HitPending);
        barrierTime = 6;
        group->initSprite(&sprite,0,nullptr);
        setDelay(8);
    }
}

void PlayerInf::Graze(const FVector &pos, DWORD color)
{
    slot->getData()->addGrazes(1);
    {
        EffectParam param;
        param.position = pos;
        param.color = color;
        param.color.rgba.a = 255;
        slot->getEffect()->NewDelayed(g_GameRandom.Rand()%4,4,&param,nullptr);
    }
    getWeaponStone(0)->addGauge(pos,getStoneEnemy()->isActive() ? 1500 : 1000,ITEM_RANDOM_STONE);
    {
        int n = getEnemy(0)->hasBoss() ? 50 : 10;
        getCharaData(0)->addTally(n);
    }
    g_Sound.Play(42,pos.x);
}

PlayerHitResult PlayerInf::HitBox(const FVector &pos, const Vector2 &size, int grazeOnly)
{
    Vector2 lo, hi;
    FVector playerLo, playerHi;
    if (getFocus()) {
        playerLo = getPosition()-range.focusedHalf;
        playerHi = getPosition()+range.focusedHalf;
    } else {
        playerLo = getPosition()-range.normalHalf;
        playerHi = getPosition()+range.normalHalf;
    }
    lo.x = pos.x-size.x/2;
    lo.y = pos.y-size.y/2;
    hi.x = pos.x+size.x/2;
    hi.y = pos.y+size.y/2;
    if (playerLo.x > hi.x || playerLo.y > hi.y || playerHi.x < lo.x || playerHi.y < lo.y) {
        lo.x = pos.x-48.f/2;
        lo.y = pos.y-48.f/2;
        hi.x = pos.x+48.f/2;
        hi.y = pos.y+48.f/2;
        if (playerLo.x > hi.x || playerLo.y > hi.y || playerHi.x < lo.x || playerHi.y < lo.y)
            return PLAYER_NO_HIT;
        return PLAYER_GRAZE;
    }
    if (g_Front && g_Front->isMessage())
        return PLAYER_NO_HIT;
    if (grazeOnly)
        return PLAYER_GRAZE;
    if (GetState() == Dying)
        return PLAYER_NO_HIT;
    if (GetState() == HitPending)
        return PLAYER_NO_HIT;
    if (GetState() == State3)
        return PLAYER_NO_HIT;
    if (barrierTime > 0)
        return PLAYER_HIT;
    DeathHit();
    return PLAYER_HIT;
}

PlayerHitResult PlayerInf::HitCircle(const FVector &pos, float radius, int grazeOnly)
{
    float distance = getDistanceSqPos(getPosition(),pos);
    float r = focused ? range.focusedSize : range.normalSize;
    r = slot->getData()->getAreaScale()*r/100;
    if (isBoosted())
        r *= spriteScale*3.6f;
    if (distance >= r*r+radius*radius) {
        float nearRange = radius/2.5f;
        if (nearRange < 40)
            nearRange = 40;
        if (distance >= (r+nearRange)*(r+nearRange)+radius*radius)
            return PLAYER_NO_HIT;
        return PLAYER_GRAZE;
    }
    if (g_Front && g_Front->isMessage())
        return PLAYER_NO_HIT;
    if (grazeOnly)
        return PLAYER_GRAZE;
    if (GetState() == Dying)
        return PLAYER_NO_HIT;
    if (GetState() == HitPending)
        return PLAYER_NO_HIT;
    if (GetState() == State3)
        return PLAYER_NO_HIT;
    if (barrierTime > 0)
        return PLAYER_HIT;
    DeathHit();
    return PLAYER_HIT;
}

PlayerHitResult PlayerInf::HitRect(const FVector &pos, float rotation, float height, float width, int grazeOnly)
{
    FVector center;
    center = pos;
    float r = getFocus() ? range.focusedSize : range.normalSize;
    r = slot->getData()->getAreaScale()*r/100;
    if (!isHitRectCircle(center.x,center.y,width,height,rotation,getPosition().x,getPosition().y,
                    getFocus() ? range.focusedSize+30 : range.normalSize+30))
        return PLAYER_NO_HIT;
    if (!isHitRectCircle(center.x,center.y,width,height,rotation,getPosition().x,getPosition().y,r))
        return PLAYER_GRAZE;
    if (g_Front && g_Front->isMessage())
        return PLAYER_NO_HIT;
    if (grazeOnly)
        return PLAYER_GRAZE;
    if (GetState() == Dying)
        return PLAYER_NO_HIT;
    if (GetState() == HitPending)
        return PLAYER_NO_HIT;
    if (GetState() == State3)
        return PLAYER_NO_HIT;
    if (barrierTime > 0)
        return PLAYER_NO_HIT;
    DeathHit();
    return PLAYER_HIT;
}

void PlayerInf::setHidden()
{
    sprite.setHidden();
    SetState(Hidden);
    clearPlayer();
}

void PlayerInf::Reset()
{
    state = Playing;
    timer = 0;
    timeSinceReset = 0;
    flags.bit0 = 0;
    flags.state3 = 0;
    focusSprite.setErase();
    focusSprite = 0;
    spriteB.setErase();
    spriteB = 0;
    shots.Clear();
    onReturn();
    OptionCalc(-1);
    moveRate = 1;
    setBombStop();
    scaleChange.Init();
    spriteScale = 1;
    setAttackRate(1);
    for (auto &p : history)
        p = getPoint();
    deathDelay = 8;
    moveSpeed = int(data->speed * PlayerPoint::Scale);
    slowSpeed = int(data->slow * PlayerPoint::Scale);
    diagonalSpeed = int(data->diagonal * PlayerPoint::Scale);
    slowDiagonalSpeed = int(data->slowDiagonal * PlayerPoint::Scale);
    collect.speed = 5;
    collect.pickup = 30;
    collect.attract = 70;
    collect.valueC = 70;
    collect.line = 128;
    range.normalSize = 3;
    range.focusedSize = 3;
    range.normalHalf.x = range.normalHalf.y = range.normalSize/2;
    range.normalHalf.z = 10.f/2;
    range.focusedHalf.x = range.focusedHalf.y = range.focusedSize/2;
    range.focusedHalf.z = 10.f/2;
    deathDelay = 8;
    scripts[0] = 0;
    scripts[1] = 1;
    scripts[2] = 2;
    scripts[3] = 3;
    scripts[4] = 4;
    if (!getGamePlayData()->getPlayerIndex() && !g_GameData.isState0() && player == 1)
        setHidden();
}

int PlayerInf::Draw()
{
    if (GetState() == Dying)
        return FUNC_NEXT;
    g_Sprt->setCamera(LAYER_INGAME_ENTITY_START,player);
    sprite.world = getPosition();
    sprite.flags.origin = 1;
    g_Sprt->drawSprt(&sprite);
    g_Sprt->flush();
    return FUNC_NEXT;
}

void PlayerInf::setPosition(float x, float y)
{
    point.x = int(x * PlayerPoint::Scale);
    point.y = int(y * PlayerPoint::Scale);
    position.x = float(point.x) / PlayerPoint::Scale;
    position.y = float(point.y) / PlayerPoint::Scale;
    OptionReset(1);
}

void PlayerInf::processMove(int x, int y)
{
    inputVelocity.x = x*g_GameSpeed.Get();
    inputVelocity.y = y*g_GameSpeed.Get();
    if (direction)
        lastInputVelocity = inputVelocity;
    moveStep.x = int(inputVelocity.x);
    moveStep.y = int(inputVelocity.y);
    getPoint().x += moveStep.x;
    getPoint().y += moveStep.y;
    if (!isWarping()) {
        if (getPoint().x < -184 * PlayerPoint::Scale)
            getPoint().x = -184 * PlayerPoint::Scale;
        else if (getPoint().x > 184 * PlayerPoint::Scale)
            getPoint().x = 184 * PlayerPoint::Scale;
        if (getPoint().y < 32 * PlayerPoint::Scale)
            getPoint().y = 32 * PlayerPoint::Scale;
        else if (getPoint().y > int((FIELD_HEIGHT-16) * PlayerPoint::Scale))
            getPoint().y = int((FIELD_HEIGHT-16) * PlayerPoint::Scale);
    }
    getPosition().x = float(getPoint().x) / PlayerPoint::Scale;
    getPosition().y = float(getPoint().y) / PlayerPoint::Scale;
}

void PlayerInf::onReturn()
{
    flags.withdrawing = 0;
    for (int i = 0; i < 10; ++i) {
        options[i].sprite.sendInterrupt2();
        options[i].secondary.sendInterrupt2();
    }
    for (int i = 0; i < 12; ++i) {
        subOptions[i].sprite.sendInterrupt2();
        subOptions[i].secondary.sendInterrupt2();
    }
    withdrawTime = 0;
}

int PlayerInf::Move()
{
    static const int directions[9][2] = {
        {0,0}, {0,-1}, {0,1}, {-1,0}, {1,0},
        {-1,-1}, {1,-1}, {-1,1}, {1,1}
    };

    int x = 0, y = 0;
    int pad = g_Input->getInputIndex(player);
    if (isWarping()) {
        if (warpTime == 0)
            clearPlayer();
        warpTime++;
        if (isWarping() == 1) {
            if (warpTime == 1)
                g_Sound.Play(81,0);
            x = -256;
            y = 0;
            if (warpTime == 8) {
                x = 384 * PlayerPoint::Scale;
                OptionReset(1);
                OptionResetSub(1);
            }
        } else {
            if (warpTime == 1)
                g_Sound.Play(80,0);
            x = 256;
            y = 0;
            if (warpTime == 8) {
                x = -384 * PlayerPoint::Scale;
                OptionReset(1);
                OptionResetSub(1);
            }
        }
        if (warpTime == 8) {
            // The crossing check also occurs outside the two direction branches.
        }
        if (warpTime >= 16) {
            onReturn();
            setWarp(0);
        } else
            goto move;
    }

    if (PAD_HELD(pad,PAD_UP|PAD_LEFT) == (PAD_UP|PAD_LEFT))
        direction = UpLeft;
    else if (PAD_HELD(pad,PAD_DOWN|PAD_LEFT) == (PAD_DOWN|PAD_LEFT))
        direction = DownLeft;
    else if (PAD_HELD(pad,PAD_UP|PAD_RIGHT) == (PAD_UP|PAD_RIGHT))
        direction = UpRight;
    else if (PAD_HELD(pad,PAD_DOWN|PAD_RIGHT) == (PAD_DOWN|PAD_RIGHT))
        direction = DownRight;
    else if (PAD_HELD(pad,PAD_DOWN))
        direction = Down;
    else if (PAD_HELD(pad,PAD_UP))
        direction = Up;
    else if (PAD_HELD(pad,PAD_LEFT))
        direction = Left;
    else if (PAD_HELD(pad,PAD_RIGHT))
        direction = Right;
    else
        direction = Still;

    if (slot->getEnemy() && slot->getEnemy()->getEnemyCount() && timeSinceReset >= 4) {
        if (focused != (PAD_HELD(pad,PAD_SLOW) ? 1 : 0))
            focusPoint = point;
        focused = PAD_HELD(pad,PAD_SLOW) ? true : false;
    } else {
        focused = false;
        optionRate = 30;
    }
    x = directions[direction][0];
    y = directions[direction][1];
    if (getFocus()) {
        if (focusSprite == 0)
            focusSprite = slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",19);
        if (auto spr = focusSprite.getSprt()) {
            if (isBoosted())
                spr->setScale2((spriteScale-1)*2+1,(spriteScale-1)*2+1);
            else
                spr->setScale2(1,1);
        }
        x *= direction >= UpLeft ? slowDiagonalSpeed : slowSpeed;
        y *= direction >= UpLeft ? slowDiagonalSpeed : slowSpeed;
    } else {
        if (focusSprite.isAlive()) {
            g_Sprt->sendInterrupt(focusSprite,1);
            focusSprite = 0;
        }
        x *= direction >= UpLeft ? diagonalSpeed : moveSpeed;
        y *= direction >= UpLeft ? diagonalSpeed : moveSpeed;
    }
    x += int(moveOffset.x * PlayerPoint::Scale);
    y += int(moveOffset.y * PlayerPoint::Scale);
    x = int(x*moveRate);
    y = int(y*moveRate);
move:
    if (x < 0 && lastX >= 0)
        group->initSprite(&sprite,scripts[1],nullptr);
    else if (x == 0 && lastX < 0)
        group->initSprite(&sprite,scripts[2],nullptr);
    if (x > 0 && lastX <= 0)
        group->initSprite(&sprite,scripts[3],nullptr);
    else if (x == 0 && lastX > 0)
        group->initSprite(&sprite,scripts[4],nullptr);
    lastX = x;
    lastY = y;
    processMove(x,y);
    if (focusSprite.isAlive())
        focusSprite.setPosition(getPosition());
    if (y || x) {
        for (int i = 0; i < int(history.size())-1; ++i)
            history[history.size()-1-i] = history[history.size()-2-i];
        history[0] = getPoint();
    }
    if (flags.withdrawing)
        ++withdrawTime;
    for (auto &option : options)
        MoveOption(&option);
    for (auto &option : subOptions)
        MoveOption(&option);
    if (withdrawTime >= 30)
        optionCount = 0;
    return 0;
}

int PlayerInf::MoveOption(PlayerOptionInf *option)
{
    FVector pos;
    if (!option->state)
        return 0;
    if (option->flags.focused != getPlayer(0)->getFocus()) {
        if (slot->getData()->getPower() >= slot->getData()->getPowerMax()) {
            option->secondary.setErase();
            option->secondary = getSprtGroup()->sprtNew(
                nullptr, data->fullPowerScript[getWeaponStone(0)->getOptionType()]);
            option->secondary.sendInterruptNowVariant(0);
        }
        option->sprite.setErase();
        option->sprite = getSprtGroup()->sprtNew(
            nullptr, data->optionScript[getWeaponStone(0)->getOptionType()], LAYER_PLAYER_OPTION);
        option->sprite.sendInterruptNowVariant(0);
        option->flags.focused = getPlayer(0)->getFocus();
    }
    if (!flags.withdrawing) {
        if (!option->flags.bit1) {
            if (!getFocus()) {
                option->targetPoint = getPoint()+option->offsets[0];
                if (option->calcNormal)
                    (option->*option->calcNormal)();
            } else {
                option->targetPoint = getPoint()+option->offsets[1];
                if (option->calcFocused)
                    (option->*option->calcFocused)();
            }
        }
    } else {
        option->targetPoint = getPoint();
        if (withdrawTime >= 30) {
            option->state = 0;
            option->sprite.sendInterrupt1();
            option->secondary.sendInterrupt1();
            return 0;
        }
    }
    if (!option->snapFrames) {
        PlayerPoint step;
        if (optionRate >= 30) {
            step = (option->targetPoint-option->point)*optionRate/100;
            if (step != 0)
                option->point += step;
            else
                option->point = option->targetPoint;
        }
    } else {
        --option->snapFrames;
        option->point = option->targetPoint;
    }
    option->point.convert(pos);
    option->sprite.setOrigin(pos);
    option->secondary.setOrigin(pos);
    option->position = pos;
    return 0;
}

void PlayerActionInf::Init(int index)
{
    time = 0;
    hits = 0;
    lastHits = 0;
    duration = 0;
    displayTime = 0;
    setSlot(index);
    sprite = getUpgradeMenu()->getSprtGroup()->sprtNew("stone",14,-1,nullptr);
    sprite.setScale(0,0);
    dimmed = false;
}

void PlayerActionInf::PerformHit(int frames)
{
    time += frames;
    if (time > 30)
        time = 30;
    ++hits;
    lastHits = hits;
    if (maxHits < lastHits)
        maxHits = lastHits;
}

void PlayerActionInf::Calc()
{
    if (displayTime > 0) {
        displayTime--;
        if (displayTime <= 0)
            displayed = 0;
    }
    FVector pos1(0,0,0), pos2(0,0,0);
    if (duration == 0) {
    } else
        duration--;
    if (!dimmed) {
        if (getPlayer(0)->getPosition().x < -140 && getPlayer(0)->getPosition().y < 80)
            dimmed = true;
    } else {
        if (getPlayer(0)->getPosition().x > -120 || getPlayer(0)->getPosition().y > 96)
            dimmed = false;
    }
    time--;
    if (time <= 0) {
        sprite.setScale(0,0);
        hits = 0;
        time = 0;
    } else
        sprite.setScale(time.GetFloat()/30,1);
}

void PlayerActionInf::Draw()
{
    if (lastHits >= 1 && displayed < lastHits && isActive()) {
        displayed = lastHits;
        displayTime = 120;
    }
    if (displayed) {
        FVector pos(56,72,0);
        g_Ascii->setColor(0xffffff00);
        if (!isActive()) {
            if (displayTime % 6 < 3)
                g_Ascii->setColor(0xffffff00);
            else
                g_Ascii->setColor(0x80808080);
        }
        g_Ascii->setAlpha(dimmed ? 64 : 255);
        g_Ascii->setAlphaShadow(dimmed ? 64 : 255);
        g_Ascii->setStyle(6);
        g_Ascii->setLayer(0);
        g_Ascii->setScale(1,1);
        g_Ascii->setAnchor(2,2);
        g_Ascii->PrintfFast(pos,displayed);
        g_Ascii->setAnchor(1,2);
        g_Ascii->setScale(.8f,.8f);
        if (displayed > 1)
            g_Ascii->PrintfFast(pos,"hits");
        else
            g_Ascii->PrintfFast(pos,"hit");
        g_Ascii->setScale(1,1);
        g_Ascii->setColor(0xffffffff);
        g_Ascii->setAlpha(255);
        g_Ascii->setAlphaShadow(255);
        g_Ascii->setLayer(0);
        g_Ascii->setAnchor(1,1);
        g_Ascii->setStyle(0);
    }
}

void PlayerInf::Dead()
{
    if (!g_GameData.isSpellPractice() && !g_Front->isMessage()) {
        // No action remains here in the release executable.
    }
    getEnemy(0)->markBomb();
    slot->getEffect()->StartScript(EffectInf::MainGroup,21,getPosition(),0);
    slot->getData()->addLife(-1);
    slot->getData()->addMisses(1);
    getCharaData(0)->addStoneRankRed(-3);
    getCharaData(0)->addStoneRankBlue(-3);
    getCharaData(0)->addStoneRankYellow(-3);
    getCharaData(0)->addStoneRankGreen(-3);
    getCharaData(0)->addStonePower(-100);
    SetState(Dying);
    timer = 0;
    barrierTime = 180;
    group->initSprite(&sprite,0,nullptr);
    for (auto &option : options) {
        option.state = 0;
        option.sprite.sendInterrupt1();
        option.secondary.sendInterrupt1();
    }
    optionCount = 0;
    for (auto &option : subOptions) {
        option.state = 0;
        option.sprite.sendInterrupt1();
        option.secondary.sendInterrupt1();
    }
    slot->getCard()->ResetBonus();
    slot->getEnemy()->addLifeLost(1);
    slot->getEnemy()->setField40(0);
    getGamePlayData()->addTotalMisses(1);
}

int PlayerInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    int pad = g_Input->getInputIndex(player);
    switch (GetState()) {
    case Hidden:
        timer = 0;
        position = {0,480,0};
        point = {0,480};
        break;
    case Returning:
        if (timer <= 1)
            group->initSprite(&sprite,scripts[0]);
        getPoint().y = timer.Get()*(-80 * PlayerPoint::Scale)/60 + 480 * PlayerPoint::Scale;
        getPosition().y = float(getPoint().y) / PlayerPoint::Scale;
        OptionReset(1);
        for (auto &p : history)
            p = getPoint();
        if (timer >= 30) {
            slot->getBullet()->BreakArea(getPosition(),640,0,99999,0);
            slot->getLaser()->BreakCircle(getPosition(),640,0,0);
            slot->getHit()->newCircle(getPosition(),120,0,1,10).setBomb();
        } else {
            float radius = timer.Get()*512.f/30+64;
            slot->getLaser()->BreakCircle(deathPosition,radius,0,1);
            slot->getLaser()->BreakCircle(deathPosition,radius/4,0,0);
        }
        if (timer >= 60) {
            onReturn();
            SetState(Playing);
            timer = 0;
            goto play;
        }
        break;
    case Playing:
play:
        if (timer <= 1)
            group->initSprite(&sprite,scripts[0]);
        if (!g_Game->isFlag19() && slot->getBombInf() && slot->getBombInf()->isAble() && PAD_ACTION(pad,PAD_BOMB))
            slot->getBombInf()->Start();
        Move();
        break;
    case HitPending:
        if (timer >= deathDelay) {
            Dead();
            goto dead;
        } else {
            if (slot->getBombInf() && PAD_ACTION(pad,PAD_BOMB) && slot->getBombInf()->isAble()) {
                slot->getBombInf()->Start();
                DeadEnd();
            }
        }
        break;
    case Dying:
dead:
        if (timer == 3) {
            if (getCharaData(0)->getMainPower() >= 4)
                getCharaData(0)->subPower(getCharaData(0)->getPowerBase()*80/100);
            else if (getCharaData(0)->getMainPower() >= 3)
                getCharaData(0)->subPower(getCharaData(0)->getPowerBase()*60/100);
            else if (getCharaData(0)->getMainPower() >= 2)
                getCharaData(0)->subPower(getCharaData(0)->getPowerBase()*50/100);
            else
                getCharaData(0)->subPower(getCharaData(0)->getPowerBase()*40/100);
            FVector target(0,getPosition().y-224,0);
            float heading = getAimTo(target);
            ItemType drop[] = {ITEM_POWER, ITEM_POWER, ITEM_POWER, ITEM_POWER,
                               ITEM_POWER, ITEM_POWER, ITEM_POWER};
            for (int i = 0; i < 7; ++i) {
                float a = i*PI/28+heading-PI*3.5f/28;
                getItem(0)->New(drop[i], getPosition(), 0xffffffff, a, 3);
            }
            OptionCalc(-1);
        }
        if (timer >= 30) {
            if (flags.clearOnDeath)
                slot->getBullet()->BreakCircle(getPosition(),80,0);
            if (getCharaData(0)->getLife() < 0 && timer == 30) {
                if (!g_Replay->isPlaying())
                    g_Pause->OpenGameOver();
                timer++;
                break;
            }
            SetState(Returning);
            g_GameSpeed = 1;
            getHit(0)->newCircle(getPosition(),32,16,30,150);
            int bombs = 0;
            if (getCharaData(0)->getBombCount() < 2)
                bombs += getCharaData(0)->getBombDefault();
            else
                bombs += getCharaData(0)->getBombCount();
            getCharaData(0)->setBombCount(bombs);
            deathPosition = getPosition();
            setPosition(0,480);
            barrierTime = 280;
            timer = 0;
        }
        break;
    case State3:
        if (timer == 4) {
        } else if (timer == 15)
            slot->getLaser()->BreakAll(1,0);
        else if (timer == 30) {
        }
        break;
    case Drifting: {
        FVector step;
        angle.getVector(step,nullptr,1);
        GetNormalScale(&step,&step,2-timer.Get()*2.f/40);
        processMove(int(step.x * PlayerPoint::Scale),int(step.y * PlayerPoint::Scale));
        if (timer >= 40) {
            state = Playing;
            timer = 0;
        }
        break;
    }
    }
    if (timer5 > 0)
        timer5--;
    if (barrierTime > 0) {
        barrierTime--;
        auto spr = &sprite;
        if (timer.IsMultiple(3)) {
            spr->setColor2(0xff0000ff);
            spr->flags.gradient = 1;
        } else
            sprite.flags.gradient = 0;
    } else {
        sprite.flags.gradient = 0;
        if (isDamageUp()) {
            auto spr = &sprite;
            if (timer%8 < 4) {
                spr->setColor2(0xffff0000);
                spr->flags.gradient = 1;
            }
        } else if (getMoveSpeedBomb() > 1.01f) {
            auto spr = &sprite;
            if (timer%8 < 4) {
                spr->setColor2(0xffffff00);
                spr->flags.gradient = 1;
            }
        }
    }
    moveRate = 1;
    setVectorOffset(zeroVector);
    sprite.anim();
    if (isBoosted()) {
        if (scaleChange.length())
            spriteScale = scaleChange.Update();
        if (!scaleChange.length() || timer.Get()%3)
            sprite.setScale(spriteScale,spriteScale);
        else
            sprite.setScale(1,1);
    } else
        sprite.setScale(1,1);
    timer++;
    timeSinceReset++;
    shots.Calc();
    action.Calc();
    return FUNC_NEXT;
}
