#include "core/stdafx.h"
#include "weaponstone.h"
#include "bullet.h"
#include "laser.h"

class StoneBlueMarisa2Inf : public StoneBaseInf
{
public:
    SprtID sprite;
    float y = 0;

    void Init() override
    {
        active = false;
        timer = 0;
        level = 1;
        timer2 = 0;
        sprite = 0;
        y = 0;
    }

    void MainShot(int t, int t2, int power) override
    {
        if (!active)
            getPlayer(0)->getShots()->Make(t,t2,index*20+power);
        else
            getPlayer(0)->getShots()->Make(t,t2,index*20+power+15);
    }
    void NarrowShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
            getPlayer(0)->getShots()->Make(t,t2,index*20+power+10);
    }
    void OptionShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
            getPlayer(0)->getShots()->Make(t,t2,index*20+power+5);
    }
    void OptionBonus() override { getCharaData(0)->setPowerRepeat(1); }
    int getOptionType() override { return index; }

    void Start() override;
    int OnStoneAttack() override;
    int End() override;
    int Stop() override;
    Vector2 *getNarrowPoint(int power, int n) override;
    Vector2 *getWidePoint(int power, int n) override;
};

StoneBaseInf *startStoneBlueMarisa2()
{
    return NEW_OBJECT(StoneBlueMarisa2Inf);
}

void StoneBlueMarisa2Inf::Start()
{
    timer = getStoneTime();
    active = true;
    sprite.setErase();
    y = 448;
    FVector pos(0,y,0);
    sprite = getPlayer(0)->getSprtGroup()->sprtNew("pl01",24,&pos,0,-1,nullptr);
}

int StoneBlueMarisa2Inf::OnStoneAttack()
{
    if (timer <= 0)
        return 1;
    else {
        sprite.setDraw();
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
        float target = getPlayer(0)->getPosition().y+8;
        if (target < 224)
            target = 224;
        y -= (y-target)*.04f;
        FVector pos(0,y,0);
        sprite.setPosition(pos);
        FVector size(384,224,0);
        pos.y += 112;
        getBullet(0)->BreakArea(pos,size,0,0,0);
        getLaser(0)->BreakBox(pos,size,0,0,0);
    }
    timer--;
    return 0;
}

int StoneBlueMarisa2Inf::End()
{
    sprite.sendInterrupt1();
    StoneBaseInf::End();
    return 0;
}

int StoneBlueMarisa2Inf::Stop()
{
    sprite.setHidden();
    return 0;
}

Vector2 *StoneBlueMarisa2Inf::getNarrowPoint(int power, int n)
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

Vector2 *StoneBlueMarisa2Inf::getWidePoint(int power, int n)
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
