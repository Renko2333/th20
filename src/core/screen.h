#pragma once

enum ScreenEffect {
    SCREEN_FADE_IN_ALL,
    SCREEN_SHAKE_LINEAR,
    SCREEN_FADE_OUT,
    SCREEN_FADE_IN,
    SCREEN_FLASH,
    SCREEN_FADE_OUT_ALL,
    SCREEN_DIM,
    SCREEN_DIM_FIELD,
    SCREEN_SHAKE,
    SCREEN_HOLD
};

class ScreenInf;

ScreenInf *screenNew(ScreenEffect type, int a, int b, int c, int d);
ScreenInf *screenNew(ScreenEffect type, int a, int b, int c, int d, int priority);
ScreenInf *screenNew(ScreenEffect type, int a, int b, int c, int d, int priority, int slot);

extern int g_CancelScreen;
