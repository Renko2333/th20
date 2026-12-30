#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"

class PlayerSlotInf;
void getScreenCoord(FVector point, float *u, float *v);

struct EffectColor {
    union { DWORD value = 0; ColorChannels rgba; };
    EffectColor() = default;
    EffectColor(DWORD c) noexcept : value(c) {}
    DWORD Get() { return value; }
    DWORD operator=(DWORD c) { return value = c; }
    void RGBMix(const EffectColor &other) {
        rgba.r = BYTE((DWORD(rgba.r) + other.rgba.r) >> 1);
        rgba.g = BYTE((DWORD(rgba.g) + other.rgba.g) >> 1);
        rgba.b = BYTE((DWORD(rgba.b) + other.rgba.b) >> 1);
    }
};

struct EffectParam {
    FVector position;
    FVector offset;
    float angle = 0, turn = 0;
    EffectColor color = 0;
    float radius = 0;
    bool state28 = true;
    FVector direction;
};

struct EffectEntry {
    int index = -1;
    EffectParam *param = nullptr;
    SprtInf *sprite = nullptr;
    int delay = 0;
    EffectParam copy;
};

struct EffectSlot {
    SprtID sprite;
};

typedef int (*EffectInitFunc)(SprtInf *, void *, int);
struct EffectDefinition {
    short group, script;
    EffectInitFunc init;
    // Each entry is 32 bytes. These six words are zero in all fifteen records.
    int parameters[6];
};
extern EffectDefinition g_EffectTable[];

class EffectInf : public TaskInf {
public:
    std::array<SprtGroupInf *, 3> groups = {nullptr};
    int state1c = 0, nextSlot = 0, state24 = 0;
    ThreadInf worker;
    int loaded = 0;
    std::array<EffectSlot, 1024> active;
    std::array<EffectEntry, 1024> requests;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    EffectInf() noexcept;
    ~EffectInf() override;
    void setSlot(int i);
    int Init(int index);
    int Load();
    int IsLoaded() { return loaded; }
    void wait() { while (!IsLoaded()) Sleep(1); }
    SprtGroupInf *getSprtGroup(int i) { return groups[i]; }
    void AllDelete();
    int getFreeSlot() {
        for (int i = 0; i < 1024; ++i) {
            int n = nextSlot;
            ++nextSlot;
            nextSlot %= 1024;
            // The original checks the following slot before returning n.
            if (active[nextSlot].sprite == 0)
                return n;
            if (!active[nextSlot].sprite.isDead())
                return n;
        }
        return -1;
    }
    int StartScript(int group, int script, const FVector &pos, float angle) {
        int n = getFreeSlot();
        if (n == -1 || n >= 1024)
            return 0;
        active[n].sprite = groups[group]->sprtNew(nullptr,script,&pos,angle,-1,nullptr);
        return n | 0x80000000;
    }
    int addSprite(SprtID id) {
        int n = getFreeSlot();
        if (n == -1 || n >= 1024)
            return 0;
        active[n].sprite = id;
        return n | 0x80000000;
    }
    int RegisterEffect(int index, void *arg, SprtInf *sprite) {
        int n = getFreeSlot();
        if (n == -1 || n >= 1024)
            return 0;
        active[n].sprite = New(index,arg,sprite);
        return n | 0x80000000;
    }
    int Calc();
    int Draw() { return FUNC_NEXT; }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    SprtID New(int index, void *arg, SprtInf *sprite = nullptr);
    SprtID NewFront(int index, void *arg, SprtInf *sprite = nullptr);
    void NewDelayed(int delay, int index, EffectParam *param, SprtInf *sprite);
};

class RenderMeshInf {
public:
    int cols = 0, rows = 0;
    SprtID root;
    SprtID *strips = nullptr;
    SprtInf **sprites = nullptr;
    sprtVERTEXC *vertices = nullptr;
    FVector *points = nullptr;
    int player = 0;
    PlayerSlotInf *slot = nullptr;
    RenderMeshInf(int width, int height, int field, int index);
    ~RenderMeshInf() {
        root.setErase();
        if (vertices) {
            g_Memory->debug_free(vertices);
            vertices = nullptr;
        }
        if (points) {
            g_Memory->debug_free(points);
            points = nullptr;
        }
        for (int i = 0; i < cols - 1; ++i)
            strips[i].setErase();
        if (strips) {
            g_Memory->debug_free(strips);
            strips = nullptr;
        }
        if (sprites) {
            g_Memory->debug_free(sprites);
            sprites = nullptr;
        }
    }
    void setSlot(int index);
    void InitRect(float x, float y, float width, float height);
    void FitScreen(float x, float y, float width, float height);
    void buildVertices();
    void setCalcFunc(SprtCalcFunc fn) { root.setCalcFunc(fn); }
};
