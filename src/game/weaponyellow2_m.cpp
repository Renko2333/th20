#include "core/stdafx.h"
#include "weaponstone.h"
#include "bullet.h"
#include "laser.h"
#include "../core/random.h"

class StoneYellowMarisa2Inf : public StoneBaseInf
{
    inline static std::array<SprtID, 4> yellowM2Sprites;
    inline static SprtID yellowM2Aura;
    inline static std::array<HitID, 4> yellowM2Hits;

  public:
    CTimer timer3, timer4;
    int cooldown = 0;
    void OptionUpdate(int power);

    void Init() override
    {
        active = false;
        timer = 0;
        level = 1;
        timer2 = 0;
        yellowM2Sprites.fill(SprtID(0));
        yellowM2Hits.fill(HitID(0));
        yellowM2Aura = 0;
        timer3 = 0;
        timer4 = 0;
        cooldown = 0;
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
    void NarrowInit(PlayerOptionInf *option, int) override
    {
        option->calcFocused = &PlayerOptionInf::calcWaveM;
    }
    void OptionInit(PlayerOptionInf *option, int) override
    {
        option->calcNormal = &PlayerOptionInf::calcWaveM;
    }
    void OptionBonus() override
    {
        timer3 = 0;
    }
    void CalcMain() override;
    void CalcSub() override;
    int getOptionType() override
    {
        return index;
    }
    void Start() override;
    int OnStoneAttack() override;
    int End() override;
    STONE_OPTION_POINT(getNarrowPoint, 1)
    STONE_OPTION_POINT(getWidePoint, 0)
};

StoneBaseInf *startStoneYellowMarisa2()
{
    return NEW_OBJECT(StoneYellowMarisa2Inf);
}

void StoneYellowMarisa2Inf::InitMain()
{
    for (auto &id : yellowM2Sprites) {
        id.setErase();
        id = 0;
    }
    for (auto &hit : yellowM2Hits)
        hit.setFree();
}

void StoneYellowMarisa2Inf::InitNarrow()
{
    if (getCharaData(0)->GetMainStone() != STONE_YELLOW2 || !getWeaponStone(0)->isStoneActive()) {
        for (auto &id : yellowM2Sprites) {
            id.setErase();
            id = 0;
        }
    }
    for (auto &hit : yellowM2Hits)
        hit.setFree();
}

void StoneYellowMarisa2Inf::InitWide()
{
    if (getCharaData(0)->GetMainStone() != STONE_YELLOW2 || !getWeaponStone(0)->isStoneActive()) {
        for (auto &id : yellowM2Sprites) {
            id.setErase();
            id = 0;
        }
    }
    for (auto &hit : yellowM2Hits)
        hit.setFree();
}

void StoneYellowMarisa2Inf::Start()
{
    timer = getStoneTime();
    active = true;
}

int StoneYellowMarisa2Inf::OnStoneAttack()
{
    if (timer <= 0) {
        return 1;
    } else {
        getCharaData(0)->setStrikeGauge(getCharaData(0)->getStrikeGaugeLimit()*timer.Get()/getStoneTime());
        for (int i = 0; i < getCharaData(0)->getMainPower(); ++i) {
            FVector pos = getPlayer(0)->getPrimaryOption(i)->getPosition();
            if (yellowM2Sprites[i] == 0) {
                EffectParam param;
                param.position = getPlayer(0)->getPosition();
                yellowM2Sprites[i] = getEffect(0)->New(8,&param,nullptr);
                yellowM2Sprites[i].setScale(32,1);
            }
            yellowM2Sprites[i].setPosition(pos);
            auto fire = [this](FVector &point) {
                getPlayer(0)->getShots()->ShootPosition(index*20+15,0,0,point);
                return 1;
            };
            if (cooldown)
                --cooldown;
            if (!cooldown) {
                cooldown += getBullet(0)->BreakCircle(pos,8,fire);
                cooldown *= 2;
                getLaser(0)->BreakCircle(pos,8,0,1);
            }
        }
    }
    timer--;
    return 0;
}

int StoneYellowMarisa2Inf::End()
{
    timer4 = 60;
    yellowM2Aura = getPlayer(0)->getSprtGroup()->sprtNew("pl01",27,getPlayer(0)->getPosition(),0,-1,nullptr);
    return StoneBaseInf::End();
}

void StoneYellowMarisa2Inf::CalcMain()
{
    if (timer4 > 0) {
        auto fire = [this](FVector &point) {
            getPlayer(0)->getShots()->ShootPosition(index*20+15,0,0,point);
            return 1;
        };
        float radius = (60-timer4.GetFloat())*10;
        getBullet(0)->BreakCircle(getPlayer(0)->getPosition(),radius,fire);
        getLaser(0)->BreakCircle(getPlayer(0)->getPosition(),radius,0,1);
        timer4--;
    }
}

void StoneYellowMarisa2Inf::CalcSub()
{
    attacking = false;
    if (timer3.Passed()) {
        for (int i = 0; i < getCharaData(0)->getMainPower(); ++i) {
            int period = getCharaData(0)->isAttackEnabled() ? 22 : 16;
            if (timer3.Get()%period == i*4) {
                FVector pos = getPlayer(0)->getPrimaryOption(i)->getPosition();
                auto fire = [this](FVector &point) {
                    getPlayer(0)->getShots()->ShootPosition(index*20+15,0,0,point);
                    attacking = true;
                    return 1;
                };
                getBullet(0)->BreakCircle(pos,3,fire);
            }
        }
    }
    timer3++;
}

void StoneYellowMarisa2Inf::OptionUpdate(int power)
{
    for (int i = 0; i < power; ++i) {
        FVector pos = getPlayer(0)->getPrimaryOption(i)->getPosition();
        if (yellowM2Sprites[i] == 0) {
            EffectParam param;
            param.position = getPlayer(0)->getPosition();
            yellowM2Sprites[i] = getEffect(0)->New(8,&param,nullptr);
            yellowM2Sprites[i].setScale(32,1);
        }
        yellowM2Sprites[i].setPosition(pos);
        if (cooldown)
            --cooldown;
        if (!cooldown)
            cooldown += getBullet(0)->BreakArea(pos,2,0,99999,0);
    }
    for (int i = power; i < 4; ++i) {
        yellowM2Sprites[i].setErase();
        yellowM2Hits[i].setFree();
    }
}

void PlayerOptionInf::calcWaveM()
{
    if (timer == 0)
        angle = g_GameRandom.GetRandAngle();
    Radian axis;
    if (!getPlayer(0)->getFocus())
        axis = offsets[0].getVector();
    else
        axis = offsets[1].getVector();
    FVector v;
    v.y = std::sin(angle)*25;
    v.x = std::sin(angle*2.f)*8;
    v *= axis;
    targetPoint.x = slot->getPlayer()->getPoint().x + int(v.x * PlayerPoint::Scale);
    targetPoint.y = slot->getPlayer()->getPoint().y + int(v.y * PlayerPoint::Scale);
    if (!getPlayer(0)->getFocus())
        targetPoint += offsets[0];
    else
        targetPoint += offsets[1];
    angle += PI*2/1000 + g_GameRandom.GetRandFloat()*(PI*2)/1000;
    timer++;
}
