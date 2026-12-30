#include "core/stdafx.h"
#include "memory.h"
#include <new>

MemoryCtrlInf *g_Memory;

MemoryCtrlInf::MemoryCtrlInf()
{
    count = 0;
}

MemoryCtrlInf::~MemoryCtrlInf()
{
}

void *MemoryCtrlInf::debug_alloc(size_t size, const char *)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
    void *p = std::malloc(size);
    return p;
}

void MemoryCtrlInf::debug_free(void *p)
{
    if (!p)
        return;
    std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
    std::free(p);
}
