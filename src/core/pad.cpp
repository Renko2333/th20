#include "core/stdafx.h"
#include "input.h"
#include "memory.h"
#include "log.h"
#include "../game/mother.h"
#include <mmsystem.h>
#include <Xinput.h>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include <wbemidl.h>

#define SAFE_RELEASE(p)                                                                    \
    {                                                                                      \
        if (p)                                                                             \
        {                                                                                  \
            (p)->Release();                                                                \
            (p) = nullptr;                                                                 \
        }                                                                                  \
    }

InputInf *g_Input;
PadInf *g_Pad[4];
static LPDIRECTINPUTDEVICE8 currentJoystick;
PadInf g_PadData[4];
static PadInf g_PadDataBackup[4];
PadKeyConfigInf g_PadDefaults;
static char buttonName[10];
static JOYCAPS joyCaps[2];

static const char *xButtonNames[] = {"A",  "B",  "X",       "Y",       "LB",    "RB",
                                     "LT", "RT", "L_THUMB", "R_THUMB", "START", "BACK"};

// Windows virtual keys, grouped by the high nibble of the key code.
static const char *keyNames[256] =
{
    "*0",  // 0x00
    "MouseL",  // 0x01
    "MouseR",  // 0x02
    "*3",  // 0x03
    "MouseM",  // 0x04
    "MouseX1",  // 0x05
    "MouseX2",  // 0x06
    "*7",  // 0x07
    "BackSpace",  // 0x08
    "Tab",  // 0x09
    "*10",  // 0x0a
    "*11",  // 0x0b
    "Clear",  // 0x0c
    "Enter",  // 0x0d
    "*14",  // 0x0e
    "*15",  // 0x0f
    "Shift",  // 0x10
    "Ctrl",  // 0x11
    "Alt",  // 0x12
    "Pause",  // 0x13
    "Caps",  // 0x14
    "Kana",  // 0x15
    "*22",  // 0x16
    "*23",  // 0x17
    "*24",  // 0x18
    "*25",  // 0x19
    "*26",  // 0x1a
    "Esc",  // 0x1b
    "Convt",  // 0x1c
    "NonConv",  // 0x1d
    "*30",  // 0x1e
    "*31",  // 0x1f
    "Space",  // 0x20
    "PageUp",  // 0x21
    "PageDown",  // 0x22
    "End",  // 0x23
    "Home",  // 0x24
    "Left",  // 0x25
    "Up",  // 0x26
    "Right",  // 0x27
    "Down",  // 0x28
    "Select",  // 0x29
    "Print",  // 0x2a
    "Execute",  // 0x2b
    "SnapShot",  // 0x2c
    "Insert",  // 0x2d
    "Del",  // 0x2e
    "Help",  // 0x2f
    "0",  // 0x30
    "1",  // 0x31
    "2",  // 0x32
    "3",  // 0x33
    "4",  // 0x34
    "5",  // 0x35
    "6",  // 0x36
    "7",  // 0x37
    "8",  // 0x38
    "9",  // 0x39
    "*58",  // 0x3a
    "*59",  // 0x3b
    "*60",  // 0x3c
    "*61",  // 0x3d
    "*62",  // 0x3e
    "*63",  // 0x3f
    "*64",  // 0x40
    "A",  // 0x41
    "B",  // 0x42
    "C",  // 0x43
    "D",  // 0x44
    "E",  // 0x45
    "F",  // 0x46
    "G",  // 0x47
    "H",  // 0x48
    "I",  // 0x49
    "J",  // 0x4a
    "K",  // 0x4b
    "L",  // 0x4c
    "M",  // 0x4d
    "N",  // 0x4e
    "O",  // 0x4f
    "P",  // 0x50
    "Q",  // 0x51
    "R",  // 0x52
    "S",  // 0x53
    "T",  // 0x54
    "U",  // 0x55
    "V",  // 0x56
    "W",  // 0x57
    "X",  // 0x58
    "Y",  // 0x59
    "Z",  // 0x5a
    "LWin",  // 0x5b
    "RWin",  // 0x5c
    "App",  // 0x5d
    "*94",  // 0x5e
    "Sleep",  // 0x5f
    "Num0",  // 0x60
    "Num1",  // 0x61
    "Num2",  // 0x62
    "Num3",  // 0x63
    "Num4",  // 0x64
    "Num5",  // 0x65
    "Num6",  // 0x66
    "Num7",  // 0x67
    "Num8",  // 0x68
    "Num9",  // 0x69
    "Num*",  // 0x6a
    "Num+",  // 0x6b
    "Separator",  // 0x6c
    "Num-",  // 0x6d
    "Num.",  // 0x6e
    "Num/",  // 0x6f
    "F1",  // 0x70
    "F2",  // 0x71
    "F3",  // 0x72
    "F4",  // 0x73
    "F5",  // 0x74
    "F6",  // 0x75
    "F7",  // 0x76
    "F8",  // 0x77
    "F9",  // 0x78
    "F10",  // 0x79
    "F11",  // 0x7a
    "F12",  // 0x7b
    "F13",  // 0x7c
    "F14",  // 0x7d
    "F15",  // 0x7e
    "F16",  // 0x7f
    "F17",  // 0x80
    "F18",  // 0x81
    "F19",  // 0x82
    "F20",  // 0x83
    "F21",  // 0x84
    "F22",  // 0x85
    "F23",  // 0x86
    "F24",  // 0x87
    "*136",  // 0x88
    "*137",  // 0x89
    "*138",  // 0x8a
    "*139",  // 0x8b
    "*140",  // 0x8c
    "*141",  // 0x8d
    "*142",  // 0x8e
    "*143",  // 0x8f
    "NumLock",  // 0x90
    "Scroll",  // 0x91
    "*146",  // 0x92
    "*147",  // 0x93
    "*148",  // 0x94
    "*149",  // 0x95
    "*150",  // 0x96
    "*151",  // 0x97
    "*152",  // 0x98
    "*153",  // 0x99
    "*154",  // 0x9a
    "*155",  // 0x9b
    "*156",  // 0x9c
    "*157",  // 0x9d
    "*158",  // 0x9e
    "*159",  // 0x9f
    "*160",  // 0xa0
    "*161",  // 0xa1
    "*162",  // 0xa2
    "*163",  // 0xa3
    "*164",  // 0xa4
    "*165",  // 0xa5
    "*166",  // 0xa6
    "*167",  // 0xa7
    "*168",  // 0xa8
    "*169",  // 0xa9
    "*170",  // 0xaa
    "*171",  // 0xab
    "*172",  // 0xac
    "*173",  // 0xad
    "*174",  // 0xae
    "*175",  // 0xaf
    "*176",  // 0xb0
    "*177",  // 0xb1
    "*178",  // 0xb2
    "*179",  // 0xb3
    "*180",  // 0xb4
    "*181",  // 0xb5
    "*182",  // 0xb6
    "*183",  // 0xb7
    "*184",  // 0xb8
    "*185",  // 0xb9
    "OEM1",  // 0xba
    "PLUS",  // 0xbb
    "COMMA",  // 0xbc
    "MINUS",  // 0xbd
    "PERIOD",  // 0xbe
    "OEM2",  // 0xbf
    "OEM3",  // 0xc0
    "*193",  // 0xc1
    "*194",  // 0xc2
    "*195",  // 0xc3
    "*196",  // 0xc4
    "*197",  // 0xc5
    "*198",  // 0xc6
    "*199",  // 0xc7
    "*200",  // 0xc8
    "*201",  // 0xc9
    "*202",  // 0xca
    "*203",  // 0xcb
    "*204",  // 0xcc
    "*205",  // 0xcd
    "*206",  // 0xce
    "*207",  // 0xcf
    "*208",  // 0xd0
    "*209",  // 0xd1
    "*210",  // 0xd2
    "*211",  // 0xd3
    "*212",  // 0xd4
    "*213",  // 0xd5
    "*214",  // 0xd6
    "*215",  // 0xd7
    "*216",  // 0xd8
    "*217",  // 0xd9
    "*218",  // 0xda
    "OEM4",  // 0xdb
    "OEM5",  // 0xdc
    "OEM6",  // 0xdd
    "OEM7",  // 0xde
    "OEM8",  // 0xdf
    "*224",  // 0xe0
    "*225",  // 0xe1
    "OEM102",  // 0xe2
    "*227",  // 0xe3
    "*228",  // 0xe4
    "*229",  // 0xe5
    "*230",  // 0xe6
    "*231",  // 0xe7
    "*232",  // 0xe8
    "*233",  // 0xe9
    "*234",  // 0xea
    "*235",  // 0xeb
    "*236",  // 0xec
    "*237",  // 0xed
    "*238",  // 0xee
    "*239",  // 0xef
    "*240",  // 0xf0
    "*241",  // 0xf1
    "*242",  // 0xf2
    "*243",  // 0xf3
    "*244",  // 0xf4
    "*245",  // 0xf5
    "*246",  // 0xf6
    "*247",  // 0xf7
    "*248",  // 0xf8
    "*249",  // 0xf9
    "*250",  // 0xfa
    "*251",  // 0xfb
    "*252",  // 0xfc
    "*253",  // 0xfd
    "*254",  // 0xfe
    "*255",  // 0xff
};

void InitKeyboard()
{
    BYTE keys[256];
    GetKeyboardState(keys);
    for (int i = 0; i < 256; i++)
    {
        keys[i] &= 0x7f;
    }
    SetKeyboardState(keys);
}

void PadInf::setKeyState()
{
    unsigned bit = 1;
    unsigned keys = key;
    repeat = 0;
    slowRepeat = 0;
    longPress = 0;
    for (unsigned i = 0; i < KeyCount; i++, keys >>= 1, bit <<= 1)
    {
        if (keys & 1)
        {
            count[i]++;
            slowCount[i]++;
            held[i]++;
            if (count[i] >= 8)
            {
                longPress |= bit;
            }
            if (count[i] >= 26)
            {
                repeat |= bit;
                count[i] -= 8;
            }
            if (slowCount[i] >= 26)
            {
                slowRepeat |= bit;
                slowCount[i] -= 12;
            }
        }
        else
        {
            count[i] = 0;
            slowCount[i] = 0;
            held[i] = 0;
        }
    }
    press = (key ^ last) & key;
    release = (key ^ last) & ~key;
}

static unsigned GetButton(unsigned &keys, short button, unsigned bit, unsigned buttons)
{
    if (button < 0)
    {
        return 0;
    }
    unsigned mask = 1u << button;
    keys |= (buttons & mask) ? bit : 0;
    return (buttons & mask) ? bit : 0;
}

int InitJoystick()
{
    JOYINFOEX info = {};
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(JOYSTICKID1, &info) != JOYERR_NOERROR &&
        joyGetPosEx(JOYSTICKID2, &info) != JOYERR_NOERROR)
    {
        g_Mother.flags.joystickPresent = 0;
        return 1;
    }
    joyGetDevCaps(JOYSTICKID1, &joyCaps[0], sizeof(JOYCAPS));
    joyGetDevCaps(JOYSTICKID2, &joyCaps[1], sizeof(JOYCAPS));
    g_Mother.flags.joystickPresent = 1;
    return 0;
}

static unsigned GetJoystickState(int id)
{
    unsigned key = 0;
    PadInf *pad = &g_PadData[id];
    JOYINFOEX info = {};
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(id == 0 ? JOYSTICKID1 : JOYSTICKID2, &info) != JOYERR_NOERROR)
    {
        return key;
    }

    GetButton(key, 0, PAD_SHOT, info.dwButtons);
    GetButton(key, 1, PAD_SHOT, info.dwButtons);
    GetButton(key, 2, PAD_SHOT, info.dwButtons);
    GetButton(key, 3, PAD_SHOT, info.dwButtons);
    unsigned deadZone = (joyCaps[id].wXmax - joyCaps[id].wXmin) / 2 / 2;
    key |= info.dwXpos > (joyCaps[id].wXmin + joyCaps[id].wXmax) / 2 + deadZone ? PAD_RIGHT
                                                                                : 0;
    key |=
        info.dwXpos < (joyCaps[id].wXmin + joyCaps[id].wXmax) / 2 - deadZone ? PAD_LEFT : 0;
    deadZone = (joyCaps[id].wYmax - joyCaps[id].wYmin) / 2 / 2;
    key |=
        info.dwYpos > (joyCaps[id].wYmin + joyCaps[id].wYmax) / 2 + deadZone ? PAD_DOWN : 0;
    key |=
        info.dwYpos < (joyCaps[id].wYmin + joyCaps[id].wYmax) / 2 - deadZone ? PAD_UP : 0;
    pad->last = pad->key;
    pad->key = key;
    pad->setKeyState();
    return key;
}

unsigned GetJoyPad()
{
    g_PadData[2].last = g_PadData[2].key;
    GetJoystickState(0);
    GetJoystickState(1);
    unsigned key = 0;
    for (int i = 0; i < XUSER_MAX_COUNT; i++)
    {
        XINPUT_STATE state;
        DWORD result = XInputGetState(i, &state);
        if (result == ERROR_SUCCESS)
        {
            unsigned buttons = state.Gamepad.wButtons;
            if (state.Gamepad.bLeftTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                buttons |= PAD_XINPUT_LEFT_TRIGGER;
            }
            if (state.Gamepad.bRightTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                buttons |= PAD_XINPUT_RIGHT_TRIGGER;
            }
            if (state.Gamepad.sThumbLY >= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_UP;
            }
            if (state.Gamepad.sThumbLY <= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_DOWN;
            }
            if (state.Gamepad.sThumbLX >= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_RIGHT;
            }
            if (state.Gamepad.sThumbLX <= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_LEFT;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_UP)
            {
                key |= PAD_UP;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_DOWN)
            {
                key |= PAD_DOWN;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_LEFT)
            {
                key |= PAD_LEFT;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT)
            {
                key |= PAD_RIGHT;
            }
            if ((buttons & XINPUT_GAMEPAD_A) || (buttons & XINPUT_GAMEPAD_B) ||
                (buttons & XINPUT_GAMEPAD_X) || (buttons & XINPUT_GAMEPAD_Y))
            {
                key |= PAD_SHOT;
            }
        }
    }
    g_PadData[2].key = g_PadData[0].key | g_PadData[1].key | key;
    g_PadData[2].setKeyState();
    return g_PadData[2].key;
}

static unsigned GetButton(unsigned &keys, short button, unsigned bit, const BYTE *buttons)
{
    if (button < 0)
    {
        return 0;
    }
    keys |= (buttons[button] & 0x80) ? bit : 0;
    return (buttons[button] & 0x80) ? bit : 0;
}

InputInf::InputInf() noexcept
{
    DebugPrint("initialize InputInf\n");
    g_Input = this;
}

// XUSB controllers can also appear through DirectInput. Match the product ID once.
static BOOL IsXInputDevice(const GUID *product)
{
    IWbemLocator *locator = nullptr;
    IEnumWbemClassObject *enumerator = nullptr;
    IWbemClassObject *devices[20] = {nullptr};
    IWbemServices *services = nullptr;
    BSTR space = nullptr;
    BSTR idProperty = nullptr;
    BSTR className = nullptr;
    ULONG count = 0;
    bool found = false;
    UINT i = 0;
    VARIANT value;
    VariantInit(&value);
    HRESULT hr = CoInitialize(nullptr);
    bool initialized = SUCCEEDED(hr) ? true : false;

    hr = CoCreateInstance(__uuidof(WbemLocator), nullptr, CLSCTX_INPROC_SERVER,
                          __uuidof(IWbemLocator), reinterpret_cast<void **>(&locator));
    if (FAILED(hr) || !locator)
    {
        goto done;
    }

    space = SysAllocString(L"\\\\.\\root\\cimv2");
    if (!space)
    {
        goto done;
    }
    className = SysAllocString(L"Win32_PNPEntity");
    if (!className)
    {
        goto done;
    }
    idProperty = SysAllocString(L"DeviceID");
    if (!idProperty)
    {
        goto done;
    }
    hr = locator->ConnectServer(space, nullptr, nullptr, nullptr, 0, nullptr, nullptr,
                                &services);
    if (FAILED(hr) || !services)
    {
        goto done;
    }
    CoSetProxyBlanket(services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                      RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr,
                      EOAC_NONE);
    hr = services->CreateInstanceEnum(className, 0, nullptr, &enumerator);
    if (FAILED(hr) || !enumerator)
    {
        goto done;
    }

    for (;;)
    {
        hr = enumerator->Next(10000, _countof(devices), devices, &count);
        if (FAILED(hr))
        {
            goto done;
        }
        if (!count)
        {
            break;
        }

        for (i = 0; i < count; i++)
        {
            if (devices[i])
            {
                hr = devices[i]->Get(idProperty, 0, &value, nullptr, nullptr);
            }
            else
            {
                continue;
            }

            if (SUCCEEDED(hr) && value.vt == VT_BSTR && value.bstrVal &&
                wcsstr(value.bstrVal, L"IG_"))
            {
                unsigned pid = 0;
                unsigned vid = 0;
                auto vendor = wcsstr(value.bstrVal, L"VID_");
                if (vendor && swscanf_s(vendor, L"VID_%4X", &vid) != 1)
                {
                    vid = 0;
                }
                auto model = wcsstr(value.bstrVal, L"PID_");
                if (model && swscanf_s(model, L"PID_%4X", &pid) != 1)
                {
                    pid = 0;
                }
                DWORD pair = MAKELONG(vid, pid);
                if (pair == product->Data1)
                {
                    found = true;
                    goto done;
                }
            }
            SAFE_RELEASE(devices[i]);
        }
    }
done:
    if (space)
    {
        SysFreeString(space);
    }
    if (idProperty)
    {
        SysFreeString(idProperty);
    }
    if (className)
    {
        SysFreeString(className);
    }
    for (i = 0; i < _countof(devices); i++)
    {
        SAFE_RELEASE(devices[i]);
    }
    SAFE_RELEASE(enumerator);
    SAFE_RELEASE(locator);
    SAFE_RELEASE(services);
    if (initialized)
    {
        CoUninitialize();
    }
    return found;
}

static BOOL CALLBACK EnumJoystick(const DIDEVICEINSTANCE *info, void *)
{
    HRESULT result;
    if (IsXInputDevice(&info->guidProduct))
    {
        return DIENUM_CONTINUE;
    }
    for (int i = 0; i < 4; i++)
    {
        if (!g_Input->getJoystick(i))
        {
            result = g_Input->getDirectInput()->CreateDevice(
                info->guidInstance, g_Input->getJoystickAddress(i), nullptr);
            return DIENUM_CONTINUE;
        }
    }
    return DIENUM_STOP;
}

static BOOL CALLBACK EnumAxes(const DIDEVICEOBJECTINSTANCE *object, void *)
{
    DIPROPRANGE range = {};
    if (object->dwType & DIDFT_AXIS)
    {
        range.diph.dwSize = sizeof(range);
        range.diph.dwHeaderSize = sizeof(range.diph);
        range.diph.dwHow = DIPH_BYID;
        range.diph.dwObj = object->dwType;
        range.lMin = -1000;
        range.lMax = 1000;
        auto joystick = currentJoystick;
        if (FAILED(joystick->SetProperty(DIPROP_RANGE, &range.diph)))
        {
            return DIENUM_STOP;
        }
    }
    return DIENUM_CONTINUE;
}

int InputInf::InitDInput()
{
    HINSTANCE instance = g_Main.getInstance();
    HRESULT hr = DirectInput8Create(instance, DIRECTINPUT_VERSION, IID_IDirectInput8,
                                    getDirectInputAddress(), nullptr);
    if (FAILED(hr))
    {
        SetDirectInput(nullptr);
        g_Log.addLog("DirectInput が使用できません\r\n");
        return -1;
    }
    if (FAILED(getDirectInput()->CreateDevice(GUID_SysKeyboard, &keyboard, nullptr)))
    {
        ReleaseDirectInput();
        g_Log.addLog("DirectInput が使用できません\r\n");
        return -1;
    }
    if (FAILED(keyboard->SetDataFormat(&c_dfDIKeyboard)))
    {
        SAFE_RELEASE(keyboard);
        ReleaseDirectInput();
        g_Log.addLog("DirectInput SetDataFormat が使用できません\r\n");
        return -1;
    }
    hr = keyboard->SetCooperativeLevel(
        g_Main.getWindow(), DISCL_NONEXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY);
    if (FAILED(hr))
    {
        SAFE_RELEASE(keyboard);
        ReleaseDirectInput();
        g_Log.addLog("DirectInput SetCooperativeLevel が使用できません\r\n");
        return -1;
    }
    keyboard->Acquire();
    g_Log.addLog("DirectInput は正常に初期化されました\r\n");
    getDirectInput()->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumJoystick, nullptr,
                                  DIEDFL_ATTACHEDONLY);
    for (int i = 0; i < 4; i++)
    {
        if (joysticks[i])
        {
            currentJoystick = joysticks[i];
            joysticks[i]->EnumObjects(EnumAxes, nullptr, DIDFT_ALL);
            devices[deviceCount].initDirectInput(i, deviceCount);
            deviceCount++;
        }
    }
    return 0;
}

void PadSourceInf::initDirectInput(int n, int index)
{
    LPDIRECTINPUTDEVICE8 padDevice = g_Input->getJoystick(n);
    if (padDevice)
    {
        padDevice->SetDataFormat(&c_dfDIJoystick2);
        padDevice->SetCooperativeLevel(g_Main.getWindow(),
                                       DISCL_NONEXCLUSIVE | DISCL_BACKGROUND);
        g_Mother.inputCaps.dwSize = sizeof(DIDEVCAPS);
        padDevice->GetCapabilities(&g_Mother.inputCaps);
        device = padDevice;
        padDevice->EnumObjects(EnumAxes, nullptr, DIDFT_ALL);
        g_Log.addLog("有効なパッドを発見しました\r\n");
        type = PAD_DINPUT;
        port = -1;
        id = index;
    }
}

int InputInf::InitXInput()
{
    int count = 0;
    for (int i = 0; i < XUSER_MAX_COUNT; i++)
    {
        XINPUT_STATE state;
        ZeroMemory(&state, sizeof(state));
        DWORD result = XInputGetState(i, &state);
        if (result == ERROR_SUCCESS)
        {
            devices[deviceCount].initXInput(i, deviceCount);
            deviceCount++;
            count++;
        }
    }
    return count;
}

int InputInf::Init()
{
    DebugPrint("start InputInf\n");
    frame = 0;
    for (int i = 0; i < 2; i++)
    {
        keys[i].pad = g_Mother.config.keys[i].pad;
        keys[i].xinput = g_Mother.config.keys[i].xinput;
        keys[i].keyboard = g_Mother.config.keys[i].keyboard;
    }
    InitDevices();
    for (int i = 0; i < 4; i++)
    {
        g_Pad[i] = &g_PadData[i];
    }
    return 0;
}

InputInf::~InputInf()
{
    DebugPrint("shutdown InputInf\n");
    g_Func->deleteFunc(calc);
    FinishInput();
    g_Input = nullptr;
}

InputInf *InputInf::start()
{
    InputInf *p = NEW_OBJECT(InputInf);
    if (!p)
    {
        return nullptr;
    }
    if (p->Init())
    {
        goto error;
    }
    g_Input = p;
    return p;
error:
    if (p)
    {
        DELETE_OBJECT(p);
    }
    return nullptr;
}

void InputInf::end(void *input)
{
    InputInf *p = static_cast<InputInf *>(input);
    if (p)
    {
        DELETE_OBJECT(p);
    }
}

int InputInf::InitDevices()
{
    FinishInput();
    std::lock_guard lock(g_Mutex.getMutex(LOCK_INPUT));
    deviceCount = 0;
    devices[deviceCount].initKeyboard(deviceCount);
    deviceCount++;
    InitDInput();
    InitXInput();
    DebugPrint("Pad Num : %d\n", deviceCount);

    selected[0] = g_Mother.config.device[0];
    selected[1] = -1;
    if (selected[0] >= deviceCount)
    {
        selected[0] = 0;
    }
    if (selected[0] < 1)
    {
        if (selected[1] == 1)
        {
            if (deviceCount > 2)
            {
                selected[0] = 2;
            }
        }
        else
        {
            if (deviceCount > 1)
            {
                selected[0] = 1;
            }
        }
    }
    g_Mother.config.device[0] = selected[0];
    return 0;
}

void InputInf::ReleaseDirectInput()
{
    SAFE_RELEASE(directInput);
}

int InputInf::FinishInput()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_INPUT));
    deviceCount = 0;
    for (int i = 0; i < 12; i++)
    {
        devices[i].Reset();
    }

    if (keyboard)
    {
        DebugPrint("DirectInput Release\n");
        keyboard->Unacquire();
        SAFE_RELEASE(keyboard);
    }
    for (int i = 0; i < 4; i++)
    {
        if (joysticks[i])
        {
            DebugPrint("DirectInput(Pad) Release\n");
            joysticks[i]->Unacquire();
            SAFE_RELEASE(joysticks[i]);
        }
    }
    DebugPrint("DirectInput Device Release\n");
    ReleaseDirectInput();
    return 0;
}

int InputInf::Calc()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_INPUT));
    for (int i = 0; i < 4; i++)
    {
        g_PadDataBackup[i] = g_PadData[i];
    }
    for (int i = 0; i < deviceCount; i++)
    {
        devices[i].read();
    }

    for (int i = 0; i < 4; i++)
    {
        if (!g_PadData[i].masked)
        {
            g_PadData[i].last = g_PadData[i].key;
        }
        else
        {
            g_PadData[i].last = g_PadData[i].key & 0x03ef0300;
        }
    }
    if (!g_PadData[0].masked)
    {
        g_PadData[0].key = getPad(selected[0])->key;
    }
    else
    {
        g_PadData[0].key = getPad(selected[0])->key & 0x03ef0300;
    }

    g_PadData[3].key = 0;
    for (int i = 0; i < deviceCount; i++)
    {
        if (i >= 1)
        {
            g_PadData[3].key |= getPad(i)->key;
        }
    }
    g_PadData[3].lastDevice = lastDevice;
    selected[2] = lastDevice;
    g_PadData[2].key = getPad(0)->key | g_PadData[3].key;
    g_PadData[0].key = getPad(0)->key | g_PadData[3].key;
    for (int i = 0; i < 4; i++)
    {
        g_PadData[i].setKeyState();
    }
    frame++;
    return FUNC_NEXT;
}

unsigned PadSourceInf::read()
{
    unsigned key = 0;
    unsigned oldKey = 0;
    std::memset(state, 0, sizeof(state));
    std::lock_guard lock(g_Mutex.getMutex(LOCK_INPUT));
    int player = g_Input->getSelectedDevice(1) == id ? 1 : 0;
    auto cfg = g_Input->getConfig(player);

    switch (type)
    {
    case PAD_KEYBOARD:
        if (g_Main.active)
        {
            GetKeyboardState(state);
            if (oldKey != key)
            {
                g_Input->SetLastDevice(type);
            }
            switch (type)
            {
            case PAD_KEYBOARD:
                key |= state[cfg->keyboard.up] & 0x80 ? PAD_UP : 0;
                key |= state[cfg->keyboard.down] & 0x80 ? PAD_DOWN : 0;
                key |= state[cfg->keyboard.left] & 0x80 ? PAD_LEFT : 0;
                key |= state[cfg->keyboard.right] & 0x80 ? PAD_RIGHT : 0;
                key |= state[cfg->keyboard.shot] & 0x80 ? PAD_SHOT : 0;
                key |= state[cfg->keyboard.bomb] & 0x80 ? PAD_BOMB : 0;
                key |= state[cfg->keyboard.slow] & 0x80 ? PAD_SLOW : 0;
                key |= state[cfg->keyboard.pause] & 0x80 ? PAD_PAUSE : 0;
                key |= state[VK_RETURN] & 0x80 ? PAD_OK : 0;
                key |= state[VK_HOME] & 0x80 ? PAD_CAPTURE : 0;
                key |= state['P'] & 0x80 ? PAD_CAPTURE : 0;
                key |= state[VK_END] & 0x80 ? PAD_RETRY : 0;
                key |= state['R'] & 0x80 ? PAD_RETRY : 0;
                key |= state[VK_NUMPAD8] & 0x80 ? PAD_UP : 0;
                key |= state[VK_NUMPAD2] & 0x80 ? PAD_DOWN : 0;
                key |= state[VK_NUMPAD4] & 0x80 ? PAD_LEFT : 0;
                key |= state[VK_NUMPAD6] & 0x80 ? PAD_RIGHT : 0;
                key |= state[VK_NUMPAD7] & 0x80 ? PAD_UP | PAD_LEFT : 0;
                key |= state[VK_NUMPAD9] & 0x80 ? PAD_UP | PAD_RIGHT : 0;
                key |= state[VK_NUMPAD1] & 0x80 ? PAD_DOWN | PAD_LEFT : 0;
                key |= state[VK_NUMPAD3] & 0x80 ? PAD_DOWN | PAD_RIGHT : 0;
            }
        }
        break;

    case PAD_XINPUT: {
        XINPUT_STATE xstate;
        ZeroMemory(&xstate, sizeof(xstate));
        DWORD result = XInputGetState(port, &xstate);
        if (result == ERROR_SUCCESS)
        {
            unsigned buttons = xstate.Gamepad.wButtons;
            if (xstate.Gamepad.bLeftTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                buttons |= PAD_XINPUT_LEFT_TRIGGER;
            }
            if (xstate.Gamepad.bRightTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                buttons |= PAD_XINPUT_RIGHT_TRIGGER;
            }
            if (xstate.Gamepad.sThumbLY >= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_UP;
            }
            if (xstate.Gamepad.sThumbLY <= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_DOWN;
            }
            if (xstate.Gamepad.sThumbLX >= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_RIGHT;
            }
            if (xstate.Gamepad.sThumbLX <= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
            {
                buttons |= XINPUT_GAMEPAD_DPAD_LEFT;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_UP)
            {
                key |= PAD_UP;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_DOWN)
            {
                key |= PAD_DOWN;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_LEFT)
            {
                key |= PAD_LEFT;
            }
            if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT)
            {
                key |= PAD_RIGHT;
            }
            if (buttons & g_XInputButtons[cfg->xinput.shot])
            {
                key |= PAD_SHOT;
            }
            if (buttons & g_XInputButtons[cfg->xinput.bomb])
            {
                key |= PAD_BOMB;
            }
            if (buttons & g_XInputButtons[cfg->xinput.slow])
            {
                key |= PAD_SLOW;
            }
            if (buttons & g_XInputButtons[cfg->xinput.pause])
            {
                key |= PAD_PAUSE;
            }

            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_A)
            {
                state[0] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_B)
            {
                state[1] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_X)
            {
                state[2] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_Y)
            {
                state[3] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB)
            {
                state[8] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
            {
                state[9] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER)
            {
                state[4] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER)
            {
                state[5] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_START)
            {
                state[10] = 0x80;
            }
            if (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_BACK)
            {
                state[11] = 0x80;
            }
            if (xstate.Gamepad.bLeftTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                state[6] = 0x80;
            }
            if (xstate.Gamepad.bRightTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            {
                state[7] = 0x80;
            }
            if (oldKey != key)
            {
                g_Input->SetLastDevice(type);
            }
        }
        break;
    }
    case PAD_DINPUT: {
        oldKey = key;
        HRESULT hr = device->Poll();
        if (FAILED(hr))
        {
            int retry = 0;
            hr = device->Acquire();
            while (hr == DIERR_INPUTLOST)
            {
                hr = device->Acquire();
                retry++;
                if (retry >= 400)
                {
                    return key;
                }
            }
            return key;
        }

        DIJOYSTATE2 joystick = {};
        hr = device->GetDeviceState(sizeof(joystick), &joystick);
        if (FAILED(hr))
        {
            return key;
        }
        GetButton(key, cfg->pad.shot, PAD_SHOT, joystick.rgbButtons);
        GetButton(key, cfg->pad.bomb, PAD_BOMB, joystick.rgbButtons);
        GetButton(key, cfg->pad.pause, PAD_PAUSE, joystick.rgbButtons);
        GetButton(key, cfg->pad.slow, PAD_SLOW, joystick.rgbButtons);
        key |= joystick.lX > g_Mother.config.deadZoneX ? PAD_RIGHT : 0;
        key |= joystick.lX < -g_Mother.config.deadZoneX ? PAD_LEFT : 0;
        key |= joystick.lY > g_Mother.config.deadZoneY ? PAD_DOWN : 0;
        key |= joystick.lY < -g_Mother.config.deadZoneY ? PAD_UP : 0;
        for (int i = 0; i < 32; i++)
        {
            if (joystick.rgbButtons[i])
            {
                state[i] = 0x80;
            }
        }
        if (oldKey != key)
        {
            g_Input->SetLastDevice(type);
        }
    }
    }
    pad.last = pad.key;
    pad.key = key;
    pad.setKeyState();
    return key;
}

const char *getKeyName(DeviceType type, int button)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_INPUT));
    switch (type)
    {
    case PAD_XINPUT:
        if (button < int(_countof(xButtonNames)))
        {
            return xButtonNames[button];
        }
        [[fallthrough]];
    case PAD_KEYBOARD:
        if (button < int(_countof(keyNames)))
        {
            return keyNames[button];
        }
    }
    sprintf_s(buttonName, sizeof(buttonName), "Button %d", button);
    return buttonName;
}