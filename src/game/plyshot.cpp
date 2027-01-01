#include "core/stdafx.h"
#include "player.h"
#include "hit.h"
#include "scenes.h"
#include "laser.h"
#include "weaponstone.h"
#include "front.h"
#include "enemy.h"
#include "game.h"
#include "../core/input.h"
#include "../core/geometry.h"
#include "../core/random.h"
#include "../core/sound.h"

// Index zero selects no callback. The last null in each populated table is
// inferred from the indexing code and the adjacent tables.
static const ShotInf::InitFunc g_ShotInit[] = {
    nullptr, &ShotInf::InitClearTarget,
    &ShotInf::InitOscillate, &ShotInf::InitAimNearest,
    &ShotInf::InitAimColumn, &ShotInf::InitScatterFive,
    &ShotInf::InitAimLoose, &ShotInf::InitResetHoming,
    &ShotInf::InitBeam, &ShotInf::InitBeam,
    &ShotInf::InitScatterFour, &ShotInf::InitScatterByData,
    &ShotInf::InitAimHighest, &ShotInf::NoInit,
    &ShotInf::InitOption, &ShotInf::InitAimNear,
    &ShotInf::InitSpreadHalf, &ShotInf::InitAimOut,
    &ShotInf::NoInit, &ShotInf::InitShiftBelow,
    &ShotInf::InitAcquire, &ShotInf::InitPierce,
    &ShotInf::InitAcquireLoose, &ShotInf::InitSpreadNarrow,
    &ShotInf::InitShiftWide, &ShotInf::InitDrift,
    &ShotInf::InitFollowInput, &ShotInf::InitSlowBeam,
    &ShotInf::InitPierce, &ShotInf::InitDriftAngle,
    &ShotInf::InitPierce, &ShotInf::InitSpreadQuarter,
    nullptr,
};

static const ShotInf::CalcFunc g_ShotCalc[] = {
    nullptr, &ShotInf::CalcGuide,
    &ShotInf::CalcRunAccel, &ShotInf::CalcSeekRow,
    &ShotInf::CalcBeam, &ShotInf::CalcWideBeam,
    &ShotInf::CalcRunAccel, &ShotInf::CalcStraight,
    &ShotInf::CalcReflect, &ShotInf::CalcAccelerateSlow,
    &ShotInf::CalcDecelerate, &ShotInf::CalcSlowStart,
    &ShotInf::CalcRandomDrift, &ShotInf::CalcTrail,
    &ShotInf::CalcAccelerateSlow, &ShotInf::CalcClearPath,
    &ShotInf::CalcCurveUp,
    nullptr,
};

static const ShotInf::HitFunc g_ShotHit[] = {
    nullptr, &ShotInf::HitSpark,
    &ShotInf::HitBeam, &ShotInf::HitWideBeam,
    &ShotInf::HitBurst, &ShotInf::HitSound,
    &ShotInf::HitExpanding, &ShotInf::HitGlint,
    &ShotInf::HitLargeGlint, &ShotInf::HitNormal,
    &ShotInf::HitBurst,
    nullptr,
};

static const ShotInf::CalcFunc g_ShotDraw[] = {nullptr};

void PlayerShotCtrlInf::Init(int index)
{
    setSlot(index);
    data = slot->getPlayer()->getPlayerShotData();
    live.Init(nullptr);
    free.Init(nullptr);
    for (auto &shot : pool) {
        shot.Init(index);
        shot.link.InitData(&shot);
        free.Insert(&shot.link);
    }
    setShotClock(-1);
    longClock = -1;
    startTime = 0;
    angle = -PI/2;
    spread = 0;
    timer4 = 0;
    nextID = 1;
}

void PlayerShotCtrlInf::Clear()
{
    for (auto item : live)
        (**item)->setFree();
    setShotClock(-1);
    longClock = -1;
    startTime = 0;
    beamActive.fill(0);
}

int PlayerShotCtrlInf::Calc()
{
    flags.firing = 0;
    if (!g_Front->isMessage() && !g_Game->isStageEmpty() && !g_StageClear &&
        !g_Game->isBlocked() && startTime >= 20 && slot->getPlayer()->isTriggerEnabled() &&
        !slot->getPlayer()->isWarping() && !slot->getPlayer()->isBoosted()) {
        Shoot();
    } else {
        shotClock = -1;
        longClock = -1;
        state12578 = 0;
        state1257c = false;
        g_Sound.Stop(30);
        g_Sound.Stop(55);
    }
    slot->getWeaponStone()->InitAll(shotClock == -1);
    {
        int count = 0;
        for (auto item : live) {
            (**item)->Calc();
            ++count;
        }
        activeCount = count;
    }
    setOptionFlag(0);
    startTime++;
    cycle++;
    return 0;
}

int PlayerShotCtrlInf::Shoot()
{
    if (g_Game->isFlag19())
        return 0;
    int index = g_Input->getInputIndex(player);
    if (PAD_HELD(index,PAD_SHOT))
        flags.firing = 1;
    if (slot->getPlayer()->GetState() == PlayerInf::Playing) {
        if (getShotClock() < 0) {
            if (PAD_HELD(index,PAD_SHOT) && !flags.inhibit) {
                if (longClock < 0)
                    longClock = 0;
                setShotClock(0);
                goto shoot;
            }
        } else {
shoot:
            if (shotClock.Passed())
                slot->getWeaponStone()->MainShot(shotClock.Get(),longClock.Get(),slot->getData()->getMainPower());
            if (shotClock >= 14) {
                if (PAD_HELD(index,PAD_SHOT) && !flags.inhibit)
                    shotClock -= 14;
                else
                    shotClock = -1;
            } else
                shotClock++;
        }
        if (longClock >= 0) {
            if (longClock >= 119) {
                if (PAD_HELD(index,PAD_SHOT) && !flags.inhibit)
                    longClock -= 119;
                else
                    longClock = -1;
            } else
                longClock++;
        }
    } else {
        state12578 = 0;
        state1257c = false;
        shotClock = -1;
    }
    return 0;
}

void PlayerShotCtrlInf::addID()
{
    int n = (nextID+1)&0xffff;
    if (!(n &= 0xffff))
        n = 1;
    nextID = n | (player<<16);
}

ShotInf *PlayerShotCtrlInf::getNewShot()
{
    auto item = free.getTop();
    if (item) {
        item->Cut();
        live.InsertFirst(item);
        item->getData()->instanceID = nextID;
        addID();
        return item->getData();
    }
    auto shot = NEW_OBJECT(ShotInf);
    shot->link.InitData(shot);
    live.InsertFirst(&shot->link);
    shot->instanceID = nextID|0x1000000;
    shot->setSlot(0);
    addID();
    return shot;
}

void PlayerShotCtrlInf::setFree(ShotInf *shot)
{
    if (!shot->hasExtra())
        free.InsertFirst(&shot->link);
}

ShotInf *PlayerShotCtrlInf::getShot(int id)
{
    if (!id)
        return nullptr;
    for (auto item : live)
        if ((**item)->instanceID == id)
            return **item;
    return nullptr;
}

int PlayerShotCtrlInf::ShootOne(int id, int t, const FVector &pos, PlayerOptionInf *opt)
{
    auto def = slot->getPlayer()->getShotType(id);
    if (def->type == 2 && getFireLaserState(def->beamGroup,0)) {
        getFireLaser(def->beamGroup)->definitionID = id;
        return 0;
    }
    auto shot = getNewShot();
    if (!shot)
        return 0;
    if (shot->New(id,t,pos,opt,player))
        return -1;
    return 0;
}

int PlayerShotCtrlInf::Make(int t, int t2, int index)
{
    int i = 0;
    int pattern = index;
    auto def = data->patterns[pattern];
    while (def->period >= 0) {
        if (!def->period || (!def->period2 ? t%def->period == def->phase : t2%def->period2 == def->phase2)) {
            ShootOne((pattern<<8)|i,t,slot->getPlayer()->getPosition(),
                    !def->option ? nullptr : slot->getPlayer()->getAssist((def->option&15)-1));
        }
        ++i;
        ++def;
    }
    return 0;
}

int PlayerShotCtrlInf::ShootPosition(int index, int t, int t2, const FVector &pos)
{
    int i = 0;
    int pattern = index;
    auto def = data->patterns[pattern];
    while (def->period >= 0) {
        if (!def->period || (!def->period2 ? t%def->period == def->phase : t2%def->period2 == def->phase2)) {
            ShootOne((pattern<<8)|i,t,pos,
                    !def->option ? nullptr : slot->getPlayer()->getAssist((def->option&15)-1));
        }
        ++i;
        ++def;
    }
    return 0;
}

void ShotInf::setSlot(int index)
{
    player = index;
    slot = g_GameData.GetSlot(player);
    owner = slot->getPlayer()->getShots();
}

int ShotInf::New(int id, int t, const FVector &pos, PlayerOptionInf *opt, int index)
{
    setSlot(index);
    auto def = slot->getPlayer()->getShotType(id);
    state = Active;
    definitionID = id;
    timer = 0;
    damage = def->damage;
    size.x = def->width;
    size.y = def->height;
    option = opt;
    pierce = 0;
    flags.focused = slot->getPlayer()->getFocus();
    if (def->option&15) {
        if (flags.focused)
            damage += damage*getCharaData(0)->getInputFocusBonus()/100;
        else
            damage += damage*getCharaData(0)->getWideShotBonus()/100;
    }
    initFunc = g_ShotInit[def->init];
    calcFunc = g_ShotCalc[def->calc];
    drawFunc = g_ShotDraw[def->draw];
    onHit = g_ShotHit[def->hit];
    move.Init();
    if (!(def->option&15)) {
        move.SetPosition(pos);
    } else if ((def->option&15) == 6) {
        move.SetPosition(zeroVector);
    } else {
        FVector p;
        slot->getPlayer()->getOptionPos((def->option&15)-1).convert(p);
        move.SetPosition(p);
    }
    if (def->type == 2) {
        angle = def->angle;
        owner->setLaserState(def->beamGroup,1,0);
        owner->setLaser(def->beamGroup,this);
    }
    move.setSpeed(def->speed);
    if (def->angle >= 1000.f) {
        if (!(def->option&15))
            move.setRotation(def->angle);
        else {
            move.setRotation(slot->getPlayer()->getOptionRotation((def->option&15)-1)+g_GameRandom.GetRandSigned()*PI/12);
            move.setSpeed(def->speed+g_GameRandom.GetRandSigned()*2);
        }
    } else if (def->angle >= 995.f) {
        if (!(def->option&15))
            move.setRotation(def->angle);
        else
            move.setRotation(slot->getPlayer()->getOptionRotation((def->option&15)-1));
    } else
        move.setRotation(def->angle);
    move.UpdateVelocity();
    if (def->type != 4 && def->type != 5 && def->type != 6) {
        move.getPosition().x += def->x-move.getVelocity().x;
        move.getPosition().y += def->y-move.getVelocity().y;
    } else {
        move.getPosition().x += def->x;
        move.getPosition().y += def->y;
    }
    group = slot->getPlayer()->GetShotGroup();
    sprite = group->sprtNew(nullptr,def->sprite,-1,nullptr);
    auto spr = sprite.getSprt();
    switch (spr->flags.autoRotate) {
    case 1:
        spr->setRotateZ(def->angle);
        break;
    case 2: {
        Radian a(def->angle);
        if (a >= -PI/2 && a <= PI/2) {
            spr->setRotateZ(a);
            spr->setScaleW(fabsf(spr->getSprtScaleW()));
        } else {
            spr->setRotateZ(a+PI);
            spr->setScaleW(-fabsf(spr->getSprtScaleW()));
        }
        break;
    }
    case 3:
        spr->setRotateZ(normalizeAngle(def->angle+PI));
        break;
    case 4:
        spr->setRotateZ(normalizeAngle(def->angle+PI/2));
        break;
    case 5:
        spr->setRotateZ(normalizeAngle(def->angle-PI/2));
    }
    if (owner->isTriggerReduced()) {
        size.x *= .8f;
        size.y *= .8f;
        if (def->type != 2)
            spr->setScale2(.8f,.8f);
        else
            spr->setScale2(1,1);
    } else {
        if (def->type != 2)
            spr->setScale2(1.1f,1.1f);
        else
            spr->setScale2(1,1);
    }
    hit = slot->getHit()->newBox(move.getPosition(),size.x,size.y,move.GetAngle(),9999999,damage);
    auto area = hit.getHit();
    if (area) {
        area->setHitCallback(HitInf::ShotCallback);
        area->setShotID(instanceID);
        area->setShotFlag(1);
    }
    flags.syncHit = 1;
    if (initFunc && (this->*initFunc)(t)) {
        setFree();
        return -1;
    }
    if (def->sound >= 0)
        g_Sound.Play(def->sound,move.getPosition().x);
    spr->world = move.getPosition();
    return 0;
}

static int hasLeftField(const FVector *v, int)
{
    return   (v[0].x <= g_Main.getScreenCenter()-FIELD_WIDTH/2 || v[0].x >= g_Main.getScreenCenter()+FIELD_WIDTH/2 ||
          v[0].y <= g_Main.getScreenTop() || v[0].y >= g_Main.getScreenTop()+FIELD_HEIGHT) &&
             (v[1].x <= g_Main.getScreenCenter()-FIELD_WIDTH/2 || v[1].x >= g_Main.getScreenCenter()+FIELD_WIDTH/2 ||
          v[1].y <= g_Main.getScreenTop() || v[1].y >= g_Main.getScreenTop()+FIELD_HEIGHT) &&
             (v[2].x <= g_Main.getScreenCenter()-FIELD_WIDTH/2 || v[2].x >= g_Main.getScreenCenter()+FIELD_WIDTH/2 ||
          v[2].y <= g_Main.getScreenTop() || v[2].y >= g_Main.getScreenTop()+FIELD_HEIGHT) &&
             (v[3].x <= g_Main.getScreenCenter()-FIELD_WIDTH/2 || v[3].x >= g_Main.getScreenCenter()+FIELD_WIDTH/2 ||
          v[3].y <= g_Main.getScreenTop() || v[3].y >= g_Main.getScreenTop()+FIELD_HEIGHT);
}

int ShotInf::Calc()
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    if (def->duration > 0 && timer >= def->duration) {
        sprite.sendInterrupt1();
        timer = -999;
    }
    if (calcFunc && (this->*calcFunc)()) {
        setFree();
        return -1;
    }
    if (state != Ending) {
        move.addRotation(def->turn);
        move.addSpeed(def->acceleration);
    }
    move.Update();
    auto spr = g_Sprt->getSprt(sprite);
    if (!spr) {
        setFree();
        return -1;
    }
    if (def->type != 2 && def->type != 8) {
        FVector corners[4];
        spr->getPoint(corners);
        if (timer >= 15 && hasLeftField(corners,player)) {
            setFree();
            return -1;
        }
    }
    if (hit.getID() && flags.syncHit) {
        if (auto area = hit.getHit()) {
            area->setPosition(move.getPosition());
            area->setAngle(move.GetAngle());
            area->setBoxSize(size);
            area->setDamage(damage);
        }
    }
    spr->world = move.getPosition();
    switch (spr->flags.autoRotate) {
    case 1:
        spr->setRotateZ(move.GetAngle());
        break;
    case 2: {
        Radian a = move.GetAngle();
        if (a >= -PI/2 && a <= PI/2) {
            spr->setRotateZ(a);
            spr->setScaleW(fabsf(spr->getSprtScaleW()));
        } else {
            spr->setRotateZ(a+PI);
            spr->setScaleW(-fabsf(spr->getSprtScaleW()));
        }
        break;
    }
    case 3:
        spr->setRotateZ(normalizeAngle(move.GetAngle()+PI));
        break;
    case 4:
        spr->setRotateZ(normalizeAngle(move.GetAngle()+PI/2));
        break;
    case 5:
        spr->setRotateZ(normalizeAngle(move.GetAngle()-PI/2));
    }
    timer++;
    return 0;
}

void ShotInf::setFree()
{
    state = Free;
    sprite.setErase();
    if (slot->getHit()) {
        if (auto area = hit.getHit())
            area->setFree();
    }
    link.Cut();
    owner->setFree(this);
    int old = instanceID;
    instanceID = 0;
    if (old & 0x1000000)
        DELETE_OBJECT_NO_CLEAR(this);
}

int ShotInf::Hit()
{
    if (!pierce) {
        auto spr = sprite.getSprt();
        move.getPosition().z = .1f;
        spr->sendInterrupt1();
        state = Ending;
        move.setSpeed(move.getSpeed()/8);
        spr->world = move.getPosition();
        hit.setFree();
        hit = 0;
    }
    return damage;
}

int ShotInf::InitClearTarget(int)
{
    target = 0;
    return 0;
}

int ShotInf::InitResetHoming(int)
{
    target = 0;
    flags.seek = Searching;
    return 0;
}

int ShotInf::NoInit(int)
{
    return 0;
}

int ShotInf::InitOscillate(int)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    Radian turn;
    turn = (PI*2/120)*(getPlayer(0)->getShots()->getCycle()%120);
    turn = def->swing*sinf(turn);
    if (def->angle < -PI/2-.001f)
        turn *= -1;
    else if (def->angle < -PI/2+.001f)
        return 0;
    turn += def->angle;
    move.setRotation(turn);
    return 0;
}

int ShotInf::InitAimNearest(int)
{
    target = slot->getEnemy()->getNearest(move.getPosition(),400);
    if (target.getID()) {
        auto enemy = target.getEnemy();
        move.setRotation(getRelativeAngle(move.getPosition(),enemy->getPosition()));
    } else
        move.setRotation(-PI/2);
    return 0;
}

int ShotInf::InitAimLoose(int)
{
    target = slot->getEnemy()->getNearest(move.getPosition(),600);
    if (target.getID()) {
        auto enemy = target.getEnemy();
        move.setRotation(getRelativeAngle(move.getPosition(),enemy->getPosition())+g_GameRandom.GetRandSigned()*PI*5/180);
    } else
        move.setRotation(-PI/2);
    return 0;
}

int ShotInf::InitAimNear(int)
{
    auto enemy = slot->getEnemy()->getNearest(move.getPosition(),128);
    if (enemy.getID()) {
        auto e = enemy.getEnemy();
        move.setRotation(getRelativeAngle(move.getPosition(),e->getPosition()));
    } else
        move.setRotation(-PI/2);
    return 0;
}

int ShotInf::InitAimColumn(int)
{
    float distance = 999;
    for (auto node : slot->getEnemy()->GetList()) {
        if (!(**node)->getData()->isNoCollision() && !(**node)->getData()->isNoBarFlag() &&
            !(**node)->getData()->isNoTarget() && !(**node)->getData()->isUntargetable() &&
            (**node)->getPosition().y >= move.getPosition().y-24 &&
            std::abs((**node)->getPosition().x-move.getPosition().x) < distance) {
            distance = std::abs((**node)->getPosition().x-move.getPosition().x);
            move.setRotation(getRelativeAngle(move.getPosition(),(**node)->getPosition()));
        }
    }
    return 0;
}

int ShotInf::InitAimHighest(int)
{
    float distance = 999;
    for (auto node : slot->getEnemy()->GetList()) {
        if (!(**node)->getData()->isNoCollision() && !(**node)->getData()->isNoBarFlag() &&
            !(**node)->getData()->isNoTarget() && !(**node)->getData()->isUntargetable() &&
            (**node)->getPosition().y-move.getPosition().y < distance) {
            distance = (**node)->getPosition().y-move.getPosition().y;
            auto def = slot->getPlayer()->getShotType(definitionID);
            move.setRotation(getRelativeAngle(move.getPosition(),(**node)->getPosition())+g_GameRandom.GetRandSigned()*def->f0);
        }
    }
    return 0;
}

int ShotInf::InitBeam(int)
{
    size.x = 0;
    g_Sound.Play(20,slot->getPlayer()->getPosition().x);
    auto area = hit.getHit();
    if (area) {
        area->setInterval(1);
        area->SetWidth(0);
    }
    flags.syncHit = 0;
    return 0;
}

int ShotInf::InitSlowBeam(int)
{
    size.x = 0;
    g_Sound.Play(20,slot->getPlayer()->getPosition().x);
    auto area = hit.getHit();
    if (area) {
        area->setInterval(4);
        area->SetWidth(0);
    }
    flags.syncHit = 0;
    return 0;
}

int ShotInf::InitScatterFive(int)
{
    Radian a = move.GetAngle()+g_GameRandom.GetRandSigned()*PI*5/180;
    move.setRotation(a);
    return 0;
}

int ShotInf::InitScatterFour(int)
{
    move.setRotation(move.GetAngle()+g_GameRandom.GetRandSigned()*PI*2/90);
    return 0;
}

int ShotInf::InitScatterByData(int)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    move.setRotation(move.GetAngle()+g_GameRandom.GetRandSigned()*def->f0);
    return 0;
}

int ShotInf::InitOption(int)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    FVector p;
    option->getPoint().convert(p);
    move.SetPosition(p);
    move.setRotation(owner->getTargetAngle()+def->angle+def->f0*owner->getSpread());
    return 0;
}

int ShotInf::InitSpreadHalf(int)
{
    move.setRotation(g_GameRandom.GetRandAngleDirect()*.5f+(-PI/2));
    return 0;
}

int ShotInf::InitSpreadNarrow(int)
{
    move.setRotation(g_GameRandom.GetRandAngleDirect()*.2f+(-PI/2));
    return 0;
}

int ShotInf::InitSpreadQuarter(int)
{
    move.setRotation(g_GameRandom.GetRandAngleDirect()*.25f+(-PI/2));
    return 0;
}

int ShotInf::InitShiftWide(int)
{
    move.addPositionX(g_GameRandom.GetRandSigned()*32);
    sprite.setScale(2,2);
    return 0;
}

int ShotInf::InitAimOut(int)
{
    move.setRotation(slot->getPlayer()->getAimTo(move.getPosition())+g_GameRandom.GetRandSigned()*(PI/180)*2);
    move.setSpeed(16);
    return 0;
}

int ShotInf::InitShiftBelow(int)
{
    move.setPosY(480);
    move.addPositionX(g_GameRandom.GetRandSigned()*32);
    return 0;
}

int ShotInf::InitAcquire(int)
{
    if (!slot->getEnemy()) {
        target = 0;
        goto end;
    } else if (!target.getID())
        target = slot->getEnemy()->getNearest(move.getPosition(),640);
    if (target.getID()) {
        if (!slot->getEnemy()->isEnemy(target.getID())) {
            target = 0;
            goto end;
        }
        auto enemy = target.getEnemy();
        if (enemy->isNotTarget()) {
            target = 0;
            goto end;
        }
        move.setRotation(getRelativeAngle(move.getPosition(),enemy->getPosition()));
    }
end:
    return 0;
}

int ShotInf::InitAcquireLoose(int)
{
    if (!slot->getEnemy()) {
        target = 0;
        goto end;
    } else if (!target.getID())
        target = slot->getEnemy()->getNearest(move.getPosition(),640);
    if (target.getID()) {
        if (!slot->getEnemy()->isEnemy(target.getID())) {
            target = 0;
            goto end;
        }
        auto enemy = target.getEnemy();
        if (enemy->isNotTarget()) {
            target = 0;
            goto end;
        }
        float a = getRelativeAngle(move.getPosition(),enemy->getPosition())+g_GameRandom.GetRandSigned()*PI*5/90;
        move.setRotation(a);
    }
end:
    return 0;
}

int ShotInf::InitPierce(int)
{
    pierce = 1;
    return 0;
}

int ShotInf::InitDrift(int)
{
    pierce = 1;
    move.setRotation(g_GameRandom.GetRandSigned()*(PI/18)+(-PI/2));
    vars[0] = 0;
    vars[1] = 0;
    return 0;
}

int ShotInf::InitFollowInput(int)
{
    pierce = 1;
    flags.syncHit = 0;
    move.setRotation(slot->getPlayer()->getPositionInput().x < -.1f ? -(PI/180)*6+(-PI/2) :
                  slot->getPlayer()->getPositionInput().x > .1f ? PI/180*6+(-PI/2) : -PI/2);
    return 0;
}

int ShotInf::InitDriftAngle(int)
{
    move.addRotation(g_GameRandom.GetRandSigned()*(PI/18));
    return 0;
}

int ShotInf::CalcGuide()
{
    if (state == Ending)
        return 0;
    if (!slot->getEnemy()) {
        target = 0;
        goto noTarget;
    } else if (!target.getID())
        target = slot->getEnemy()->getNearest(move.getPosition(),256);
    if (target.getID()) {
        if (!slot->getEnemy()->isEnemy(target.getID())) {
            target = 0;
            goto noTarget;
        }
        auto enemy = target.getEnemy();
        if (enemy->isNotTarget()) {
            target = 0;
            goto noTarget;
        }
        float aim = getRelativeAngle(move.getPosition(),enemy->getPosition());
        float delta = subAngle(aim,move.GetAngle());
        float speed = move.getSpeed();
        if (GetTimer() < 60) {
            if (fabsf(delta) >= PI*1/4) {
                speed -= .2f;
                if (speed < 4)
                    speed = 4;
            } else if (fabsf(delta) < PI/12) {
                speed += .2f;
                if (speed > 16)
                    speed = 16;
            }
            move.setRotation(move.GetAngle()+delta*.08f);
            move.setSpeed(speed);
        } else {
            move.setSpeed(speed+.2f);
        }
    } else {
    noTarget:
        float speed = move.getSpeed();
        speed += .1f;
        if (speed > 16)
            speed = 16;
        move.setSpeed(speed);
    }
    return 0;
}

int ShotInf::CalcRunAccel()
{
    if (state == Active)
        move.addSpeed(.3f);
    return 0;
}

int ShotInf::CalcSeekRow()
{
    if (state == Ending)
        return 0;
    if (flags.seek == Searching) {
        if (!slot->getEnemy())
            target = 0;
        else if (!target.getID()) {
            FVector pos = move.getPosition();
            for (auto node : slot->getEnemy()->GetList()) {
                if ((**node)->isVisibleBar() && !(**node)->isNotTarget() &&
                    pos.y >= (**node)->getPosition().y-16 && pos.y <= (**node)->getPosition().y+16 &&
                    (pos.x <= (**node)->getPosition().x-16 || pos.x >= (**node)->getPosition().x+16)) {
                    flags.seek = Turning;
                    getShotVisual().sendInterrupt2();
                    setCounter2(0);
                    move.setSpeed(0);
                    rowTarget = (**node)->getPosition();
                    break;
                }
            }
        }
    }
    if (flags.seek == Turning) {
        if (GetTimer2() == 4) {
            if (move.GetX() > rowTarget.x)
                move.setRotation(-PI);
            else
                move.setRotation(0);
            move.setSpeed(14);
            flags.seek = Launched;
        }
        addCounter2(1);
    }
    return 0;
}

int ShotInf::CalcStraight()
{
    if (state == Ending)
        return 0;
    return 0;
}

int ShotInf::CalcReflect()
{
    if (state != Active)
        return 0;
    if (move.GetX() < -192 || move.GetX() > 192)
        move.setRotation((-PI/2)*2-move.GetAngle());
    return 0;
}

int ShotInf::CalcAccelerateSlow()
{
    if (state == Active)
        move.addSpeed(.1f);
    return 0;
}

int ShotInf::CalcDecelerate()
{
    if (state == Active)
        move.addSpeed(-.22f);
    if (GetTimer() >= 20)
        return -1;
    return 0;
}

int ShotInf::CalcSlowStart()
{
    if (state != Active)
        return 0;
    if (GetTimer() < 120) {
        if (move.getSpeed() > 0) {
            move.addSpeed(-.95f);
            if (move.getSpeed() <= .2f)
                move.setSpeed(.2f);
        }
    } else
        move.addSpeed(.2f);
    return 0;
}

int ShotInf::CalcRandomDrift()
{
    if (!(timer%30)) {
        vars[0] = g_GameRandom.GetRandSigned()*(PI/180);
        vars[1] = g_GameRandom.GetRandSigned()*.2f;
    }
    move.addRotation(vars[0]);
    if (move.getSpeed() >= 2 || vars[1] >= 0)
        move.addSpeed(vars[1]);
    return 0;
}

int ShotInf::CalcTrail()
{
    move.addSpeed(.1f);
    float length = 16;
    auto part = sprite.getChild(9,0);
    if (part) {
        part->setScaleW(move.getSpeed()+part->getSprtScaleW());
        length = part->getSprtScaleW();
    }
    auto area = hit.getHit();
    if (area) {
        FVector pos;
        Vector2 extent;
        GetNormalScale(&pos,&move.getVelocity(),-length/2);
        pos += move.getPosition();
        area->setPosition(pos);
        area->setAngle(move.GetAngle());
        extent = {length,28};
        area->setBoxSize(extent);
        area->setDamage(damage);
    }
    if (timer >= 130)
        return 1;
    return 0;
}

int ShotInf::CalcClearPath()
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    if (timer == def->stopTime) {
        move.setSpeed(0);
        move.setVelocityFixed(1);
        sprite.sendInterrupt2();
        g_Sound.Play(27,player == 0 ? -100.f : 100.f);
    } else if (timer > def->stopTime && timer <= def->stopTime+10) {
        FVector delta;
        rotatePointXY(delta,{4,0,0},move.GetAngle());
        move.addPosition(delta);
    }
    if (timer >= def->stopTime+10 && timer < def->stopTime+20) {
        FVector extent(24,56,0);
        slot->getBullet()->BreakArea(move.getPosition(),extent,move.GetAngle(),0,0);
        slot->getLaser()->BreakBox(move.getPosition(),extent,move.GetAngle(),0,1);
    }
    return 0;
}

int ShotInf::CalcCurveUp()
{
    if (state == Active) {
        move.addSpeed(.1f);
        move.addRotation((-PI/2-move.GetAngle())*.05f);
    }
    return 0;
}

static bool isBeam(PlayerShotDataInf *data, int option, int index)
{
    auto def = data->patterns[index];
    while (def->period >= 0) {
        if ((def->option&15) == option && def->type == 2)
            return true;
        ++def;
    }
    return false;
}

int ShotInf::CalcBeam()
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    FVector pos, delta;
    if (option)
        option->getPoint().convert(pos);
    else
        pos = slot->getPlayer()->getPosition();
    move.SetPosition(pos);
    move.addPosition({def->x,def->y,0});
    Radian from = move.GetAngle();
    Radian to(def->angle);
    if (fabsf(from-to) > .001f)
        move.setRotation((to-from)*.4f+from);
    else
        move.setRotation(to);
    if (state == Ending)
        return 0;
    g_Sound.setPan(20,slot->getPlayer()->getPosition().x);
    if (size.x < 512) {
        size.x += 18;
        auto area = hit.getHit();
        if (area)
            area->SetWidth(size.x);
    }
    setSpeedXY(delta,move.GetAngle(),size.x/2);
    pos += delta;
    pos.z = 0;
    auto spr = getShotVisual().getSprt();
    if (spr) {
        spr->setSpan(size.x);
        spr->setTextureScaleX(size.x/512);
    }
    auto area = hit.getHit();
    if (area) {
        area->setPosition(pos);
        area->setDamage(def->damage);
        area->setRotation(move.GetAngle());
    }
    if (!beamContact && state == Active && beamEffect == 1) {
        getShotVisual().sendInterrupt3();
        beamEffect = 0;
    }
    if (state == Active) {
        if (!def->beamTime && owner->getShotClock() < 0)
            goto stop;
        if (slot->getPlayer()->GetState() == PlayerInf::Dying)
            goto stop;
        if (slot->getPlayer()->GetState() == PlayerInf::HitPending)
            goto stop;
        if (owner->isActive())
            goto stop;
        if (g_Front && g_Front->isMessage())
            goto stop;
        if (!slot->getEnemy())
            goto stop;
        if (def->beamTime > 0 && timer >= def->beamTime)
            goto stop;
        if (option) {
            if (!isBeam(getPlayer(0)->getPlayerShotData(),option->getFireIndex()+1,getWeaponStone(0)->getShotIndex()))
                goto stop;
        }
        if (getWeaponStone(0)->isStoneDisabled())
            goto stop;
        goto end;
    stop:
        auto box = hit.getHit();
        if (box)
            box->setFree();
        state = Ending;
        getShotVisual().sendInterrupt1();
        owner->setLaserState(def->beamGroup,0,0);
        g_Sound.Stop(20);
    }
end:
    beamContact = 0;
    return 0;
}

int ShotInf::CalcWideBeam()
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    FVector pos, delta;
    if (option)
        option->getPoint().convert(pos);
    else
        pos = slot->getPlayer()->getPosition();
    move.SetPosition(pos);
    move.addPosition({def->x,def->y,0});
    pos = move.getPosition();
    Radian from = move.GetAngle();
    Radian to(def->angle);
    if (fabsf(from-to) > .001f)
        move.setRotation((to-from)*.1f+from);
    else
        move.setRotation(to);
    if (state == Ending)
        return 0;
    g_Sound.setPan(20,slot->getPlayer()->getPosition().x);
    if (size.x < 512) {
        size.x += 18;
        auto area = hit.getHit();
        if (area)
            area->SetWidth(size.x);
    }
    setSpeedXY(delta,move.GetAngle(),size.x/2);
    pos += delta;
    pos.z = 0;
    auto spr = getShotVisual().getSprt();
    if (spr) {
        spr->setSpan(size.x);
        spr->setTextureScaleX(size.x/512);
    }
    auto area = hit.getHit();
    if (area) {
        area->setPosition(pos);
    }
    if (!beamContact && state == Active && beamEffect == 1) {
        getShotVisual().sendInterrupt3();
        beamEffect = 0;
    }
    if (state == Active) {
        if (!def->beamTime && owner->getShotClock() < 0)
            goto stop;
        if (g_Front && g_Front->isMessage())
            goto stop;
        if (!slot->getEnemy())
            goto stop;
        if (!getWeaponStone(0)->getStoneState())
            goto stop;
        goto end;
    stop:
        auto box = hit.getHit();
        if (box)
            box->setFree();
        state = Ending;
        getShotVisual().sendInterrupt1();
        owner->setLaserState(def->beamGroup,0,0);
        g_Sound.Stop(20);
    }
end:
    beamContact = 0;
    return 0;
}

// All four numeric hit notifications enter the same empty release-build routine.
// Its original name is unknown. No points are added here.
static void ShotHitValue(int) {}

int ShotInf::HitSpark(const FVector &, const Vector2 *, float, float)
{
    auto id = slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",148,move.getPosition(),
        move.GetAngle()+g_GameRandom.GetRandSigned(PI/180*20)+PI,-1,nullptr);
    auto spr = id.getSprt();
    spr->setRGBA_R(BYTE(g_GameRandom.Rand(128))+127);
    spr->setRGBA_G(BYTE(g_GameRandom.Rand(64))+64);
    spr->setRGBA_B(BYTE(g_GameRandom.Rand(64))+64);
    spr->setRGBA_A(BYTE(g_GameRandom.Rand(64))+96);
    ShotHitValue(50);
    return Hit();
}

int ShotInf::HitNormal(const FVector &, const Vector2 *, float, float)
{
    return Hit();
}

int ShotInf::HitSound(const FVector &pos, const Vector2 *, float, float)
{
    g_Sound.Play(40,pos.x);
    return Hit();
}

int ShotInf::HitGlint(const FVector &, const Vector2 *, float, float)
{
    auto id = slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",148,move.getPosition(),
        move.GetAngle()+g_EffectRandom.GetRandSigned(PI/180*20),-1,nullptr);
    return Hit();
}

int ShotInf::HitLargeGlint(const FVector &, const Vector2 *, float, float)
{
    auto id = slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect",148,move.getPosition(),
        move.GetAngle()+g_EffectRandom.GetRandSigned(PI/180*20),-1,nullptr);
    auto spr = id.getSprt();
    spr->setInterpScale(20,0,{1,1},{3,3});
    spr->setRGBA_R(BYTE(g_EffectRandom.Rand(128))+127);
    spr->setRGBA_G(BYTE(g_EffectRandom.Rand(128))+64);
    spr->setRGBA_B(BYTE(g_EffectRandom.Rand(64))+64);
    return Hit();
}

int ShotInf::HitBurst(const FVector &, const Vector2 *, float, float)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    auto area = slot->getHit()->getHit(slot->getHit()->newCircle(move.getPosition(),24,1,16,def->damage));
    if (!area)
        return 0;
    area->setInterval(2);
    area->setSpeed(.3f);
    area->setRotation(-PI/2);
    area->setShotFlag(1);
    getShotVisual().sendInterrupt1();
    state = Ending;
    area = hit.getHit();
    if (!area)
        return 0;
    area->setFree();
    hit = 0;
    move.setSpeed(.3f);
    area->setPositionMove(move);
    g_Sound.Play(65,move.getPosition().x);
    ShotHitValue(200);
    return damage;
}

int ShotInf::HitExpanding(const FVector &, const Vector2 *, float, float)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    auto area = slot->getHit()->getHit(slot->getHit()->newCircle(move.getPosition(),24,def->f0,20,def->damage));
    if (!area)
        return 0;
    area->setInterval(4);
    area->setShotFlag(1);
    getShotVisual().sendInterrupt1();
    state = Ending;
    move.setSpeed(2);
    area->setPositionMove(move);
    area = hit.getHit();
    if (!area)
        return 0;
    area->setFree();
    hit = 0;
    g_Sound.Play(65,move.getPosition().x);
    return damage;
}

int ShotInf::HitWideBeam(const FVector &, const Vector2 *, float, float)
{
    beamContact = 1;
    if (beamEffect == 0) {
        getShotVisual().sendInterrupt2();
        beamEffect = 1;
    }
    if (GetTimer().IsMultiple(1)) {
        ShotHitValue(100);
        auto area = hit.getHit();
        return area ? area->getDamagePower() : 0;
    }
    return 0;
}

int ShotInf::HitBeam(const FVector &pos, const Vector2 *extent, float rotation, float radius)
{
    auto def = slot->getPlayer()->getShotType(definitionID);
    beamContact = 1;
    if (beamEffect == 0) {
        getShotVisual().sendInterrupt2();
        beamEffect = 1;
    }
    if (!extent) {
        auto area = hit.getHit();
        if (!area)
            return 0;
        float nearHit, farHit;
        getBeamHitRange(&nearHit,&farHit,move.getPosition(),move.GetAngle(),pos,radius+area->getSizeY()/2);
        size.x = nearHit+8;
        if (size.x < 0)
            size.x = 0;
        area->SetWidth(size.x);
    } else {
        FVector first, last;
        auto area = hit.getHit();
        if (!area)
            return 0;
        if (findLineRect(&first,&last,move.getPosition(),move.GetAngle(),pos.x,pos.y,
                     extent->x+area->getSizeY(),extent->y+area->getSizeY(),rotation)) {
            if (fabsf(subAngle(getRelativeAngle(move.getPosition(),first),move.GetAngle())) < PI/2) {
                first -= move.getPosition();
                size.x = getLengthXY(first)+8;
            } else
                size.x = 0.f+8;
            if (size.x < 0)
                size.x = 0;
            area->SetWidth(size.x);
        } else {
            FVector diff = pos;
            diff -= move.getPosition();
            size.x = getLengthXY(diff)-24;
            if (size.x < 0)
                size.x = 0;
            area->SetWidth(size.x+16);
        }
    }
    if (GetTimer().IsMultiple(2)) {
        FVector p, v;
        setSpeedXY(p,move.GetAngle(),size.x);
        p += move;
        setSpeedXY(v,move.GetAngle(),64);
        p.z = 0;
        v.z = 0;
        SprtID id;
        id = group->sprtNew(nullptr,def->hitSprite,p,0,-1,nullptr);
        slot->getEffect()->addSprite(id);
        id.setRotateZ(move.GetAngle());
        id.getSprt()->setInterpPosition(20,4,zeroVector,v);
    }
    if (GetTimer().IsMultiple(4)) {
        ShotHitValue(100);
        auto area = hit.getHit();
        return area ? area->getDamagePower() : 0;
    }
    return 0;
}
