#include "core/stdafx.h"
#include "hit.h"
#include "../core/geometry.h"
#include "bomb.h"
#include "player.h"
#include "enemy.h"
#include "weaponstone.h"

HitCtrlInf::HitCtrlInf() noexcept
{
    DebugPrint("initialize HitCtrlInf\n");
}

HitCtrlInf::~HitCtrlInf()
{
    DebugPrint("shutdown HitCtrlInf\n");
    g_Func->deleteFunc(calc);

    for (auto item : live) {
        (**item)->setFree();
    }
}

int HitCtrlInf::calcFunc(void *p) { return static_cast<HitCtrlInf *>(p)->Calc(); }

int HitCtrlInf::Calc()
{
    int n = 0;
    for (auto item : live) {
        (**item)->Calc();
        ++n;
    }
    count = n;
    timer++;
    return FUNC_NEXT;
}

void HitInf::setPositionMove(const MoveInf &v)
{
    move = v;
}

void HitInf::Calc()
{
    move.Update();
    radius += growth;
    angle += turn;
    last = 0;
    timer--;
    --delay;
    if (timer <= 0)
        setFree();
}

int HitCtrlInf::Init(int index)
{
    setSlot(index);
    calc = createCalcFuncStop(28,calcFunc,this);
    g_GameData.GetSlot(index)->SetHit(this);
    live.Init(nullptr);
    free.Init(nullptr);
    for (auto &hit : pool) {
        hit.link.InitData(&hit);
        free.Insert(&hit.link);
    }
    nextID = (index << 16) | 1;
    timer = 0;
    return 0;
}

HitCtrlInf *startHit(int index)
{
    auto ctrl = NEW_OBJECT(HitCtrlInf);
    if (!ctrl)
    {
        return nullptr;
    }
    if (ctrl->Init(index))
    {
        goto error;
    }
    return ctrl;
error:
    if (ctrl)
    {
        DELETE_OBJECT(ctrl);
    }
    return nullptr;
}

void endHit(int index)
{
    g_GameData.GetSlot(index)->deleteHit();
}

void HitCtrlInf::advanceID()
{
    int n = (nextID + 1) & 0xffff;
    if (!(n &= 0xffff))
    {
        n = 1;
    }
    nextID = n;
}

HitInf *HitCtrlInf::getHit(HitID id)
{
    if (!id.getID())
    {
        return nullptr;
    }
    for (auto item : live)
    {
        if (item->getData()->id == id)
        {
            return item->getData();
        }
    }
    return nullptr;
}

HitInf *HitID::getHit()
{
    auto hit = ::getHit(0)->getHit(*this);
    if (!hit)
    {
        number = 0;
    }
    return hit;
}

HitID HitID::setBomb()
{
    if (getHit())
    {
        getHit()->setBomb();
    }
    return *this;
}

void HitID::setPosition(const FVector &pos)
{
    if (getHit())
    {
        getHit()->setPosition(pos);
    }
}

HitID HitCtrlInf::newBox(const FVector &pos, float w, float h, float angle, int duration, int power)
{
    HitID id(nextID);
    auto hit = getNewHit();
    if (hit)
    {
        hit->setSlot(player);
        hit->setBox(pos, w, h, angle, duration, power);
        id = hit->id;
    }
    else
    {
        id = 0;
    }
    return id;
}

HitID HitCtrlInf::newCircle(const FVector &pos, float r, float growth, int duration, int power)
{
    HitID id(nextID);
    auto hit = getNewHit();
    if (hit)
    {
        hit->setSlot(player);
        hit->setCircle(pos, r, growth, duration, power);
        id = hit->id;
    }
    else
    {
        id = 0;
    }
    return id;
}

int HitInf::setBox(const FVector &pos, float w, float h, float a, int duration, int power)
{
    flags.active = 1;
    flags.shape = Box;
    flags.bomb = 0;
    flags.itemReward = 0;
    move.Init();
    setPosition(pos);
    size.x = w;
    size.y = h;
    angle = a;
    turn = 0;
    timer = duration;
    damage = power;
    totalDamage = 0;
    limit = 9999999;
    hitInterval = 1;
    callback = NoCallback;
    last = 0;
    delay = 0;
    damageGroup = 0;
    return id.getID();
}

int HitInf::setCircle(const FVector &pos, float r, float rate, int duration, int power)
{
    flags.active = 1;
    flags.shape = Circle;
    flags.bomb = 0;
    flags.itemReward = 0;
    move.Init();
    setPosition(pos);
    radius = r;
    growth = rate;
    timer = duration;
    damage = power;
    totalDamage = 0;
    limit = 9999999;
    hitInterval = 1;
    callback = NoCallback;
    last = 0;
    delay = 0;
    damageGroup = 0;
    return id.getID();
}

void HitCtrlInf::setFree(HitInf *hit)
{
    if (hit)
    {
        hit->link.Cut();
        if (!hit->isExtra())
        {
            free.InsertFirst(&hit->link);
        }
    }
}

void HitID::setFree()
{
    if (getHit())
    {
        getHit()->setFree();
    }
}

void HitInf::setFree()
{
    if (!id.getID())
    {
        return;
    }
    int old = id.getID();
    slot->getHit()->setFree(this);
    flags.active = 0;
    id = 0;
    if (old & 0x1000000)
    {
        DELETE_OBJECT_NO_CLEAR(this);
    }
}

ShotInf *HitInf::getShot()
{
    return getSlot()->getPlayer()->getShot(shotID);
}

static int ShotHit(HitInf *hit, const FVector &pos, const Vector2 *extent, float angle, float radius)
{
    auto shot = hit->getShot();
    FVector point = pos;
    if (shot->onHit)
    {
        int damage = (shot->*shot->onHit)(pos, extent, angle, radius);
        return damage;
    }
    return shot->Hit();
}

static int BeamHit(HitInf *hit, const FVector &pos, const Vector2 *, float, float)
{
    auto shot = hit->getShot();
    FVector point = hit->getPosition() + pos;
    point /= 2;
    point.z = 0;
    int damage = shot->damage;
    shot->damage = 1;
    return damage;
}

static const HitInf::HitFunc g_HitCallbacks[HitInf::CallbackCount] = {nullptr, ShotHit, BeamHit};

bool HitInf::isHit(const FVector &pos, const Vector2 *extent, float rotation, float r)
{
    if (flags.shape == Box)
    {
        if (extent)
        {
            if (isHitRectRect(move.getPosition().x,
                              move.getPosition().y,
                              size.x,
                              size.y,
                              angle,
                              pos.x,
                              pos.y,
                              extent->x,
                              extent->y,
                              rotation))
            {
                return true;
            }
        }
        else
        {
            if (isHitRectCircle(move.getPosition().x,
                                move.getPosition().y,
                                size.x,
                                size.y,
                                angle,
                                pos.x,
                                pos.y,
                                r))
            {
                return true;
            }
        }
    }
    else if (flags.shape == Circle)
    {
        if (extent)
        {
            if (isHitRectCircle(pos.x,
                                pos.y,
                                extent->x,
                                extent->y,
                                rotation,
                                move.getPosition().x,
                                move.getPosition().y,
                                radius))
            {
                return true;
            }
        }
        else
        {
            if ((radius + r) * (radius + r) >= getDistanceSqPos(move.getPosition(), pos))
            {
                return true;
            }
        }
    }
    else if (flags.shape == Ellipse)
    {
        if (extent)
        {
            if (isHitRectEllipse(pos.x,
                                 pos.y,
                                 extent->x,
                                 extent->y,
                                 rotation,
                                 move.getPosition().x,
                                 move.getPosition().y,
                                 size.x,
                                 size.y,
                                 angle))
            {
                return true;
            }
        }
        else
        {
            if (isHitCircleEllipse(pos.x,
                                   pos.y,
                                   r,
                                   move.getPosition().x,
                                   move.getPosition().y,
                                   size.x,
                                   size.y,
                                   angle))
            {
                return true;
            }
        }
    }
    else if (flags.shape == Polygon)
    {
        if (extent)
        {
            if (isHitRectPolygon(pos.x,
                                 pos.y,
                                 extent->x,
                                 extent->y,
                                 rotation,
                                 move.getPosition().x,
                                 move.getPosition().y,
                                 radius,
                                 angle,
                                 outerVertexCount))
            {
                return true;
            }
        }
        else
        {
            if (isHitCirclePolygon(pos.x,
                                   pos.y,
                                   r,
                                   move.getPosition().x,
                                   move.getPosition().y,
                                   radius,
                                   angle,
                                   outerVertexCount))
            {
                return true;
            }
        }
    }
    else if (flags.shape == Star)
    {
        if (extent)
        {
            if (isHitRectStar(pos.x,
                              pos.y,
                              extent->x,
                              extent->y,
                              rotation,
                              move.getPosition().x,
                              move.getPosition().y,
                              radius,
                              innerRadius,
                              angle,
                              outerVertexCount))
            {
                return true;
            }
        }
        else
        {
            if (isHitCircleStar(pos.x,
                                pos.y,
                                r,
                                move.getPosition().x,
                                move.getPosition().y,
                                radius,
                                innerRadius,
                                angle,
                                outerVertexCount))
            {
                return true;
            }
        }
    }
    return false;
}

int HitCtrlInf::Damage(const FVector &pos,
                       const Vector2 *extent,
                       float rotation,
                       float radius,
                       int *bomb,
                       FVector *contact,
                       int probe,
                       EnemyID enemy)
{
    if (!slot->getPlayer()->getAttackEnabled())
    {
        return 0;
    }
    int total = 0;
    int amount = slot->getBombInf()->Hit(&pos, extent);
    if (bomb)
    {
        *bomb = 0;
        if (amount > 0)
        {
            *bomb = 1;
        }
    }
    total += amount;
    int seen[HitInf::DamageGroups] = {0, 0, 0, 0};
    int power[HitInf::DamageGroups] = {0, 0, 0, 0};
    int applied[HitInf::DamageGroups] = {0, 0, 0, 0};
    int n = 0;
    for (auto item : live)
    {
        ++n;
        if (!(**item)->timer.IsMultiple((**item)->hitInterval))
        {
            continue;
        }
        if ((**item)->delay > 0)
        {
            continue;
        }
        if (!(**item)->damage)
        {
            continue;
        }
        if (!(**item)->isHit(pos, extent, rotation, radius))
        {
            continue;
        }
        if ((**item)->damageGroup > 0 && (**item)->damageGroup <= HitInf::DamageGroups)
        {
            if (seen[(**item)->damageGroup - 1] && power[(**item)->damageGroup - 1] > (**item)->damage)
            {
                continue;
            }
            seen[(**item)->damageGroup - 1] = 1;
            total -= applied[(**item)->damageGroup - 1];
            power[(**item)->damageGroup - 1] = (**item)->damage;
        }
        if (enemy.getID())
        {
            if ((**item)->last.getID() == enemy.getID())
            {
                continue;
            }
            (**item)->last = enemy.getID();
            auto target = enemy.getEnemy();
            if (target)
            {
                if ((**item)->flags.kill)
                {
                    target->getHP()->setDead();
                    continue;
                }
            }
        }
        if (bomb && (**item)->flags.bomb)
        {
            *bomb = 1;
        }
        auto hit = **item;
        if ((**item)->limit < 9999999 && (**item)->limit <= (**item)->totalDamage)
        {
            (**item)->setFree();
        }
        amount = hit->damage;
        if (!probe)
        {
            hit->totalDamage += (**item)->damage;
            if (hit->callback)
            {
                hit->target = enemy;
                int result = g_HitCallbacks[hit->callback](**item, pos, extent, rotation, radius);
                if (result >= 0)
                {
                    amount = result;
                }
            }
        }
        if (hit->damageGroup > 0 && hit->damageGroup <= HitInf::DamageGroups)
        {
            applied[hit->damageGroup - 1] = amount;
        }
        total += amount;
        if (contact)
        {
            *contact = hit->move;
        }
        if (total > 0)
        {
            auto target = slot->getEnemy()->getEnemy(enemy.getID());
            if (target)
            {
                FVector point = hit->move.getPosition() - pos;
                point /= 2;
                point += pos;
                getWeaponStone(0)->addGauge(point, !target->isWeak() ? total : total * 10, ITEM_RANDOM_STONE);
                if (hit->flags.itemReward)
                {
                    target->setItemReward(1);
                }
            }
        }
    }
    if (total > slot->getPlayer()->getAttackLimit())
    {
        total = slot->getPlayer()->getAttackLimit();
    }

    if (!probe && total)
    {
        g_GameData.addScore(total / 10 + 10);
    }
    return total;
}

HitInf *HitCtrlInf::getNewHit()
{
    auto item = free.getTop();
    if (item)
    {
        item->Cut();
        live.Insert(item);
        auto hit = item->getData();
        hit->id = nextID;
        advanceID();
        return hit;
    }

    auto hit = NEW_OBJECT(HitInf);
    hit->link.InitData(hit);
    live.Insert(&hit->link);
    hit->id = nextID | 0x1000000;
    hit->setSlot(0);
    advanceID();
    return hit;
}
