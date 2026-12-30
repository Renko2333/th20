#include "core/stdafx.h"
#include "weaponstone.h"

class StoneBlueMarisaInf : public StoneBaseInf {
public:
    void MainShot(int t, int t2, int power) override
    {
        if (!active) {
            getWeaponStone(0)->setActive();
            getPlayer(0)->getShots()->Make(t,t2,index*20+power);
        } else {
            getWeaponStone(0)->setDisabled();
            getPlayer(0)->getShots()->Make(t,t2,index*20+power+15);
        }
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
    void NarrowInit(PlayerOptionInf *option, int n) override;
    void OptionInit(PlayerOptionInf *option, int n) override;
    void OptionBonus() override;
    int getOptionType() override { return index; }
    void Start() override;
    int OnStoneAttack() override;
    bool isAttackActive() override { return isNormalActive(); }
    Vector2 *getNarrowPoint(int power, int n) override;
    Vector2 *getWidePoint(int power, int n) override;
};

StoneBaseInf *startStoneBlueMarisa()
{
    return NEW_OBJECT(StoneBlueMarisaInf);
}

void StoneBlueMarisaInf::NarrowInit(PlayerOptionInf *option, int n)
{
    option->calcFocused = &PlayerOptionInf::calcOrbitM;
    if (getCharaData(0)->getMainPower())
        option->setRotation(n*(PI*2/getCharaData(0)->getMainPower()));
}

void StoneBlueMarisaInf::OptionInit(PlayerOptionInf *option, int n)
{
    option->calcNormal = &PlayerOptionInf::calcOrbitM;
    if (getCharaData(0)->getMainPower())
        option->setRotation(n*(PI*2/getCharaData(0)->getMainPower()));
}

void StoneBlueMarisaInf::OptionBonus()
{
    if (getCharaData(0)->isAttackEnabled())
        getCharaData(0)->setWideShotBonus(7);
    else
        getCharaData(0)->setWideShotBonus(12);
}

void StoneBlueMarisaInf::Start()
{
    timer = getStoneTime();
    active = true;
    timer2 = 0;
}

int StoneBlueMarisaInf::OnStoneAttack()
{
    if (timer <= 0)
        return 1;
    else
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
    if (!getPlayer(0)->getShots()->getShotActive())
        timer2++;
    else
        timer2 = 0;
    if (timer2 < 30 || !(timer2%4))
        timer--;
    return 0;
}

Vector2 *StoneBlueMarisaInf::getNarrowPoint(int power, int n)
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

Vector2 *StoneBlueMarisaInf::getWidePoint(int power, int n)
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

void PlayerOptionInf::calcOrbitM()
{
    FVector v;
    setSpeedXY(v,angle,!slot->getPlayer()->getFocus() ? 40.f : 28.f);
    point.x = slot->getPlayer()->getPoint().x + int(v.x*128);
    point.y = slot->getPlayer()->getPoint().y + int(v.y*128);
    if (!slot->getPlayer()->getFocus())
        angle = normalizeAngle(angle - PI/120);
    else
        angle = normalizeAngle(angle - PI/40);
}
