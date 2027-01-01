#pragma once
#include "stone.h"
#include "../core/vector.h"

struct ShotDefinitionInf {
    signed char period, phase;
    short damage;
    float x, y, width, height;
    float angle, turn, speed, acceleration, swing;
    signed char option, type;
    short sprite, sound, hitSprite, value30;
    signed char period2, phase2;
    int duration, beamGroup, beamTime, stopTime, value44;
    int init, calc, draw, hit;
    int args[4];
    float f0, f1, f2, f3;
};

struct PlayerShotDataInf {
    enum LimitType { Normal, Focused, StoneAttack, LimitCount };

    unsigned short state00, patternCount;
    int state04[3];
    float speed, slow, diagonal, slowDiagonal;
    int levels, step;
    int damageLimit[MAIN_STONE_COUNT][LimitCount];
    int optionScript[MAIN_STONE_COUNT], fullPowerScript[MAIN_STONE_COUNT];
    int stateC8[3];
    Vector2 points[MAIN_STONE_COUNT][2][10];
    ShotDefinitionInf *patterns[1];  // Trailing patternCount entries in the file.
};
