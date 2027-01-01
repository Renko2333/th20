#include "core/stdafx.h"
#include "memoryresource.h"
#include "thread.h"

#include <new>

void *debug_memory_resource::do_allocate(size_t size, size_t alignment)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
    void *p = ::operator new(size, std::align_val_t(alignment));
    return p;
}

void debug_memory_resource::do_deallocate(void *p, size_t, size_t alignment)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
    ::operator delete(p, std::align_val_t(alignment));
}
