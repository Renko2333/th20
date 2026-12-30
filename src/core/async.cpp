#include "core/stdafx.h"
#include "async.h"
#include "../game/ascii.h"

AsyncTaskInf g_AsyncTask;

void AsyncTaskInf::Start(Callback &fn)
{
    thread.Start(fn,nullptr);
}

bool AsyncTaskInf::WaitFrame(double elapsed)
{
    if (elapsed >= 1.0 / 60.0)
        return true;
    Sleep(1);
    return false;
}
