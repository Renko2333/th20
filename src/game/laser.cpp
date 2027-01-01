#include "core/stdafx.h"
#include "laser.h"
#include "enemy.h"
#include "player.h"
#include "field.h"
#include "game.h"
#include "../core/log.h"
#include "../core/angle.h"
#include "../core/geometry.h"
#include "../core/sound.h"
#include "../core/main.h"
#include <cstring>

LaserDataInf::LaserDataInf() noexcept
{
    // The derived constructors install their own vtables after this reset.
    std::memset(this, 0, sizeof(*this));
    timer = 0;
}

LaserDataInf::~LaserDataInf()
{
    if (hit)
    {
        DELETE_OBJECT(hit);
    }
}

LaserInf::LaserInf() noexcept
{
    DebugPrint("initialize LaserInf\n");
}

LaserInf::~LaserInf()
{
    DebugPrint("shutdown LaserInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    Reset();
}

int LaserInf::BreakBox(const FVector &pos, const FVector &extent, float angle,
                       int drop, int mode)
{
    int n = 0;
    position = pos;
    size = extent;
    for (auto item : live)
    {
        if ((**item)->state != LaserDataInf::Removed && (**item)->flags.clearable)
        {
            n += (**item)->BreakBox(pos, extent, angle, drop, mode);
        }
    }
    return n;
}

int LaserInf::BreakCircle(const FVector &pos, float radius, int drop, int mode)
{
    int n = 0;
    position = pos;
    for (auto item : live)
    {
        if ((**item)->state != LaserDataInf::Removed)
        {
            n += (**item)->BreakCircle(pos, radius, drop, mode);
        }
    }
    return n;
}

int LaserInf::BreakAll(int drop, int mode)
{
    for (auto item : live)
    {
        if ((**item)->state != LaserDataInf::Removed)
        {
            (**item)->BreakAll(drop, mode);
        }
    }
    return 1;
}

void LaserInf::Add(LaserDataInf *laser)
{
    laser->link.InitData(laser);
    live.InsertFirst(&laser->link);
    ++count;
}

int LaserInf::FinishAll()
{
    const int checkProtection = 0;
    for (auto item : live)
    {
        (**item)->offscreenDelay = 0;
        (**item)->protectedTime = 0;
        (**item)->BreakAll(1, checkProtection);
    }
    return 0;
}

int LaserInf::Init(int index)
{
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_BULLET, "bullet.anm")))
    {
        g_Log.addLog("敵弾データが見つかりません。データが壊れています\r\n");
        return -1;
    }
    calc = createCalcFuncStop(37, calcFunc, this);
    draw = createDrawFuncStop(39, drawFunc, this);
    g_GameData.GetSlot(index)->SetLaser(this);
    setSlot(index);
    live.Init(nullptr);
    return 0;
}

static int BulletValue(SprtInf *spr, int index)
{
    auto laser = (LaserDataInf *)spr->userData;
    if (g_BulletTypes[laser->bulletType].values[0][0] >= 0)
    {
        return g_BulletTypes[laser->bulletType].values[laser->variant][index];
    }
    else
    {
        return index;
    }
}

int LaserInf::calcFunc(void *p)
{
    if (g_Game->isPaused())
    {
        return 1;
    }
    if (g_Game->state.bit11)
    {
        return 1;
    }
    if (g_Game->isStopped())
    {
        float speed = g_GameSpeed.Get();
        g_GameSpeed = 0;
        int result = static_cast<LaserInf *>(p)->Calc();
        g_GameSpeed = speed;
        return result;
    }
    return static_cast<LaserInf *>(p)->Calc();
}

int LaserInf::drawFunc(void *p)
{
    if (g_Game->isLoading())
    {
        return 1;
    }
    return static_cast<LaserInf *>(p)->Draw();
}

LaserInf *startLaser(int index)
{
    auto laser = NEW_OBJECT(LaserInf);
    if (!laser)
    {
        return nullptr;
    }
    if (laser->Init(index))
    {
        goto error;
    }
    return laser;
error:
    if (laser)
    {
        DELETE_OBJECT(laser);
    }
    return nullptr;
}

void endLaser(int index)
{
    g_GameData.GetSlot(index)->deleteLaser();
}

void LaserInf::setSlot(int i)
{
    player = i;
    slot = g_GameData.GetSlot(player);
}

void LaserInf::Delete(LaserDataInf *laser)
{
    laser->link.Cut();
    --count;
}

int LaserInf::Calc()
{
    g_Sprt->setFieldIndex(player);

    for (auto item : live)
    {
        if ((**item)->flags.cancelled)
        {
            ++(**item)->flags.cancelled;
            if ((**item)->flags.cancelled >= 2)
            {
                (**item)->Finish();
                Delete(**item);
                DELETE_OBJECT_NO_CLEAR(**item);
                continue;
            }
        }

        if ((**item)->state == LaserDataInf::Removed)
        {
            (**item)->Finish();
            Delete(**item);
            DELETE_OBJECT_NO_CLEAR(**item);
            continue;
        }

        if ((**item)->flags.grazeOnly)
        {
            (**item)->HitCheck(1);
            continue;
        }

        if ((**item)->Calc())
        {
            (**item)->Finish();
            Delete(**item);
            DELETE_OBJECT_NO_CLEAR(**item);
            continue;
        }

        (**item)->timer++;
        (**item)->flags.clearable = 1;
    }
    return 1;
}

int LaserInf::Draw()
{
    g_Sprt->setFieldIndex(player);
    g_Sprt->setCamera(LAYER_INGAME_ENTITY_START, player);

    for (auto item : live)
    {
        if ((**item)->state != LaserDataInf::Removed)
        {
            (**item)->Draw();
        }
    }
    return 1;
}

#define LASER_OVERLAP(T)                                                       \
    int T::MatchCircle(const FVector &p, float r)                              \
    {                                                                          \
        FVector lo, hi;                                                        \
        lo = p - position;                                                     \
        rotatePointXY(hi, lo, -angle);                                         \
        lo.x = hi.x - r;                                                       \
        lo.y = hi.y - r;                                                       \
        hi.x += r;                                                             \
        hi.y += r;                                                             \
        if (lo.x > length || lo.y > width / 2 || hi.x < 0 ||                   \
            hi.y < -width / 2)                                                 \
            return 0;                                                          \
        return 2;                                                              \
    }

LASER_OVERLAP(LaserLineInf)
LASER_OVERLAP(LaserInfiniteInf)
LASER_OVERLAP(LaserCurveInf)
#undef LASER_OVERLAP

int LaserInf::New(LaserType type, void *args)
{
    if (count >= 512)
    {
        return 0;
    }

    ++nextID;
    if (nextID < 0x10000)
    {
        nextID = 0x10000;
    }

    switch (type)
    {
    case LASER_LINE: {
        auto laser = NEW_OBJECT(LaserLineInf);
        if (!laser)
            return 0;
        laser->id = nextID;
        if (laser->Init(args) < 0)
            return 0;
        Add(laser);
        break;
    }
    case LASER_INFINITE: {
        auto laser = NEW_OBJECT(LaserInfiniteInf);
        if (!laser)
            return 0;
        laser->id = nextID;
        if (laser->Init(args) < 0)
            return 0;
        Add(laser);
        break;
    }

    case LASER_BEAM: {
        auto laser = NEW_OBJECT(LaserBeamInf);
        if (!laser)
            return 0;
        laser->id = nextID;
        if (laser->Init(args) < 0)
            return 0;
        Add(laser);
        break;
    }

    case LASER_CURVE: {
        auto laser = NEW_OBJECT(LaserCurveInf);
        if (!laser)
            return 0;
        laser->id = nextID;
        if (laser->Init(args) < 0)
            return 0;
        Add(laser);
        break;
    }
    }
    return nextID;
}

int LaserLineInf::Calc()
{
    if (move())
    {
        return 1;
    }
    HitCheck(0);
    body.setScaleW(width / body.getTileData()->width);
    body.setScaleH(length / body.getTileData()->height);
    body.anim();
    if (travelled == 0)
    {
        glow.anim();
    }
    head.anim();
    age++;
    flags.updated = 0;
    return 0;
}

int LaserLineInf::move()
{
    if (flags.updated)
    {
        return 0;
    }
    flags.updated = 1;
    flags.hitReady = 0;
again:
    Exec();
    if (mask.value)
    {
        int finished = 0;
        if (mask.initialSpeed)
        {
            finished += RunInitialSpeed();
        }
        if (mask.accelerate)
        {
            finished += RunAccel();
        }
        if (mask.accelerateTo)
        {
            finished += RunAccel2();
        }
        if (mask.turn)
        {
            finished += ResetAngleStep();
        }
        if (mask.change)
        {
            switch (actions[ACT_CHANGE].change.mode)
            {
            case 0:
                finished += ResetAngle();
                break;
            case 4:
                finished += ResetAngle4();
                break;
            case 1:
                finished += ResetAngle1();
            }
        }
        if (mask.bounce)
        {
            finished += Rebound();
        }
        if (mask.wrap)
        {
            finished += Wrap();
        }
        if (mask.wait)
        {
            if (actions[ACT_WAIT].time <= 0)
            {
                mask.wait = 0;
                ++finished;
            }
            else
            {
                actions[ACT_WAIT].time--;
            }
        }
        if (protectedTime)
        {
            --protectedTime;
        }
        if (finished)
        {
            goto again;
        }
    }
    if (length < arg.length)
    {
        length += speed * g_GameSpeed.Get() * value84 * value88;
        if (length > arg.length)
        {
            length = arg.length;
        }
    }
    else
    {
        travelled += speed * g_GameSpeed.Get() * value84 * value88;
        position += velocity * g_GameSpeed.Get() * value84 * value88;
        if (arg.maxDistance > 0 && travelled + length > arg.maxDistance)
        {
            arg.length = length = arg.maxDistance - travelled;
            if (length <= 0)
            {
                return 1;
            }
        }
    }
    if (offscreenDelay <= 0 && keepTime <= 0)
    {
        FVector end;
        setSpeedXY(end, angle, length);
        end += position;
        if (frameOut(position, width, width) && frameOut(end, width, width))
        {
            return 1;
        }
    }
    else
    {
        if (offscreenDelay > 0)
        {
            offscreenDelay--;
        }
        if (keepTime > 0)
        {
            keepTime--;
        }
    }
    return 0;
}

int LaserLineInf::Init(void *data)
{
    arg = *(LaserLineParam *)data;
    state = Active;
    type = LASER_LINE;
    bulletType = arg.type;
    variant = arg.color;
    setSlot(arg.player);
    color = 0xffd08080;
    switch (getEtamaData(bulletType)->clearType)
    {
    case 6:
        color = getEtamaData(bulletType)->values[variant][4];
    }
    body.Reset();
    body.setArgFunc(BulletValue);
    body.userData = static_cast<LaserDataInf *>(this);
    slot->getLaser()->group->initSpriteScript(&body, getEtamaAnim(bulletType));
    body.sendInterrupt(2);
    body.anim();
    body.setBlendAdd();
    body.flags.drawMode = 1;
    body.flags.anchorX = 0;
    body.flags.anchorY = 2;
    body.flags.origin = 1;
    slot->getLaser()->group->initSprite(&glow, arg.color + 58);
    glow.sendInterrupt(2);
    glow.anim();
    glow.setBlendAdd();
    glow.flags.drawMode = 1;
    glow.flags.origin = 1;
    if (bulletType <= 17 || bulletType == 38)
    {
        slot->getLaser()->group->initSprite(&head, arg.color + 93);
        head.setBlendAdd();
    }
    else
    {
        slot->getLaser()->group->initSprite(&head, arg.color + 85);
    }
    head.flags.origin = 1;
    offscreenDelay = 30;
    keepTime = 3;
    if (arg.sound >= 0)
    {
        g_Sound.Play(arg.sound, 0.f);
    }
    grazeTimer = 0;
    age = 0;
    position = arg.position;
    if (arg.radius != 0)
    {
        FVector delta;
        setSpeedXY(delta, arg.angle, arg.radius);
        position.x += delta.x;
        position.y += delta.y;
    }
    length = arg.initialLength;
    width = arg.width;
    speed = arg.speed;
    angle = arg.angle;
    if (length > arg.length)
    {
        travelled = .01f;
    }
    else
    {
        travelled = 0;
    }
    setSpeedXY(velocity, angle, speed);
    step = arg.firstStep;
    value88 = 1;
    value84 = 1;
    hit = NEW_OBJECT(LaserHitDataInf);
    hitCapacity = 1;
    return 0;
}

int LaserLineInf::Draw()
{
    body.setPosition(position);
    body.setRotateZ(normalizeAngleAdd(angle, PI / 2));
    body.draw();
    getWorldEnd(head.getPosition());
    head.draw();
    if (travelled == 0)
    {
        glow.setPosition(position);
        glow.draw();
    }
    return 0;
}

int LaserLineInf::getHits(LaserHitDataInf *out)
{
    auto box = hit;
    int count = 0;
    flags.hitReady = 1;
    box->flags.active = 0;
    if ((state == Expanding || state == Active) && length > 16 && width > 3)
    {
        FVector p;
        float w = width < 32 ? width * .5f : width - (width + 16) / 2;
        float h = arg.state.fullLength ? length : length * 4 / 5;
        setSpeedXY(p, angle, length / 2);
        p += position;
        box->position = p;
        box->angle = angle;
        box->direction = angle;
        box->flags.bit0 = 0;
        box->flags.bit1 = 0;
        box->flags.rect = 1;
        box->flags.active = 1;
        box->speed = speed;
        box->size.x = h * 1.f;
        box->size.y = w * 1.f;
        if (out)
        {
            *out = *box;
        }
        ++count;
    }
    return count;
}

int LaserLineInf::BreakAll(int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    FVector pos, delta;
    float dist = 16.f / 2;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    delta += delta;
    while (dist + 16.f / 2 < length)
    {
        ++count;
        if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
        {
            slot->getBullet()->getSprtGroup()->sprtNew("bullet", arg.color * 2 + 212,
                                                       pos, 0, -1, nullptr);
        }
        else if (bulletType <= 31 || bulletType == 27)
        {
            slot->getBullet()->getSprtGroup()->sprtNew("bullet", arg.color * 2 + 260,
                                                       pos, 0, -1, nullptr);
        }
        else if (bulletType <= 33)
        {
            slot->getBullet()->getSprtGroup()->sprtNew("bullet", arg.color * 2 + 284,
                                                       pos, 0, -1, nullptr);
        }
        pos += delta;
        dist += 16;
    }
    state = Removed;
    return count;
}

int LaserLineInf::BreakSplit(unsigned char *cut, int count)
{
    FVector start = position;
    int i = 0;
    FVector delta;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    delta += delta;
    while (i < count && cut[i])
    {
        ++i;
    }
    if (i)
    {
        position += delta * float(i);
        length -= i * 16.f;
        if (length > 16.f * 1.5f)
        {
            arg.length = length;
            travelled = i * 16.f;
        }
        else
        {
            flags.cancelled = 1;
            return 1;
        }
    }
    int n = 0;
    while (i < count && !cut[i])
    {
        ++i;
        ++n;
    }
    if (i < count)
    {
        arg.length -= length - n * 16.f;
        length = n * 16.f;
        if (16.f * 1.5f > length)
        {
            flags.cancelled = 1;
        }

        while (i < count)
        {
            while (i < count && cut[i])
            {
                ++i;
            }
            if (i >= count)
            {
                break;
            }
            n = 0;
            int first = i;
            while (i < count && !cut[i])
            {
                ++i;
                ++n;
            }
            LaserLineParam next = arg;
            next.length = next.initialLength = n * 16.f;
            if (next.length > 16.f * 1.5f)
            {
                next.position = start + delta * float(first);
                slot->getLaser()->New(LASER_LINE, &next);
            }
        }
    }
    return 0;
}

int LaserLineInf::BreakBox(const FVector &center, const FVector &extent,
                           float rotation, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (isHitRectRect(center.x, center.y, extent.x, extent.y, rotation, pos.x,
                          pos.y, delta.x, delta.y, angle))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 30)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        if (count >= i)
        {
            flags.cancelled = 1;
            return count;
        }
        BreakSplit(cut, i);
    }
    return count;
}

int LaserLineInf::RunAccel()
{
    if (actions[ACT_ACCEL].time >= actions[ACT_ACCEL].motion.duration)
    {
        mask.accelerate = 0;
        return 1;
    }
    else
    {
        speed += actions[ACT_ACCEL].speed * g_GameSpeed.Get();
        velocity += actions[ACT_ACCEL].velocity * g_GameSpeed.Get();
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f)
        {
            angle = atan2f(velocity.y, velocity.x);
        }
    }
    actions[ACT_ACCEL].time++;
    return 0;
}

int LaserLineInf::ResetAngle()
{
    float v;
    if (actions[ACT_CHANGE].time >= actions[ACT_CHANGE].change.interval)
    {
        if (arg.sound2 >= 0)
        {
            g_Sound.Play(arg.sound2, 0);
        }
        ++actions[ACT_CHANGE].change.count;
        angle += actions[ACT_CHANGE].angle;
        speed = actions[ACT_CHANGE].speed;
        v = speed;
        actions[ACT_CHANGE].time = 0;
        if (actions[ACT_CHANGE].change.count >= actions[ACT_CHANGE].change.limit)
        {
            setSpeedXY(velocity, angle, v);
            mask.change = 0;
            return 1;
        }
    }
    else
    {
        v = speed - speed * actions[ACT_CHANGE].time.GetFloat() / actions[ACT_CHANGE].change.interval;
    }
    setSpeedXY(velocity, angle, v);
    actions[ACT_CHANGE].time++;
    return 0;
}

int LaserLineInf::RunAccel2()
{
    if (actions[ACT_ACCEL_TO].time >= actions[ACT_ACCEL_TO].motion.duration)
    {
        mask.accelerateTo = 0;
        return 1;
    }
    else
    {
        speed += actions[ACT_ACCEL_TO].speed * g_GameSpeed.Get();
        velocity += actions[ACT_ACCEL_TO].velocity * g_GameSpeed.Get();
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f)
        {
            angle = atan2f(velocity.y, velocity.x);
        }
    }
    actions[ACT_ACCEL_TO].time++;
    return 0;
}

int LaserLineInf::Rebound()
{
    FVector end;
    setSpeedXY(end, angle, length);
    end += position;
    end.z = 0;
    if (frameOut(end, 0, 0))
    {
        int bounced = 0;
        if ((actions[ACT_BOUNCE].border.sides & 1) && end.y < 0)
        {
            if (!(actions[ACT_BOUNCE].border.sides & 16))
            {
                findLineIntersection(&arg.position.x, &arg.position.y, -256, 0, 256, 0,
                                     end.x, end.y, position.x, position.y);
                arg.position.z = 0;
                arg.angle = -angle;
                arg.speed = actions[ACT_BOUNCE].speed;
                arg.radius = 0;
                slot->getLaser()->New(LASER_LINE, &arg);
            }
            bounced = 1;
        }
        if ((actions[ACT_BOUNCE].border.sides & 2) && end.y > FIELD_HEIGHT)
        {
            if (!(actions[ACT_BOUNCE].border.sides & 16))
            {
                findLineIntersection(&arg.position.x, &arg.position.y, -256,
                                     FIELD_HEIGHT, 256, FIELD_HEIGHT, end.x, end.y,
                                     position.x, position.y);
                arg.position.z = 0;
                arg.angle = -angle;
                arg.speed = actions[ACT_BOUNCE].speed;
                arg.radius = 0;
                slot->getLaser()->New(LASER_LINE, &arg);
            }
            bounced = 1;
        }
        if ((actions[ACT_BOUNCE].border.sides & 4) && end.x < -FIELD_WIDTH / 2)
        {
            if (!(actions[ACT_BOUNCE].border.sides & 16))
            {
                findLineIntersection(&arg.position.x, &arg.position.y,
                                     -FIELD_WIDTH / 2, -192, -FIELD_WIDTH / 2,
                                     FIELD_HEIGHT + 192, end.x, end.y, position.x,
                                     position.y);
                arg.position.z = 0;
                arg.angle = normalizeAngle(-angle - PI);
                arg.speed = actions[ACT_BOUNCE].speed;
                arg.radius = 0;
                slot->getLaser()->New(LASER_LINE, &arg);
            }
            bounced = 1;
        }
        if ((actions[ACT_BOUNCE].border.sides & 8) && end.x > FIELD_WIDTH / 2)
        {
            if (!(actions[ACT_BOUNCE].border.sides & 16))
            {
                findLineIntersection(&arg.position.x, &arg.position.y, FIELD_WIDTH / 2,
                                     -192, FIELD_WIDTH / 2, FIELD_HEIGHT + 192, end.x,
                                     end.y, position.x, position.y);
                arg.position.z = 0;
                arg.angle = normalizeAngle(-angle - PI);
                arg.speed = actions[ACT_BOUNCE].speed;
                arg.radius = 0;
                slot->getLaser()->New(LASER_LINE, &arg);
            }
            bounced = 1;
        }
        if (bounced)
        {
            mask.bounce = 0;
            if (arg.sound2 >= 0)
            {
                g_Sound.Play(arg.sound2, 0);
            }
            return 1;
        }
    }
    return 0;
}

void LaserLineInf::Exec()
{
    for (;;)
    {
        if (unsigned(step) >= arg.steps.size())
        {
            return;
        }
        auto op = &arg.steps[step];
        auto kind = op->type;
        if (kind == ET_END)
        {
            return;
        }
        if (!op->flags && mask.value)
        {
            return;
        }
        switch (kind)
        {
        case ET_END:
            mask.initialSpeed = 1;
            actions[ACT_INITIAL_SPEED].time = 0;
            actions[ACT_INITIAL_SPEED].velocity.z = 0;
            break;
        case ET_ACCEL:
            mask.accelerate = 1;
            actions[ACT_ACCEL].speed = op->f0;
            actions[ACT_ACCEL].angle = getFireAngle(player, angle, position, op->f1, op->f2);
            actions[ACT_ACCEL].time = 0;
            actions[ACT_ACCEL].motion.duration = op->i0;
            setSpeedXY(actions[ACT_ACCEL].velocity, actions[ACT_ACCEL].angle, actions[ACT_ACCEL].speed);
            if (step && arg.sound2 >= 0)
            {
                g_Sound.Play(arg.sound2, 0);
            }
            break;
        case ET_ACCEL_TO:
            mask.accelerateTo = 1;
            actions[ACT_ACCEL_TO].speed = (op->f0 - speed) / op->i0;
            actions[ACT_ACCEL_TO].angle =
                getFireAngle(player, angle, position, op->f1, op->f2);
            actions[ACT_ACCEL_TO].time = 0;
            actions[ACT_ACCEL_TO].motion.duration = op->i0;
            setSpeedXY(actions[ACT_ACCEL_TO].velocity, actions[ACT_ACCEL_TO].angle, actions[ACT_ACCEL_TO].speed);
            if (step && arg.sound2 >= 0)
            {
                g_Sound.Play(arg.sound2, 0);
            }
            break;
        case ET_TURN:
            mask.turn = 1;
            actions[ACT_TURN].speed = op->f0;
            actions[ACT_TURN].angle = op->f1;
            actions[ACT_TURN].time = 0;
            actions[ACT_TURN].motion.duration = op->i0;
            if (step && arg.sound2 >= 0)
            {
                g_Sound.Play(arg.sound2, 0);
            }
            break;
        case ET_CHANGE:
            mask.change = 1;
            actions[ACT_CHANGE].angle = op->f0;
            actions[ACT_CHANGE].speed = op->f1 > -999.f ? op->f1 : speed;
            actions[ACT_CHANGE].time = 0;
            actions[ACT_CHANGE].change.interval = op->i0;
            actions[ACT_CHANGE].change.limit = op->i1;
            actions[ACT_CHANGE].change.count = 0;
            actions[ACT_CHANGE].change.mode = op->i2;
            break;
        case ET_BOUNCE:
            if (op->i0 > 0)
            {
                mask.bounce = 1;
                if (op->f0 >= 0)
                {
                    actions[ACT_BOUNCE].speed = op->f0;
                }
                else
                {
                    actions[ACT_BOUNCE].speed = speed;
                }
                --op->i0;
                actions[ACT_BOUNCE].border.limit = op->i0;
                actions[ACT_BOUNCE].border.count = 0;
                actions[ACT_BOUNCE].border.sides = op->i1;
            }
            break;
        case ET_WRAP:
            mask.wrap = 1;
            actions[ACT_WRAP].time = op->i0;
            break;
        case ET_WAIT:
            if (op->i0 > 0)
            {
                mask.wait = 1;
                actions[ACT_WAIT].time = op->i0;
            }
            else
            {
                ++step;
                continue;
            }
            break;
        case ET_KEEP:
            keepTime = op->i0;
            ++step;
            continue;
        case ET_SPRITE:
            slot->getBullet()->group->initSprite(&body, getEtamaAnim(op->i0) + op->i1);
            ++step;
            continue;
        case ET_BREAK:
            state = Standby;
            break;
        case ET_SOUND:
            g_Sound.Play(op->i0, position.x);
            ++step;
            continue;
        case ET_FIRE: {
            DebugAllocator<EtamaArgInf> allocator;
            auto next = std::allocate_shared<EtamaArgInf>(allocator);
            auto pattern = next.get();
            EtamaFireInf shot;
            setSpeedXY(shot.position, angle, length);
            shot.position += position;
            shot.position.z = 0;
            pattern->mode = EtamaFireMode(op->i0);
            pattern->firstStep = op->i1;
            shot.count = short(op->i2);
            shot.layers = short(op->i3);
            shot.angle = op->f0 <= -999990.f  ? angle
                         : op->f0 >= 999990.f ? slot->getPlayer()->getAim(position)
                                              : op->f0;
            shot.step = op->f1;
            shot.speed = op->f2 <= -999990.f ? speed : op->f2;
            shot.speed2 = op->f3;
            ++op;
            ++step;
            shot.type = op->i0;
            shot.color = op->i1;
            int cancel = op->i2;
            std::memcpy(pattern->steps.data(), arg.steps.data(),
                        sizeof(EtamaCmdInf) * pattern->steps.size());
            slot->getBullet()->Make(&shot, std::move(next));
            ++step;
            if (cancel)
            {
                BreakAll(0, 0);
                continue;
            }
        }
            continue;
        case ET_ID:
            id = op->i0;
            ++step;
            continue;
        case ET_JUMP:
            if (op->i1 <= 0)
            {
                step = op->i0;
            }
            else if (!loopCount)
            {
                loopCount = op->i1;
                step = op->i0;
            }
            else if (loopCount == 1)
            {
                loopCount = 0;
                break;
            }
            else
            {
                --loopCount;
                step = op->i0;
            }
            continue;
        case ET_PROTECT:
            protectedTime = op->i0;
            break;
        case ET_BLEND:
            if (op->i0)
            {
                body.setBlendAdd();
            }
            else
            {
                body.setBlend();
            }
            ++step;
            continue;
        case ET_NO_GRAZE_EFFECT:
            mask.noGrazeEffect = op->i0;
        }
        ++step;
    }
}

int LaserLineInf::HitCheck(int grazeOnly)
{
    auto box = hit;
    body.setColorMode(0);
    if (!flags.hitReady)
    {
        if (!getHits(nullptr))
        {
            return 0;
        }
    }
    else if (!box->flags.active)
    {
        return 0;
    }
    value84 = 1;
    FVector pos, playerPos;
    int grazed = 0;
    pos = box->position;
    PlayerHitResult result = slot->getPlayer()->HitRect(pos, box->angle, box->size.y, box->size.x,
                                            grazeOnly);
    if (result == PLAYER_GRAZE)
    {
        playerPos = slot->getPlayer()->getPosition();
    }
    else if (result == PLAYER_NO_HIT && grazed)
    {
        result = PLAYER_GRAZE;
    }
    if (result == PLAYER_HIT)
    {
        FVector extent(32, 32, 0);
        BreakBox(slot->getPlayer()->getPosition(), extent, 0, 0, 1);
    }
    else if (result == PLAYER_GRAZE)
    {
        ++grazeCount;
        if (!(grazeTimer % 8))
        {
            FVector nearest;
            findNearestPoint(pos, box->size.x, box->angle, playerPos, &nearest);
            slot->getPlayer()->Graze(nearest, color);
        }
        if (!mask.noGrazeEffect)
        {
            int green = 208 - grazeCount * 2;
            if (green > 240)
            {
                green = 240;
            }
            if (green < 96)
            {
                green = 96;
            }
            body.setColorMode(1);
            body.setRGBA2(255, BYTE(green), 128, 255);
        }
        grazeTimer++;
    }
    else
    {
        grazeCount = 0;
    }
    return 0;
}

int LaserLineInf::BreakCount(const FVector &center, const FVector &extent,
                             float rotation, int, int mode, int *boss)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, half, local, delta, rotated;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    local = position - center;
    local.z = 0;
    rotatePointXY(local, local, rotation);
    setSpeedXY(rotated, normalizeAngle(angle + rotation), 16.f / 2);
    rotated.z = 0;
    half = extent / 2;
    local += rotated;
    rotated += rotated;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (!*boss && slot->getEnemy()->getBoss(0) &&
            isHitRectCircle(
                slot->getEnemy()->getBoss(0)->getPosition().x,
                slot->getEnemy()->getBoss(0)->getPosition().y,
                slot->getEnemy()->getBoss(0)->getSprite(0)->getTileData()->width *
                    .75f,
                slot->getEnemy()->getBoss(0)->getSprite(0)->getTileData()->height *
                    .75f,
                0, pos.x, pos.y, 16.f / 2))
        {
            *boss = 1;
        }
        if (local.x < -half.x || local.x > half.x || local.y < -half.y ||
            local.y > half.y)
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        {
            int value = 15;
            if (speed >= 12)
            {
                value *= 3;
            }
            else if (speed >= 4 && speed < 12)
            {
                value = int(value * ((speed - 4) / 8 * 2 + 1));
            }
            if (width >= 96)
            {
                value = int(value + (96.f - 16) / 80 * 3 + 1);
            }
            else if (width >= 16 && width < 96)
            {
                value = int(value + (width - 16) / 80 * 3 + 1);
            }
            slot->getLaser()->state4c += value;
        }
    next:
        pos += delta;
        local += rotated;
        dist += 16;
        ++i;
    }
    return count;
}

int LaserLineInf::BreakCircle(const FVector &center, float radius, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    radius *= radius;
    int effects = 0;
    while (dist + 16.f / 2 <= length)
    {
        if (getDistanceSqPos(center, pos) > radius)
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        ++slot->getBullet()->cancelled;
        if (!(effects % 4))
        {
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
        ++effects;
    next:
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        if (count >= i)
        {
            flags.cancelled = 1;
            return count;
        }
        BreakSplit(cut, i);
    }
    return count;
}

int LaserLineInf::BreakPolygon(const FVector &center, float radius, float rotation,
                               int sides, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (isHitRectPolygon(pos.x, pos.y, delta.x, delta.y, angle, center.x, center.y,
                             radius, rotation, sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        if (count >= i)
        {
            flags.cancelled = 1;
            return count;
        }
        BreakSplit(cut, i);
    }
    return count;
}

int LaserLineInf::BreakEllipse(const FVector &center, float rx, float ry,
                               float rotation, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (isHitRectEllipse(pos.x, pos.y, delta.x, delta.y, angle, center.x, center.y,
                             rx, ry, rotation))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        if (count >= i)
        {
            flags.cancelled = 1;
            return count;
        }
        BreakSplit(cut, i);
    }
    return count;
}

int LaserLineInf::BreakStar(const FVector &center, float radius, float inner,
                            float rotation, int sides, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    radius *= radius;
    while (dist + 16.f / 2 <= length)
    {
        if (isHitRectStar(pos.x, pos.y, delta.x, delta.y, angle, center.x, center.y,
                          radius, inner, rotation, sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        if (count >= i)
        {
            flags.cancelled = 1;
            return count;
        }
        BreakSplit(cut, i);
    }
    return count;
}

int LaserInfiniteInf::Draw()
{
    body.setPosition(position);
    body.setRotateZ(normalizeAngleAdd(angle, PI / 2));
    body.draw();
    if (travelled == 0)
    {
        glow.setPosition(position);
        glow.draw();
    }
    return 0;
}

int LaserInfiniteInf::Calc()
{
    if (move())
    {
        return 1;
    }
    HitCheck(0);
    body.setScaleW(width / body.getTileData()->width);
    body.setScaleH(length / body.getTileData()->height);
    body.anim();
    if (travelled == 0)
    {
        glow.anim();
    }
    flags.updated = 0;
    return 0;
}

void LaserInfiniteInf::Exec()
{
    for (;;)
    {
        if (unsigned(step) >= arg.steps.size())
        {
            return;
        }
        if (step >= 24)
        {
            return;
        }
        auto op = &arg.steps[step];
        auto kind = op->type;
        if (kind == ET_END)
        {
            return;
        }
        if (!op->flags && mask.value)
        {
            return;
        }
        switch (kind)
        {
        case ET_BREAK:
            state = Standby;
            break;
        case ET_PROTECT:
            protectedTime = op->i0;
            break;
        case ET_BLEND:
            if (op->i0)
            {
                body.setBlendAdd();
            }
            else
            {
                body.setBlend();
            }
            ++step;
            continue;
        case ET_NO_GRAZE_EFFECT:
            mask.noGrazeEffect = op->i0;
        }
        ++step;
    }
}

int LaserInfiniteInf::move()
{
    if (flags.updated)
    {
        return 0;
    }
    if (!hit)
    {
        return 0;
    }
    flags.updated = 1;
    flags.hitReady = 0;
    Exec();
    if (mask.value)
    {
        if (mask.wait)
        {
            if (actions[ACT_WAIT].time <= 0)
            {
                mask.wait = 0;
            }
            else
            {
                actions[ACT_WAIT].time--;
            }
        }
        if (protectedTime)
        {
            --protectedTime;
        }
    }
    if (length < arg.length)
    {
        length += speed * g_GameSpeed.Get();
        if (length > arg.length)
        {
            length = arg.length;
        }
    }
    angle = normalizeAngleAdd(angle, arg.rotation * g_GameSpeed.Get());
    position = arg.position;
    if (arg.state.followBoss)
    {
        if (slot->getEnemy()->getBoss(0))
        {
            position = slot->getEnemy()->getBoss(0)->getPosition();
        }
    }
    position += arg.offset * g_GameSpeed.Get();
    if (arg.radius != 0)
    {
        FVector delta;
        setSpeedXY(delta, angle, arg.radius);
        position.x += delta.x;
        position.y += delta.y;
    }
    switch (state)
    {
    case Standby:
        if (timer >= arg.delay)
        {
            timer = 0;
            state = Expanding;
        }
        break;
    case Expanding:
        if (timer >= arg.expandTime)
        {
            timer = 0;
            state = Active;
            width = arg.width;
            goto active;
        }
        width = arg.width * timer.GetFloat() / arg.expandTime;
        break;
    case Active:
    active:
        if (timer >= arg.activeTime)
        {
            timer = 0;
            state = Shrinking;
            goto shrink;
        }
        break;
    case Shrinking:
    shrink:
        if (timer >= arg.shrinkTime)
        {
            return 1;
        }
        width = arg.width - arg.width * timer.GetFloat() / arg.shrinkTime;
    }
    return 0;
}

int LaserInfiniteInf::Init(void *data)
{
    arg = *(LaserInfiniteParam *)data;
    state = Standby;
    type = LASER_INFINITE;
    bulletType = arg.type;
    variant = arg.color;
    setSlot(arg.player);
    color = 0xffd08080;
    switch (getEtamaData(bulletType)->clearType)
    {
    case 6:
        color = getEtamaData(bulletType)->values[variant][4];
    }

    body.Reset();
    body.setArgFunc(BulletValue);
    body.userData = static_cast<LaserDataInf *>(this);
    slot->getLaser()->group->initSpriteScript(&body, getEtamaAnim(bulletType));
    body.sendInterrupt(2);
    body.anim();
    body.setBlendAdd();
    body.flags.drawMode = 1;
    body.flags.anchorX = 0;
    body.flags.anchorY = 2;
    body.flags.origin = 1;

    slot->getLaser()->group->initSprite(&glow, arg.color + 58);
    glow.sendInterrupt(2);
    glow.anim();
    glow.setBlendAdd();
    glow.flags.drawMode = 1;
    glow.flags.origin = 1;
    if (arg.sound >= 0)
    {
        g_Sound.Play(arg.sound, 0.f);
    }
    position = arg.position;
    if (arg.radius != 0)
    {
        FVector delta;
        setSpeedXY(delta, arg.angle, arg.radius);
        position.x += delta.x;
        position.y += delta.y;
    }
    length = arg.initialLength;
    width = 2;
    speed = arg.speed;
    angle = arg.angle;
    step = arg.firstStep;
    id = arg.id;
    grazeTimer = 0;
    phase = 0;
    hit = NEW_OBJECT(LaserHitDataInf);
    hitCapacity = 1;
    if (bulletType == 38)
    {
        flags.trimHitWidth = 1;
    }
    return 0;
}

int LaserInfiniteInf::getHits(LaserHitDataInf *out)
{
    auto box = hit;
    int count = 0;
    flags.hitReady = 1;
    box->flags.active = 0;
    if ((state == Expanding || state == Active) && length > 16)
    {
        FVector p;
        float w = width < 32 ? width * .5f : width - (width + 16) / 3;
        float h = length * .95f;
        if (flags.trimHitWidth)
        {
            w = width - (width < 32 ? 2.f : 4.f);
        }
        setSpeedXY(p, angle, length / 2);
        p += position;
        box->position = p;
        box->angle = angle;
        box->direction = angle;
        box->flags.bit0 = 0;
        box->flags.bit1 = 0;
        box->flags.rect = 1;
        box->flags.active = 1;
        box->speed = 0;
        box->size.x = h * 1.f;
        box->size.y = w * 1.f;
        if (out)
        {
            *out = *box;
        }
        ++count;
    }
    return count;
}

int LaserInfiniteInf::BreakAll(int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    FVector pos, delta;
    float dist = 16.f / 2;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    delta += delta;
    while (dist + 16.f / 2 < length)
    {
        ++count;
        if (!frameOut(pos, 16, 16))
        {
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 212,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 260,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 284,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
        }
        pos += delta;
        dist += 16;
    }
    state = Removed;
    return count;
}

int LaserInfiniteInf::BreakSplit(unsigned char *cut, int count)
{
    int i = 0;
    FVector delta;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    delta += delta;
    while (i < count && cut[i])
    {
        ++i;
    }
    int n;
    if (i)
    {
        length = 0;
        n = 0;
        goto split;
    }
    n = 0;
    while (i < count && !cut[i])
    {
        ++i;
        ++n;
    }
    if (i < count)
    {
        length = n * 16.f;
    split:
        while (i < count)
        {
            while (i < count && cut[i])
            {
                ++i;
            }
            if (i >= count)
            {
                break;
            }
            n = 0;
            int first = i;
            while (i < count && !cut[i])
            {
                ++i;
                ++n;
            }
            LaserLineParam next;
            next.length = next.initialLength = n * 16.f;
            next.position = position + delta * float(first);
            next.speed = 8;
            next.angle = angle;
            next.width = width;
            next.type = arg.type;
            next.color = arg.color;
            next.maxDistance = arg.length - first * 16.f;
            next.state.active = arg.state.active;
            next.radius = 0;
            next.sound = -1;
            next.sound2 = -1;
            next.player = player;
            slot->getLaser()->New(LASER_LINE, &next);
        }
    }
    return 0;
}

int LaserInfiniteInf::BreakBox(const FVector &center,
                               const FVector &extent,
                               float rotation,
                               int,
                               int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (isHitRectRect(center.x,
                          center.y,
                          extent.x,
                          extent.y,
                          rotation,
                          pos.x,
                          pos.y,
                          delta.x,
                          delta.y,
                          angle))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 212,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 260,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",
                                                           arg.color * 2 + 284,
                                                           pos,
                                                           0,
                                                           -1,
                                                           nullptr);
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserInfiniteInf::HitCheck(int grazeOnly)
{
    auto box = hit;
    body.setColorMode(0);
    if (!flags.hitReady)
    {
        if (!getHits(nullptr))
        {
            return 0;
        }
    }
    else if (!box->flags.active)
    {
        return 0;
    }
    FVector pos, playerPos;
    float grazeRange = 0;
    pos = box->position;
    PlayerHitResult result = slot->getPlayer()->HitRect(pos,
                                            box->angle,
                                            box->size.y,
                                            box->size.x,
                                            grazeOnly);
    if (result == PLAYER_GRAZE)
    {
        playerPos = slot->getPlayer()->getPosition();
        grazeRange = box->size.y + 5 + 30;
    }
    if (result == PLAYER_HIT)
    {
        FVector extent(32, 32, 0);
        BreakBox(slot->getPlayer()->getPosition(), extent, 0, 0, 1);
    }
    else if (result == PLAYER_GRAZE)
    {
        ++grazeCount;
        if (!(grazeTimer % 8))
        {
            FVector nearest;
            FVector middle;
            findNearestPoint(pos, box->size.x, box->angle, playerPos, &nearest);
            middle = (nearest + slot->getPlayer()->getPosition()) / 2;
            slot->getPlayer()->Graze(middle, color);
        }
        if (!mask.noGrazeEffect)
        {
            int green = 208 - grazeCount * 2;
            if (green > 240)
            {
                green = 240;
            }
            if (green < 96)
            {
                green = 96;
            }
            body.setColorMode(1);
            body.setRGBA2(255, BYTE(green), 128, 255);
        }
        grazeTimer++;
    }
    else
    {
        grazeCount = 0;
    }
    return 0;
}

int LaserInfiniteInf::BreakCount(const FVector &center,
                                 const FVector &extent,
                                 float rotation,
                                 int,
                                 int mode,
                                 int *boss)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, half, local, delta, rotated;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    local = position - center;
    local.z = 0;
    rotatePointXY(local, local, rotation);
    setSpeedXY(rotated, normalizeAngle(angle + rotation), 16.f / 2);
    rotated.z = 0;
    half = extent / 2;
    local += rotated;
    setSpeedXY(delta, angle, 16.f / 2);
    delta.z = 0;
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 <= length)
    {
        if (!*boss &&
            isHitRectCircle(slot->getEnemy()->getBoss(0)->getPosition().x,
                            slot->getEnemy()->getBoss(0)->getPosition().y,
                            slot->getEnemy()
                                    ->getBoss(0)
                                    ->getSprite(0)
                                    ->getTileData()
                                    ->width *
                                .75f,
                            slot->getEnemy()
                                    ->getBoss(0)
                                    ->getSprite(0)
                                    ->getTileData()
                                    ->height *
                                .75f,
                            0,
                            pos.x,
                            pos.y,
                            16.f / 2))
        {
            *boss = 1;
        }
        if (local.x < -half.x || local.x > half.x || local.y < -half.y ||
            local.y > half.y)
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        {
            int value = 18;
            if (width >= 96)
            {
                value = int(value + (96.f - 16) / 80 * 3 + 1);
            }
            else if (width >= 16 && width < 96)
            {
                value = int(value + (width - 16) / 80 * 3 + 1);
            }
            slot->getLaser()->state4c += value;
        }
    next:
        pos += delta;
        local += rotated;
        dist += 16;
        ++i;
    }
    return count;
}

int LaserInfiniteInf::BreakCircle(const FVector &center, float radius, int,
                                  int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    radius *= radius;
    while (dist + 16.f / 2 < length)
    {
        if (getDistanceSqPos(center, pos) > radius)
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        ++slot->getBullet()->cancelled;
        if (!frameOut(pos, 32, 32))
        {
            if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 31 || bulletType == 27)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
            }
            else if (bulletType <= 33)
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
            }
        }
    next:
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserInfiniteInf::BreakPolygon(const FVector &center, float radius,
                                   float rotation, int sides, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 < length)
    {
        if (isHitRectPolygon(pos.x, pos.y, delta.x, delta.y, angle, center.x,
                             center.y, radius, rotation, sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!frameOut(pos, 32, 32))
            {
                if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 31 || bulletType == 27)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 33)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
                }
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserInfiniteInf::BreakEllipse(const FVector &center, float rx, float ry,
                                   float rotation, int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    while (dist + 16.f / 2 < length)
    {
        if (isHitRectEllipse(pos.x, pos.y, delta.x, delta.y, angle, center.x,
                             center.y, rx, ry, rotation))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!frameOut(pos, 32, 32))
            {
                if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 31 || bulletType == 27)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 33)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
                }
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserInfiniteInf::BreakStar(const FVector &center, float radius,
                                float inner, float rotation, int sides, int,
                                int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos, delta;
    FVector start = position;
    float dist = 16.f / 2;
    unsigned char cut[512] = {};
    delta.z = 0;
    setSpeedXY(delta, angle, 16.f / 2);
    pos = position + delta;
    pos.z = 0;
    delta += delta;
    radius *= radius;
    while (dist + 16.f / 2 < length)
    {
        if (isHitRectStar(pos.x, pos.y, delta.x, delta.y, angle, center.x,
                          center.y, radius, inner, rotation, sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!frameOut(pos, 32, 32))
            {
                if (bulletType <= 17 || bulletType == 34 || bulletType == 38)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 31 || bulletType == 27)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 260, pos, 0, -1, nullptr);
                }
                else if (bulletType <= 33)
                {
                    slot->getBullet()->getSprtGroup()->sprtNew(
                        "bullet", arg.color * 2 + 284, pos, 0, -1, nullptr);
                }
            }
        }
        pos += delta;
        dist += 16;
        ++i;
    }
    if (count)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserBeamInf::Init(void *data)
{
    arg = *(LaserBeamParam *)data;
    state = Standby;
    type = LASER_BEAM;

    position = arg.position;
    setSlot(arg.player);
    length = arg.length;
    angle = arg.angle;
    variant = arg.color;
    id = arg.id;

    for (int i = 0; i < 512; ++i)
    {
        lengths[i] = length;
    }

    width = 1;
    valueD2c = 0;

    body.Reset();
    body.setBlendAdd();
    return 0;
}

int LaserBeamInf::BreakAll(int, int mode)
{
    if (!mode)
    {
        flags.cancelled = 1;
    }
    return 0;
}

LaserCurveInf::~LaserCurveInf()
{
    Finish();
}

int LaserCurveInf::Finish()
{
    auto eq = equation.next;

    while (eq)
    {
        auto next = eq->next;
        DELETE_OBJECT(eq);
        eq = next;
    }
    equation.next = nullptr;

    FREE_OBJECT(vertices);
    FREE_OBJECT(points);

    return 0;
}

void CurveEquationInf::getPoint(FVector *pos,
                                float *outSpeed,
                                float *outAngle,
                                const FVector &last,
                                float previousSpeed,
                                float previousAngle,
                                float t,
                                int previous) const
{
    auto eq = this;
    while (eq)
    {
        if (t >= eq->begin && t < eq->end)
        {
            if (!previous)
            {
                eq->getPositionAt(pos, outSpeed, outAngle, t);
            }
            else
            {
                eq->getPrevious(pos,
                                outSpeed,
                                outAngle,
                                last,
                                previousSpeed,
                                previousAngle,
                                t);
            }
            break;
        }
        eq = eq->next;
    }
}

void CurveEquationInf::getPositionAt(FVector *pos,
                                     float *outSpeed,
                                     float *outAngle,
                                     float t) const
{
    t -= begin;
    switch (mode)
    {
    case Linear:
        *pos = origin + direction * t * speed;
        *outSpeed = speed;
        *outAngle = angle;
        break;
    case Accelerate:
        if (accelerationAngle < -990.f)
        {
            *pos = origin + direction * (t * acceleration + speed * 2) * (t + 1) / 2;
            *outSpeed = acceleration * t + speed;
            *outAngle = angle;
        }
        else
        {
            FVector p = origin;
            FVector v, a;
            v.z = 0;
            a.z = 0;
            setSpeedXY(v, angle, speed);
            setSpeedXY(a, accelerationAngle, acceleration);
            v += a;
            p += v * t;
            *pos = p;
            *outSpeed = getLengthXY(v);
            *outAngle = getPolarAngle(v);
        }
        break;
    case Turn: {
        FVector p = origin;
        FVector v;
        v.z = 0;
        float a = angle;
        float s = speed;
        for (int i = 0; i < int(t); ++i)
        {
            setSpeedXY(v, a, s);
            a = normalizeAngle(a + turnRate);
            s += acceleration;
            p += v;
        }
        setSpeedXY(v, a, s);
        p += v * (t - floorf(t));
        *pos = p;
        *outSpeed = s;
        *outAngle = a;
        break;
    }
    }
}

void CurveEquationInf::getPrevious(FVector *pos,
                                   float *outSpeed,
                                   float *outAngle,
                                   const FVector &last,
                                   float previousSpeed,
                                   float previousAngle,
                                   float t) const
{
    switch (mode)
    {
    case Linear:
        *pos = last - direction * speed;
        *outSpeed = speed;
        *outAngle = angle;
        break;
    case Accelerate:
        if (accelerationAngle < -990.f)
        {
            *pos = last - direction * (previousSpeed - acceleration);
            *outSpeed = speed - acceleration;
            *outAngle = previousAngle;
        }
        else
        {
            FVector v, a;
            v.z = 0;
            a.z = 0;
            setSpeedXY(v, previousAngle, -previousSpeed);
            setSpeedXY(a, accelerationAngle, -acceleration);
            v += a;
            *pos = last + v;
            *outSpeed = getLengthXY(v);
            *outAngle = getPolarAngle(v);
        }
        break;
    case Turn: {
        FVector v;
        v.z = 0;
        setSpeedXY(v, previousAngle, previousSpeed);
        *pos = last - v * (t - floorf(t));
        *outSpeed = previousSpeed - acceleration;
        *outAngle = normalizeAngle(previousAngle - turnRate);
        setSpeedXY(v, *outAngle, *outSpeed);
        *pos = *pos - v * (1 - t + floorf(t));
        break;
    }
    }
}

static int BulletValueCurve(SprtInf *spr, int index)
{
    auto laser = (LaserDataInf *)spr->userData;
    index = laser->variant + 524;
    return index;
}

int LaserCurveInf::Init(void *data)
{
    arg = *(LaserCurveParam *)data;
    state1320 = arg.state50;
    state = Active;
    type = LASER_CURVE;
    bulletType = arg.type;
    variant = arg.color;
    setSlot(arg.player);
    body.Reset();
    switch (bulletType)
    {
    default:
        body.setArgFunc(BulletValueCurve);
        body.userData = static_cast<LaserDataInf *>(this);
        slot->getLaser()->group->initSpriteScript(&body, bulletType + 145);
        hitWidthScale = 1.1f;
        break;
    case 1:
        slot->getLaser()->group->initSpriteScript(&body, 327);
        hitWidthScale = 1.1f;
        break;
    case 2:
        slot->getEnemy()->getSprtGroup(EnemyCtrlInf::FirstScriptGroup + 1)->initSpriteScript(&body, 11);
        hitWidthScale = .55f;
        break;
    }
    color = 0xffd08080;
    switch (getEtamaData(bulletType)->clearType)
    {
    case 6:
        color = getEtamaData(bulletType)->values[variant][4];
    }
    body.sendInterrupt(2);
    body.anim();
    body.setBlendAdd();
    body.flags.drawMode = 1;
    body.flags.anchorX = 0;
    body.flags.anchorY = 2;
    body.flags.origin = 1;
    followHead = arg.followHead;
    slot->getLaser()->group->initSprite(&glow, arg.color + 58);
    glow.sendInterrupt(2);
    glow.anim();
    glow.setBlendAdd();
    glow.flags.drawMode = 1;
    glow.flags.origin = 1;
    vertices = ALLOCATE(sprtVERTEXC, sizeof(sprtVERTEXC) * arg.count * 2);
    if (!vertices) return -1;
    points = ALLOCATE(LaserCurveVtxInf, sizeof(LaserCurveVtxInf) * arg.count);
    if (!points)
    {
        return -1;
    }
    std::memset(vertices, 0, sizeof(sprtVERTEXC) * arg.count * 2);
    std::memset(points, 0, sizeof(LaserCurveVtxInf) * arg.count);
    position = arg.position;
    if (arg.radius != 0)
    {
        FVector delta;
        setSpeedXY(delta, arg.angle, arg.radius);
        position.x += delta.x;
        position.y += delta.y;
        arg.position = position;
        arg.radius = 0;
    }
    width = arg.width;
    angle = arg.angle;
    speed = arg.speed;
    setSpeedXY(velocity, angle, speed);
    velocity.z = 0;
    for (int i = 0; i < arg.count; ++i)
    {
        points[i].position = position;
        points[i].velocity = zeroVector;
        points[i].angle = arg.angle;
        points[i].speed = arg.speed;
    }
    age = arg.time;
    if (arg.equation)
    {
        equation = *arg.equation;
        auto dst = &equation;
        auto src = arg.equation;
        while (src)
        {
            if (src->next)
            {
                dst->next = NEW_OBJECT(CurveEquationInf);
                if (!dst->next)
                {
                    return -1;
                }

                // Copy the record as a whole. The back link still refers to the source list.
                *dst->next = *src->next;
                dst = dst->next;
            }

            src = src->next;
        }

        arg.equation = nullptr;
        step = 99;
    }
    else
    {
        equation.next = nullptr;

        equation.speed = speed;
        equation.angle = angle;

        setSpeedXY(equation.direction, angle, 1);
        equation.direction.z = 0;

        equation.mode = CurveEquationInf::Linear;
        equation.begin = 0;
        equation.origin = position;
        equation.end = 999999.f;

        step = arg.firstStep;
    }

    points[0].velocity = velocity;
    int previous = 0;

    for (int i = 0; i < arg.count; ++i)
    {
        if (age.GetFloat() - i >= 0)
        {
            // The first call passes the preceding slot even with previous == 0.
            equation.getPoint(
                &points[i].position,
                &points[i].speed,
                &points[i].angle,

                points[i - 1].position,
                points[i - 1].speed,
                points[i - 1].angle,

                age.GetFloat() - i,
                previous);

            previous = 1;
        }
        else
        {
            points[i].position = arg.position;
            points[i].velocity = zeroVector;

            points[i].angle = arg.angle;
            points[i].speed = arg.speed;
        }
    }

    offscreenDelay = 30;

    if (arg.sound >= 0)
    {
        g_Sound.Play(arg.sound, 0.f);
    }

    grazeTimer = 0;

    value88 = 1;
    value84 = 1;

    hitCapacity = arg.count - 1;
    hit = ALLOCATE(LaserHitDataInf,
                   sizeof(LaserHitDataInf) * hitCapacity);
    if (!hit)
    {
        return -1;
    }
    return 0;
}

int LaserCurveInf::getHits(LaserHitDataInf *out)
{
    auto box = hit;
    int count = 0;
    flags.hitReady = 1;
    float total = 0;
    auto point = points;
    value84 = 1;
    for (int i = 0; i < arg.count - 1; ++i)
    {
        FVector pos;
        setSpeedXY(pos, point->angle, point->speed * .5f);
        pos += point->position;
        total += point->speed;
        if (total >= 16)
        {
            FVector delta;
            float w = width * .5f;
            float h = point->speed;
            setSpeedXY(delta, angle, h / 2);
            pos += delta;
            box->position = pos;
            box->size.x = h * 1.1f;
            box->size.y = w * hitWidthScale;
            box->angle = point->angle;
            box->direction = point->angle;
            box->flags.bit0 = 0;
            box->flags.bit1 = 0;
            box->flags.rect = 1;
            box->speed = point->speed;
            ++count;
            ++box;
        }
        ++point;
    }
    hitCount = count;
    if (count && out)
    {
        std::memcpy(out, hit, sizeof(LaserHitDataInf) * count);
    }
    return count;
}

int LaserCurveInf::BreakAll(int, int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    // Curve segments produce removal effects without contributing to the count.
    const int count = 0;
    FVector pos;
    auto point = points;
    for (int i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (!(i % 3))
        {
            slot->getBullet()
                ->getSprtGroup()
                ->sprtNew("bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
        }
        ++point;
    }
    state = Removed;
    return count;
}

int LaserCurveInf::BreakSplit(unsigned char *cut, int count)
{
    int i = 0;
    while (i < arg.count && cut[i])
    {
        ++i;
    }
    int n;
    if (i)
    {
        n = 0;
        for (int j = i; j < arg.count; ++j, ++n)
        {
            cut[n] = cut[j];
        }
        if (followHead)
        {
            n = 0;
            for (int j = i; j < arg.count; ++j, ++n)
            {
                points[n] = points[j];
            }
        }
        age -= i;
        arg.count -= i;
        if (arg.count < 4)
        {
            flags.cancelled = 1;
            return 1;
        }
        i = 0;
    }
    while (i < arg.count && !cut[i])
    {
        ++i;
    }
    int keep = i;
    while (i < arg.count)
    {
        while (i < arg.count && cut[i])
        {
            ++i;
        }
        if (i >= count)
        {
            break;
        }
        n = 0;
        int first = i;
        while (i < arg.count && !cut[i])
        {
            ++i;
            ++n;
        }
        if (!followHead && n >= 4)
        {
            LaserCurveParam next = arg;
            next.equation = &equation;
            next.count = n;
            next.time = age.GetFloat() - first;
            next.sound = -1;
            next.state50 = 999;
            slot->getLaser()->New(LASER_CURVE, &next);
        }
    }
    if (keep >= 4)
    {
        arg.count = keep;
        state1320 = 9999;
    }
    else
    {
        flags.cancelled = 1;
    }
    return 0;
}

int LaserCurveInf::Draw()
{
    auto v = vertices;
    auto point = points;
    float u = 0;
    Radian a, previous;
    for (int i = 0; i < arg.count; ++i)
    {
        v->rhw = 1;
        v->color = 0xffffffff;
        v->u = u;
        v->v = body.getV(0);
        if (i == 0)
        {
            a = point->angle + PI / 2;
        }
        else
        {
            a = point->angle + PI / 2;
            previous = point[-1].angle + PI / 2;
            a += (previous - a) / 2.f;
        }
        setSpeedXY(v->position, a, arg.width * 0.5f);
        v->position += point->position;
        v->position.x += g_Main.getPlayCenterX(player);
        v->position.y += g_Main.getPlayCenterY(player);
        v->position.z = 0;
        ++v;

        v->rhw = 1;
        v->color = 0xffffffff;
        v->u = u;
        v->v = body.getV(2);
        if (i == 0)
        {
            a = point->angle - PI / 2;
        }
        else
        {
            a = point->angle - PI / 2;
            previous = point[-1].angle - PI / 2;
            a += (previous - a) / 2.f;
        }
        setSpeedXY(v->position, a, arg.width * 0.5f);
        v->position += point->position;
        v->position.x += g_Main.getPlayCenterX(player);
        v->position.y += g_Main.getPlayCenterY(player);
        v->position.z = 0;
        ++v;
        ++point;
        u += 1.f / (arg.count - 1);
    }
    body.flags.verticesOffset = 1;
    g_Sprt->drawTriangleStrip(&body, vertices, arg.count * 2);
    if (arg.count >= age.Get())
    {
        glow.setPosition(points[arg.count - 1].position);
        glow.draw();
    }
    return 0;
}

int LaserCurveInf::Calc()
{
    if (move())
    {
        return -1;
    }
    HitCheck(0);
    body.anim();
    glow.anim();
    age += value84 * value88;
    flags.updated = 0;
    return 0;
}

int LaserCurveInf::move()
{
    if (flags.updated)
    {
        return 0;
    }
    flags.updated = 1;
    flags.hitReady = 0;
again:
    Exec();
    if (mask.value)
    {
        int finished = 0;
        if (mask.initialSpeed)
        {
            finished += RunInitialSpeed();
        }
        if (mask.accelerate)
        {
            finished += RunAccel();
        }
        if (mask.turn)
        {
            finished += ResetAngleStep();
        }
        if (mask.change)
        {
            switch (actions[ACT_CHANGE].change.mode)
            {
            case 0:
                finished += ResetAngle();
                break;
            case 4:
                finished += ResetAngle4();
                break;
            case 1:
                finished += ResetAngle1();
            }
        }
        if (mask.bounce)
        {
            finished += Rebound();
        }
        if (mask.wrap)
        {
            finished += Wrap();
        }
        if (mask.guide)
        {
            finished += Guide();
        }
        if (mask.delay)
        {
            finished += Keep();
        }
        if (mask.wait)
        {
            if (actions[ACT_WAIT].time <= 0)
            {
                mask.wait = 0;
                ++finished;
            }
            else
            {
                actions[ACT_WAIT].time--;
            }
        }
        if (protectedTime)
        {
            --protectedTime;
        }
        if (finished)
        {
            goto again;
        }
    }
    auto point = points;
    if (!followHead)
    {
        if (!flags.freezeCurve)
        {
            int previous = 0;
            for (int i = 0; i < arg.count; ++i)
            {
                if (age.GetFloat() - i >= 0)
                {
                    equation.getPoint(
                        &point[i].position,
                        &point[i].speed,
                        &point[i].angle,
                        point[i - 1].position,
                        point[i - 1].speed,
                        point[i - 1].angle,
                        age.GetFloat() - i,
                        previous);
                    previous = 1;
                }
                else
                {
                    point[i].position = arg.position;
                    point[i].velocity = zeroVector;
                    point[i].angle = arg.angle;
                    point[i].speed = arg.speed;
                }
            }
        }
    }
    else
    {
        for (int i = arg.count - 1; i > 0; --i)
        {
            points[i] = points[i - 1];
        }
        points[0].speed = speed;
        points[0].velocity = velocity;
        points[0].position += velocity;
        points[0].angle = angle;
    }
    point = points;
    if (offscreenDelay <= 0 && !mask.delay)
    {
        for (int i = 0; i < arg.count; ++i)
        {
            FVector end;
            setSpeedXY(end, angle, length);
            end += position;
            if (!frameOut(point->position, width, width))
            {
                goto visible;
            }
            ++point;
        }
        return 1;
    }
    else
    {
        offscreenDelay--;
    }
visible:
    return 0;
}

int LaserCurveInf::RunAccel()
{
    if (actions[ACT_ACCEL].time >= actions[ACT_ACCEL].motion.duration)
    {
        mask.accelerate = 0;
        return 1;
    }
    else
    {
        speed += actions[ACT_ACCEL].speed * g_GameSpeed.Get();
        velocity += actions[ACT_ACCEL].velocity * g_GameSpeed.Get();
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f)
        {
            angle = atan2f(velocity.y, velocity.x);
        }
    }
    actions[ACT_ACCEL].time++;
    return 0;
}

int LaserCurveInf::ResetAngle()
{
    float v;
    if (actions[ACT_CHANGE].time >= actions[ACT_CHANGE].change.interval)
    {
        if (arg.sound2 >= 0)
        {
            g_Sound.Play(arg.sound2, 0);
        }
        ++actions[ACT_CHANGE].change.count;
        angle += actions[ACT_CHANGE].angle;
        speed = actions[ACT_CHANGE].speed;
        v = speed;
        actions[ACT_CHANGE].time = 0;
        if (actions[ACT_CHANGE].change.count >= actions[ACT_CHANGE].change.limit)
        {
            setSpeedXY(velocity, angle, v);
            mask.change = 0;
            return 1;
        }
    }
    else
    {
        v = speed - speed * actions[ACT_CHANGE].time.GetFloat() / actions[ACT_CHANGE].change.interval;
    }
    setSpeedXY(velocity, angle, v);
    actions[ACT_CHANGE].time++;
    return 0;
}

int LaserCurveInf::ResetAngleStep()
{
    if (actions[ACT_TURN].time >= actions[ACT_TURN].motion.duration)
    {
        mask.turn = 0;
        return 1;
    }
    else
    {
        angle =
            normalizeAngleAdd(angle, actions[ACT_TURN].angle * g_GameSpeed.Get());
        speed += actions[ACT_TURN].speed * g_GameSpeed.Get();
        setSpeedXY(velocity, angle, speed);
    }
    actions[ACT_TURN].time++;
    return 0;
}

int LaserCurveInf::Keep()
{
    actions[ACT_KEEP].time--;
    if (actions[ACT_KEEP].time <= 0)
    {
        mask.delay = 0;
        return 1;
    }
    return 0;
}

int LaserCurveInf::Guide()
{
    if (actions[ACT_GUIDE].time >= actions[ACT_GUIDE].motion.duration)
    {
        mask.guide = 0;
        return 1;
    }
    else
    {
        position = points[0].position;
        float aim = normalizeAngleAdd(
            actions[ACT_GUIDE].angle,
            slot->getPlayer()->getAim(position));
        FVector target;
        setSpeedXY(target, aim, actions[ACT_GUIDE].speed);
        velocity += (target - velocity) * actions[ACT_GUIDE].velocity.x;
        velocity.z = 0;
        speed = getLengthXY(velocity);
        angle = getPolarAngle(velocity);
    }
    actions[ACT_GUIDE].time++;
    return 0;
}

void LaserCurveInf::Exec()
{
    for (;;)
    {
        if (unsigned(step) >= arg.steps.size())
        {
            return;
        }
        if (step >= 24)
        {
            return;
        }
        auto op = &arg.steps[step];
        auto kind = op->type;
        if (kind == ET_END)
        {
            return;
        }
        if ((!op->flags && mask.value) || (mask.value & (1ull << op->type)))
        {
            return;
        }
        switch (kind)
        {

        case ET_END:
            mask.initialSpeed = 1;
            actions[ACT_INITIAL_SPEED].time = 0;
            actions[ACT_INITIAL_SPEED].velocity.z = 0;
            break;

        case ET_ACCEL:
        {
            auto eq = addEquation(float(op->i1));
            eq->mode = CurveEquationInf::Accelerate;
            eq->prev->getPositionAt(
                &eq->origin,
                &eq->speed,
                eq->angle.Data(),
                eq->prev->end);
            eq->origin.z = 0;
            setSpeedXY(eq->direction, eq->angle, 1);
            eq->direction.z = 0;
            eq->acceleration = op->f0;
            eq->accelerationAngle = op->f1;
            if (op->i0 >= 0)
            {
                eq->end = float(op->i1) + float(op->i0);
                eq = addEquation(eq->end);
                eq->mode = CurveEquationInf::Linear;
                eq->prev->getPositionAt(
                    &eq->origin,
                    &eq->speed,
                    eq->angle.Data(),
                    eq->prev->end);
                eq->origin.z = 0;
                setSpeedXY(eq->direction, eq->angle, 1);
                eq->direction.z = 0;
                eq->end = 999999.f;
            }
            else
            {
                eq->end = 999999.f;
            }
            ++step;
            continue;
        }

        case ET_TURN:
        {
            auto eq = addEquation(float(op->i1));
            eq->mode = CurveEquationInf::Turn;
            eq->prev->getPositionAt(
                &eq->origin,
                &eq->speed,
                eq->angle.Data(),
                eq->prev->end);
            eq->origin.z = 0;
            setSpeedXY(eq->direction, eq->angle, 1);
            eq->direction.z = 0;
            eq->acceleration = op->f0;
            eq->turnRate = op->f1;
            if (op->i0 >= 0)
            {
                eq->end = float(op->i1) + float(op->i0);
                eq = addEquation(eq->end);
                eq->mode = CurveEquationInf::Linear;
                eq->prev->getPositionAt(
                    &eq->origin,
                    &eq->speed,
                    eq->angle.Data(),
                    eq->prev->end);
                eq->origin.z = 0;
                setSpeedXY(eq->direction, eq->angle, 1);
                eq->direction.z = 0;
                eq->end = 999999.f;
            }
            else
            {
                eq->end = 999999.f;
            }
            break;
        }

        case ET_CHANGE:
            mask.change = 1;
            actions[ACT_CHANGE].angle = op->f0;
            actions[ACT_CHANGE].speed = op->f1 > -999.f ? op->f1 : speed;
            actions[ACT_CHANGE].time = 0;
            actions[ACT_CHANGE].change.interval = op->i0;
            actions[ACT_CHANGE].change.limit = op->i1;
            actions[ACT_CHANGE].change.count = 0;
            actions[ACT_CHANGE].change.mode = op->i2;
            break;

        case ET_BOUNCE:
            if (op->i0 > 0)
            {
                mask.bounce = 1;
                if (op->f0 >= 0)
                {
                    actions[ACT_BOUNCE].speed = op->f0;
                }
                else
                {
                    actions[ACT_BOUNCE].speed = speed;
                }
                --op->i0;
                actions[ACT_BOUNCE].border.limit = op->i0;
                actions[ACT_BOUNCE].border.count = 0;
                actions[ACT_BOUNCE].border.sides = op->i1;
            }
            break;

        case ET_WRAP:
            mask.wrap = 1;
            actions[ACT_WRAP].time = op->i0;
            break;

        case ET_WAIT:
            if (op->i0 > 0)
            {
                mask.wait = 1;
                actions[ACT_WAIT].time = op->i0;
            }
            else
            {
                ++step;
                continue;
            }
            break;

        case ET_KEEP:
            mask.delay = 1;
            actions[ACT_KEEP].time = op->i0;
            actions[ACT_KEEP].checkReturn = op->i1;
            ++step;
            continue;

        case ET_SPRITE:
            slot->getBullet()->group->initSprite(
                &body,
                getEtamaAnim(op->i0) + op->i1);
            ++step;
            continue;

        case ET_BREAK:
            state = Standby;
            break;

        case ET_SOUND:
            g_Sound.Play(op->i0, position.x);
            ++step;
            continue;

        case ET_FIRE:
        {
            DebugAllocator<EtamaArgInf> allocator;
            auto next = std::allocate_shared<EtamaArgInf>(allocator);
            auto pattern = next.get();
            EtamaFireInf shot;
            setSpeedXY(shot.position, angle, length);
            shot.position += position;
            shot.position.z = 0;
            pattern->mode = EtamaFireMode(op->i0);
            pattern->firstStep = op->i1;
            shot.count = short(op->i2);
            shot.layers = short(op->i3);
            shot.angle = op->f0 <= -999990.f ? angle
                         : op->f0 >= 999990.f
                             ? slot->getPlayer()->getAim(position)
                             : op->f0;
            shot.step = op->f1;
            shot.speed = op->f2 <= -999990.f ? speed : op->f2;
            shot.speed2 = op->f3;
            ++op;
            ++step;
            shot.type = op->i0;
            shot.color = op->i1;
            int cancel = op->i2;
            // Fixed 24-step transfer in the curve path. The capacity assumption remains unresolved.
            std::memcpy(
                pattern->steps.data(),
                arg.steps.data(),
                sizeof(EtamaCmdInf) * 24);
            slot->getBullet()->Make(&shot, std::move(next));
            ++step;
            if (cancel)
            {
                BreakAll(0, 0);
                continue;
            }
        }
            continue;

        case ET_ID:
            id = op->i0;
            ++step;
            continue;

        case ET_JUMP:
            step = op->i0;
            continue;

        case ET_PROTECT:
            protectedTime = op->i0;
            break;

        case ET_GUIDE:
            followHead = 1;
            mask.guide = 1;
            actions[ACT_GUIDE].speed = op->f0;
            actions[ACT_GUIDE].angle = op->f1;
            actions[ACT_GUIDE].velocity.x = op->f2;
            actions[ACT_GUIDE].time = 0;
            actions[ACT_GUIDE].motion.duration = op->i0;
            break;

        case ET_BLEND:
            if (op->i0)
            {
                body.setBlendAdd();
            }
            else
            {
                body.setBlend();
            }
            ++step;
            continue;

        case ET_FREEZE_CURVE:
            flags.freezeCurve = op->i0;
            break;

        case ET_NO_GRAZE_EFFECT:
            mask.noGrazeEffect = op->i0;
        }
        ++step;
    }
}

int LaserCurveInf::HitCheck(int grazeOnly)
{
    struct Contact
    {
        PlayerHitResult result;
        LaserHitDataInf *box;
    } contact;
    contact.box = hit;
    auto selected = contact.box;
    if (!flags.hitReady)
    {
        getHits(nullptr);
    }
    if (!hitCount)
    {
        return 0;
    }
    FVector pos, playerPos, grazePos;
    int grazed = 0;
    for (int i = 0; i < hitCount; ++i)
    {
        pos = contact.box->position;
        contact.result = slot->getPlayer()->HitRect(
            pos,
            contact.box->angle,
            contact.box->size.y,
            contact.box->size.x,
            grazeOnly);
        if (contact.result == PLAYER_GRAZE)
        {
            playerPos = slot->getPlayer()->getPosition();
        }
        if (contact.result == PLAYER_HIT)
        {
            FVector extent(32, 32, 0);
            BreakBox(slot->getPlayer()->getPosition(), extent, 0, 0, 1);
        }
        else if (contact.result == PLAYER_GRAZE && !grazed)
        {
            grazed = 1;
            selected = contact.box;
            grazePos = playerPos;
        }
        else
        {
            grazeCount = 0;
        }
        ++contact.box;
    }
    if (grazed && !(grazeTimer % 8))
    {
        FVector nearest;
        findNearestPoint(
            selected->position,
            selected->size.x,
            selected->angle,
            grazePos,
            &nearest);
        slot->getPlayer()->Graze(nearest, color);
        ++grazeCount;
    }
    grazeTimer++;
    return 0;
}

int LaserCurveInf::BreakCount(
    const FVector &center,
    const FVector &extent,
    float rotation,
    int,
    int mode,
    int *boss)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector low, high, pos;
    FVector start = position;
    high = extent / 2;
    low = center - high;
    high = center + high;
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (!*boss && isHitRectCircle(
                          slot->getEnemy()->getBoss(0)->getPosition().x,
                          slot->getEnemy()->getBoss(0)->getPosition().y,
                          slot->getEnemy()
                                  ->getBoss(0)
                                  ->getSprite(0)
                                  ->getTileData()
                                  ->width *
                              .75f,
                          slot->getEnemy()
                                  ->getBoss(0)
                                  ->getSprite(0)
                                  ->getTileData()
                                  ->height *
                              .75f,
                          0,
                          pos.x,
                          pos.y,
                          16.f / 2))
        {
            *boss = 1;
        }
        if (!isInRotatedRect(
                center.x,
                center.y,
                extent.x,
                extent.y,
                rotation,
                pos.x,
                pos.y))
        {
            goto next;
        }
        ++count;
        {
            int value = 15;
            if (speed >= 12)
            {
                value *= 3;
            }
            else if (speed >= 4 && speed < 12)
            {
                value = int(value * ((speed - 4) / 8 * 2 + 1));
            }
            if (width >= 96)
            {
                value = int(value + (96.f - 16) / 80 * 3 + 1);
            }
            else if (width >= 16 && width < 96)
            {
                value = int(value + (width - 16) / 80 * 3 + 1);
            }
            slot->getLaser()->state4c += value;
        }
    next:
        ++point;
    }
    return count;
}

int LaserCurveInf::BreakBox(
    const FVector &center,
    const FVector &extent,
    float rotation,
    int,
    int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector low, high, pos;
    FVector start = position;
    auto cut = ALLOCATE(u_char, arg.count);
    if (!cut)
    {
        return 0;
    }
    std::memset(cut, 0, arg.count);
    high = extent / 2;
    low = center - high;
    high = center + high;
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (!isInRotatedRect(
                center.x,
                center.y,
                extent.x,
                extent.y,
                rotation,
                pos.x,
                pos.y))
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        ++slot->getBullet()->cancelled;
        if (!(i % 20))
        {
            slot->getBullet()
                ->getSprtGroup()
                ->sprtNew("bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
        }
    next:
        ++point;
    }
    if (count >= arg.count)
    {
        flags.cancelled = 1;
    }
    else if (count > 0)
    {
        BreakSplit(cut, i);
    }
    FREE_OBJECT(cut);
    return count;
}

int LaserCurveInf::BreakCircle(
    const FVector &center,
    float radius,
    int,
    int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos;
    FVector start = position;
    unsigned char cut[512] = {};
    radius *= radius;
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (getDistanceSqPos(center, pos) > radius)
        {
            goto next;
        }
        cut[i] = 1;
        ++count;
        ++slot->getBullet()->cancelled;
        if (!(i % 20))
        {
            slot->getBullet()
                ->getSprtGroup()
                ->sprtNew("bullet", arg.color * 2 + 212, pos, 0, -1, nullptr);
        }
    next:
        ++point;
    }
    if (count >= arg.count)
    {
        flags.cancelled = 1;
    }
    else if (count > 0)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserCurveInf::BreakPolygon(
    const FVector &center,
    float radius,
    float rotation,
    int sides,
    int,
    int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos;
    FVector start = position;
    unsigned char cut[512] = {};
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (isHitPointPolygon(
                pos.x,
                pos.y,
                center.x,
                center.y,
                radius,
                rotation,
                sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!(i % 20))
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet",
                    arg.color * 2 + 212,
                    pos,
                    0,
                    -1,
                    nullptr);
            }
        }
        ++point;
    }
    if (count >= arg.count)
    {
        flags.cancelled = 1;
    }
    else if (count > 0)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserCurveInf::BreakEllipse(
    const FVector &center,
    float rx,
    float ry,
    float rotation,
    int,
    int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos;
    FVector start = position;
    unsigned char cut[512] = {};
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (isHitPointEllipse(
                pos.x,
                pos.y,
                center.x,
                center.y,
                rx,
                ry,
                rotation))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!(i % 20))
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet",
                    arg.color * 2 + 212,
                    pos,
                    0,
                    -1,
                    nullptr);
            }
        }
        ++point;
    }
    if (count >= arg.count)
    {
        flags.cancelled = 1;
    }
    else if (count > 0)
    {
        BreakSplit(cut, i);
    }
    return count;
}

int LaserCurveInf::BreakStar(
    const FVector &center,
    float radius,
    float inner,
    float rotation,
    int sides,
    int,
    int mode)
{
    if (mode && protectedTime)
    {
        return 0;
    }
    int count = 0;
    int i = 0;
    FVector pos;
    FVector start = position;
    unsigned char cut[512] = {};
    auto point = points;
    for (i = 0; i < arg.count; ++i)
    {
        pos = point->position;
        if (isHitPointStar(
                pos.x,
                pos.y,
                center.x,
                center.y,
                radius,
                inner,
                rotation,
                sides))
        {
            cut[i] = 1;
            ++count;
            ++slot->getBullet()->cancelled;
            if (!(i % 20))
            {
                slot->getBullet()->getSprtGroup()->sprtNew(
                    "bullet",
                    arg.color * 2 + 212,
                    pos,
                    0,
                    -1,
                    nullptr);
            }
        }
        ++point;
    }
    if (count >= arg.count)
    {
        flags.cancelled = 1;
    }
    else if (count > 0)
    {
        BreakSplit(cut, i);
    }
    return count;
}
