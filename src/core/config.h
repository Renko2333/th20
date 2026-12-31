#pragma once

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

struct ConfigFlag {
    unsigned force16BitTextures : 1;
    unsigned useReferenceDevice : 1;
    unsigned disableFog : 1;
    unsigned noDirectInput : 1;
    unsigned preloadBGM : 1;
    unsigned noVSync : 1;
    unsigned noFontDetect : 1;
    unsigned askOnStartup : 1;
    unsigned holdShotForSlow : 1;

    ConfigFlag() {
        force16BitTextures = 0;
        useReferenceDevice = 0;
        disableFog = 0;
        noDirectInput = 0;
        preloadBGM = 0;
        noVSync = 0;
        noFontDetect = 0;
        askOnStartup = 1;
        holdShotForSlow = 0;
    }
};

enum DisplayColor : unsigned char {
    DISPLAY_32BIT, DISPLAY_16BIT, DISPLAY_COLOR_COUNT, DISPLAY_FIRST_RUN = 0xff
};

enum DisplayMode : int {
    FULL_640, FULL_960, FULL_1280,
    WINDOW_640, WINDOW_960, WINDOW_1280, WINDOW_1920, WINDOW_2560,
    BORDERLESS_DOT, BORDERLESS_MAX, DISPLAY_MODE_COUNT
};

enum InputMethod : unsigned char {
    INPUT_SAFE, INPUT_STANDARD, INPUT_AUTO, INPUT_FAST
};

struct ConfigInf {
    int Save();
    ConfigInf() noexcept {}
    static constexpr int Version = 0x200002;
    int version = Version;
    int size = sizeof(ConfigInf);
    PadKeyConfigInf keys[2];
    int device[2] = {};
    short deadZoneX = 600;
    short deadZoneY = 600;
    DisplayColor colorFormat = DISPLAY_32BIT;
    unsigned char soundMode = 1;
    unsigned char effectsEnabled = 1;
    DisplayMode displayMode = BORDERLESS_DOT;
    unsigned char frameSkip = 0;
    unsigned char option7d = 2;
    signed char musicVolume = 100;
    signed char effectVolume = 80;
    unsigned char option80 = 0;
    InputMethod latency = INPUT_AUTO;
    unsigned char sizeIndex = 0;
    unsigned char option83[1] = {};
    ConfigFlag flags;
    int windowX = (-2147483647 - 1);
    int windowY = (-2147483647 - 1);
    int option90 = 1;
    unsigned char option94 = 0;
    unsigned char option95 = 0;
    unsigned char option96 = 0;
    unsigned char option97 = 0;
    unsigned char option98 = 0;
    unsigned char option99 = 0;
    unsigned char option9a = 1;
    unsigned char option9b = 0;
    unsigned char option9c = 0;
    unsigned char option9d = 0;
    unsigned char option9e = 0;
    unsigned char option9f = 0;
    unsigned char optionA0 = 0;
    unsigned char optionA1 = 0;
    unsigned char optionA2 = 0;
    unsigned char optionA3 = 0;
    unsigned char optionA4 = 0;
    int optionA8[2] = {};
};
