#pragma once
#include <windows.h>

enum DeviceType {
    PAD_KEYBOARD, PAD_DINPUT, PAD_XINPUT
};

extern unsigned g_XInputButtons[20];
extern BYTE g_AssignableKeys[72];
const char *getKeyName(DeviceType type, int button);
