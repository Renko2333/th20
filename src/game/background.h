#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "../core/camera.h"

struct StageFileHeaderInf;
struct StageObjectInf;
struct StagePlacement;
struct StageCommand;
class RenderMeshInf;
class BackGroundInf;

struct BackGroundSceneInf {
    BackGroundSceneInf() noexcept {}
    CTimer time;
    int offset = 0;
    enum Motion : BYTE {
        NoMotion, Sway, Roll, Slide, ReverseRoll, Bob, FadeSlide, Orbit, Drift, TiltAndRoll,
        DeepSway = 11, SideSway, SmallSway
    };
    Motion motion = NoMotion;
    CTimer motionTime, slideFadeTime;
    InterpolateInf<FVector> direction, eye, up;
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
    Radian phaseX[2], phaseY[2];
    enum MeshMode { NoWave, UpperWave, FieldWave };
    MeshMode meshMode = NoWave;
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
