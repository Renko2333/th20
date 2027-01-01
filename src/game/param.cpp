#include "core/stdafx.h"
#include "playdata.h"
#include "front.h"
#include "../core/sound.h"

unsigned getLifeRequirement()
{
    return g_LifeRequirements[getCharaData(0)->getExtendCount()];
}

void PlayerDataInf::addScore(std::uint64_t n)
{
    score += n / 10;
    if (score >= 1000000000)
        score = 999999999;
}

int PlayerDataInf::addLife(int n)
{
    if (lives >= getLifeLimit())
        lifePieces = 0;
    lives += n;
    if (lives > getLifeLimit()) {
        lives = getLifeLimit();
        lifePieces = 0;
    }
    if (g_Front)
        g_Front->setLives(getLife(),getLifePieces(),getLifeLimit());
    return 1;
}

void PlayerDataInf::addLifePieces(int n)
{
    if (lives >= getLifeLimit()) {
        lifePieces = 0;
        return;
    }
    lifePieces += n;
    int required = g_GameData.getDifficulty() == 4 ? g_ExtraLifeRequirements[extendCount] : g_LifeRequirements[extendCount];
    while (lifePieces >= required) {
        lifePieces -= required;
        extend();
    }
    if (g_Front)
        g_Front->setLives(getLife(),getLifePieces(),getLifeLimit());
}

void PlayerDataInf::extend()
{
    if (addLife(1)) {
        g_Sound.Play(17,0);
        if (g_Front)
            g_Front->startBonus(FrontInf::Extend,0);
    }
    ++extendCount;
}

void PlayerDataInf::setBombCount(int n)
{
    bombs = n;
    if (bombs < 0)
        bombs = 0;
    if (bombs > getBombLimit())
        bombs = getBombLimit();
    if (g_Front)
        g_Front->setBombs(getBombCount(), getBombPieces(), getBombLimit());
}

void PlayerDataInf::addBomb(int n)
{
    bombs += n;
    if (bombs >= getBombLimit())
        bombPieces = 0;
    if (bombs > getBombLimit())
        bombs = getBombLimit();
    else
        g_Sound.Play(46,0);
    if (g_Front)
        g_Front->setBombs(getBombCount(),getBombPieces(),getBombLimit());
}

void PlayerDataInf::addBombPieces(int n)
{
    if (bombs >= getBombLimit()) {
        bombPieces = 0;
        return;
    }
    bombPieces += n;
    if (bombPieces >= 3) {
        bombPieces = 0;
        addBomb(1);
    }
    if (g_Front)
        g_Front->setBombs(getBombCount(),getBombPieces(),getBombLimit());
}

void PlayerDataInf::useBomb()
{
    --bombs;
    if (bombs < 0)
        bombs = 0;
    if (bombs > getBombLimit())
        bombs = getBombLimit();
    if (g_Front)
        g_Front->setBombs(getBombCount(), getBombPieces(), getBombLimit());
}

int PlayerDataInf::addPower(int n)
{
    if (power >= maxPower)
        return 0;
    power += n;
    if (power > maxPower) {
        power = maxPower;
        g_Front->startBonus(FrontInf::FullPower,0);
    }
    return (power-n)/minPower != power/minPower ? 1 : 0;
}

int PlayerDataInf::subPower(int n)
{
    if (power <= minPower)
        return 0;
    power -= n;
    if (power < minPower)
        power = minPower;
    return (power+n)/minPower != power/minPower ? 1 : 0;
}
