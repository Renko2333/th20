#pragma once
#include "func.h"
#include "memory.h"

class TaskInf {
public:
    struct {
        unsigned managed : 1;
        unsigned active : 1;
    } flag = {};
    funcChainInf *calc = nullptr;
    funcChainInf *draw = nullptr;

    TaskInf() { flag.active = 1; }
    virtual ~TaskInf() {}
    virtual void Play() { PlayFunc(); }
    virtual void Stop() { StopFunc(); }
    int isActive() { return calc && calc->isActive(); }
    void PlayFunc() {
        if (calc)
            calc->setFuncActive();
        if (draw)
            draw->setFuncActive();
    }
    void StopFunc() {
        if (calc)
            calc->resetFuncActive();
        if (draw)
            draw->resetFuncActive();
    }
};

inline void DeleteTask(void *task)
{
    auto p = static_cast<TaskInf *>(task);
    if (p) {
        DELETE_OBJECT(p);
    }
}
