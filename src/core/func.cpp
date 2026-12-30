#include "core/stdafx.h"
#include "func.h"
#include "memory.h"
#include "../game/mother.h"

FuncCtrlInf *g_Func;

int FuncCtrlInf::RegisterCalc(funcChainInf *chain, int priority)
{
    int result = 0;
    if (chain->onAdd)
    {
        result = chain->onAdd(chain->getArg());
        chain->onAdd = nullptr;
    }

    std::lock_guard lock(g_Mutex.getMutex(LOCK_FUNC));
    chain->priority = priority;
    for (auto item : calc)
    {
        if ((**item)->priority >= priority)
        {
            item->InsertBefore(&chain->link);

            return result;
        }
    }

    calc.Insert(&chain->link);

    return result;
}

int FuncCtrlInf::RegisterDraw(funcChainInf *chain, int priority)
{
    int result = 0;
    if (chain->onAdd)
    {
        result = chain->onAdd(chain->getArg());
        chain->onAdd = nullptr;
    }

    std::lock_guard lock(g_Mutex.getMutex(LOCK_FUNC));
    chain->priority = priority;
    for (auto item : draw)
    {
        if ((**item)->priority >= priority)
        {
            item->InsertBefore(&chain->link);

            return result;
        }
    }

    draw.Insert(&chain->link);

    return result;
}

void FuncCtrlInf::cut(funcChainInf *chain)
{
    if (!chain)
    {
        return;
    }

    auto link = calc.Find(chain);
    if (!link)
    {
        link = draw.Find(chain);
        if (!link)
        {
            return;
        }
    }

    if (current == link)
    {
        current = link->Next();
    }

    link->Cut();
    chain->func = nullptr;
    if (chain->flag.managed)
    {
        DELETE_OBJECT(chain);
    }
}

void FuncCtrlInf::deleteFunc(funcChainInf *chain)
{
    if (!chain)
    {
        return;
    }

    std::lock_guard lock(g_Mutex.getMutex(LOCK_FUNC));
    cut(chain);
}

int FuncCtrlInf::runCalc()
{
    g_Mutex.enter(LOCK_FUNC);
    int count;
restart:
    count = 0;
    for (auto item : calc)
    {
        if ((**item)->func)
        {
        repeat:
            if ((**item)->flag.active)
            {
                int result;
                if (closing)
                {
                    goto finish;
                }

                g_Mutex.leave(LOCK_FUNC);
                result = (**item)->func((**item)->param);
                g_Mutex.enter(LOCK_FUNC);
                switch (result)
                {
                    case FUNC_REMOVE:
                    {
                        cut(**item);

                        break;
                    }

                    case FUNC_NEXT:
                    {
                        break;
                    }

                    case FUNC_REPEAT:
                    {
                        goto repeat;
                    }

                    case FUNC_RETURN_ZERO:
                    {
                        count = 0;
                        goto done;
                    }

                    case FUNC_STOP:
                    {
                        count = 0;
                        goto done;
                    }

                    case FUNC_RETURN_ONE:
                    {
                        count = 1;
                        goto done;
                    }

                    case FUNC_RETURN_ERROR:
                    {
                        count = -1;
                        goto done;
                    }

                    case FUNC_RESTART:
                    {
                        goto restart;
                    }

                    case FUNC_FINISH:
                    {
                    finish:
                        if ((**item)->getDeleteFunc())
                        {
                            auto fn = (**item)->getDeleteFunc();
                            fn((**item)->getArg());
                        }
                    }
                }
            }

            count++;
        }
    }
done:
    g_Mutex.leave(LOCK_FUNC);

    return count;
}

int FuncCtrlInf::runDraw()
{
    g_Mutex.enter(LOCK_FUNC);
    int count = 0;
    for (auto item : draw)
    {
        if ((**item)->func)
        {
        repeat:
            if ((**item)->flag.active)
            {
                g_Mutex.leave(LOCK_FUNC);
                int result = (**item)->func((**item)->getArg());
                g_Mutex.enter(LOCK_FUNC);
                switch (result)
                {
                    case FUNC_REMOVE:
                    {
                        cut(**item);

                        break;
                    }

                    case FUNC_NEXT:
                    {
                        break;
                    }

                    case FUNC_REPEAT:
                    {
                        goto repeat;
                    }

                    case FUNC_RETURN_ZERO:
                    {
                        count = 0;
                        goto done;
                    }

                    case FUNC_RETURN_ONE:
                    {
                        count = 1;
                        goto done;
                    }

                    case FUNC_RETURN_ERROR:
                    {
                        count = -1;
                        goto done;
                    }
                }
            }

            count++;
        }
    }
done:
    for (auto item : draw)
    {
        item->setIterator(nullptr);
    }

    g_Mutex.leave(LOCK_FUNC);

    return count;
}

void FuncCtrlInf::finish()
{
    g_Mother.SyncCloseSubThread();
    closing = 1;
    runCalc();
    for (auto item : calc)
    {
        deleteFunc(item->getData());
    }

    for (auto item : draw)
    {
        deleteFunc(item->getData());
    }
}

funcChainInf *createCalcFunc(int priority, FuncPtr fn, void *param)
{
    auto chain = g_Func->newFunc(fn);
    chain->setArg(param);
    chain->setFuncActive();
    g_Func->RegisterCalc(chain, priority);

    return chain;
}

funcChainInf *createCalcFuncStop(int priority, FuncPtr fn, void *param)
{
    auto chain = g_Func->newFunc(fn);
    chain->setArg(param);
    chain->resetFuncActive();
    g_Func->RegisterCalc(chain, priority);

    return chain;
}

funcChainInf *createDrawFunc(int priority, FuncPtr fn, void *param)
{
    auto chain = g_Func->newFunc(fn);
    chain->setArg(param);
    chain->setFuncActive();
    g_Func->RegisterDraw(chain, priority);

    return chain;
}

funcChainInf *createDrawFuncStop(int priority, FuncPtr fn, void *param)
{
    auto chain = g_Func->newFunc(fn);
    chain->setArg(param);
    chain->resetFuncActive();
    g_Func->RegisterDraw(chain, priority);

    return chain;
}

funcChainInf *FuncCtrlInf::newFunc(FuncPtr fn)
{
    auto chain = NEW_OBJECT(funcChainInf);
    chain->setFunc(fn);
    chain->setAutoDelete();

    return chain;
}
