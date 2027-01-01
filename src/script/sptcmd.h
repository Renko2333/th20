#pragma once
#include "sptfile.h"
#include "../core/interpolate.h"
#include <memory_resource>
#include <vector>

class SptResourceInf;
class SptInf;

struct SptStackInf {
    std::pmr::vector<int> values;
    int top = 0;
    int base = 0;
    void InitStack() {
        top = 0;
        base = 0;
        values.clear();
        values.reserve(256);
    }
    int GetTop() { return top; }
    int GetBase() { return base; }
    void SetTop(int n) { top = n; }
    int *data(int offset);
    int *dataLocal(int offset);
    int push(int size, const void *data, char type = 0);
    int pop(int size, void *data, char type = 0);
    int read(int offset, void *data, char type = 0);
    int startFrame(int size);
    int endFrame();
};

struct SptPC {
    int sub = 0;
    int offset = 0;
};

struct SptInterpolation {
    InterpolateInf<float> change;
    int base = 0;
    SptPC pc;
};

struct SptBaseInf {
    float time = 0;
    SptPC pc;
    SptStackInf stack;
    int threadID = 0;
    SptInf *owner = nullptr;
    int state2c = 0;
    unsigned char mask = 0;
    std::pmr::vector<SptInterpolation> interpolations;
    struct { unsigned paused : 1; } flags = {};
    SptBaseInf() noexcept {}
    SptCommandInf *getOp();
    int *findInt(int index);
    float *findFloat(int index);
    float *findFloat(SptCommandInf *cmd, int base, int index);
    int getValueI(int index);
    int getValueI(int index, int value);
    int getValueIPop(int index);
    int getValueIPop(int index, int value);
    float getValueF(int index);
    float getValueF(int index, float value);
    float getValueFPop(int index);
    float getValueFPop(int index, float value);
    int runSub(SptBaseInf *target, int first, int name);
    int Run(float delta);
};
