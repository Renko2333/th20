#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include "gallery.h"
#include <deque>

struct TrophyMsgInf {
    static constexpr int TextSize = 256;
    static constexpr int LineCount = 3;
    int id = 0;
    BYTE title[TextSize];
    BYTE lines[2][LineCount][TextSize];
    void init() { id = -1; }
};

template<class T>
class QueueInf {
public:
    std::pmr::deque<T> values;
    QueueInf() noexcept {}
    void add(T n) { values.push_back(n); }
    T pull(unsigned i) {
        if (values.size() <= i)
            return T();
        T n = values[i];
        values.erase(values.begin()+i);
        return n;
    }
    int getCount() { return int(values.size()); }
    int getSize() { return getCount(); }
};

class TrophyInf : public TaskInf {
public:
    SprtGroupInf *group = nullptr;
    QueueInf<int> queue;
    int previous = 0, state = 0, state34 = 0;
    CTimer timer;
    SprtID panel, title, caption;

    TrophyInf() noexcept;
    ~TrophyInf() override;
    void Play() override;
    void Add(int id) { queue.add(id); }
    void setState(int n) {
        previous = state;
        state = n;
        state34 = 0;
        timer = 0;
    }
    int Init(int id);
    int Calc();
    int Draw() { return FUNC_NEXT; }
    static int calcFunc(void *p);
    static int drawFunc(void *p);
};
