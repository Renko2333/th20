#include "core/stdafx.h"
#include "weaponstone.h"
#include "bullet.h"
#include "laser.h"

class StoneGreenMarisa2Inf : public StoneBaseInf
{
  public:
    SprtID sprite;
    CTimer timer3, timer4;
    float radius = 0;
    InterpolateInf<float> scale;
    FVector position;

    void Init() override
    {
        active = false;
        timer = 0;
        level = 1;
        timer2 = 0;
        position = FVector();
        radius = 0;
        scale.Init();
        sprite = 0;
        timer3 = 0;
        timer4 = 0;
    }
    void MainShot(int t, int t2, int power) override
    {
        if (!active)
            getPlayer(0)->getShots()->Make(t, t2, index * 20 + power);
    }
    void NarrowShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
            getPlayer(0)->getShots()->Make(t, t2, index * 20 + power + 10);
    }
    void OptionShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
            getPlayer(0)->getShots()->Make(t, t2, index * 20 + power + 5);
    }
    void OptionBonus() override
    {
        if (getCharaData(0)->isAttackEnabled())
            getCharaData(0)->setTimeBonus(10);
        else
            getCharaData(0)->setTimeBonus(15);
    }
    int getOptionType() override
    {
        return index;
    }
    void Start() override;
    int OnStoneAttack() override;
    int End() override;
    int Stop() override;
    FVector *getPosition() override
    {
        return &position;
    }
    bool isAttackActive() override
    {
        return getWeaponStone(0)->isStoneActive();
    }
    Vector2 *getNarrowPoint(int power, int n) override;
    Vector2 *getWidePoint(int power, int n) override;
};

StoneBaseInf *startStoneGreenMarisa2()
{
    return NEW_OBJECT(StoneGreenMarisa2Inf);
}

void StoneGreenMarisa2Inf::Start()
{
    timer = getStoneTime();
    active = true;
    sprite.setErase();
    EffectParam param;
    param.position = getPlayer(0)->getPosition();
    sprite = getEffect(0)->New(9,&param,nullptr);
    radius = 16;
    sprite.setScale(radius,1);
    position = getPlayer(0)->getPosition();
    scale.start(20,4,16.f,96.f);
    sprite.setUserData(this);
    sprite.setCalcFunc([](SprtInf *spr) {
        auto stone = (StoneGreenMarisa2Inf *)spr->userData;
        stone->radius = stone->scale.Update();
        stone->position.y -= 280.f/getStoneTime();
        spr->setWorld(stone->position);
        spr->setScale(stone->radius,1);
        return 0;
    });
}

int StoneGreenMarisa2Inf::OnStoneAttack()
{
    if (timer <= 0) {
        sprite.setErase();
        return 1;
    } else {
        sprite.setCalcOn();
        sprite.setDraw();
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
        getBullet(0)->BreakArea(position,radius,0,99999,0);
        getLaser(0)->BreakCircle(position,radius,0,1);
        auto hit = getHit(0)->newCircle(position,radius,0,2,20);
        hit.getHit()->setShotFlag(1);
    }
    timer--;
    return 0;
}

int StoneGreenMarisa2Inf::End()
{
    sprite.setErase();
    return StoneBaseInf::End();
}

int StoneGreenMarisa2Inf::Stop()
{
    sprite.setCalcStop();
    sprite.setHidden();
    return 0;
}

Vector2 *StoneGreenMarisa2Inf::getNarrowPoint(int power, int n)
{
    switch (power) {
    default:
        return &getPlayer(0)->getPlayerShotData()->points[index][1][0];
        break;
    case 1:
        return &getPlayer(0)->getPlayerShotData()->points[index][1][n];
        break;
    case 2:
        return &getPlayer(0)->getPlayerShotData()->points[index][1][n+1];
        break;
    case 3:
        return &getPlayer(0)->getPlayerShotData()->points[index][1][n+3];
        break;
    case 4:
        return &getPlayer(0)->getPlayerShotData()->points[index][1][n+6];
    }
}

Vector2 *StoneGreenMarisa2Inf::getWidePoint(int power, int n)
{
    switch (power) {
    default:
        return &getPlayer(0)->getPlayerShotData()->points[index][0][0];
        break;
    case 1:
        return &getPlayer(0)->getPlayerShotData()->points[index][0][n];
        break;
    case 2:
        return &getPlayer(0)->getPlayerShotData()->points[index][0][n+1];
        break;
    case 3:
        return &getPlayer(0)->getPlayerShotData()->points[index][0][n+3];
        break;
    case 4:
        return &getPlayer(0)->getPlayerShotData()->points[index][0][n+6];
    }
}
