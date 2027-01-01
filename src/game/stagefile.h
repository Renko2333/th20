#pragma once
#include "../core/vector.h"

struct CameraInf;

// The object offset table follows this header. Both offsets are relative to the file start.
struct StageFileHeaderInf {
    short objects, sprites;
    int placementOffset, scriptOffset, stateC;
    char animation[128];
};

struct StagePrimitive {
    short type, length;
    short script, index;
    float x, y, z;
    float width, height;
};

struct StagePlacement {
    short object;
    unsigned short visible : 1;
    float x, y, z;
};

struct StageObjectInf {
    short id;
    signed char layer, flags;
    int noClip;
    float turn;
    float rotation;
    int state10, state14;
    FVector origin, size;
    StagePrimitive first;  // Advance by length until the next type is negative.
    int checkClip(const FVector &pos, float distance2, CameraInf *camera);
};

struct StageCommand {
    enum Op : short {
        Stop, Jump, SetEye, MoveEye, SetDirection, ChangeDirection, SetUp, SetFov,
        SetFog, ChangeFog, EyeHermite, DirectionHermite, SetMotion, ClearColor,
        SetSprite, Unknown15, Label, SetMesh, ChangeUp, Interrupt, ClipDistance,
        ChangeFov, PauseRotation
    };

    int time;
    Op op;
    short length;
    // Only the operands present in this variable-size record may be read.
    union {
        int i[11];
        float f[11];
        unsigned char bytes[44];
    };
};
