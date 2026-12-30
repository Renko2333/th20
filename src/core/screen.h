#pragma once
#include "task.h"
#include "timer.h"
#include "vector.h"

struct ScreenRect {
    float left, top, right, bottom;
};

class ScreenInf : public TaskInf {
    struct ScreenVertex {
        FVector position;
        float rhw = 0;
        unsigned color = 0;
    };

public:
    int type = 0;
    int state14 = 0;
    int alpha = 0;
    int duration = 0;
    int arg2 = 0;
    int arg3 = 0;
    int arg4 = 0;
    int closing = 0;
    CTimer timer;
    int slot = 0;

    ScreenInf() noexcept;
    ~ScreenInf() override;
    void Init(int type, int a, int b, int c, int d, int priority);
    static void DrawRect(const ScreenRect &rect, unsigned color);
};

ScreenInf *screenNew(int type, int a, int b, int c, int d);
ScreenInf *screenNew(int type, int a, int b, int c, int d, int priority);
ScreenInf *screenNew(int type, int a, int b, int c, int d, int priority, int slot);
int screenFinish(ScreenInf *screen);
int screenCalcFadeIn(ScreenInf *screen);
int screenCalcFadeOut(ScreenInf *screen);
int screenCalcFadeInHalf(ScreenInf *screen);
int screenCalcFlash(ScreenInf *screen);
int screenCalcHold(ScreenInf *screen);
int screenCalcShakeAlways(ScreenInf *screen);
int screenCalcShake(ScreenInf *screen);
int screenDrawFill(ScreenInf *screen);
int screenDrawAll(ScreenInf *screen);
int screenDrawField(ScreenInf *screen);
int screenDrawFlash(ScreenInf *screen);

extern int g_CancelScreen;
extern ScreenInf g_Screen;
