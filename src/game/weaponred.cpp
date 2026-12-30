#include "core/stdafx.h"
#include "weaponstone.h"

class StoneRedReimuInf : public StoneBaseInf {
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
    void OptionBonus() override
    {
        if (getCharaData(0)->isAttackEnabled())
            getCharaData(0)->setInputFocusBonus(7);
        else
            getCharaData(0)->setInputFocusBonus(12);
    }
    void Start() override;
    int OnStoneAttack() override;
    bool isAttackActive() override { return hasFocusEffect(); }
    STONE_OPTION_POINT(getNarrowPoint, 1)
    STONE_OPTION_POINT(getWidePoint, 0)
};

StoneBaseInf *startStoneRedReimu()
{
    return NEW_OBJECT(StoneRedReimuInf);
}

void StoneRedReimuInf::Start()
{
    timer = getStoneTime();
    active = true;
    timer2 = 0;
}

int StoneRedReimuInf::OnStoneAttack()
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
