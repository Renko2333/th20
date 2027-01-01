#pragma once
#include "config.h"
#include <windows.h>
#include <d3d9.h>

#define FRAME_RATE 60.0
#define FRAME_INTERVAL (1.0 / FRAME_RATE)

#define SCREEN_640 0
#define SCREEN_960 1
#define SCREEN_1280 2
#define SCREEN_1920 3
#define SCREEN_2560 4
#define SCREEN_DESKTOP 5

#define SCREEN_WIDTH 640.0f
#define SCREEN_HEIGHT 480.0f
#define FIELD_WIDTH 384.0f
#define FIELD_HEIGHT 448.0f
#define FIELD_LEFT ((SCREEN_WIDTH - FIELD_WIDTH) / 2)
#define FIELD_CENTER_X (FIELD_LEFT + FIELD_WIDTH / 2)

// The render offset and the game-over capture use a fixed left edge.
#define FIELD_OFFSET_X 32
#define FIELD_TOP 16
#define FIELD_MARGIN 32.0f

// Release logging keeps the call sites and returns without writing.
inline void DebugPrint(const char *, ...) {}

enum DisplayDialogState : unsigned {
    DISPLAY_PLAY, DISPLAY_CANCEL, DISPLAY_SELECT
};

struct mainFlag {
    unsigned running : 1 = 0;
    unsigned displayChanged : 1 = 0;
    unsigned autoPresent : 1 = 0;
    DisplayDialogState dialogState : 2 = DISPLAY_PLAY;
    unsigned bit5 : 1 = 0;
    unsigned disableCapture : 1 = 0;
    unsigned painted : 1 = 0;
};

#define FRAME_WAIT_DEFAULT 0
#define FRAME_WAIT_MENU 1
#define FRAME_WAIT_GAME 2
#define FRAME_WAIT_SHORT 3
#define FRAME_WAIT_COUNT 4

struct FrameWaitInf {
    int limit = 0;
    int wait = 0;
    int count = 0;
    void init(int value) {
        limit = value;
        wait = value;
        count = 0;
    }
};

class MainInf {
public:
    MainInf() noexcept {}
    HWND window = nullptr;
    HWND dialog = nullptr;
    int quit = 0;
    HINSTANCE instance = nullptr;
    int baseWidth = 0;
    int baseHeight = 0;
    int fieldWidth = 0;
    int fieldHeight = 0;
    int originX = 0;
    int originY = 0;
    int fieldLeft[2] = {};
    int fieldTop[2] = {};
    int centerX[2] = {};
    int centerY[2] = {};
    int scaledLeft[2] = {};
    int scaledTop[2] = {};
    int screenCenter = 0;
    int screenTop = 0;
    int scaledCenter = 0;
    int scaledScreenTop = 0;
    bool active = false;
    bool inactive = false;
    int state6c = 0;
    signed char calcCount = 0;
    LARGE_INTEGER frequency = {};
    LARGE_INTEGER start = {};
    bool state88 = false;
    char dataPath[4096] = {};
    char path[4096] = {};
    unsigned char screensaver = 0;
    unsigned char lowPower = 0;
    unsigned char powerOff = 0;
    DisplayMode display = FULL_1280;
    mainFlag flags;
    int displayWait = 0;
    double time2098 = 0;
    int width = 0;
    int height = 0;
    int windowWidth = 0;
    int windowHeight = 0;
    DWORD desktopWidth = 0;
    DWORD desktopHeight = 0;
    int backBufferWidth = 0;
    int backBufferHeight = 0;
    float scale = 0;
    double frameTime = 0;
    double previousFrame = 0;
    double updateTime = 0;
    double timeOffset = 0;
    double presentEnd = 0;
    double presentStart = 0;
    int state20f8 = 0;
    int remaining = 0;
    int waitIndex = FRAME_WAIT_DEFAULT;
    FrameWaitInf waits[FRAME_WAIT_COUNT];

    double getTime();
    HWND getDialog() { return dialog; }
    HWND getWindow() { return window; }
    void setWindow(HWND h) { window = h; }
    void setDialog(HWND handle) { dialog = handle; }
    HINSTANCE getInstance() { return instance; }
    void setAbort() { quit = -2; }
    int isDisplayChanged() { return flags.displayChanged; }
    void setDisplayChanged(int value) { flags.displayChanged = value; }
    void setCalcCount(signed char value) { calcCount = value; }
    void setDisplayWait(int value) { displayWait = value; }
    int getDisplayWait() { return displayWait; }
    void addDisplayWait(int value) { displayWait += value; }
    int SystemInit();
    void SystemFinish();
    int initWindow(HINSTANCE instance);
    int d3dInitDevice();
    int MainLoopAuto();
    int MainLoopVSync();
    int MainLoopTimer();
    void BeforePresent();
    void Blit();
    void BlitSync();
    void AutoPresent();
    int EndFrame() { return 0; }
    FrameWaitInf &getActiveWait() { return waits[waitIndex]; }
    void setWindowMode(DisplayMode mode) { display = mode; }
    DisplayMode getWindowMode() { return display; }
    void setWindowSize(int autoScale);
    void setWidth(int x) { baseWidth = x; }
    void setHeight(int y) { baseHeight = y; }
    void setMainWidth(int x) { fieldWidth = x; }
    void setMainHeight(int y) { fieldHeight = y; }
    int getMainWidth() { return fieldWidth; }
    int getMainHeight() { return fieldHeight; }
    int getWidth() { return baseWidth; }
    int getHeight() { return baseHeight; }
    void setOffsetX(int x) { originX = x; }
    void setOffsetY(int y) { originY = y; }
    int getOffsetX() { return originX; }
    int getOffsetY() { return originY; }
    int getPlayCenterX(int i) { return centerX[i]; }
    int getPlayCenterY(int i) { return centerY[i]; }
    int getScreenWidth() { return width; }
    int getScreenHeight() { return height; }
    int getScreenCenter() { return screenCenter; }
    int getScreenTop() { return screenTop; }
    int getScreenCenterScaled() { return scaledCenter; }
    int getScreenTopScaled() { return scaledScreenTop; }
    float getWindowScale() { return scale; }
    void setMainXBase(int i, int x) { fieldLeft[i] = x; }
    void setMainYBase(int i, int y) { fieldTop[i] = y; }
    void setMainX(int i, int x) { scaledLeft[i] = x; }
    void setMainY(int i, int y) { scaledTop[i] = y; }
    void setPlayCenterX(int i, int x) { centerX[i] = x; }
    void setPlayCenterY(int i, int y) { centerY[i] = y; }
    void setScreenCenter(int x) { screenCenter = x; }
    void setScreenTop(int y) { screenTop = y; }
    void setScreenCenterScaled(int x) { scaledCenter = x; }
    void setScreenTopScaled(int y) { scaledScreenTop = y; }
};

extern MainInf g_Main;
int isJapanese();
int checkInstance(HINSTANCE instance);
const char *getDisplayAdapterName(int index);
void SaveDisplaySettings();
void ShowDisplayDialog(HINSTANCE instance);
int d3dCreate();
int createDevice(D3DPRESENT_PARAMETERS *present);
int d3dResetDevice(int reset);
void ResetRenderState();
void SwitchToGameWindow(HWND window);
LRESULT CALLBACK procWindow(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterJoystick(HWND window);
INT_PTR CALLBACK SelectDisplayProc(HWND window, UINT msg, WPARAM wParam, LPARAM lParam);
