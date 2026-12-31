#pragma once
#include <windows.h>

enum {
    SE_COUNT = 90,
    SE_SAMPLE_COUNT = 72
};

struct SoundSetting {
    int id;
    int sample;
    short volume;
    short priority;
    DWORD playFlags;
    int state10;
};

extern SoundSetting g_SoundSettings[SE_COUNT];
