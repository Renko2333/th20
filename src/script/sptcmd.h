#pragma once
#include "../core/link.h"
#include "../core/memory.h"
#include "../core/interpolate.h"
#include <array>
#include <cstdint>
#include <memory_resource>
#include <vector>

class SptResourceInf;
class SptInf;

struct SptCommandInf {
    int time;
    short code;
    unsigned short length, variables;
    unsigned char mask, arguments, discard;
    union {
        int i[16];
        float f[16];
        char text[64];
    };
};

struct SptFileHeader {
    unsigned id;
    unsigned short version, includeSize;
    int state08, state0c;
    unsigned short count, state12;
    int state14[4];
};

struct SptSubHeader {
    unsigned id, offset, state08, state0c;
};

struct SptSubEntry {
    const char *name;
    SptSubHeader *sub;
};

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

class SptResourceInf {
public:
    int fileCount = 0, subCount = 0;
    std::array<SptFileHeader *,64> files = {};
    int state10c[64] = {};
    std::pmr::vector<SptSubEntry> entries;
    SptStackInf stack;

    virtual int Load(const char *) { return 0; }
    virtual int EclIncludes(char *) { return 0; }
    virtual ~SptResourceInf() {}
    int Register(void *data);
    int findSub(const char *name);
    SptCommandInf *getCommand(int sub, int offset) {
        return (SptCommandInf *)((char *)&entries[sub].sub[1]+offset);
    }
    int Start(SptInf *script, int sub);
    int Start(SptInf *script, const char *name);
    int CheckAndStart(SptInf *script, const char *name);
};

class SptInf {
public:
    int state04 = 0;
    int state08 = 0;
    SptBaseInf *current = nullptr;
    SptBaseInf main;
    SptResourceInf *resource = nullptr;
    LinkInf<SptBaseInf *> threads;

    SptInf() noexcept {}
    virtual ~SptInf();
    virtual int Exec() { return 0; }
    virtual int getValueInt(int) { return 0; }
    virtual int *findIntVar(int) { return nullptr; }
    virtual float getValueFloat(int) { return 0; }
    virtual float *findFloatVar(int) { return nullptr; }
    void KillThreads();
    void abortThreads();
    int StartThread(int id, int first);
    LinkInf<SptBaseInf *> *getThread(int id);
    void InitScript();
    SptResourceInf *GetResource() { return resource; }
    SptCommandInf *getOp() { return current->getOp(); }
    int getValueI(int i) { return current->getValueI(i); }
    int getValueI(int i, int value) { return current->getValueI(i,value); }
    float getValueF(int i) { return current->getValueF(i); }
    float getValueF(int i, float value) { return current->getValueF(i,value); }
    float *findFloatArg(int i) { return current->findFloat(i); }
    int *findIntArg(int i) { return current->findInt(i); }
    void SetResource(SptResourceInf *p) { resource = p; }
    void setSub(int sub);
    void setSub(const char *name);
    void setSubOffset(int offset);
    void setFrame(float time);
    void subTime(float frames) { current->time -= frames; }
    int Start(int sub);
    int Start(const char *name);
    int Run(float delta);
};

inline SptInf::~SptInf()
{
    KillThreads();
}

inline void SptInf::KillThreads()
{
    auto item = threads.Next();
    while (item) {
        auto next = item->Next();
        auto script = item->getData();
        g_Memory->debug_delete_object(script);
        g_Memory->debug_delete_object(item);
        item = next;
    }
}

inline void SptInf::InitScript()
{
    main.time = 0;
    main.pc.offset = -1;
    main.pc.sub = -1;
    main.threadID = -1;
    main.owner = this;
    main.flags.paused = 0;
    main.state2c = 0;
    main.interpolations.clear();
    current = &main;
    main.stack.InitStack();
    threads.InitData(&main);
}
