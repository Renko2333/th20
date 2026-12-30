#pragma once
#include "thread.h"
#include <cstdlib>
#include <memory>
#include <memory_resource>

class debug_memory_resource : public std::pmr::memory_resource {
    void *do_allocate(size_t size, size_t alignment) override;
    void do_deallocate(void *p, size_t size, size_t alignment) override;
    bool do_is_equal(const std::pmr::memory_resource &) const noexcept override { return true; }
public:
    ~debug_memory_resource() override {}
};

class MemoryCtrlInf {
    int count = 0;
    debug_memory_resource resource = {};
public:
    MemoryCtrlInf();
    ~MemoryCtrlInf();
    void *debug_alloc(size_t size, const char *);
    void debug_free(void *p);

    template<class T>
    T *debug_new_object(const char *) {
        return new T();
    }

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
#define NEW_OBJECT(T) g_Memory->debug_new_object<T>(__FILE__ ":" STRINGIZE(__LINE__) " " #T)
#define NEW_WITH(T, ...) g_Memory->debug_new_object<T>(__FILE__ ":" STRINGIZE(__LINE__) " " #T, __VA_ARGS__)
#define NEW_ARRAY(T, n) g_Memory->debug_new_array<T>(__FILE__ ":" STRINGIZE(__LINE__) " " #T, n)
#define DELETE_ARRAY(p) g_Memory->debug_delete_array(p); (p) = nullptr
#define DELETE_OBJECT(p) g_Memory->debug_delete_object<decltype(p)>(p); (p) = nullptr
#define ALLOCATE(T, size) (T *)g_Memory->debug_alloc(size, __FILE__ ":" STRINGIZE(__LINE__) " " #T)
#define FREE_OBJECT(p) { if (p) { g_Memory->debug_free(p); (p) = nullptr; } }
