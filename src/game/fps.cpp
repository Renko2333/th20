#include "core/stdafx.h"
#include "game.h"
#include "mother.h"
#include "fps.h"
#include "ascii.h"
#include "../core/main.h"
#include "../core/memory.h"

FPSInf *g_FPS;

const char *const FPSInf::weekdayNames[7] =
{
    "Sun",
    "Mon",
    "Tue",
    "Wed",
    "Thu",
    "Fri",
    "Sat"
};

FPSInf::FPSInf() noexcept
{
    DebugPrint("initialize FPSInf\n");
    g_FPS = this;
    start(0);
}

FPSInf::~FPSInf()
{
    DebugPrint("shutdown FPSInf\n");
    g_Func->deleteFunc(draw);
    g_FPS = nullptr;
}

int FPSInf::Init()
{
    draw = createDrawFunc(96, drawFunc, this);
    return 0;
}

std::chrono::system_clock::time_point &FPSInf::getToday()
{
    now = std::chrono::system_clock::now();
    timestamp = std::chrono::system_clock::to_time_t(now);
    localtime_s(&localTime, &timestamp);
    return now;
}

void FPSInf::end(void *fps)
{
    FPSInf *p = static_cast<FPSInf *>(fps);
    if (p)
    {
        DELETE_OBJECT(p);
    }
}

FPSInf *FPSInf::start()
{
    FPSInf *p = NEW_OBJECT(FPSInf);
    if (!p)
    {
        return nullptr;
    }
    if (p->Init())
    {
        goto error;
    }
    return p;
error:
    if (p)
    {
        DELETE_OBJECT(p);
    }
    return nullptr;
}

int FPSInf::Calc()
{
    double t = g_Main.getTime();
    if (previousTime > t)
        previousTime = t;
    if (t - previousTime >= 1.0) {
        double seconds = t - previousTime;
        previousTime += seconds;
        fps = static_cast<float>(frames / seconds);
        if (fps > 65.0f)
            fastCount++;
        else
            fastCount = 0;
        if (g_Game && !g_Game->state.suspended && !g_Game->state.loading) {
            nominal += FRAME_RATE;
            if (fps > 57.0f)
                actual += FRAME_RATE;
            else
                actual += fps;
        }
        if (g_Game)
            g_Game->state.bit8 = 0;
        frames = 0;
    }
    frames += g_Mother.config.frameSkip + 1;
    getToday();
    return FUNC_NEXT;
}

int FPSInf::drawFunc(void *param)
{
    return static_cast<FPSInf *>(param)->Draw();
}

int FPSInf::Draw()
{
    if ((g_Mother.getMode() != SCENE_ENDING && g_Mother.getMode() != SCENE_TITLE) || getGamePlayData()->isShownFPS()) {
        float value = fps;
        if (g_Ascii) {
            g_Ascii->setColor(value < 30.0f ? 0xff5050ff : value < 40.0f ? 0xffa0a0ff : 0xffffffff);
            FVector pos(588.0f, 470.0f, 0.0f);
            g_Ascii->setStyle(1);
            g_Ascii->PrintfFast(pos, static_cast<float>(value + 0.05), "fps", 1);
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setStyle(0);
        }
    }
    return FUNC_NEXT;
}
