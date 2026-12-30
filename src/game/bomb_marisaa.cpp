#include "core/stdafx.h"
#include "bomb.h"
#include "card.h"
#include "enemy.h"
#include "player.h"
#include "bullet.h"
#include "laser.h"
#include "../core/geometry.h"
#include "../core/screen.h"
#include "../core/sound.h"

class BombMarisaAInf : public BombBaseInf
{
  public:
    BombMarisaAInf()
    {
    }
    FVector position;
    Radian angle;
    SprtID beam;
    int Init(int index) override;
    int Calc() override;
    int Draw() override
    {
        return FUNC_NEXT;
    }
    int StopAttack() override;
};

int BombMarisaAInf::Calc()
{
    auto master = beam.getSprt();
    getPlayer(0)->setBarrierTime(40);
    int duration = 300;
    if (!master)
    {
        effect.sendInterrupt1();
        return -1;
    }
    else if (time <= duration)
    {
        if (time == duration)
        {
            beam.sendInterrupt1();
            effect.sendInterrupt1();
            getPlayer(0)->setBombSpeed(1);
            getPlayer(0)->setBombStop();
        }
        master->setRotateZ(angle);
        if (getPlayer(0)->getPositionInput().x < 0)
        {
            angle -= PI / 1200;
        }
        else if (getPlayer(0)->getPositionInput().x > 0)
        {
            angle += PI / 1200;
        }
        getPlayer(0)->setBombSpeed(.5f);
        position = getPlayer(0)->getPosition();
        if (time.IsMultiple(3))
        {
            FVector pos;
            pos.z = 0;
            setSpeedXY(pos, angle, 208);
            pos += position;
            HitID id;
            id = getHit(0)->newBox(
                pos,
                512,
                32,
                angle,
                0,
                50);
            id.setBomb();

            setSpeedXY(pos, angle, 240);
            pos += position;
            id = getHit(0)->newBox(
                pos,
                512,
                128,
                angle,
                0,
                15);
            id.setBomb();

            setSpeedXY(pos, angle, 304);
            pos += position;
            id = getHit(0)->newBox(
                pos,
                512,
                256,
                angle,
                0,
                15);
            id.setBomb();
        }
    }
    FVector pos, size;
    int i = 0;
    int script = 57;
    while (auto part = beam.getChild(script, i))
    {
        size.x = master->getSprtScaleW() * 48;
        size.y = master->getSprtScaleH() * 160;
        part->getOriginField(pos);
        getBullet(0)->BreakArea(
            pos,
            size,
            angle,
            0,
            0);
        getLaser(0)->BreakBox(
            pos,
            size,
            angle,
            0,
            1);
        ++i;
    }
    time++;
    return 0;
}

int BombMarisaAInf::Init(int)
{
    FVector pos;
    position = getPlayer(0)->getPosition();
    angle = -PI / 2;
    g_Sound.Play(49, 0);
    auto follow = [](SprtInf *s) {
        s->setOriginDirect(((BombMarisaAInf *)s->userData)->position);
        return 0;
    };

    beam = getPlayer(0)->getSprtGroup()->sprtNew("pl01",
                                                 51,
                                                 &position,
                                                 0,
                                                 -1,
                                                 nullptr);
    beam.setUserData(this);
    beam.setCalcFunc(follow);

    effect = getPlayer(0)->getSprtGroup()->sprtNew("pl01",
                                                   65,
                                                   &position,
                                                   0,
                                                   -1,
                                                   nullptr);
    effect.setUserData(this);
    effect.setCalcFunc(follow);
    pos = position;
    getCard(0)->ResetBonus();
    getPlayer(0)->setBarrierTime(120);
    getEnemy(0)->addBomb(1);
    screenNew(8, 3, 60, 240, 30);
    getPlayer(0)->setBombStart();
    return 0;
}

int BombMarisaAInf::StopAttack()
{
    effect.sendInterrupt1();
    beam.sendInterrupt1();
    g_Memory->debug_delete_object(this);
    return 0;
}

BombBaseInf *startBombMarisaA(int)
{
    return NEW_OBJECT(BombMarisaAInf);
}
