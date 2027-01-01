#pragma once
#include "../core/vector.h"
#include <memory>
#include <memory_resource>
#include <vector>

// A zero command ends the sequence before the initial-speed cases in the switches.
enum EtamaCommand : int {
    ET_END = 0,
    ET_APPEAR = 1,
    ET_ACCEL = 2,
    ET_TURN = 3,
    ET_CHANGE = 4,
    ET_BOUNCE = 6,
    ET_PROTECT = 7,
    ET_KEEP = 8,
    ET_SPRITE = 9,
    ET_BREAK = 10,
    ET_SOUND = 11,
    ET_WRAP = 12,
    ET_FIRE = 13,
    ET_ID = 15,
    ET_JUMP = 16,
    ET_MOVE = 17,
    ET_VELOCITY = 18,
    ET_ADD_VELOCITY = 19,
    ET_BLEND = 20,
    ET_ACCEL_TO = 21,
    ET_RESIZE = 22,
    ET_SAVE = 23,
    ET_ENEMY = 24,
    ET_LAYER = 25,
    ET_HIDE = 26,
    ET_LASER = 27,
    ET_FREEZE_CURVE = 28,
    ET_RADIUS = 29,
    ET_WAIT = 30,
    ET_GUIDE = 31,
    ET_ACCEL_RATIO = 32,
    ET_NO_GRAZE_EFFECT = 33
};

enum LaserType : int { LASER_LINE, LASER_INFINITE, LASER_CURVE, LASER_BEAM };

struct EtamaCmdInf {
    float f0 = 0, f1 = 0, f2 = 0, f3 = 0;
    int i0 = 0, i1 = 0, i2 = 0, i3 = 0;
    EtamaCommand type = ET_END;
    int flags = 0;
    const char *script = nullptr;
};

enum EtamaFireMode : unsigned short {
    FIRE_AIMED_FAN,
    FIRE_FAN,
    FIRE_AIMED_RING,
    FIRE_RING,
    FIRE_AIMED_OFFSET_RING,
    FIRE_OFFSET_RING,
    FIRE_RANDOM_ANGLE,
    FIRE_RANDOM_SPEED_RING,
    FIRE_RANDOM,
    FIRE_AIMED_PAIRED_RING,
    FIRE_PAIRED_RING,
    FIRE_ELLIPSE,
    FIRE_SINE_RING
};

struct EtamaArgInf {
    float radius = 0;
    std::pmr::vector<EtamaCmdInf> steps;
    float width = 0, length = 0, value1c = 0, value20 = 0;
    int laserParam = 0;  // Infinite laser delay, curve point count or beam flags.
    int expandTime = 0, activeTime = 0, shrinkTime = 0, laserFlags = 0;
    EtamaFireMode mode = FIRE_AIMED_FAN;
    unsigned short state3a = 0;
    int sound = 21, sound2 = 38, firstStep = 0;
    unsigned char state48 = 0;
    bool state49 = false;

    EtamaArgInf() noexcept { steps.resize(2); }
};

struct EtamaFireInf {
    int type = 0, color = 0;
    union {
        FVector position{};
        struct {
            float initialLength, length, maxDistance;
        } laser;
    };
    float angle = 0, step = 0, speed = 0, speed2 = 0;
    short count = 0, layers = 0;
};
