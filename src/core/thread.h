#pragma once
#include <array>
#include <atomic>
#include <mutex>
#include <thread>

enum LockID {
    LOCK_FUNC,
    LOCK_MEMORY,
    LOCK_FILE,
    LOCK_LOG = 3,
    LOCK_TIME = 5,
    LOCK_THREAD = 6,
    LOCK_SPRITE = 9,
    LOCK_RANDOM = 10,
    LOCK_SOUND = 11,
    LOCK_STREAM = 12,
    LOCK_INPUT = 15,
    LOCK_SPRITE_LOAD = 17,
    LOCK_TEXT = 18,
    LOCK_FONT = 19,
    LOCK_SCORE = 20,
    LOCK_COUNT = 22
};

class MutexCtrlInf {
    std::array<std::recursive_mutex, LOCK_COUNT> locks;
    std::array<unsigned char, LOCK_COUNT> depth = {};
    bool enabled = false;

public:
    void init() { enabled = true; }
    void finish() { enabled = false; }
    std::recursive_mutex &getMutex(LockID id) { return locks[id]; }
    void enter(LockID id) {
        if (enabled) {
            locks[id].lock();
            depth[id]++;
        }
    }
    void leave(LockID id) {
        if (enabled) {
            depth[id]--;
            locks[id].unlock();
        }
    }
};

extern MutexCtrlInf g_Mutex;

class ThreadInf {
    std::jthread thread;
    std::atomic<bool> stop = false;

public:
    ~ThreadInf() { Join(); }
    bool isJoinable() { return thread.joinable(); }
    template<class Func, class... Args>
    void Start(Func &&fn, Args &&...args) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        Detach();
        stop = false;
        thread = std::jthread(fn, args...);
    }
    template<class T, class Result, class Arg>
    void Start(T *owner, Result (T::*fn)(void *), Arg &&arg) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        Detach();
        stop = false;
        thread = std::jthread([owner,fn,arg]() {
            (owner->*fn)(arg);
        });
    }
    void Detach() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        if (thread.joinable())
            thread.detach();
    }
    void Finish() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        stop = true;
        Detach();
    }
    void Join() {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        stop = true;
        if (thread.joinable())
            thread.join();
    }
};
