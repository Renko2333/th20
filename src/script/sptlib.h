#pragma once
#include "sptcmd.h"
#include "../core/link.h"
#include "../core/memory.h"
#include <array>
#include <memory_resource>
#include <vector>

struct SptSubEntry {
    const char *name;
    SptSubHeader *sub;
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
    int Register(SptFileHeader *data);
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
        DELETE_OBJECT_NO_CLEAR(script);
        DELETE_OBJECT_NO_CLEAR(item);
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
