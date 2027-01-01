#include "core/stdafx.h"
#include "bomb.h"
#include "card.h"
#include "enemy.h"
#include "hit.h"
#include "laser.h"
#include "player.h"
#include "../core/geometry.h"
#include "../core/screen.h"
#include "../core/sound.h"

struct BombOrb
{
    SprtID sprite;
    MoveInf move;
    InterpolateInf<FVector> motion;
    int state = 0;
    CTimer timer;
    FVector delta;
    EnemyID target;
    EnemyInf *enemy = nullptr;
    int index = 0;
    HitID hit;
    int stateD0 = 0;
    float rotationStep = 0;
    void Cancel();
    void Calc();
    void Launch(int n, const FVector &pos, int damage);
};

void BombOrb::Calc()
{
    FVector previous;
    if (timer.Passed())
    {
        if (timer < 90)
        {
            move.setVelocity(getPlayer(0)->getPosition());
            move.addRadius(1.5f);
            move.addRotation(rotationStep);
        }
        else if (timer < 90 + index * 10)
        {
            move.setVelocity(getPlayer(0)->getPosition());
            move.addRotation(rotationStep);
        }
        else if (timer == 90 + index * 10)
        {
            move.setLinear();
            move.setRotation(getPolarAngle(delta));
            move.setSpeed(getLengthXY(delta));
        }
        else
        {
            if (getEnemy(0))
            {
                target =
                    getEnemy(0)->getNearest(move.getPosition(), 512);
            }
            if (target.getID())
            {
                enemy = target.getEnemy();
                if (!enemy->isNotTarget())
                {
                    const float targetAngle = getRelativeAngle(
                        move.getPosition(), enemy->getPosition());
                    float diff = subAngle(targetAngle, move.GetAngle());
                    float speed = move.getSpeed();
                    if (fabsf(diff) >= PI * 1 / 4)
                    {
                        speed -= .7f;
                        if (speed < 1)
                        {
                            speed = 1;
                        }
                    }
                    else if (fabsf(diff) < PI / 12)
                    {
                        speed += .2f;
                        if (speed > 8)
                        {
                            speed = 8;
                        }
                    }
                    move.setRotation(move.GetAngle() + diff * .1f);
                    move.setSpeed(speed);
                }
            }
            else
            {
                if (move.isOutside(0, 224, 320, 384))
                {
                    move.setSpeed(move.getSpeed() * .9f);
                }
            }
        }
    }
    previous = move.getPosition();
    move.Update();
    sprite.setPosition(move.getPosition());
    delta = move.getPosition() - previous;
    timer++;
}

void BombOrb::Launch(int n, const FVector &pos, int damage)
{
    move.setVelocity(pos);
    sprite = getPlayer(0)->getSprtGroup()->sprtNew(
        "pl00", 46, move.getPosition(), 0, -1, nullptr);
    state = 1;
    timer = 0;
    index = n;
    hit = getHit(0)->newCircle(move.getPosition(), 56, 0, 9999, damage);
    auto area = hit.getHit();
    area->setInterval(3);
    area->setBomb();
}

void BombOrb::Cancel()
{
    if (!stateD0)
    {
        if (state)
        {
            g_Sound.Play(27, move.getPosition().x);
            getBullet(0)->BreakArea(move.getPosition(), 128, 0, 99999,
                                    0);
            getLaser(0)->BreakCircle(move.getPosition(), 128, 1, 1);
            getHit(0)
                ->newCircle(move.getPosition(), 64, 8, 11, 100)
                .setBomb();
        }
        sprite.sendInterrupt1();
        state = 0;
        if (hit.getID())
            hit.setFree();
        hit = 0;
    }
    else
    {
        sprite.setErase();
    }
}

class BombReimuAInf : public BombBaseInf
{
  public:
    BombReimuAInf()
    {
    }
    static constexpr int MaxOrbs = 24;
    static constexpr int OrbsPerWave = 8;
    struct OrbList
    {
        BombOrb orbs[MaxOrbs];
        OrbList() {}
        void Clear();
    } list;
    int Init(int index) override;
    int Calc() override;
    int Draw() override
    {
        return FUNC_NEXT;
    }
    int StopAttack() override;
};

void BombReimuAInf::OrbList::Clear()
{
    for (int i = 0; i < MaxOrbs; ++i)
        orbs[i].Cancel();
}

int BombReimuAInf::Calc()
{
    getPlayer(0)->setBarrierTime(40);
    auto group = &list;
    BombOrb *orb;
    effect.setPosition(getPlayer(0)->getPosition());
    if (time >= 120)
    {
        int count = 0;
        for (auto &item : group->orbs)
        {
            if (item.sprite.isAlive())
            {
                ++count;
                break;
            }
        }
        if (!count)
        {
            effect.sendInterrupt1();
            return -1;
        }
    }
    if (time == 240)
    {
        group->Clear();
        effect.sendInterrupt1();
    }
    else
    {
        if (time.Passed())
        {
            if (time == 0)
            {
                orb = group->orbs;
                Radian angle(0);
                for (int i = 0; i < OrbsPerWave; ++i, ++orb)
                {
                    orb->Launch(i, getPlayer(0)->getPosition(), 15);
                    orb->move.setCircle();
                    orb->move.setRadius(0);
                    orb->move.setRotation(angle);
                    orb->move.setRadialSpeed(PI / 64);
                    orb->rotationStep = PI / 30;
                    angle += PI * 2 / OrbsPerWave;
                }
            }
            else if (time == 40)
            {
                Radian angle(0);
                orb = &group->orbs[OrbsPerWave];
                g_Sound.Play(44, getPlayer(0)->getPosition().x);
                for (int i = 0; i < OrbsPerWave; ++i, ++orb)
                {
                    orb->Launch(i, getPlayer(0)->getPosition(), 7);
                    orb->move.setCircle();
                    orb->move.setRadius(0);
                    orb->move.setRotation(angle);
                    orb->move.setRadialSpeed(-PI / 64);
                    orb->rotationStep = -PI / 30;
                    angle += PI * 2 / OrbsPerWave;
                }
            }
        }
        orb = group->orbs;
        for (int i = 0; i < MaxOrbs; ++i, ++orb)
        {
            if (!orb->state)
                continue;
            orb->Calc();
            if (orb->hit.getHit())
            {
                if (orb->hit.getHit()->GetDamage() >= 300)
                {
                    orb->Cancel();
                    g_Sound.Play(27, orb->move.getPosition().x);
                    screenNew(SCREEN_SHAKE_LINEAR, 4, 6, 6, 0);
                    continue;
                }
                orb->hit.setPosition(orb->move.getPosition());
            }
        }
        group = &list;
        orb = group->orbs;
        for (int i = 0; i < MaxOrbs; ++i, ++orb)
        {
            if (!orb->state)
                continue;
            if (time % OrbsPerWave != i % OrbsPerWave)
                continue;
            getBullet(0)->BreakArea(orb->move.getPosition(), 64, 0,
                                    99999, 0);
            getLaser(0)->BreakCircle(orb->move.getPosition(), 64, 0, 1);
        }
    }
    time++;
    return 0;
}

int BombReimuAInf::Init(int)
{
    move = getPlayer(0)->getPosition();
    g_Sound.Play(49, 0);
    getCard(0)->ResetBonus();
    getEnemy(0)->addBomb(1);
    effect = getPlayer(0)->getSprtGroup()->sprtNew(
        "pl00", 61, move.getPosition(), 0, -1, nullptr);
    time = 0;
    return 0;
}

int BombReimuAInf::StopAttack()
{
    list.Clear();
    effect.sendInterrupt1();
    DELETE_OBJECT_NO_CLEAR(this);
    return 0;
}

BombBaseInf *startBombReimuA(int)
{
    return NEW_OBJECT(BombReimuAInf);
}
