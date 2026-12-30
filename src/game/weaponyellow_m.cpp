#include "core/stdafx.h"
#include "weaponstone.h"
#include "bullet.h"
#include "laser.h"

class StoneYellowMarisaInf : public StoneBaseInf
{
    inline static std::array<SprtID, 4> yellowMSprites;
    inline static SprtID yellowMAura;
    inline static std::array<HitID, 4> yellowMHits;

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
        yellowMSprites.fill(SprtID(0));
        yellowMHits.fill(HitID(0));
        yellowMAura = 0;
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

StoneBaseInf *startStoneYellowMarisa()
{
    return NEW_OBJECT(StoneYellowMarisaInf);
}

void StoneYellowMarisaInf::InitMain()
{
    for (auto &id : yellowMSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowMHits)
        hit.setFree();
}

void StoneYellowMarisaInf::InitNarrow()
{
    for (auto &id : yellowMSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowMHits)
        hit.setFree();
}

void StoneYellowMarisaInf::InitWide()
{
    for (auto &id : yellowMSprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowMHits)
        hit.setFree();
}

void StoneYellowMarisaInf::Start()
{
    timer = getStoneTime();
    active = true;
    EffectParam param;
    param.position = getPlayer(0)->getPosition();
    yellowMAura.setErase();
    yellowMAura = getEffect(0)->New(7,&param,nullptr);
    yellowMAura.setUserData(this);
    yellowMAura.setCalcFunc([](SprtInf *spr) {
        auto stone = (StoneYellowMarisaInf *)spr->userData;
        spr->setScale(stone->GetTimer().Get()*96.f/getStoneTime()+26,1);
        spr->setWorld(getPlayer(0)->getPosition());
        return 0;
    });
}

int StoneYellowMarisaInf::OnStoneAttack()
{
    if (timer <= 0)
        return 1;
    else {
        yellowMAura.setCalcOn();
        yellowMAura.setDraw();
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
    }
    timer--;
    return 0;
}

int StoneYellowMarisaInf::End()
{
    if (getWeaponStone(0)->getStoneState() == 2) {
        getBullet(0)->BreakArea(getPlayer(0)->getPosition(),32,0,99999,0);
        getLaser(0)->BreakCircle(getPlayer(0)->getPosition(),32,0,1);
        timer -= 200.f;
        return 1;
    }
    yellowMAura.setErase();
    return StoneBaseInf::End();
}

int StoneYellowMarisaInf::Stop()
{
    yellowMAura.setCalcStop();
    yellowMAura.setHidden();
    return 0;
}

Vector2 *StoneYellowMarisaInf::getNarrowPoint(int power, int n)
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

Vector2 *StoneYellowMarisaInf::getWidePoint(int power, int n)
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

void StoneYellowMarisaInf::OptionUpdate(int power)
{
    for (int i = 0; i < power; ++i) {
        FVector pos = getPlayer(0)->getPrimaryOption(i)->GetTarget();
        if (yellowMSprites[i] == 0) {
            EffectParam param;
            param.position = getPlayer(0)->getPosition();
            yellowMSprites[i] = getEffect(0)->New(7,&param,nullptr);
            yellowMSprites[i].setScale(32,1);
            yellowMHits[i].setFree();
            yellowMHits[i] = getHit(0)->newCircle(pos,32,0,9999999,2);
            yellowMHits[i].getHit()->setInterval(3);
            yellowMHits[i].getHit()->SetLimit(9999999);
            yellowMHits[i].getHit()->setShotFlag(1);
        }
        yellowMSprites[i].setPosition(pos);
        yellowMHits[i].setPosition(pos);
    }
    for (int i = power; i < 4; ++i) {
        yellowMSprites[i].setErase();
        yellowMHits[i].setFree();
    }
}
