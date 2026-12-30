#include "core/stdafx.h"
#include "weaponstone.h"
#include "bullet.h"
#include "laser.h"

class StoneYellowReimuInf : public StoneBaseInf
{
    inline static std::array<SprtID, 4> yellowRSprites;
    inline static SprtID yellowRAura;
    inline static std::array<HitID, 4> yellowRHits;

  public:
    CTimer timer3;
    void OptionUpdate(int power);

    void Init() override
    {
        active = false;
        timer = 0;
        level = 1;
        timer2 = 0;
        timer3 = 0;
        yellowRSprites.fill(SprtID(0));
        yellowRHits.fill(HitID(0));
        yellowRAura = 0;
    }
    void MainShot(int t, int t2, int power) override
    {
        getPlayer(0)->getShots()->Make(t, t2, index * 20 + power);
    }
    void NarrowShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
        {
            getPlayer(0)->getShots()->Make(t, t2, index * 20 + power + 10);
        }
        OptionUpdate(power);
    }
    void OptionShot(int t, int t2, int power) override
    {
        if (!isAllDisabled())
        {
            getPlayer(0)->getShots()->Make(t, t2, index * 20 + power + 5);
        }
        OptionUpdate(power);
    }
    void InitMain() override;
    void InitNarrow() override;
    void InitWide() override;
    void NarrowInit(PlayerOptionInf *option, int) override;
    void OptionInit(PlayerOptionInf *option, int) override;
    void OptionBonus() override
    {
        getCharaData(0)->setExtraGrazeAttack(1);
        getCharaData(0)->setGrazeCounter(0);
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

StoneBaseInf *startStoneYellowReimu()
{
    return NEW_OBJECT(StoneYellowReimuInf);
}

void StoneYellowReimuInf::InitMain()
{
    for (auto &id : yellowRSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowRHits)
        hit.setFree();
}

void StoneYellowReimuInf::InitNarrow()
{
    for (auto &id : yellowRSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowRHits)
        hit.setFree();
}

void StoneYellowReimuInf::InitWide()
{
    for (auto &id : yellowRSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowRHits)
        hit.setFree();
}

void StoneYellowReimuInf::NarrowInit(PlayerOptionInf *option, int)
{
    option->calcFocused = &PlayerOptionInf::Stay;
}

void StoneYellowReimuInf::OptionInit(PlayerOptionInf *option, int)
{
    option->calcNormal = &PlayerOptionInf::Stay;
}

void StoneYellowReimuInf::Start()
{
    timer = getStoneTime();
    active = true;
    EffectParam param;
    param.position = getPlayer(0)->getPosition();
    yellowRAura.setErase();
    yellowRAura = getEffect(0)->New(7,&param,nullptr);
    yellowRAura.setUserData(this);
    yellowRAura.setCalcFunc([](SprtInf *spr) {
        auto stone = (StoneYellowReimuInf *)spr->userData;
        spr->setScale(stone->GetTimer().Get()*96.f/getStoneTime()+26,1);
        spr->setWorld(getPlayer(0)->getPosition());
        return 0;
    });
}

int StoneYellowReimuInf::OnStoneAttack()
{
    if (timer <= 0)
        return 1;
    else {
        yellowRAura.setCalcOn();
        yellowRAura.setDraw();
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
    }
    timer--;
    return 0;
}

int StoneYellowReimuInf::End()
{
    if (getWeaponStone(0)->getStoneState() == 2) {
        getBullet(0)->BreakArea(getPlayer(0)->getPosition(),32,0,99999,0);
        getLaser(0)->BreakCircle(getPlayer(0)->getPosition(),32,0,1);
        timer -= 200.f;
        return 1;
    }
    yellowRAura.setErase();
    return StoneBaseInf::End();
}

int StoneYellowReimuInf::Stop()
{
    yellowRAura.setCalcStop();
    yellowRAura.setHidden();
    return 0;
}

Vector2 *StoneYellowReimuInf::getNarrowPoint(int power, int n)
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

Vector2 *StoneYellowReimuInf::getWidePoint(int power, int n)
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

void StoneYellowReimuInf::OptionUpdate(int power)
{
    for (int i = 0; i < power; ++i) {
        FVector pos = getPlayer(0)->getPrimaryOption(i)->GetTarget();
        if (yellowRSprites[i] == 0) {
            EffectParam param;
            param.position = getPlayer(0)->getPosition();
            yellowRSprites[i] = getEffect(0)->New(7,&param,nullptr);
            yellowRSprites[i].setScale(32,1);
            yellowRHits[i].setFree();
            yellowRHits[i] = getHit(0)->newCircle(pos,32,0,9999999,2);
            yellowRHits[i].getHit()->setInterval(3);
            yellowRHits[i].getHit()->SetLimit(9999999);
            yellowRHits[i].getHit()->setShotFlag(1);
        }
        yellowRSprites[i].setPosition(pos);
        yellowRHits[i].setPosition(pos);
    }
    for (int i = power; i < 4; ++i) {
        yellowRSprites[i].setErase();
        yellowRHits[i].setFree();
    }
}
