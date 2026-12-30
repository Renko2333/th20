#pragma once
#include "thread.h"

class AsyncTaskInf {
    ThreadInf thread;
    unsigned char unknown10[56];
public:
    using Callback = int(void *);
    void Start(Callback &fn);
    static bool WaitFrame(double elapsed);
};

extern AsyncTaskInf g_AsyncTask;
