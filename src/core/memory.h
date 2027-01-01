#pragma once
#include "memoryresource.h"
#include "thread.h"
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>

class MemoryCtrlInf {
    int count = 0;
    debug_memory_resource resource = {};
public:
    MemoryCtrlInf();
    ~MemoryCtrlInf();
    void *debug_alloc(size_t size, const char *);
    void debug_free(void *p);

    template<class T, class... Args>
    T *debug_new_object(const char *, Args... args) {
        return new T(std::forward<Args>(args)...);
    }

    template<class T>
    T *debug_new_array(const char *, size_t count) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
        T *p = new T[count];
        return p;
    }

    template<class T>
    void debug_delete_array(T *p) {
        if (!p)
            return;
        std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
        delete[] p;
    }

    template<class T>
    void debug_delete_object(T p) {
        if (!p)
            return;
        std::destroy_at(p);
        std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
        ::operator delete(p);
    }
};

extern MemoryCtrlInf *g_Memory;

template<class T>
struct DebugAllocator {
    using value_type = T;
    DebugAllocator() = default;
    template<class U>
    DebugAllocator(const DebugAllocator<U> &) {}
    T *allocate(size_t n) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
        T *p = (T *)::operator new(n*sizeof(T));
        return p;
    }
    void deallocate(T *p, size_t) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_MEMORY));
        ::operator delete(p);
    }
};

#define STRINGIZE_DETAIL(x) #x
#define STRINGIZE(x) STRINGIZE_DETAIL(x)
#define NEW_OBJECT(T, ...) g_Memory->debug_new_object<T>(__FILE__ ":" STRINGIZE(__LINE__) " " #T, __VA_ARGS__)
#define NEW_ARRAY(T, n) g_Memory->debug_new_array<T>(__FILE__ ":" STRINGIZE(__LINE__) " " #T, n)
#define DELETE_ARRAY(p) g_Memory->debug_delete_array(p); (p) = nullptr
#define DELETE_OBJECT_NO_CLEAR(p) g_Memory->debug_delete_object<decltype(p)>(p)
#define DELETE_OBJECT(p) DELETE_OBJECT_NO_CLEAR(p); (p) = nullptr
#define ALLOCATE(T, size) (T *)g_Memory->debug_alloc(size, __FILE__ ":" STRINGIZE(__LINE__) " " #T)
#define FREE_OBJECT(p) { if (p) { g_Memory->debug_free(p); (p) = nullptr; } }
