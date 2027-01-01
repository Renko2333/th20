#pragma once
#include "../core/debug.h"
#include "../core/task.h"
#include <chrono>
#include <ctime>

#define FRAME_RATE 60.0
#define FRAME_INTERVAL (1.0 / FRAME_RATE)

class FPSInf : public TaskInf {
    int state = 0;
    double previousTime = 0;
    int fastCount = 0;
    unsigned frames = 0;
    double actual = 0;
    double nominal = 0;
    float fps = 0;
    double time40 = 0;
    double time48 = 0;
    std::chrono::steady_clock::time_point beginTime[8];
    std::chrono::steady_clock::time_point endTime[8];
    std::chrono::system_clock::time_point now;
    std::time_t timestamp;
    std::tm localTime;
    static const char *const weekdayNames[7];

    int Init();
    static int drawFunc(void *param);
    int Draw();
    std::chrono::system_clock::time_point &getToday();
public:
    FPSInf() noexcept;
    ~FPSInf() override;
    static FPSInf *start();
    static void end(void *fps);
    void Play() override {
        calc->setFuncActive();
        draw->setFuncActive();
    }
    int Calc();
    float GetFPS() { return fps; }
    double setRealFPS(double value) { return actual = value; }
    double setInitialFPS(double value) { return nominal = value; }
    float getSlowRate() {
        float rate = 100.0f - static_cast<float>(actual / nominal) * 100.0f;
        return rate;
    }
    void start(int id) { beginTime[id] = endTime[id] = std::chrono::steady_clock::now(); }
    void stop(int id) { endTime[id] = std::chrono::steady_clock::now(); }
    double getStopTime(int id) {
        return std::chrono::duration_cast<std::chrono::microseconds>(endTime[id] - beginTime[id]).count() / 1000000.0;
    }
};

extern FPSInf *g_FPS;

inline FPSInf::FPSInf() noexcept
{
    DebugPrint("initialize FPSInf\n");
    g_FPS = this;
    start(0);
}
