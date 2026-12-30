#pragma once
#include <array>
#include <cstring>
#include "config.h"
#include "mapping.h"

enum PadBit {
    PAD_SHOT_BIT = 0, PAD_SKIP_BIT = 9
};

enum PadKey {
    PAD_SHOT = 1 << PAD_SHOT_BIT, PAD_BOMB = 4, PAD_SLOW = 8,
    PAD_UP = 0x10, PAD_DOWN = 0x20, PAD_LEFT = 0x40, PAD_RIGHT = 0x80,
    PAD_PAUSE = 0x100, PAD_SKIP = 1 << PAD_SKIP_BIT,
    PAD_CAPTURE = 0x40000, PAD_OK = 0x80000, PAD_RETRY = 0x200000,
    PAD_CONFIRM = PAD_SHOT | PAD_OK,
    PAD_CANCEL = PAD_PAUSE | PAD_BOMB | 2,
    PAD_MENU = PAD_CONFIRM | PAD_CANCEL | PAD_SLOW,
    PAD_GAME_MASK = 0xffff
};

class PadInf {
public:
    static constexpr unsigned KeyCount = 32;
    unsigned key = 0;
    unsigned last = 0;
    unsigned repeat = 0;
    unsigned slowRepeat = 0;
    unsigned press = 0;
    unsigned release = 0;
    std::array<unsigned, KeyCount> count = {};
    std::array<unsigned, KeyCount> slowCount = {};
    std::array<unsigned, KeyCount> gameCount = {};
    std::array<unsigned, KeyCount> held = {};
    std::array<unsigned, KeyCount> gameHeld = {};
    unsigned state298 = 0;
    unsigned gameKey = 0;
    unsigned gameLast = 0;
    unsigned gameRepeat = 0;
    unsigned gamePress = 0;
    unsigned gameRelease = 0;
    unsigned longPress = 0;
    unsigned gameLongPress = 0;
    DeviceType lastDevice = PAD_KEYBOARD;
    int masked = 0;

    PadInf() { std::memset(this, 0, sizeof(this)); }
    void setKeyState();
    void setPlayInput();
    unsigned PadGameFrames(PadBit bit) { return KeyGame(1u<<bit) ? gameHeld[bit] : 0; }
    unsigned PadFrames(PadBit bit) { return Key(1u<<bit) ? held[bit] : 0; }
    unsigned Key(unsigned mask) { return key & mask; }
    unsigned KeyPress(unsigned mask) { return press & mask; }
    unsigned KeyGame(unsigned mask) { return gameKey & mask; }
    unsigned KeyGamePress(unsigned mask) { return gamePress & mask; }
    int Repeat(unsigned mask) { return KeyPress(mask) || (repeat & mask); }
    void ResetRepeat() {
        gameCount.fill(0);
        gameHeld.fill(0);
        state298 = 0;
        gameKey = 0;
        gameLast = 0;
        gameRepeat = 0;
        gamePress = 0;
        gameRelease = 0;
        gameLongPress = 0;
    }
};

class InputInf;
extern InputInf *g_Input;
extern PadInf *g_Pad[4];
extern PadInf g_PadData[4];
extern PadInf g_PadDataBackup[4];
extern PadKeyConfigInf g_PadDefaults;

#define PAD_HOLD_FRAMES(i, bit) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->PadGameFrames(bit))
#define PAD_KEY_FRAMES(i, bit) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->PadFrames(bit))
#define PAD_KEY(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->Key(mask))
#define PAD_PRESS(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyPress(mask))
#define PAD_ACTION(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyGamePress(mask))
#define PAD_HELD(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyGame(mask))
#define PAD_REPEAT(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->Repeat(mask))

unsigned GetJoyPad();
int InitJoystick();
void InitKeyboard();
