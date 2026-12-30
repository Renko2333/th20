#pragma once
#include "../core/vector.h"
#include <memory>
#include <memory_resource>
#include <vector>

struct EtamaCmdInf {
    float f0 = 0, f1 = 0, f2 = 0, f3 = 0;
    int i0 = 0, i1 = 0, i2 = 0, i3 = 0;
    int type = 0, flags = 0;
    const char *script = nullptr;
};

struct EtamaArgInf {
    float radius = 0;
    std::pmr::vector<EtamaCmdInf> steps;
    float width = 0, length = 0, value1c = 0, value20 = 0;
    int time0 = 0, time1 = 0, time2 = 0, time3 = 0, time4 = 0;
    unsigned short mode = 0, state3a = 0;
    int sound = 21, sound2 = 38, firstStep = 0;
    unsigned char state48 = 0;
    bool state49 = false;

    EtamaArgInf() noexcept { steps.resize(2); }
};

struct EtamaFireInf {
    int type = 0, color = 0;
    FVector position;
    float angle = 0, step = 0, speed = 0, speed2 = 0;
    short count = 0, layers = 0;
};
