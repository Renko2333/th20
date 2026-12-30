#pragma once
#include "link.h"

typedef int (*FuncPtr)(void *);

enum FuncResult {
    FUNC_REMOVE = 0,
    FUNC_NEXT = 1,
    FUNC_REPEAT = 2,
    FUNC_RETURN_ONE = 3,
    FUNC_RETURN_ZERO = 4,
    FUNC_RETURN_ERROR = 5,
    FUNC_RESTART = 6,
    FUNC_FINISH = 7,
    FUNC_STOP = 8
};

class funcChainInf {
public:
    int priority = 0;
    struct {
        unsigned managed : 1;
        unsigned active : 1;
    } flag = {};
    FuncPtr func = nullptr;
    FuncPtr onAdd = nullptr;
    FuncPtr onDelete = nullptr;
    LinkInf<funcChainInf *> link;
    void *param = nullptr;

    funcChainInf() noexcept : link(this) {}
    ~funcChainInf() {
        func = nullptr;
        onAdd = nullptr;
        onDelete = nullptr;
    }

    void setFunc(FuncPtr fn) {
        func = fn;
        onAdd = nullptr;
        onDelete = nullptr;
    }
    void setAutoDelete() { flag.managed = 1; }
    void setFuncActive() { flag.active = 1; }
    void resetFuncActive() { flag.active = 0; }
    int isActive() { return flag.active; }
    void setArg(void *p) { param = p; }
    void *getArg() { return param; }
    FuncPtr getDeleteFunc() { return onDelete; }
    void setOnAdd(FuncPtr fn) { onAdd = fn; }
    void setOnDelete(FuncPtr fn) { onDelete = fn; }
};

class FuncCtrlInf {
    LinkInf<funcChainInf *> *current = nullptr;
    LinkListInf<funcChainInf *> calc;
    LinkListInf<funcChainInf *> draw;
    int closing = 0;

    void cut(funcChainInf *chain);
public:
    FuncCtrlInf() {}
    ~FuncCtrlInf() { finish(); }
    funcChainInf *newFunc(FuncPtr fn);
    int RegisterCalc(funcChainInf *chain, int priority);
    int RegisterDraw(funcChainInf *chain, int priority);
    void deleteFunc(funcChainInf *chain);
    int runCalc();
    int runDraw();
    void finish();
};

extern FuncCtrlInf *g_Func;
funcChainInf *createCalcFunc(int priority, FuncPtr fn, void *param);
funcChainInf *createCalcFuncStop(int priority, FuncPtr fn, void *param);
funcChainInf *createDrawFunc(int priority, FuncPtr fn, void *param);
funcChainInf *createDrawFuncStop(int priority, FuncPtr fn, void *param);
