#include "core/stdafx.h"
#include "random.h"

RandomInf::RandomInf(int index) : id(index) {}

RandomInf g_GameRandom(0);
RandomInf g_EffectRandom(1);
RandomInf g_SubRandom(2);
RandomInf g_ReserveRandom(3);
