#pragma once
#include "effect.h"
#include "../core/camera.h"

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
    union {
        unsigned short flags;
        struct { unsigned short visible : 1; };
    };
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
    StagePrimitive first;
    int checkClip(const FVector &pos, float distance2, CameraInf *camera);
};

struct StageCommand {
    int time;
    short op, length;
    union {
        int i[11];
        float f[11];
        BYTE bytes[44];
    };
};

class BackGroundInf;

struct BackGroundSceneInf {
    BackGroundSceneInf() noexcept {}
    CTimer time;
    int offset = 0;
    BYTE motion = 0;
    CTimer time2, time3;
    InterpolateInf<FVector> target, eye, up;
    InterpolateInf<FogInf> fog;
    InterpolateInf<float> fov;
    CameraInf camera;
    BackGroundInf *owner = nullptr;
    SprtInf sprites[8];
    int layers[8] = {};
    float distance2 = 0;
    RenderMeshInf *meshes[2] = {nullptr};
    float stateC0[2] = {};
    float stateC8[2] = {};
    int stateD0[2] = {};
    CTimer meshTimes[2];
    Radian angles[2], rates[2];
    int meshMode = 0;
    SprtTint tint;
    void CalcMesh();
    void draw(int layer);
    int runScript();
    void setFog(int frames, int mode, const FogInf &next);
};

class BackGroundInf : TaskInf {
public:
    BackGroundSceneInf scene;
    SprtInf *sprites = nullptr;
    StageFileHeaderInf *header = nullptr;
    StageObjectInf **objects = nullptr;
    StagePlacement *placements = nullptr;
    StageCommand *script = nullptr;
    SprtGroupInf *group = nullptr;
    int shown = 0, culled = 0, primitives = 0;
    struct {
        unsigned visible : 1 = 0;
        unsigned fadingOut : 1 = 0;
        unsigned fadingIn : 1 = 0;
        unsigned finished : 1 = 0;
        unsigned pauseRotation : 1 = 0;
    } flags;
    CTimer timer;
    int stage = 0, frame = 0;
    void *file = nullptr;
    unsigned size = 0;
    funcChainInf *draw2 = nullptr;

    BackGroundInf() noexcept;
    ~BackGroundInf() override;
    void Play() override;
    int Init(const char *name, int index);
    int load(const char *name);
    int loadStage(const char *name);
    int Calc();
    int Draw();
    int Draw2();
    int drawLayer(int layer);
    int calcObjects();
    void sendInterrupt(int event);
    void scriptJump(int label);
    void setInterpCameraFog(int frames, int mode, const FogInf &fog) { scene.setFog(frames,mode,fog); }
    void setPauseRotation(int value) { flags.pauseRotation = value; }
    void Invisible() { flags.visible = 0; }
    void Visible() { flags.visible = 1; }
    SprtGroupInf *getSprtGroup() { return group; }
    int isComplete() { return flags.finished; }
    void startFadeIn();
    void startFadeOut();
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int drawFunc2(void *p);
};

extern BackGroundInf *g_BackGround, *g_BackGround2;
BackGroundInf *startBackGround(const char *name, int index);
