#pragma once
#include "../core/task.h"
#include "../core/sprtlib.h"
#include <deque>

struct TrophyMsgInf {
    int id = 0;
    BYTE title[256];
    BYTE lines[2][3][256];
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

const char *getTrophyTitle(int index);
const char *getTrophyLine(int index, int unlocked, int line);
extern TrophyInf *g_Trophy;
extern TrophyMsgInf *g_TrophyMessages;
TrophyInf *startTrophy(int id);
int InitTrophy();
int ReleaseTrophy();
