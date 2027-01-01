#include "core/stdafx.h"
#include "weaponstone.h"
#include "item.h"
#include "bullet.h"
#include "laser.h"
#include "front.h"
#include "game.h"
#include "scenes.h"
#include "replay.h"
#include "stone.h"
#include "../core/log.h"
#include "../core/sound.h"
#include "../core/geometry.h"

int getStoneTime()
{
    int duration = getCharaData(0)->getStrikeGaugeLevel() * 1200 / 100;
    return duration + duration * getCharaData(0)->getTimeBonus() / 100;
}

void endWeaponStone(int player)
{
    g_GameData.GetSlot(player)->deleteWeaponStone();
}

int StoneBaseInf::End()
{
    active = false;
    return 0;
}

int StoneBaseInf::getShotIndex()
{
    switch (slot)
    {
    case STONE_MAIN:
        return index * 20 + getCharaData(0)->getMainPower();
    case STONE_NORMAL:
        return index * 20 + getCharaData(0)->getMainPower() + 5;
    case STONE_FOCUSED:
        return index * 20 + getCharaData(0)->getMainPower() + 10;
    default:
        return 0;
    }
}

bool StoneBaseInf::hasFocusEffect()
{
    return !isAllDisabled() && getPlayer(0) &&
           getPlayer(0)->getShots()->getShotClock() >= 0 &&
           getPlayer(0)->getFocus();
}

bool StoneBaseInf::isNormalActive()
{
    return !isAllDisabled() && getPlayer(0) &&
           getPlayer(0)->getShots()->getShotClock() >= 0 &&
           !getPlayer(0)->getFocus();
}

int WeaponStoneInf::Init(int index)
{
    DebugPrint("initialize WeaponStoneInf\n");
    setSlot(index);
    slot->setWeaponStone(this);
    g_Sprt->setFieldIndex(index);
    if (!(group = g_Sprt->readAnim(SPRT_GROUP_AURA, "aura.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    calc = createCalcFunc(27, calcFunc, this);
    draw = createDrawFunc(55, drawFunc, this);
    createWeapons(MARISA);
    createWeapons(REIMU);
    timer = 0;
    cancelTime = 0;
    return 0;
}

WeaponStoneInf::~WeaponStoneInf()
{
    DELETE_OBJECT(main);
    DELETE_OBJECT(focused);
    DELETE_OBJECT(normal);
    DELETE_OBJECT(attack);
    DELETE_OBJECT(mesh);
    DebugPrint("shitdown WeaponStoneInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_AURA);
}

void WeaponStoneInf::InitAll(bool all)
{
    if (all)
    {
        main->InitMain();
        if (getPlayer(0)->getFocus())
        {
            focused->InitNarrow();
        }
        else
        {
            normal->InitWide();
        }
    }
    else if (
        getCharaData(0)->GetFocusedStone() !=
        getCharaData(0)->GetNormalStone())
    {
        if (!getPlayer(0)->getFocus())
        {
            focused->InitNarrow();
        }
        else
        {
            normal->InitWide();
        }
    }
}

void WeaponStoneInf::createWeapons(int character)
{
    setMain(character, getCharaData(0)->GetMainType());
    setWide(character, getCharaData(0)->GetNormalType());
    setNarrow(character, getCharaData(0)->GetFocusedType());
    setSpecial(character, getCharaData(0)->GetAttackType());
}

void WeaponStoneInf::setMain(int character, int type)
{
    DELETE_OBJECT(main);
    getCharaData(0)->SetMainStone(type);
    main = g_StoneTable[character][type]();
    main->SetSlot(STONE_MAIN);
    main->SetIndex(type);
}

void WeaponStoneInf::setNarrow(int character, int type)
{
    DELETE_OBJECT(focused);
    getCharaData(0)->setNarrowEnabled(false);
    if (type == STONE_COMMON)
    {
        type = getCharaData(0)->getWeapon(STONE_MAIN);
        getCharaData(0)->setNarrowEnabled(true);
    }
    getCharaData(0)->SetFocusedStone(type);
    focused = g_StoneTable[character][type]();
    focused->SetSlot(STONE_FOCUSED);
    focused->SetIndex(type);
}

void WeaponStoneInf::setSpecial(int character, int type)
{
    DELETE_OBJECT(attack);
    getCharaData(0)->setSpecialEnabled(false);
    if (type == STONE_COMMON)
    {
        type = getCharaData(0)->getWeapon(STONE_MAIN);
        getCharaData(0)->setSpecialEnabled(true);
    }
    getCharaData(0)->SetAttackStone(type);
    attack = g_StoneTable[character][type]();
    attack->SetSlot(STONE_ATTACK);
    attack->SetIndex(type);
}

void WeaponStoneInf::setWide(int character, int type)
{
    DELETE_OBJECT(normal);
    getCharaData(0)->setWideEnabled(false);
    if (type == STONE_COMMON)
    {
        type = getCharaData(0)->getWeapon(STONE_MAIN);
        getCharaData(0)->setWideEnabled(true);
    }
    getCharaData(0)->SetNormalStone(type);
    normal = g_StoneTable[character][type]();
    normal->SetSlot(STONE_NORMAL);
    normal->SetIndex(type);
}

int WeaponStoneInf::getShotIndex()
{
    if (getPlayer(0)->getFocus())
    {
        return focused->getShotIndex();
    }
    else
    {
        return normal->getShotIndex();
    }
}

int WeaponStoneInf::getOptionType()
{
    if (getPlayer(0)->getFocus())
    {
        return focused->getOptionType();
    }
    else
    {
        return normal->getOptionType();
    }
}

void WeaponStoneInf::InitOption(PlayerOptionInf *option, int index)
{
    focused->NarrowInit(option, index);
    normal->OptionInit(option, index);
}

void StoneGaugeInf::addGauge(const FVector &pos, int n, ItemType type)
{
    value += n;
    while (value > limit)
    {
        getItem(0)->NewWithSpread(pos, 1, type);
        value -= limit;
    }
}

void WeaponStoneInf::MainShot(int t, int t2, int level)
{
    main->MainShot(t, t2, level);
    if (getPlayer(0)->getFocus())
    {
        focused->NarrowShot(t, t2, level);
    }
    else
    {
        normal->OptionShot(t, t2, level);
    }
    getPlayer(0)->getShots()->setSpecialShot(0);
}

int WeaponStoneInf::calcFunc(void *p)
{
    return static_cast<WeaponStoneInf *>(p)->Calc();
}

int WeaponStoneInf::drawFunc(void *p)
{
    return static_cast<WeaponStoneInf *>(p)->Draw();
}

int WeaponStoneInf::Draw()
{
    return FUNC_NEXT;
}

WeaponStoneInf *startWeaponStone(int index)
{
    auto weapon = NEW_OBJECT(WeaponStoneInf);
    if (weapon->Init(index))
    {
        goto error;
    }
    return weapon;
error:
    if (weapon)
    {
        DELETE_OBJECT(weapon);
    }
    return nullptr;
}

void WeaponStoneInf::Play()
{
    TaskInf::Play();
    createWeapons(getCharaData(0)->getCharacter());
    if (g_Game->isReplay())
    {
        for (auto i : StoneSlot{})
        {
            getCharaData(0)->setStoneEnabled(
                i,
                g_Replay->GetHeader()->enabled[i]);
        }
    }
    getWeaponStone(0)->Reset();
}

int WeaponStoneInf::Reset()
{
    getCharaData(0)->setInputFocusBonus(0);
    getCharaData(0)->setWideShotBonus(0);
    getCharaData(0)->setStrikeGaugeBonus(0);
    getCharaData(0)->setPowerRepeat(0);
    getCharaData(0)->setTimeBonus(0);
    getCharaData(0)->setExtraGrazeAttack(0);
    main->Init();
    main->Finish();
    focused->Init();
    normal->Init();
    attack->Init();
    attack->OptionBonus();
    timer = 0;
    meshTime = 0;
    mesh = nullptr;
    cancelTime = 0;
    attackState = Idle;
    gauge.Reset();
    setActive();

    {
        int table[] = {30, 30, 40, 65, 100, 60, 70, 20};
        getCharaData(0)->setStrikeGaugeLevel(
            table[getCharaData(0)->GetMainStone()]);
    }
    {
        int table[] = {130, 130, 150, 150, 180, 130, 130, 150};
        getCharaData(0)->setStrikeGaugeLimit(
            table[getCharaData(0)->GetMainStone()]);
    }
    {
        int table[] = {0, 1100, 1200, 1300, 1400, 1400, 1400, 1400};
        getCharaData(0)->setStonePowerPool(table[g_Stage->stage]);
        getCharaData(0)->setStonePower(
            getCharaData(0)->getStonePower() / 2);
        if (getCharaData(0)->getStonePower() >=
            getCharaData(0)->getStonePowerPool() - 200)
        {
            getCharaData(0)->setStonePower(
                getCharaData(0)->getStonePowerPool() - 200);
        }
    }
    return 0;
}

void WeaponStoneInf::addPower(int n)
{
    if (g_Front->isMessage())
    {
        return;
    }
    if (attackState)
    {
        return;
    }
    int period = getCharaData(0)->isAttackEnabled() ? 15 : 10;
    if (getCharaData(0)->hasStrikeGaugeBonus() &&
        getCharaData(0)->getStrikeGauge() % period == period - 1)
    {
        ++n;
        attack->setStoneAttack(true);
    }
    if (getCharaData(0)->getStrikeGauge() >=
        getCharaData(0)->getStrikeGaugeLimit())
    {
        if (!attackState)
        {
            getCharaData(0)->setStrikeGauge(
                getCharaData(0)->getStrikeGaugeLimit());
            startStoneAttack();
        }
    }
    else
    {
        getCharaData(0)->addStrikeGauge(n);
        if (getCharaData(0)->getStrikeGauge() >=
            getCharaData(0)->getStrikeGaugeLimit())
        {
            getCharaData(0)->setStrikeGauge(
                getCharaData(0)->getStrikeGaugeLimit());
            startStoneAttack();
        }
    }
}

void WeaponStoneInf::startStoneAttack()
{
    g_Sound.Play(28, getPlayer(0)->getPosition().x);
    startEffect();
    if (sprite != 0)
    {
        sprite.sendInterrupt1();
    }
    sprite = group->sprtNew(
        "aura",
        29,
        getPlayer(0)->getPosition(),
        0,
        -1,
        nullptr);
    main->Start();
    attackState = Attacking;
}

int WeaponStoneInf::Calc()
{
    if (g_Game && g_Game->hasClearFlag() && attackState)
    {
        sprite.sendInterrupt(1);
        sprite = 0;
        attackState = Idle;
        main->End();
    }
    if (g_Game && g_Game->isActive() && g_Front && !g_Front->isMessage())
    {
        bool cancel = getCharaData(0)->GetMainStone() != STONE_YELLOW2 &&
                              getCharaData(0)->GetMainStone() != STONE_GREEN2
                          ? true
                          : false;
        if (attackState == Hit)
        {
            if (!main->End())
            {
                cancelRadius = 128;
                if (cancel)
                {
                    cancelTime = 60;
                }
                goto finish;
            }
            attackState = Attacking;
        }
        if (attackState == Attacking)
        {
            if (!sprite.hasSprt())
            {
                sprite = group->sprtNew(
                    "aura",
                    29,
                    getPlayer(0)->getPosition(),
                    0,
                    -1,
                    nullptr);
            }
            sprite.setPosition(getPlayer(0)->getPosition());
            if (main->OnStoneAttack())
            {
                main->End();
                if (getCharaData(0)->GetMainStone() == STONE_GREEN)
                {
                    cancel = false;
                }
                if (cancel)
                {
                    cancelTime = 4;
                }
                cancelRadius = 24;
            finish:
                sprite.sendInterrupt(1);
                sprite = 0;
                attackState = Idle;
                startEffectEnd();
                getCharaData(0)->setStrikeGauge(0);
            }
        }
        if (cancelTime > 0 && cancel)
        {
            getBullet(0)->BreakArea(
                getPlayer(0)->getPosition(),
                cancelRadius,
                0,
                99999,
                0);
            getLaser(0)
                ->BreakCircle(getPlayer(0)->getPosition(), cancelRadius, 0, 1);
            cancelTime--;
        }
        main->CalcMain();
        focused->UpdateFocused();
        normal->UpdateNormal();
        attack->CalcSub();
        timer++;
    }
    else if (g_Front && g_Front->isMessage())
    {
        sprite.setErase();
        main->Stop();
    }
    return FUNC_NEXT;
}

void WeaponStoneInf::startEffect()
{
    DELETE_OBJECT(mesh);
    mesh = NEW_OBJECT(RenderMeshInf, 12, 12, RenderMeshInf::Playfield, player);
    meshTime = 0;

    mesh->setCalcFunc([](SprtInf *) {
        getWeaponStone(0)->calcEffect();
        return 0;
    });

    {
        EffectParam param;
        Radian angle = 0;
        param.position = getPlayer(0)->getPosition();
        param.turn = PI / 20;
        param.color = 0xffffc080;

        for (int i = 0; i < 24; ++i)
        {
            param.angle = angle;
            getEffect(0)->New(5, &param, nullptr);
            angle += PI * 2 / 24;
        }

        param.turn = -PI / 20;

        for (int i = 0; i < 24; ++i)
        {
            param.angle = angle;
            getEffect(0)->New(5, &param, nullptr);
            angle -= PI * 2 / 24;
        }
    }
}

void WeaponStoneInf::calcEffect()
{
    if (mesh)
    {
        if (meshTime >= 80)
        {
            DELETE_OBJECT(mesh);
        }
        else
        {
            FVector pos = getCharaData(0)->GetMainStone() != STONE_GREEN2
                              ? getPlayer(0)->getPosition()
                              : *main->getPosition();
            const float radius = 120;
            mesh->InitRect(
                pos.x - radius,
                pos.y - radius,
                radius * 2,
                radius * 2);

            pos.x += g_Main.getPlayCenterX(player);
            pos.y += g_Main.getPlayCenterY(player);

            Radian phase, wave;
            phase = meshTime.Get() * PI / 10;

            auto point = mesh->sourcePoints;
            auto vertex = mesh->vertices;

            for (int i = 0; i < mesh->cols; ++i)
            {
                for (int j = 0; j < mesh->rows; ++j)
                {
                    FVector delta = *point - pos;
                    float distance = getLengthXY(delta);

                    if (point->x < -(FIELD_WIDTH + 32) / 2 +
                                       g_Main.getPlayCenterX(player) ||
                        point->x > (FIELD_WIDTH + 32) / 2 +
                                       g_Main.getPlayCenterX(player) ||
                        point->y < g_Main.getPlayCenterY(player) - 32 ||
                        point->y > FIELD_HEIGHT + 32 +
                                       g_Main.getPlayCenterY(player))
                    {
                        goto next;
                    }

                    if (distance <= radius)
                    {
                        distance /= radius;
                        vertex->color = 0xffffffff;
                        if (distance > .8f)
                        {
                            vertex->rgba.a =
                                BYTE(255 - (distance - .8f) * 255 / .2f);
                        }
                        if (meshTime > 60)
                        {
                            vertex->rgba.a = BYTE(
                                vertex->rgba.a * (80 - meshTime.Get()) / 20);
                        }

                        wave = PI * 2 * distance;
                        wave -= meshTime.Get() * PI / 2 / 60;
                        delta.x *= sinf(wave) * distance * .5f;
                        delta.y *= sinf(wave) * distance * .5f;
                        vertex->position += delta;

                        if (vertex->position.x <
                            -(FIELD_WIDTH + 32) / 2 +
                                g_Main.getPlayCenterX(player))
                        {
                            vertex->position.x =
                                -(FIELD_WIDTH + 32) / 2 +
                                g_Main.getPlayCenterX(player);
                        }
                        else if (
                            vertex->position.x >
                            (FIELD_WIDTH + 32) / 2 +
                                g_Main.getPlayCenterX(player))
                        {
                            vertex->position.x =
                                (FIELD_WIDTH + 32) / 2 +
                                g_Main.getPlayCenterX(player);
                        }
                        if (vertex->position.y <
                            g_Main.getPlayCenterY(player) - 32)
                        {
                            vertex->position.y =
                                -32.f + g_Main.getPlayCenterY(player);
                        }
                        else if (
                            vertex->position.y >
                            FIELD_HEIGHT + 32 +
                                g_Main.getPlayCenterY(player))
                        {
                            vertex->position.y =
                                FIELD_HEIGHT + 32 +
                                g_Main.getPlayCenterY(player);
                        }
                        vertex->position.z = 0;
                        point->z = 0;
                    }
                    else
                    {
                        vertex->rgba.a = 0;
                    }
                next:
                    ++point;
                    ++vertex;
                }
            }

            mesh->buildVertices();
            meshTime++;
        }
    }
}

int WeaponStoneInf::End()
{
    g_Sprt->setEraseGroup(SPRT_GROUP_AURA, false);
    attackState = Idle;
    sprite.setErase();
    sprite = 0;

    DELETE_OBJECT(mesh);
    Stop();
    return 0;
}

void WeaponStoneInf::startEffectEnd()
{
    FVector pos = getCharaData(0)->GetMainStone() != STONE_GREEN2
                      ? getPlayer(0)->getPosition()
                      : *main->getPosition();
    DELETE_OBJECT(mesh);
    mesh = NEW_OBJECT(RenderMeshInf, 12, 12, RenderMeshInf::Playfield, player);
    meshTime = 0;

    mesh->setCalcFunc([](SprtInf *) {
        getWeaponStone(0)->calcEffect();
        return 0;
    });

    {
        EffectParam param;
        Radian angle = 0;
        param.position = pos;
        param.follow = getCharaData(0)->GetMainStone() != STONE_GREEN2 ? true : false;
        param.turn = PI / 20;
        param.color = 0xffffc080;

        for (int i = 0; i < 24; ++i)
        {
            param.angle = angle;
            getEffect(0)->New(6, &param, nullptr);
            angle += PI * 2 / 24;
        }

        param.turn = -PI / 20;

        for (int i = 0; i < 24; ++i)
        {
            param.angle = angle;
            getEffect(0)->New(6, &param, nullptr);
            angle -= PI * 2 / 24;
        }
    }
}
