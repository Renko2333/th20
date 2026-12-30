#pragma once
#include <random>
#include "thread.h"

class RandomInf {
    unsigned count = 0;
    std::minstd_rand engine;
    unsigned minValue = 0;
    unsigned maxValue = 0xffff00;
    unsigned range = 0;
    unsigned last = 0;
    int id;
public:
    RandomInf(int index);
    void Init(unsigned seed);
    unsigned GetSeed() { return last; }
    void ResetCount() { count = 0; }
    unsigned Rand();
    unsigned Rand(unsigned limit) { return limit ? Rand() % limit : 0; }
    unsigned char Char();
    unsigned short RandWord();
    float GetRandFloat() { return float(Rand()) / (float(range) - 1.0f); }
    float GetRandSigned() { return float(Rand()) / (float(range) / 2.0f - 1.0f) - 1.0f; }
    float GetRandFloat(float scale) { return GetRandFloat() * scale; }
    float GetRandSigned(float scale) { return GetRandSigned() * scale; }
    float GetRandAngle() { return GetRandSigned() * 3.14159265f; }
    float GetRandAngleDirect() {
        return float(Rand()) / (float(range) / (3.14159265f * 2.0f) - 3.14159265f) - 3.14159265f;
    }
};

inline void RandomInf::Init(unsigned seed)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_RANDOM));
    minValue = 0;
    maxValue = (std::numeric_limits<unsigned>::max)() / 2;
    range = maxValue - minValue;
    last = seed;
    engine.seed(last);
}

inline unsigned RandomInf::Rand()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_RANDOM));
    last = engine();
    return last % range;
}

inline unsigned char RandomInf::Char()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_RANDOM));
    last = engine();
    return static_cast<unsigned char>(last);
}

inline unsigned short RandomInf::RandWord()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_RANDOM));
    last = engine();
    return static_cast<unsigned short>(last);
}

inline RandomInf g_GameRandom(0);
inline RandomInf g_EffectRandom(1);
inline RandomInf g_SubRandom(2);
inline RandomInf g_ReserveRandom(3);
