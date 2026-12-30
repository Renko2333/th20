#pragma once

class GameSpeedInf {
public:
    float rate = 1.0f;
    unsigned state04 = 0;
    ~GameSpeedInf() {}
    float Get() { return rate; }
    void operator=(float value) { rate = value; }
    float operator*(float amount) { return rate * amount; }
};

extern GameSpeedInf g_GameSpeed;

class CTimer {
    static GameSpeedInf *speeds[];
public:
    int previous = 0;
    int current = 0;
    float value = 0;
    union {
        unsigned flags = 0;
        struct {
            unsigned initialized : 1;
            unsigned mode : 2;
        } flag;
    };

    void Reset() {
        current = 0;
        previous = -999999;
        value = 0;
    }
    void SetMode(unsigned mode) { flag.mode = mode; }
    void Set(int frame) {
        if (!flag.initialized) {
            Reset();
            SetMode(0);
            flag.initialized = 1;
        }
        current = frame;
        value = static_cast<float>(frame);
        previous = frame - 1;
    }
    void operator=(int frame) { Set(frame); }
    void Set(float frame) {
        if (!flag.initialized) {
            Reset();
            SetMode(0);
            flag.initialized = 1;
        }
        current = int(frame);
        value = frame;
        previous = int(frame-1.f);
    }
    void operator=(float frame) { Set(frame); }
    void operator=(const CTimer &other) { Set(other.current); }
    void operator++() { Tick(); }
    void operator++(int) { Tick(); }
    void operator--(int) { Subtract(1); }
    void operator-=(int amount) { Subtract(amount); }
    void operator-=(float amount) { Subtract(amount); }
    int operator-(int n) { return current - n; }
    int operator+(int n) { return current + n; }
    int operator/(int n) { return current / n; }
    float operator/(float n) { return value / n; }
    int operator*(int n) { return current * n; }
    int operator%(int n) { return current % n; }
    void operator+=(int n) { Add(n); }
    void operator+=(float n) { Add(n); }
    void Add(int amount) { Add(float(amount)); }
    void Add(float amount);
    void addDirect(float amount);
    void Subtract(int amount) { Add(-amount); }
    void Subtract(float amount) { Add(-amount); }
    bool operator<(int n) { return current < n; }
    bool operator>(int n) { return current > n; }
    bool operator<=(int n) { return current <= n; }
    bool operator>=(int n) { return current >= n; }
    bool operator==(int n) { return current == n; }
    bool operator!=(int n) { return current != n; }
    int IsMultiple(int n) { return current != previous && current % n == 0; }
    int Get() { return current; }
    int Passed() { return current != previous; }
    float GetFloat() { return value; }
    float getSpeed();
    int Tick();
};
