#pragma once
#include <array>
#include <cstring>
#include <windows.h>
#include <dinput.h>
#include "task.h"
#include "config.h"

enum PadKey {
    PAD_SHOT = 1, PAD_BOMB = 4, PAD_SLOW = 8, PAD_PAUSE = 0x100,
    PAD_UP = 0x10, PAD_DOWN = 0x20, PAD_LEFT = 0x40, PAD_RIGHT = 0x80,
    PAD_CAPTURE = 0x40000, PAD_OK = 0x80000, PAD_RETRY = 0x200000
};

class PadInf {
public:
    unsigned key = 0;
    unsigned last = 0;
    unsigned repeat = 0;
    unsigned slowRepeat = 0;
    unsigned press = 0;
    unsigned release = 0;
    std::array<unsigned, 32> count = {};
    std::array<unsigned, 32> slowCount = {};
    std::array<unsigned, 32> gameCount = {};
    std::array<unsigned, 32> held = {};
    std::array<unsigned, 32> gameHeld = {};
    unsigned state298 = 0;
    unsigned gameKey = 0;
    unsigned gameLast = 0;
    unsigned gameRepeat = 0;
    unsigned gamePress = 0;
    unsigned gameRelease = 0;
    unsigned longPress = 0;
    unsigned gameLongPress = 0;
    int lastDevice = 0;
    int masked = 0;

    PadInf() { std::memset(this, 0, sizeof(this)); }
    void setKeyState();
    void setPlayInput();
    unsigned PadGameFrames(int bit) { return KeyGame(1u<<bit) ? gameHeld[bit] : 0; }
    unsigned PadFrames(int bit) { return Key(1u<<bit) ? held[bit] : 0; }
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
extern unsigned g_XInputButtons[20];
extern BYTE g_AssignableKeys[72];
extern PadKeyConfigInf g_PadDefaults;

#define PAD_HOLD_FRAMES(i, bit) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->PadGameFrames(bit))
#define PAD_KEY_FRAMES(i, bit) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->PadFrames(bit))
#define PAD_KEY(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->Key(mask))
#define PAD_PRESS(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyPress(mask))
#define PAD_ACTION(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyGamePress(mask))
#define PAD_HELD(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->KeyGame(mask))
#define PAD_REPEAT(i, mask) ((i) < 0 || !g_Pad[i] ? 0 : g_Pad[i]->Repeat(mask))

unsigned GetButton(unsigned &keys, short button, unsigned bit, unsigned buttons);
unsigned GetButton(unsigned &keys, short button, unsigned bit, const BYTE *buttons);
unsigned GetJoystickState(int id);
unsigned GetJoyPad();
int InitJoystick();
void InitKeyboard();
const char *getKeyName(int type, int button);

enum DeviceType {
    PAD_KEYBOARD, PAD_DINPUT, PAD_XINPUT
};

class PadSourceInf {
public:
    int type = 0;
    int id = 0;
    LPDIRECTINPUTDEVICE8 device = nullptr;
    int port = 0;
    PadInf pad;
    BYTE state[256] = {};
    int state3d0 = 0;

    void Reset() {
        type = 0;
        id = 0;
        device = nullptr;
        port = 0;
    }
    void initKeyboard(int index) {
        type = PAD_KEYBOARD;
        id = index;
    }
    void initXInput(int n, int index) {
        type = PAD_XINPUT;
        port = n;
        id = index;
    }
    void initDirectInput(int n, int index);
    PadInf *getPad() { return &pad; }
    unsigned read();
    int isKeyboard() { return type == PAD_KEYBOARD ? 1 : 0; }
    int isDirectInput() { return type == PAD_DINPUT ? 1 : 0; }
    int isXInput() { return type == PAD_XINPUT ? 1 : 0; }
    BYTE *getRawState() { return &state[0]; }
};

class InputInf : public TaskInf {
public:
    int frame = 0;
    int deviceCount = 0;
    int lastDevice = 0;
    LPDIRECTINPUT8 directInput = nullptr;
    PadSourceInf devices[12];
    LPDIRECTINPUTDEVICE8 keyboard = nullptr;
    LPDIRECTINPUTDEVICE8 joysticks[4] = {nullptr};
    int selected[3] = {};
    int state2e30[2] = {};
    PadKeyConfigInf keys[4];

    InputInf() noexcept;
    ~InputInf() override;
    static InputInf *start();
    int Init();
    int FinishInput();
    int InitDevices();
    LPDIRECTINPUTDEVICE8 getDInputKeyboard() { return keyboard; }
    int getInputIndex(int player) { return state2e30[player]; }
    int InitDInput();
    int InitXInput();
    int Calc();
    void ReleaseDirectInput();
    LPDIRECTINPUT8 getDirectInput() { return directInput; }
    void **getDirectInputAddress() { return reinterpret_cast<void **>(&directInput); }
    void SetDirectInput(LPDIRECTINPUT8 input) { directInput = input; }
    LPDIRECTINPUTDEVICE8 getJoystick(int i) { return joysticks[i]; }
    LPDIRECTINPUTDEVICE8 *getJoystickAddress(int i) { return &joysticks[i]; }

    PadKeyConfigInf *getConfig(int i) { return &keys[i]; }
    PadInf *getPad(int i) { return devices[i].getPad(); }
    int GetCount() { return deviceCount; }
    PadSourceInf *getSelected(int player) { return &devices[selected[player]]; }
    void setTargetDevice(int player, int index) { selected[player] = index; }
    void resetKeys(int player) { keys[player] = g_PadDefaults; }
    int getSelectedDevice(int player) { return player == 1 ? -1 : selected[player]; }
    void SetLastDevice(int type) { lastDevice = type; }
};

void deleteInput(void *input);
