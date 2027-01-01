#include "core/stdafx.h"
#include "enemy.h"
#include "game.h"
#include "front.h"
#include "card.h"
#include "bomb.h"
#include "mother.h"
#include "../core/log.h"
#include "../core/filectrl.h"
#include "background.h"
#include "bullet.h"
#include "item.h"
#include "player.h"
#include "hit.h"
#include "stoneenemy.h"
#include "weaponstone.h"
#include "../core/sound.h"
#include "../core/random.h"
#include "../core/geometry.h"

unsigned g_LastEnemyID;

// Six calls share this implementation in the release executable.
int ResourceHook()
{
    return 0;
}

const FVector &EnemyID::getPosition()
{
    return getEnemy() ? getEnemy()->getPosition() : zeroVector;
}
int g_NextEnemyID;
int g_ExtraGalleryMode = -1;
using EclFile = std::pair<SptFileHeader *, std::pmr::string>;

std::pmr::list<EclFile> g_EclFiles;

EnemyCtrlInf::EnemyCtrlInf() noexcept
{
    DebugPrint("initialize EnemyCtrlInf\n");
    incrementID();
}

int EnemyCtrlInf::incrementID()
{
    g_LastEnemyID = g_NextEnemyID;
    ++g_NextEnemyID;
    if (!(g_NextEnemyID &= 0xffff))
    {
        ++g_NextEnemyID;
    }
    g_NextEnemyID |= player << 16;
    return g_LastEnemyID;
}

EnemyInf *EnemyID::getEnemy()
{
    EnemyInf *result = nullptr;
    if (::getEnemy(0))
    {
        result = ::getEnemy(0)->getEnemy(id);
    }
    return result;
}

EnemyInf *EnemyCtrlInf::Spawn(const char *name, const EnemySpawnInf &info, EnemyInf *parent)
{
    auto enemy = NEW_OBJECT(EnemyInf);
    enemy->InitEnemy(player, name);

    if (parent)
    {
        parent->children.Insert(&enemy->childLink);
    }

    enemy->Spawn(info);
    live.InsertFirst(&enemy->link);
    ++count;
    return enemy;
}

EnemyInf::~EnemyInf()
{
    for (auto item : children)
    {
        item->getData()->FreeParent();
    }
    childLink.Cut();
    slot->getEnemy()->Delete(this);
    if (!data.flags.uncounted)
    {
        if (data.flags.boss)
        {
            slot->getEnemy()->setBoss(data.bossIndex, nullptr);
        }
        for (auto &entry : data.sprites)
        {
            entry.sprite.setErase();
        }
    }
    DELETE_OBJECT(data.render);
}

void EnemyCtrlInf::Delete(EnemyInf *enemy)
{
    if (current == &enemy->link)
    {
        current = enemy->link.Next();
    }
    enemy->link.Cut();
    if (!enemy->data.flags.uncounted)
    {
        --count;
    }
}

void EnemyCtrlInf::Shutdown()
{
    for (int i = 0; i < int(groups.size()); ++i)
    {
        g_Sprt->setEraseGroup(SPRT_GROUP_ENEMY + i, false);
    }
    for (auto item : live)
    {
        DELETE_OBJECT_NO_CLEAR(item->getData());
    }
    stage.bosses.fill(EnemyID(0));
    names.clear();
    StopFunc();
    stateCC = 0;
    stage.state34 = 0;
    stage.state30 = 0;
    stage.params.init();
}

EnemyID EnemyCtrlInf::getNearest(const FVector &pos, float range)
{
    EnemyInf *closest = nullptr;
    range *= range;
    for (auto item : live)
    {
        auto enemy = item->getData();
        if (!enemy->data.flags.script.noCollision && !enemy->data.flags.script.hidden && !enemy->data.flags.noTarget &&
            !enemy->data.flags.untargetable)
        {
            float dist = getDistanceSqPos(pos, enemy->getPosition());
            if (dist < range)
            {
                range = dist;
                closest = enemy;
            }
        }
    }
    EnemyID result;
    if (closest)
    {
        result = closest->getID();
    }
    else
    {
        result = 0;
    }
    return result;
}

SprtGroupInf *EnemyCtrlInf::getSprtGroup(int index)
{
    return index == BackgroundGroup ? g_BackGround->getSprtGroup()
           : index == BulletGroup ? slot->getBullet()->getSprtGroup()
           : index == EffectGroup ? slot->getEffect()->getSprtGroup(EffectInf::MainGroup)
                        : groups.at(index);
}

void EnemyCtrlInf::Break()
{
    for (auto item : live)
    {
        auto enemy = item->getData();
        if ((!enemy->data.flags.script.hidden && !enemy->data.flags.script.keepAlive && !enemy->data.flags.bit38 &&
             !enemy->data.flags.boss && !enemy->data.flags.script.protectedEnemy) ||
            enemy->data.flags.script.forceRemove)
        {
            enemy->data.drops.Init();
            enemy->data.offset.x = 0;
            enemy->data.offset.y = 192;
            enemy->data.phase.weight = 0;
            enemy->Die();
            for (auto &entry : enemy->data.sprites)
            {
                entry.sprite.setErase();
            }
            enemy->data.sprites.clear();
            enemy->data.flags.parentGone = 1;
        }
    }
    stage.timer++;
}

int EnemyCtrlInf::Init(int index, const char *script)
{
    {
        g_GameData.GetSlot(index)->SetEnemy(this);
        setSlot(index);
        resource = NEW_OBJECT(EclResourceInf);
        resource->setSlot(index);
    }
    resource->Load(script);

    calc = createCalcFuncStop(36, calcFunc, this);
    draw = createDrawFuncStop(23, drawFunc, this);
    stage.timer = 0;
    stage.limit = 99999;
    stateC8 = 0;
    return 0;
}

int EnemyCtrlInf::Init2(const char *script)
{
    stage.timer = 0;
    live.Init(nullptr);
    script = nullptr;
    return 0;
}

struct EclIncludeHeader
{
    unsigned id;
    unsigned count;
};

int EclResourceInf::EclIncludes(char *data)
{
    auto header = (EclIncludeHeader *)data;
    if (header->id != 'MINA')
    {
        return 0;
    }
    char *name = (char *)&header[1];
    for (unsigned i = 0; i < header->count; ++i)
    {
        int index = player + i * 2;
        if (!slot->getEnemy()->getSprtGroup(i + EnemyCtrlInf::FirstScriptGroup))
        {
            if (auto group = g_Sprt->getSprtGroupByName(name))
            {
                slot->getEnemy()->setScriptGroup(i + EnemyCtrlInf::FirstScriptGroup, group);
                DebugPrint("%s is skiped\n", name);
            }
            else
            {
                if (!slot->getEnemy()->setScriptGroup(i + EnemyCtrlInf::FirstScriptGroup,
                                                      g_Sprt->preloadAnim(index + SPRT_GROUP_ENEMY, name)))
                {
                    g_Log.addLog("データが壊れています\r\n");
                    return -1;
                }
            }
        }
        name += std::strlen(name) + 1;
    }
    if ((name - data) % 4)
    {
        name += 4 - (name - data) % 4;
    }
    auto includes = (EclIncludeHeader *)name;
    if (includes->id != 'ILCE')
    {
        return 0;
    }
    name = (char *)&includes[1];
    for (unsigned i = 0; i < includes->count; ++i)
    {
        Load(name);
        name += std::strlen(name) + 1;
    }
    return 0;
}

int EclResourceInf::Load(const char *name)
{
    for (auto &file : slot->getEnemy()->names)
    {
        if (file == name)
        {
            DebugPrint("%s is skiped.\n", name);
            return -1;
        }
    }
    slot->getEnemy()->names.emplace_back(std::pmr::string(name));
    SptFileHeader *data = nullptr;
    for (auto &file : g_EclFiles)
    {
        if (file.second == name)
        {
            data = file.first;
            DebugPrint("%s was loaded in 1P.\n", name);
            break;
        }
    }
    if (!data)
    {
        data = (SptFileHeader *)fileLoad(getDataPath(name), nullptr, 0);
        g_EclFiles.emplace_back(EclFile(data, name));
    }
    if (Register(data) < 0)
    {
        return -1;
    }
    return 0;
}

void EnemyHPInf::Init()
{
    current = 0;
    maximum = 0;
    lifeToThreshold = 0;
    state.dead = 0;
    totalDamage = 0;
}

EnemyDataInf::BossRenderInf::~BossRenderInf()
{
    DELETE_OBJECT(mesh);
}

int EnemyDataInf::getValueI(int i)
{
    return owner->getValueI(i);
}
int EnemyDataInf::getValueI(int i, int v)
{
    return owner->getValueI(i, v);
}
float EnemyDataInf::getValueF(int i)
{
    return owner->getValueF(i);
}
float EnemyDataInf::getValueF(int i, float v)
{
    return owner->getValueF(i, v);
}
float *EnemyDataInf::findFloatArg(int i)
{
    return owner->findFloatArg(i);
}
int *EnemyDataInf::findIntArg(int i)
{
    return owner->findIntArg(i);
}

int EnemyDataInf::Init()
{
    motions.clear();
    motions.resize(1);
    damageFrames = 20;
    killFrames = 3;
    hitSound = -1;
    deathScript = 0;
    deathScript = 0;
    absolute.Init();
    size.x = 24;
    size.y = 24;
    hitSize.x = 24;
    hitSize.y = 24;
    spriteAngle = 0;
    bossIndex = -1;
    drops.Init();
    time = 0;
    timer = 0;
    damageDelay = 0;
    contactDelay = 0;
    layer = 1;
    deathSub = -1;
    slowdown = 0;
    value40 = 0;
    life.Init();
    interrupts.clear();
    sprites.resize(1);
    bombDamageRate = 1;
    phase.weight = 0;
    return 0;
}

void EnemyInf::InitEnemy(int index, const char *name)
{
    InitScript();
    setSlot(index);
    data.owner = this;
    data.Init();
    children.Init(this);
    childLink.InitData(this);
    callback = nullptr;
    data.id = slot->getEnemy()->getIssuedID();
    slot->getEnemy()->incrementID();
    slot->getEnemy()->GetResource()->Start(this, name);
}

EnemyCtrlInf::~EnemyCtrlInf()
{
    DebugPrint("shutdown EnemyCtrlInf\n");
    Shutdown();
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    for (auto file : g_EclFiles)
    {
        FREE_OBJECT(file.first);
    }
    g_EclFiles.clear();
    DELETE_OBJECT(resource);
    resource = nullptr;
    for (int i = 0; i < MaxGroups; ++i)
    {
        g_Sprt->deleteSprtGroup(SPRT_GROUP_ENEMY + i);
    }
}

EnemyCtrlInf *startEnemy(int index, const char *script)
{
    auto enemy = NEW_OBJECT(EnemyCtrlInf);
    if (!enemy)
    {
        return nullptr;
    }
    if (enemy->Init(index, script))
    {
        goto error;
    }
    return enemy;
error:
    if (enemy)
    {
        DELETE_OBJECT(enemy);
    }
    return nullptr;
}

void EnemyItemInf::Init()
{
    std::memset(this,0,sizeof(*this));
    height = 32;
    width = 32;
    item = ITEM_NONE;
    duration = 0;
    timer = 0;
}

void EnemyItemInf::CreateItems(const FVector &pos)
{
    FVector offset;
    float angle = g_GameRandom.GetRandAngle();
    for (int i = 0; i < ITEM_TYPE_COUNT - 1; ++i) {
        int n = counts[i];
        if (duration && timer < duration && timed[i] > 0)
            n += timed[i] - timed[i]*timer.Get()/duration;
        for (int k = 0; k < n; ++k) {
            setPolar(&offset,angle,width,height);
            offset *= g_GameRandom.GetRandFloat()*.5f+.5f;
            offset.z = 0;
            offset += pos;
            ::getItem(player)->New(ItemType(i+1), offset);
            angle = normalizeAngle(angle+PI/2+g_GameRandom.GetRandAngle()/4);
        }
    }
    counts.fill(0);
}

int EnemyInf::Die()
{
    for (auto child : children) {
        child->getData()->Die();
        child->getData()->data.flags.parentGone = 1;
    }
    childLink.Cut();
    if (data.deathSound >= 0)
        g_Sound.Play(data.deathSound,data.absolute.GetX());
    float angle;
    if (getDistanceSqPos(data.offset,getPosition()) < .2f*.2f)
        angle = -PI/2;
    else
        angle = getRelativeAngle(data.offset,getPosition());
    if (data.deathScript >= 0)
        slot->getEffect()->addSprite(getSprtGroup(data.deathGroup)->sprtNew(nullptr,data.deathScript,getPosition(),angle));
    slot->getEnemy()->setLastAngle(angle);
    data.drops.Drop(getPosition(),isUnderBomb());
    if (isGivingReward()) {
        getPlayer(0)->getAttackState()->PerformHit(data.killFrames);
        int rate[] = {100,150,200,250,300,400,500,600,700,800};
        int multiplier = rate[getPlayer(0)->getAttackState()->GetHits() >= 10 ? 9 : getPlayer(0)->getAttackState()->GetHits()];
        int value = data.points*multiplier/100;
        getCharaData(0)->addTally(value);
        if (!getStoneEnemy()->isActive())
            getCharaData(0)->addStonePower(value);
        int r = g_GameRandom.Rand()%5;
        getWeaponStone(0)->addGauge(getPosition(),2000,ItemType(ITEM_RED+r));
        if (!getStoneEnemy()->isActive()) {
            if (r != 4)
                getCharaData(0)->addChargeColor(getCharaData(0)->getStone(r),value);
            else {
                r = g_GameRandom.Rand()%8;
                getCharaData(0)->addChargeColor(r,value);
            }
        }
    }
    if (data.deathSub != -1) {
        KillThreads();
        InitScript();
        Start(data.deathSub);
        Run(0);
        data.deathSub = -1;
        if (data.flags.keepAfterDeath)
            return 0;
    }
    if (callback)
        callback(this);
    return 1;
}

int EnemyInf::Spawn(const EnemySpawnInf &info)
{
    spawn = info;
    data.motions.resize(1);
    data.motions[0].move.SetPosition(info.position);
    data.spawnValue.Set(info.value);
    data.life.SetLife(info.life);
    data.life.SetMaxLife(info.life);
    data.life.setHitValue(info.life);
    data.drops.SetItem(info.item);
    data.flags.mirrored = info.mirror;
    data.difficulty = g_GameData.getDifficulty();
    if (data.difficulty < 4)
        main.mask = 1 << data.difficulty;
    else
        main.mask = 2;
    data.params = info.params;
    data.damageDelay = 2;
    data.flags.untargetable = info.flags.untargetable;
    data.tag = 0;
    data.parent = info.parent;
    if (info.life >= 1000)
        data.flags.highLife = 1;
    data.phase.step = g_GameData.getPhase();
    Simulate();
    if (data.flags.boss) {
        ItemType item = data.drops.getItem();
        data.drops.SetItem(item);
    }
    data.deathSound = (data.id.getID() & 1)+3;
    if (!data.deathScript) {
        data.deathScript = 37;
        if (data.mainGroup == EnemyCtrlInf::FirstScriptGroup) {
            switch (data.mainScript) {
            case 0: case 20: case 59: case 62: case 104: data.deathScript = 37; break;
            case 5: case 25: case 53: case 94: data.deathScript = 33; break;
            case 15: case 109: data.deathScript = 45; break;
            case 10: case 56: case 99: data.deathScript = 41; break;
            case 30: data.deathScript = 51; break;
            case 35: data.deathScript = 50; break;
            case 40: data.deathScript = 49; break;
            }
        }
        data.deathGroup = EnemyCtrlInf::EffectGroup;
    }
    return 0;
}

int EnemyDataInf::processScript()
{
    if (flags.scriptDone)
        return 0;
    flags.scriptDone = 1;
    if (RunMove())
        return -1;
    if (owner->Run(time.getSpeed()))
        return -1;
    if (onUpdate && (this->*onUpdate)())
        return -1;
    return 0;
}

int EnemyInf::Simulate()
{
    if (data.slowdown <= 0) {
        if (data.flags.slowed)
            for (auto &entry : data.sprites)
                if (auto spr = entry.sprite.getSprt())
                    spr->setAnimSpeed(0);
        return data.Simulate();
    } else {
        float old = g_GameSpeed.Get();
        float rate = old-old*data.slowdown;
        if (rate > 1)
            rate = 1;
        else if (rate < 0)
            rate = 0;
        g_GameSpeed = rate;
        for (auto &entry : data.sprites)
            if (auto spr = entry.sprite.getSprt())
                spr->setAnimSpeed(data.slowdown);
        int result = data.Simulate();
        g_GameSpeed = old;
        data.flags.slowed = 1;
        return result;
    }
}

void EnemyDataInf::RunMoveSum()
{
    FVector delta;
    for (auto &part : motions)
        delta += part.move.getPosition();
    delta -= absolute.getPosition();
    absolute.setVelocity(delta);
    absolute.UpdatePosition();
    if (flags.limited) {
        if (absolute.GetX() < range.x-range.z/2)
            absolute.SetX(range.x-range.z/2);
        else if (absolute.GetX() > range.z/2+range.x)
            absolute.SetX(range.z/2+range.x);
        if (absolute.getPositionY() < range.y-range.w/2)
            absolute.setPosY(range.y-range.w/2);
        else if (absolute.getPositionY() > range.w/2+range.y)
            absolute.setPosY(range.w/2+range.y);
        delta = absolute.getPosition();
        int i = 0;
        for (auto &part : motions) {
            if (i > 0)
                delta -= part.move.getPosition();
            ++i;
        }
        motions[0].move.SetPosition(delta);
    }
}

int EnemyDataInf::RunMove()
{
    previous = absolute;
    if (flags.followParent)
        motions[0].move = owner->getParent()->getPosition();
    for (auto &part : motions) {
        if (part.angle.length() && !part.move.isCircle() && !part.move.isEllipse())
            part.move.setRotation(normalizeAngle(part.angle.Update()));
        if (part.speed.length())
            part.move.setSpeed(part.speed.Update());
        if (part.orbit.length()) {
            auto v = part.orbit.Update();
            part.move.setRadius(v.x);
            part.move.setRadialSpeed(v.y);
        }
        if (part.motion.length()) {
            FVector delta = part.motion.Update()-part.move.getPosition();
            part.move.setVelocity(delta);
        } else
            part.move.UpdateVelocity();
        part.move.UpdatePosition();
        if (flags.untargetable)
            part.move.getPosition() += g_Mother.camera[0].eyeDelta;
    }
    RunMoveSum();
    if (flags.directional) {
        Facing direction = Center;
        if (absolute.getVelocity().x < -.03f)
            direction = Left;
        else if (absolute.getVelocity().x > .03f)
            direction = Right;
        else
            direction = Center;
        if (facing != direction) {
            DirectionScriptOffset scriptOffset = Idle;
            switch (facing) {
            case Left: scriptOffset = direction == Center ? StopLeft : MoveRight; break;
            case Center: scriptOffset = direction == Left ? MoveLeft : MoveRight; break;
            case Right: scriptOffset = direction == Center ? StopRight : MoveLeft; break;
            }
            auto spr = sprites[0].sprite.getSprt();
            FVector pos(0,0,0);
            auto group = slot->getEnemy()->getSprtGroup(mainGroup);
            if (spr) {
                pos = spr->getPosition();
                sprites[0].sprite.setErase();
            }
            sprites[0].sprite = group->sprtNewWorld(nullptr, directionScript+scriptOffset, pos, 0, LAYER_ENEMY0+layer, nullptr);
            facing = direction;
        }
    }
    if (auto spr = sprites[0].sprite.getSprt()) {
        spriteSize.x = fabsf(spr->getSprtHeight());
        spriteSize.y = fabsf(spr->getSprtWidth());
    }
    if (absolute.GetX()+spriteSize.x/2 < -FIELD_WIDTH/2 || absolute.GetX()-spriteSize.x/2 > FIELD_WIDTH/2) {
        flags.inField = 0;
        if (flags.entered && !flags.script.keepX)
            return -1;
    } else if (absolute.getPositionY()+spriteSize.y/2 < 0 || absolute.getPositionY()-spriteSize.y/2 > FIELD_HEIGHT) {
        flags.inField = 0;
        if (flags.entered && !flags.script.keepY)
            return -1;
    } else {
        flags.entered = 1;
        flags.inField = 1;
    }
    return 0;
}

int EnemyDataInf::Simulate()
{
    if (flags.updated)
        return 0;
    flags.updated = 1;
    if (processScript())
        return -1;
    if (HitCheck())
        return -1;
    BossDraw();
    if (!flags.untargetable) {
        for (auto &entry : sprites) {
            auto spr = entry.sprite.getSprt();
            if (spr) {
                FVector pos = entry.offset+absolute.getPosition();
                if (entry.baseSprite >= 0) {
                    if (auto base = sprites[entry.baseSprite].sprite.getSprt())
                        pos += base->getPosition();
                }
                spr->setWorld(pos);
                switch (spr->flags.autoRotate) {
                case 1:
                    spr->setRotateZ(getPolarAngle(absolute.getVelocity()));
                    spriteAngle = spr->getSprtAngle();
                    break;
                case 2: {
                    Radian angle(getPolarAngle(absolute.getVelocity()));
                    if (angle >= -PI/2 && angle <= PI/2) {
                        spr->setRotateZ(angle);
                        spr->setScaleW(fabsf(spr->getSprtScaleW()));
                    } else {
                        spr->setRotateZ(angle+PI);
                        spr->setScaleW(-fabsf(spr->getSprtScaleW()));
                    }
                    spriteAngle = spr->getSprtAngle();
                    break;
                }
                case 3:
                    spr->setRotateZ(normalizeAngle(getPolarAngle(absolute.getVelocity())+PI));
                    spriteAngle = spr->getSprtAngle();
                    break;
                case 4:
                    spr->setRotateZ(normalizeAngle(getPolarAngle(absolute.getVelocity())+PI/2));
                    spriteAngle = spr->getSprtAngle();
                    break;
                case 5:
                    spr->setRotateZ(normalizeAngle(getPolarAngle(absolute.getVelocity())-PI/2));
                    spriteAngle = spr->getSprtAngle();
                    break;
                }
            }
        }
    } else {
        for (auto &entry : sprites)
            entry.sprite.setPosition(absolute.getPosition());
    }
    drops.CalcDrop();
    if (damageDelay > 0)
        damageDelay--;
    if (contactDelay > 0)
        contactDelay--;
    timer++;
    time++;
    flags.scriptDone = 0;
    return 0;
}

void EnemyDataInf::BossDraw()
{
    if (render) {
        auto point = render->mesh->sourcePoints;
        FVector pos, delta;
        float radius = render->radius;
        Radian a = render->phaseX;
        Radian b = render->phaseY;
        const float amplitude = 8;
        if (render->radius < render->targetRadius)
            render->radius += g_GameSpeed.Get()*2;
        BYTE alpha = 255;
        if (render->radius < 32)
            alpha = 0;
        else if (render->radius < 64)
            alpha = BYTE((render->radius-32)*255/32);
        pos = getPosition();
        render->mesh->InitRect(pos.x-radius-20,pos.y-radius-20,radius*2+40,radius*2+40);
        pos.x += g_Main.getPlayCenterX(player);
        pos.y += g_Main.getPlayCenterY(player);
        auto vertex = render->mesh->vertices;
        for (int i = 0; i < render->mesh->cols; ++i) {
            for (int j = 0; j < render->mesh->rows; ++j) {
                delta = *point-pos;
                float rate = getDistanceSqPos(delta);
                rate = radius*radius-rate;
                if (rate >= 0) {
                    rate /= radius*radius;
                    vertex->color = render->color;
                    vertex->rgba.r = BYTE(255-(255-vertex->rgba.r)*rate);
                    vertex->rgba.g = BYTE(255-(255-vertex->rgba.g)*rate);
                    vertex->rgba.b = BYTE(255-(255-vertex->rgba.b)*rate);
                    vertex->rgba.a = 255;
                    GetNormalScale(&delta,&delta,rate*32);
                    delta.x += sinf(a)*rate*amplitude;
                    delta.y += sinf(b)*rate*amplitude;
                    vertex->position += delta;
                    vertex->position.z = 0;
                    point->z = 0;
                } else
                    vertex->rgba.a = 0;
                a += PI/32;
                b -= PI/64;
                if (point->x <= 0) {
                    vertex->position.x = 1;
                    point->x = 1;
                } else if (point->x >= g_Main.width) {
                    vertex->position.x = float(g_Main.width)-1;
                    point->x = float(g_Main.width)-1;
                }
                if (point->y <= 0) {
                    vertex->position.y = 1;
                    point->y = 1;
                } else if (point->y >= g_Main.height) {
                    vertex->position.y = float(g_Main.height)-1;
                    point->y = float(g_Main.height)-1;
                }
                getScreenCoord(*point,&vertex->u,&vertex->v);
                ++point;
                ++vertex;
            }
        }
        render->phaseX += PI/16*g_GameSpeed.Get();
        render->phaseY += PI/32*g_GameSpeed.Get();
        render->mesh->buildVertices();
    }
}

int EnemyHPInf::operator-=(int n)
{
    totalDamage += n;
    if (state.scaled) {
        scaledLife -= n;
        current = (scaledLife - threshold * DamageScale) / DamageScale + threshold;
        return current;
    } else
        return current -= n;
}

char *EnemyInf::calcLifeInterrupt()
{
    data.life.setHitValue(data.life.getHP());
    data.life.SetBase(0);
    for (int index = 0; auto &entry : data.interrupts) {
        if (entry.life >= 0) {
            data.life.setHitValue(data.life.getHP()-entry.life);
            data.life.SetBase(entry.life);
            if (data.life.getHP() <= entry.life) {
                if (data.phase.weight && data.phase.step == g_GameData.getPhase()) {
                    slot->getData()->addPhaseCount(data.phase.weight);
                    data.phase.weight = 0;
                }
                data.life = entry.life;
                entry.life = -1;
                data.time = 0;
                data.flags.timedOut = 0;
                return entry.lifeSub;
            }
            break;
        }
        ++index;
    }
    return nullptr;
}

char *EnemyInf::calcTimeInterrupt()
{
    for (auto &entry : data.interrupts) {
        if (entry.life >= 0 && entry.time > 0) {
            if (data.flags.boss)
                g_Front->setCardTime((entry.time-data.time.Get())/60,(entry.time-data.time.Get())%60*100/60);
            if (data.time >= entry.time) {
                data.life = entry.life;
                entry.life = -1;
                data.time = 0;
                data.flags.timedOut = 1;
                if (!slot->getCard()->isLocked()) {
                    slot->getCard()->setTimeOver();
                    slot->getCard()->ResetBonus();
                    slot->getEnemy()->setField40(0);
                } else if (slot->getCard()->isLocked() && slot->getCard()->isActive()) {
                    data.flags.timedOut = 0;
                    slot->getData()->addPhaseCount(data.phase.weight);
                }
                data.phase.weight = 0;
                return entry.timeSub;
            }
            break;
        }
    }
    return nullptr;
}

int getBeamHitRange(float *nearHit, float *farHit, const FVector &origin, float angle,
                     const FVector &center, float radius)
{
    return findLineCircle(nearHit,farHit,origin,angle,center,radius);
}

int EnemyDataInf::HitCheck()
{
    if (!sprites[0].sprite.getSprt())
        return 0;
    flags.reward = 0;
    if (flags.reactToBomb) {
        if (slot->getBombInf()->isActive() && !flags.bombActive) {
            if (bombScript >= 0) {
                directionScript = bombScript;
                sprites[0].sprite.changeScript(directionScript);
            }
            flags.bombActive = 1;
            flags.script.noCollision = 1;
        } else if (!slot->getBombInf()->isActive() && flags.bombActive) {
            if (bombScript >= 0) {
                directionScript = savedDirectionScript;
                sprites[0].sprite.changeScript(directionScript);
            }
            flags.bombActive = 0;
            flags.script.noCollision = 0;
        }
    } else if (!slot->getBombInf()->isActive() && flags.bombActive) {
        if (bombScript >= 0) {
            directionScript = savedDirectionScript;
            sprites[0].sprite.changeScript(directionScript);
        }
        flags.bombActive = 0;
        flags.script.noCollision = 0;
    }
    if (flags.script.dieOnBomb) {
        int amount = 0;
        int bomb = 0;
        flags.bit25 = 0;
        if (!flags.script.rectangular)
            amount = slot->getHit()->Damage(absolute.getPosition(),nullptr,0,size.x/2,&bomb,&offset,1,owner->getID());
        else
            amount = slot->getHit()->Damage(absolute.getPosition(),&size,spriteAngle,0,&bomb,&offset,1,owner->getID());
        if (amount && bomb && owner->Die())
            return 1;
    }
    auto timeout = owner->calcTimeInterrupt();
    if (timeout) {
        time = 0;
        owner->KillThreads();
        owner->InitScript();
        owner->Start(timeout);
        if (owner->Run(time.getSpeed()))
            return -1;
    }
    int bomb = 0;
    flags.damaged = 0;
    if (!flags.script.noCollision && !flags.script.hidden) {
        int damage = 0;
        if (size.x > 0) {
            if (!flags.script.rectangular)
                damage = slot->getHit()->Damage(absolute.getPosition(),nullptr,0,size.x/2,&bomb,&offset,0,owner->getID());
            else
                damage = slot->getHit()->Damage(absolute.getPosition(),&size,spriteAngle,0,&bomb,&offset,0,owner->getID());
            damage = int(damage*slot->getPlayer()->getAttackRate());
            if (isWeak() && getCharaData(0)->getStoneBonus() > 0 && damage > 0) {
                damage += getCharaData(0)->getStoneBonus()*damage/100;
                getWeaponStone(0)->getStoneAttack()->setStoneAttack(true);
            }
        }
        if (onDamage)
            damage += (this->*onDamage)(damage);
        if (pendingDamage > 0) {
            damage += pendingDamage;
            pendingDamage = 0;
        }
        if (slot->getPlayer()->GetState() == PlayerInf::Dying || slot->getPlayer()->GetState() == PlayerInf::Returning)
            damage /= 5;
        if (g_Front->isMessage())
            damage = 0;
        if (damage > 0) {
            if (bomb) {
                int n = damage >= getHP()->getHP() ?
                    getHP()->getHP()+(damage-getHP()->getHP())/4 : damage;
                slot->getEnemy()->stage.damage.bomb += n;
            } else
                slot->getEnemy()->stage.damage.normal += damage;
        }
        if (slot->getBombInf()->isActive() && bombDamageRate < 1) {
            if (damage && bombDamageRate <= 0)
                g_Sound.Play(36,absolute.getPosition().x);
            damage = int(damage*bombDamageRate);
        }
        if (damage) {
            getPlayer(0)->getAttackState()->addTime(damageFrames,5);
            if (slot->getCard()->isReduced())
                damage /= 30;
            if (!flags.script.invulnerable && damageDelay <= 0)
                life -= damage;
            else
                life.addTotalDamage(damage);
            hitTimer = 30;
            if (auto next = owner->calcLifeInterrupt()) {
                if (bomb)
                    drops.OnBomb();
                time = 0;
                owner->KillThreads();
                owner->InitScript();
                owner->Start(next);
                if (owner->Run(time.getSpeed()))
                    return -1;
            }
            if (!flags.script.keepAlive && !life.isAlive()) {
                if (bomb)
                    drops.OnBomb();
                if (owner->Die())
                    return 1;
            }
            flags.damaged = 1;
        }
    }
    if (life.isDefeated() && owner->Die())
        return 1;
    if (!flags.script.noContact && !flags.script.hidden && contactDelay <= 0 && !flags.untargetable &&
        (!slot->getEnemy()->stateC8 || flags.boss)) {
        if (onContact)
            (this->*onContact)();
        else {
            PlayerHitResult result;
            if (!flags.script.rectangular)
                result = slot->getPlayer()->HitCircle(absolute.getPosition(),hitSize.x/2,0);
            else {
                FVector pos;
                auto spr = sprites[0].sprite.getSprt();
                pos.x = 0;
                pos.y = 0;
                pos.z = 0;
                if (spr)
                    rotatePointXY(pos,pos,normalizeAngle(spr->getSprtAngle()+PI/2));
                pos += absolute.getPosition();
                result = slot->getPlayer()->HitRect(pos,spriteAngle,hitSize.y,hitSize.x,0);
            }
            if (flags.script.graze && result == PLAYER_GRAZE && !(time%6))
                slot->getPlayer()->Graze(slot->getPlayer()->getPosition(),0);
        }
    }
    auto spr = sprites[0].sprite.getSprt();
    if (spr) {
        if (!flashWait) {
            if (flags.flashMagenta) {
                if (!(time%4)) {
                    spr->setColor2(0xffff00ff);
                    spr->flags.gradient = 1;
                } else
                    spr->flags.gradient = 0;
            }
            if (flags.damaged && !flags.script.noFlash) {
                spr->setColor2(0xff0000ff);
                spr->flags.gradient = 1;
                flashWait = 4;
                if (hitSound < 0) {
                    if ((flags.highLife || flags.boss) &&
                        (!slot->getCard()->isActive() || !slot->getCard()->isLocked()) &&
                        ((slot->getCard()->isActive() && owner->getHP()->GetValue() < 200) ||
                         (!slot->getCard()->isActive() && owner->getHP()->GetValue() < 900)))
                        g_Sound.Play(35,getPosition().x);
                    else
                        g_Sound.Play(34,getPosition().x);
                } else
                    g_Sound.Play(hitSound,getPosition().x);
            } else {
                if (!(time%4)) {
                    if ((flags.highLife || flags.boss) &&
                        (!slot->getCard()->isActive() || !slot->getCard()->isLocked()) &&
                        ((slot->getCard()->isActive() && owner->getHP()->GetValue() < 100) ||
                         (!slot->getCard()->isActive() && owner->getHP()->GetValue() < 500))) {
                        spr->setColor2(0xff0000ff);
                        spr->flags.gradient = 1;
                    }
                } else
                    spr->flags.gradient = 0;
            }
        } else {
            spr->flags.gradient = 0;
            --flashWait;
        }
    }
    if (hitTimer > 0)
        hitTimer--;
    return 0;
}

void EnemyCtrlInf::Break(int tag)
{
    for (auto item : live) {
        auto enemy = item->getData();
        if ((!enemy->data.flags.script.hidden && !enemy->data.flags.script.keepAlive &&
             !enemy->data.flags.bit38 && !enemy->data.flags.boss &&
             !enemy->data.flags.script.protectedEnemy) || enemy->data.flags.script.forceRemove) {
            if (enemy->data.tag == tag) {
                enemy->data.drops.Init();
                enemy->data.offset.x = 0;
                enemy->data.offset.y = 192;
                enemy->data.phase.weight = 0;
                enemy->Die();
                for (auto &entry : enemy->data.sprites)
                    entry.sprite.setErase();
                enemy->data.sprites.clear();
                enemy->data.flags.parentGone = 1;
            }
        }
    }
    stage.timer++;
}

void EnemyInf::setInterrupt(unsigned index, int life, int frames, const char *sub)
{
    if (data.interrupts.size() < index+1)
        data.interrupts.resize(index+1);
    data.interrupts[index].life = life;
    if (life >= 0) {
        data.interrupts[index].time = frames;
        if (sub) {
            strcpy_s(data.interrupts[index].lifeSub,64,sub);
            strcpy_s(data.interrupts[index].timeSub,64,sub);
        } else {
            data.interrupts[index].lifeSub[0] = 0;
            data.interrupts[index].timeSub[0] = 0;
        }
    }
}

void EnemyInf::setInterruptTime(unsigned index, const char *sub)
{
    if (data.interrupts.size() < index+1)
        data.interrupts.resize(index+1);
    if (sub)
        strcpy_s(data.interrupts.at(index).timeSub,64,sub);
    else
        data.interrupts[index].timeSub[0] = 0;
}

void EnemyCtrlInf::BreakNoScript()
{
    for (auto item : live) {
        auto enemy = item->getData();
        if ((!enemy->data.flags.script.hidden && !enemy->data.flags.script.keepAlive &&
             !enemy->data.flags.bit38 && !enemy->data.flags.boss &&
             !enemy->data.flags.script.protectedEnemy) || enemy->data.flags.script.forceRemove) {
            enemy->data.drops.Init();
            enemy->data.offset.x = 0;
            enemy->data.offset.y = 192;
            enemy->data.phase.weight = 0;
            enemy->data.deathSub = -1;
            enemy->Die();
            for (auto &entry : enemy->data.sprites)
                entry.sprite.setErase();
            enemy->data.sprites.clear();
            enemy->data.flags.parentGone = 1;
        }
    }
    stage.timer++;
}

void EnemyCtrlInf::BreakNormal()
{
    for (auto item : live) {
        auto enemy = item->getData();
        if ((!enemy->data.flags.script.hidden && !enemy->data.flags.script.keepAlive &&
             !enemy->data.flags.bit38 && !enemy->data.flags.boss &&
             !enemy->data.flags.script.protectedEnemy) || enemy->data.flags.script.forceRemove) {
            if (!enemy->data.isWeak()) {
                enemy->data.drops.Init();
                enemy->data.offset.x = 0;
                enemy->data.offset.y = 192;
                enemy->data.phase.weight = 0;
                enemy->Die();
                for (auto &entry : enemy->data.sprites)
                    entry.sprite.setErase();
                enemy->data.sprites.clear();
                enemy->data.flags.parentGone = 1;
            }
        }
    }
    stage.timer++;
}

void endEnemy(int index)
{
    g_GameData.GetSlot(index)->deleteEnemy();
}

int EnemyCtrlInf::calcFunc(void *p)
{
    if (!g_Game)
        return FUNC_NEXT;
    if (g_Game->isPaused())
        return FUNC_NEXT;
    if (g_Game->state.bit11)
        return FUNC_NEXT;
    if (g_Game->isStopped())
        return FUNC_NEXT;
    if (g_Game->isBlocked())
        return FUNC_NEXT;
    if (g_Game->isFlag19())
        return FUNC_NEXT;
    return static_cast<EnemyCtrlInf *>(p)->Calc();
}

int EnemyCtrlInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    int visited = 0;
    stage.damage.bomb = 0;
    stage.damage.normal = 0;
    if (stateCC > 0) {
        if (timer > 0) {
            timer--;
            if (timer <= 0) {
                stateCC = 0;
                timer = 0;
            }
        }
        g_Front->setCardTime(timer/60,timer%60*100/60);
    }
    for (auto item : live) {
        if ((**item)->data.flags.parentGone || (**item)->Simulate())
            DELETE_OBJECT_NO_CLEAR(**item);
        else
            (**item)->data.flags.updated = 0;
        ++visited;
    }
    getStoneEnemy()->Calc();
    if (slot->getPlayer()->getAttackRate() > 1.01f)
        slot->getPlayer()->setRateUp(1);
    else
        slot->getPlayer()->setRateUp(0);
    slot->getPlayer()->setAttackRate(1);
    stage.timer++;
    return FUNC_NEXT;
}

float StoneEnemyCtrlInf::getEchoScale(int layer) const
{
    return change.value*echoRate(layer)+1;
}

int EnemyCtrlInf::Draw()
{
    g_Sprt->setCamera(LAYER_INGAME_ENEMY_START,player);
    getStoneEnemy()->Draw();
    return FUNC_NEXT;
}
