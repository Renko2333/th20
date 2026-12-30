#include "core/stdafx.h"
#include "weaponstone.h"
#include "item.h"

class StoneGreenMarisaInf : public StoneBaseInf
{
  public:
    SprtID sprite;
    CTimer timer3, timer4;

    void Init() override
    {
        active = false;
        timer = 0;
        level = 1;
        timer2 = 0;
        sprite = 0;
        timer3 = 0;
        timer4 = 0;
    }

    void MainShot(int t, int t2, int power) override
    {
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

    void NarrowInit(PlayerOptionInf *option, int) override;
    void OptionBonus() override
    {
        if (getCharaData(0)->isAttackEnabled())
            getCharaData(0)->setStoneBonus(20);
        else
            getCharaData(0)->setStoneBonus(30);
    }
    int getOptionType() override
    {
        return index;
    }
    void Start() override;
    int OnStoneAttack() override;
    int End() override;
    int Stop() override;
    Vector2 *getNarrowPoint(int power, int n) override;
    Vector2 *getWidePoint(int power, int n) override;
};

StoneBaseInf *startStoneGreenMarisa()
{
    return NEW_OBJECT(StoneGreenMarisaInf);
}

void StoneGreenMarisaInf::NarrowInit(PlayerOptionInf *option, int)
{
    option->calcFocused = &PlayerOptionInf::calcFollowDelta;
}

void StoneGreenMarisaInf::Start()
{
    timer = getStoneTime();
    active = true;
    sprite.setErase();
    EffectParam param;
    param.position = getPlayer(0)->getPosition();
    sprite = getEffect(0)->New(8,&param,nullptr);
    sprite.setScale(160,1);
    auto spr = sprite.getSprt();
    spr->userData = this;
    spr->setCalcFunc([](SprtInf *spr) {
        auto stone = (StoneGreenMarisaInf *)spr->userData;
        spr->setWorld(getPlayer(0)->getPosition());
        spr->setScale(stone->GetTimer().GetFloat()*160/getStoneTime(),1);
        return 0;
    });
}

int StoneGreenMarisaInf::OnStoneAttack()
{
    if (timer <= 0) {
        getItem(0)->New(6,FVector(0,64,0),-1,-PI/2,2.2f,0,0,-1);
        sprite.setErase();
        return 1;
    } else {
        sprite.setCalcOn();
        sprite.setDraw();
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
    }
    timer--;
    return 0;
}

int StoneGreenMarisaInf::End()
{
    sprite.setErase();
    return StoneBaseInf::End();
}

int StoneGreenMarisaInf::Stop()
{
    sprite.setCalcStop();
    sprite.setHidden();
    return 0;
}

Vector2 *StoneGreenMarisaInf::getNarrowPoint(int power, int n)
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

Vector2 *StoneGreenMarisaInf::getWidePoint(int power, int n)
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

void PlayerOptionInf::calcFollowDelta()
{
    point = slot->getPlayer()->delta + trail[1];
}
