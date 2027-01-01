#pragma once

enum DeviceType {
    PAD_KEYBOARD, PAD_DINPUT, PAD_XINPUT
};

#define PAD_XINPUT_LEFT_TRIGGER 0x10000
#define PAD_XINPUT_RIGHT_TRIGGER 0x20000

struct PadKeyInf {
    short shot = 0;
    short bomb = 0;
    short slow = 0;
    short pause = 0;
    short up = 0;
    short down = 0;
    short left = 0;
    short right = 0;
};

struct PadKeyConfigInf {
    PadKeyInf pad;
    PadKeyInf xinput;
    PadKeyInf keyboard;

    PadKeyConfigInf() noexcept {
        pad.shot = 0;
        pad.bomb = 1;
        pad.slow = 2;
        pad.pause = 3;
        pad.up = -1;
        pad.down = -1;
        pad.left = -1;
        pad.right = -1;

        xinput.shot = 0;
        xinput.bomb = 1;
        xinput.slow = 5;
        xinput.pause = 10;
        xinput.up = -1;
        xinput.down = -1;
        xinput.left = -1;
        xinput.right = -1;

        keyboard.shot = 'Z';
        keyboard.bomb = 'X';
        keyboard.slow = 0x10;
        keyboard.pause = 0x1b;
        keyboard.up = 0x26;
        keyboard.down = 0x28;
        keyboard.left = 0x25;
        keyboard.right = 0x27;
    }
};

extern unsigned g_XInputButtons[20];
extern unsigned char g_AssignableKeys[72];
const char *getKeyName(DeviceType type, int button);
