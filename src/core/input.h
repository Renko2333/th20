#pragma once
#include <dinput.h>
#include "mapping.h"
#include "task.h"
#include "pad.h"

extern PadKeyConfigInf g_PadDefaults;

class PadSourceInf {
public:
    DeviceType type = PAD_KEYBOARD;
    int id = 0;
    LPDIRECTINPUTDEVICE8 device = nullptr;
    int port = 0;
    PadInf pad;
    BYTE state[256] = {};
    int state3d0 = 0;

    void Reset() {
        type = PAD_KEYBOARD;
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
    DeviceType lastDevice = PAD_KEYBOARD;
    LPDIRECTINPUT8 directInput = nullptr;
    PadSourceInf devices[12];
    LPDIRECTINPUTDEVICE8 keyboard = nullptr;
    LPDIRECTINPUTDEVICE8 joysticks[4] = {nullptr};
    int selected[3] = {};
    int playerPad[2] = {};
    PadKeyConfigInf keys[4];

    InputInf() noexcept;
    ~InputInf() override;
    static InputInf *start();
    static void end(void *input);
    int Init();
    int FinishInput();
    int InitDevices();
    LPDIRECTINPUTDEVICE8 getDInputKeyboard() { return keyboard; }
    int getInputIndex(int player) { return playerPad[player]; }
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
    void SetLastDevice(DeviceType type) { lastDevice = type; }
};
