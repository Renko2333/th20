#include "core/stdafx.h"
#include <winrt/base.h>
#include <filesystem>
#include <mmsystem.h>
#include <winnls32.h>
#include <cfenv>
#include <cstring>
#include <cstdio>
#include "thread.h"
#include "pad.h"
#include "memory.h"
#include "log.h"
#include "sound.h"
#include "filectrl.h"
#include "grpfont.h"
#include "../game/fps.h"
#include "../resource.h"
#include "../game/mother.h"

MainInf g_Main;
static HANDLE instanceMutex;

static int displayControls[DISPLAY_MODE_COUNT] = {
    IDC_FULL640,
    IDC_FULL960,
    IDC_FULL1280,
    IDC_WINDOW640,
    IDC_WINDOW960,
    IDC_WINDOW1280,
    IDC_WINDOW1920,
    IDC_WINDOW2560,
    IDC_DOT,
    IDC_BORDERLESS
};

static int deviceSizes[][2] = {
    {640, 480},
    {960, 720},
    {1024, 768},
    {1152, 864},
    {1280, 960},
    {1280, 1024},
    {1600, 1024},
    {1600, 1200},
    {1920, 1080},
    {1920, 1200},
    {1920, 1440},
    {2048, 1152},
    {2048, 1536},
    {2560, 1440},
    {2560, 1600},
    {3840, 2160}
};

static int displaySizes[DISPLAY_MODE_COUNT] = {SCREEN_640, SCREEN_960, SCREEN_1280, SCREEN_640, SCREEN_960, SCREEN_1280, SCREEN_1920, SCREEN_2560, SCREEN_DESKTOP, SCREEN_DESKTOP};

static int dialogOrder[DISPLAY_MODE_COUNT] = {
    IDC_DOT,
    IDC_BORDERLESS,
    IDC_FULL1280,
    IDC_FULL960,
    IDC_FULL640,
    IDC_WINDOW2560,
    IDC_WINDOW1920,
    IDC_WINDOW1280,
    IDC_WINDOW960,
    IDC_WINDOW640
};

void SwitchToGameWindow(HWND window)
{
    SetForegroundWindow(window);
}

int isJapanese()
{
    LCID locale = GetUserDefaultLCID();
    return locale == 0x0411;
}

void SaveDisplaySettings()
{
    if (IsDlgButtonChecked(g_Main.getDialog(), IDC_ASK_STARTUP) == BST_CHECKED)
    {
        g_Mother.config.flags.askOnStartup = 1;
    }
    else
    {
        g_Mother.config.flags.askOnStartup = 0;
    }

    for (int i = 0; i < DISPLAY_MODE_COUNT; i++)
    {
        if (IsDlgButtonChecked(g_Main.getDialog(), displayControls[i]) == BST_CHECKED)
        {
            g_Mother.config.displayMode = DisplayMode(i);
            g_Mother.config.sizeIndex = static_cast<unsigned char>(displaySizes[i]);
            break;
        }
    }
}

void RegisterJoystick(HWND window)
{
    RAWINPUTDEVICE device;
    device.usUsagePage = 1;
    device.usUsage = 4;
    device.dwFlags = RIDEV_INPUTSINK;
    device.hwndTarget = window;
    RegisterRawInputDevices(&device, 1, sizeof(device));
}

// The startup call immediately before font creation has no observable side effects.
int InitBeforeFonts()
{
    return -1;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    int result = 0;
    MSG message;

    g_Main.instance = instance;
    g_Main.state6c = 0;
    timeBeginPeriod(1);
    std::fesetround(FE_TONEAREST);
    g_Mutex.init();
    g_Memory = new MemoryCtrlInf;
    debug_memory_resource resource;
    std::pmr::set_default_resource(&resource);
    g_Log.addLog("東方動作記録 --------------------------------------------- \r\n");

    if (checkInstance(instance) == -1)
    {
        goto shutdown;
    }
    g_Mother.SetInstance(instance);
    if (g_Main.SystemInit())
    {
        g_Log.addLogError("セーブデータが保存できません\r\n");
        goto shutdown;
    }
    if (g_Mother.loadConfig("th20.cfg"))
    {
        goto shutdown;
    }
    InitJoystick();
    InitKeyboard();
    ShowDisplayDialog(instance);
    if (g_Main.flags.dialogState)
    {
        goto shutdown;
    }
    g_Main.display = g_Mother.config.displayMode;
    InitBeforeFonts();
    setupFonts();

restart:
    if (d3dCreate())
    {
        goto shutdown;
    }
    if (g_Main.initWindow(instance))
    {
        goto shutdown;
    }
    if (g_Main.d3dInitDevice())
    {
        goto shutdown;
    }
    g_Func = NEW_OBJECT(FuncCtrlInf);
    g_Sprt = NEW_OBJECT(SprtCtrlInf);
    if (!g_Mother.IsWindowed() || g_Mother.isWindowBorderless()) {
        WINNLSEnableIME(nullptr, FALSE);
        do {} while (ShowCursor(FALSE) >= 0);
        SetCursor(nullptr);
    }
    g_Main.timeOffset = 0;
    g_Main.updateTime = g_Main.getTime();
    g_Main.frameTime = g_Main.updateTime;
    g_Main.previousFrame = g_Main.frameTime;
    g_Main.presentStart = g_Main.getTime();
    g_Main.presentEnd = g_Main.presentStart;
    SwitchToGameWindow(g_Main.window);
    result = startMother();
    if (result) {
        if (result == -1)
            goto finish;
        else {
            result = 2;
            goto finish;
        }
    }

    result = 0;
    g_Main.setCalcCount(-4);
    g_Main.flags.running = 1;
    while (!g_Main.quit) {
        if (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessage(&message);
        } else {
            if (!g_Mother.GetDevice())
                continue;
            HRESULT hr = g_Mother.GetDevice()->TestCooperativeLevel();
            if (hr == D3D_OK) {
                if (g_Main.isDisplayChanged())
                    goto reset;
                if (g_Main.flags.autoPresent) {
                    result = g_Main.MainLoopAuto();
                    if (result)
                        goto finish;
                } else if (g_Mother.present.PresentationInterval == D3DPRESENT_INTERVAL_ONE &&
                           !g_Mother.config.frameSkip) {
                    result = g_Main.MainLoopVSync();
                    if (result)
                        goto finish;
                } else {
                    result = g_Main.MainLoopTimer();
                    if (result)
                        goto finish;
                }
                g_Mother.flags.deviceReset = 0;
            } else if (hr == D3DERR_DEVICENOTRESET) {
reset:
                g_Main.setDisplayWait(10);
                if (g_Main.isDisplayChanged()) {
                    if (g_Main.getWindowMode() <= FULL_1280) {
                        GetWindowRect(g_Main.window, &g_Mother.windowRect);
                        g_Mother.present.Windowed = FALSE;
                        if (g_Mother.config.colorFormat == DISPLAY_32BIT)
                            g_Mother.present.BackBufferFormat = D3DFMT_A8R8G8B8;
                        else
                            g_Mother.present.BackBufferFormat = D3DFMT_R5G6B5;
                    } else {
                        g_Mother.present.BackBufferFormat = g_Mother.desktopMode.Format;
                        g_Mother.present.FullScreen_RefreshRateInHz = 0;
                        g_Mother.present.Windowed = TRUE;
                    }
                    g_Main.setWindowSize(0);
                }
                g_Mother.releaseSurfaces();
                g_Sprt->resetTextures();
                if (d3dResetDevice(1))
                    goto finish;
                ResetRenderState();
                g_Sprt->reloadTextures();
                g_Mother.stateB2c = 3;
                g_Mother.flags.deviceReset = 1;
                if (g_Main.isDisplayChanged()) {
                    g_Mother.initRenderOffset();
                    if (g_Main.getWindowMode() == BORDERLESS_DOT || g_Main.getWindowMode() == BORDERLESS_MAX) {
                        SetWindowLong(g_Main.window, GWL_STYLE, 0);
                        ShowWindow(g_Main.window, SW_SHOW);
                        int width = g_Main.windowWidth;
                        int height = g_Main.windowHeight;
                        DebugPrint("%d, %d\n", width, height);
                        SetWindowPos(g_Main.window, nullptr, 0, 0, width, height, SWP_SHOWWINDOW);
                        WINNLSEnableIME(nullptr, FALSE);
                        do {} while (ShowCursor(FALSE) >= 0);
                        SetCursor(nullptr);
                        g_Main.inactive = false;
                    } else if (g_Main.getWindowMode() == WINDOW_640) {
                        SetWindowLong(g_Main.window, GWL_STYLE,
                                      WS_VISIBLE | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
                        int width = g_Main.windowWidth + GetSystemMetrics(SM_CXDLGFRAME) * 2;
                        int height = g_Main.windowHeight + GetSystemMetrics(SM_CYDLGFRAME) * 2 +
                                     GetSystemMetrics(SM_CYCAPTION);
                        SetWindowPos(g_Main.window, nullptr, g_Mother.windowRect.left, g_Mother.windowRect.top,
                                     width, height, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
                        ShowWindow(g_Main.window, SW_SHOWNORMAL);
                        WINNLSEnableIME(nullptr, TRUE);
                        do {} while (ShowCursor(TRUE) < 0);
                    } else {
                        int width = g_Main.width;
                        int height = g_Main.height;
                        SetWindowLong(g_Main.window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
                        SetWindowPos(g_Main.window, nullptr, 0, 0, width, height, SWP_FRAMECHANGED);
                        WINNLSEnableIME(nullptr, FALSE);
                        do {} while (ShowCursor(FALSE) >= 0);
                        SetCursor(nullptr);
                        g_Main.inactive = false;
                    }
                }
                GetWindowRect(g_Main.window, &g_Mother.windowRect);
                g_Mother.initSurfaces();
                g_Main.setDisplayChanged(0);
            }
        }
    }

finish:
    g_Mother.config.displayMode = g_Main.getWindowMode();
    if (g_Mother.config.displayMode >= WINDOW_640) {
        GetWindowRect(g_Main.window, &g_Mother.windowRect);
        g_Mother.config.windowX = g_Mother.windowRect.left;
        g_Mother.config.windowY = g_Mother.windowRect.top;
    }
    motherEnd(&g_Mother);
    DELETE_OBJECT(g_Func);
shutdown:
    g_Sound.End();
    DELETE_OBJECT(g_Sprt);
    if (g_Mother.renderSurface) {
        g_Mother.renderSurface->Release();
        g_Mother.renderSurface = nullptr;
    }
    if (g_Mother.compositeSurface) {
        g_Mother.compositeSurface->Release();
        g_Mother.compositeSurface = nullptr;
    }
    if (g_Mother.backBuffer) {
        g_Mother.backBuffer->Release();
        g_Mother.backBuffer = nullptr;
    }
    g_Mother.ReleaseDevice();
    g_Mother.ReleaseD3D();
    if (g_Main.window) {
        ShowWindow(g_Main.window, SW_HIDE);
        DestroyWindow(g_Main.window);
        g_Main.window = nullptr;
    }
    do {} while (ShowCursor(TRUE) < 0);
    if (result == 2) {
        g_Log.Clear();
        g_Log.addLog("再起動を要するオプションが変更されたので再起動します\r\n");
        if (!g_Mother.IsWindowed())
            WINNLSEnableIME(nullptr, TRUE);
        int i = 0;
        while (i < 60) {
            if (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&message);
                DispatchMessage(&message);
            }
            ++i;
        }
        g_Mother.flags.closing = 0;
        goto restart;
    }
    g_Mother.config.Save();
    timeEndPeriod(1);
    {
        char path[4096];
        strcpy_s(path, sizeof(path), g_Main.dataPath);
        strcat_s(path, sizeof(path), "log.txt");
        g_Log.Finish();
    }
    g_Main.SystemFinish();
    delete g_Memory;
    g_Mutex.finish();
    return 0;
}

int ConfigInf::Save()
{
    std::filesystem::path path(g_Main.dataPath);
    path /= "th20.cfg";
    std::string file = path.string();
    const char *name = file.c_str();
    return fileSave(name, this, sizeof(ConfigInf));
}

int MainInf::SystemInit()
{
    SystemParametersInfo(SPI_GETSCREENSAVEACTIVE, 0, &g_Main.screensaver, 0);
    SystemParametersInfo(SPI_GETLOWPOWERACTIVE, 0, &g_Main.lowPower, 0);
    SystemParametersInfo(SPI_GETPOWEROFFACTIVE, 0, &g_Main.powerOff, 0);
    SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, FALSE, nullptr, SPIF_SENDCHANGE);
    SystemParametersInfo(SPI_SETLOWPOWERACTIVE, FALSE, nullptr, SPIF_SENDCHANGE);
    SystemParametersInfo(SPI_SETPOWEROFFACTIVE, FALSE, nullptr, SPIF_SENDCHANGE);
    QueryPerformanceFrequency(&g_Main.frequency);
    QueryPerformanceCounter(&g_Main.start);
    wchar_t buffer[4096];
    std::string file;
    std::filesystem::path dir;
    const char *name;
    GetEnvironmentVariable(L"APPDATA", buffer, 4096);
    WideCharToMultiByte(932, 0, buffer, -1, dataPath, MAX_PATH, nullptr, nullptr);
    if (buffer[0]) {
        dir = g_Main.dataPath;
        dir /= "ShanghaiAlice";
        std::filesystem::create_directory(dir);
        dir /= "th20";
        std::filesystem::create_directory(dir);
        file = dir.string();
        name = file.c_str();
        strcpy_s(dataPath, MAX_PATH, name);
        dir = g_Main.dataPath;
        dir /= "replay";
        std::filesystem::create_directory(dir);
        dir = g_Main.dataPath;
        dir /= "snapshot";
        std::filesystem::create_directory(dir);
        DebugPrint("%s\n", name);
    }
    GetModuleFileName(nullptr, buffer, 4096);
    WideCharToMultiByte(932, 0, buffer, -1, path, MAX_PATH, nullptr, nullptr);
    dir = g_Main.path;
    dir = dir.parent_path();
    file = dir.string();
    name = file.c_str();
    strcpy_s(path, MAX_PATH, name);
    return 0;
}

void MainInf::SystemFinish()
{
    SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, g_Main.screensaver, nullptr, SPIF_SENDCHANGE);
    SystemParametersInfo(SPI_SETLOWPOWERACTIVE, g_Main.lowPower, nullptr, SPIF_SENDCHANGE);
    SystemParametersInfo(SPI_SETPOWEROFFACTIVE, g_Main.powerOff, nullptr, SPIF_SENDCHANGE);
    WINNLSEnableIME(nullptr, TRUE);
}

double MainInf::getTime()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TIME));
    double time;
    if (g_Main.frequency.QuadPart) {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        time = static_cast<double>(counter.QuadPart - g_Main.start.QuadPart)
             / static_cast<double>(g_Main.frequency.QuadPart);
        if (g_Main.timeOffset > time)
            g_Main.timeOffset = time;
        return time - g_Main.timeOffset;
    } else {
        double t = timeGetTime();
        if (g_Main.timeOffset > t)
            g_Main.timeOffset = t;
        time = g_Main.timeOffset * 1000.0;
        time = (t - time) / 1000.0;
        return time;
    }
}

void MainInf::setWindowSize(int autoScale)
{
    if (g_Main.getWindowMode() == BORDERLESS_MAX || g_Main.getWindowMode() == BORDERLESS_DOT) {
        g_Main.windowWidth = g_Main.desktopWidth;
        g_Main.windowHeight = g_Main.desktopHeight;
        if (autoScale) {
            if (g_Main.windowWidth >= 2560 && g_Main.windowHeight >= 1920) {
                g_Main.scale = 2.0f;
                g_Mother.config.sizeIndex = SCREEN_2560;
            } else if (g_Main.windowWidth >= 1920 && g_Main.windowHeight >= 1440) {
                g_Main.scale = 2.0f;
                g_Mother.config.sizeIndex = SCREEN_1920;
            } else if (g_Main.windowWidth >= 1280 && g_Main.windowHeight >= 960) {
                g_Main.scale = 2.0f;
                g_Mother.config.sizeIndex = SCREEN_1280;
            } else if (g_Main.windowWidth >= 960 && g_Main.windowHeight >= 720) {
                g_Main.scale = 1.5f;
                g_Mother.config.sizeIndex = SCREEN_960;
            } else {
                g_Mother.config.sizeIndex = SCREEN_640;
                g_Main.scale = 1.0f;
            }
        }
        g_Main.width = int(SCREEN_WIDTH * g_Main.scale);
        g_Main.height = int(SCREEN_HEIGHT * g_Main.scale);
        if (g_Main.getWindowMode() == BORDERLESS_MAX) {
            if (float(g_Main.windowWidth) / g_Main.windowHeight >= float(g_Main.width) / g_Main.height) {
                float aspect = float(g_Main.windowWidth) / g_Main.windowHeight;
                g_Main.backBufferWidth = int(g_Main.height * aspect);
                g_Main.backBufferHeight = g_Main.height;
            } else {
                float aspect = float(g_Main.windowHeight) / g_Main.windowWidth;
                g_Main.backBufferWidth = g_Main.width;
                g_Main.backBufferHeight = int(g_Main.width * aspect);
            }
        } else {
            if (float(g_Main.windowWidth) / g_Main.windowHeight >= float(g_Main.width) / g_Main.height) {
                float aspect = float(g_Main.windowWidth) / g_Main.windowHeight;
                int h = g_Main.height;
                while (h + g_Main.height / 2 < g_Main.windowHeight)
                    h += g_Main.height / 2;
                float ratio = float(g_Main.windowHeight) / h;
                g_Main.backBufferHeight = int(g_Main.height * ratio);
                g_Main.backBufferWidth = int(g_Main.backBufferHeight * aspect);
            } else {
                float aspect = float(g_Main.windowHeight) / g_Main.windowWidth;
                int w = g_Main.width;
                while (w + g_Main.width / 2 < g_Main.windowWidth)
                    w += g_Main.width / 2;
                float ratio = float(g_Main.windowWidth) / w;
                // This branch uses height and the preceding output height in the original.
                g_Main.backBufferWidth = int(g_Main.height * ratio);
                g_Main.backBufferHeight = int(g_Main.backBufferHeight * aspect);
            }
        }
    } else if (g_Main.getWindowMode() == WINDOW_2560) {
        g_Main.scale = 2.0f;
        g_Main.windowWidth = 2560;
        g_Main.windowHeight = 1920;
    } else if (g_Main.getWindowMode() == WINDOW_1920) {
        g_Main.scale = 2.0f;
        g_Main.windowWidth = 1920;
        g_Main.windowHeight = 1440;
    } else if (g_Main.getWindowMode() == FULL_1280 || g_Main.getWindowMode() == WINDOW_1280) {
        g_Main.scale = 2.0f;
        g_Main.windowWidth = 1280;
        g_Main.windowHeight = 960;
    } else if (g_Main.getWindowMode() == FULL_960 || g_Main.getWindowMode() == WINDOW_960) {
        g_Main.scale = 1.5f;
        g_Main.windowWidth = 960;
        g_Main.windowHeight = 720;
    } else {
        g_Main.scale = 1.0f;
        g_Main.windowWidth = 640;
        g_Main.windowHeight = 480;
    }
    g_Main.width = int(SCREEN_WIDTH * g_Main.scale);
    g_Main.height = int(SCREEN_HEIGHT * g_Main.scale);
    setWidth(int(SCREEN_WIDTH));
    setHeight(int(SCREEN_HEIGHT));
    setMainWidth(int(FIELD_WIDTH));
    setMainHeight(int(FIELD_HEIGHT));
    setOffsetX((g_Main.width - getWidth()) / 2);
    setOffsetY((g_Main.height - getHeight()) / 2);
    setMainXBase(0, getOffsetX() + FIELD_OFFSET_X);
    setMainXBase(1, getOffsetX() + FIELD_OFFSET_X);
    setMainYBase(0, getOffsetX() + FIELD_TOP);
    setMainYBase(1, getOffsetX() + FIELD_TOP);
    setMainX(0, int(FIELD_OFFSET_X * g_Main.scale));
    setMainX(1, int(FIELD_OFFSET_X * g_Main.scale));
    setMainY(0, int(FIELD_TOP * g_Main.scale));
    setMainY(1, int(FIELD_TOP * g_Main.scale));
    setPlayCenterX(0, getOffsetX() + int(FIELD_CENTER_X));
    setPlayCenterX(1, getOffsetX() + int(FIELD_CENTER_X));
    setPlayCenterY(0, getOffsetY() + FIELD_TOP);
    setPlayCenterY(1, getOffsetY() + FIELD_TOP);
    setScreenCenter(g_Main.width / 2);
    setScreenTop((g_Main.height - int(FIELD_HEIGHT)) / 2);
    setScreenCenterScaled(g_Main.width / 2);
    setScreenTopScaled(int(FIELD_TOP * g_Main.scale));
}

void MainInf::BeforePresent()
{
    g_Sprt->checkCopyRequests();
    if (PAD_PRESS(2, PAD_CAPTURE) && !g_Main.flags.disableCapture) {
        char name[256];
        std::filesystem::path output(g_Main.dataPath);
        output /= "snapshot";
        std::filesystem::create_directory(output);
        int i;
        for (i = 0; i < 10000; ++i) {
            sprintf_s(name, sizeof(name), "th20_%.3d.png", i);
            output = g_Main.dataPath;
            output /= "snapshot";
            output /= name;
            std::string file = output.string();
            const char *filename = file.c_str();
            if (!fileExists(filename))
                break;
        }
        if (i < 10000) {
            std::string file = output.string();
            const char *filename = file.c_str();
            g_Mother.snapshot(filename);
        }
    }
}

void CalcTimeAll();

void AfterPresent()
{
    if (g_FPS)
        g_FPS->Calc();
    CalcTimeAll();
}

void MainInf::Blit()
{
    BeforePresent();
    if (FAILED(g_Mother.GetDevice()->Present(nullptr, nullptr, nullptr, nullptr))) {
        g_Mother.releaseSurfaces();
        g_Sprt->resetTextures();
        g_Mother.GetDevice()->Reset(&g_Mother.present);
        g_Sprt->reloadTextures();
        g_Mother.initSurfaces();
        ResetRenderState();
        g_Mother.stateB2c = 2;
    }
    AfterPresent();
}

void MainInf::BlitSync()
{
    frameTime = getTime();
    if (g_Mother.config.latency == INPUT_STANDARD && frameTime - presentEnd < FRAME_INTERVAL && frameTime - presentEnd > 0) {
        int wait = int((presentEnd + FRAME_INTERVAL - frameTime) * 1000.0 - 3.5);
        if (wait > 0)
            Sleep(wait);
    }
    presentStart = getTime();
    BeforePresent();
    if (FAILED(g_Mother.GetDevice()->Present(nullptr, nullptr, nullptr, nullptr))) {
        g_Mother.releaseSurfaces();
        g_Sprt->resetTextures();
        g_Mother.GetDevice()->Reset(&g_Mother.present);
        g_Sprt->reloadTextures();
        g_Mother.initSurfaces();
        ResetRenderState();
        g_Mother.stateB2c = 2;
    }
    presentEnd = getTime();
    AfterPresent();
}

void MainInf::AutoPresent()
{
    frameTime = getTime();
    remaining = int((presentEnd + FRAME_INTERVAL - frameTime) * 1000.0 - 2.5);
    if (getActiveWait().wait >= remaining) {
        if (remaining >= 0)
            getActiveWait().wait = remaining;
        else
            getActiveWait().wait = 0;
        getActiveWait().count = 0;
    } else {
        getActiveWait().count++;
        if (getActiveWait().count >= 15) {
            if (getActiveWait().wait < getActiveWait().limit)
                getActiveWait().wait++;
            getActiveWait().count = 0;
        }
    }
    if (remaining < 0)
        remaining = 0;
    D3DRASTER_STATUS status = {};
    status.ScanLine = 0;
    double now = getTime();
    if (presentStart > now)
        presentStart = now;
    if (now - presentStart < 0.019) {
        if (!g_Mother.IsWindowed()) {
            int scan = 0;
            while (getTime() - presentStart < 0.013)
                Sleep(1);
            status.InVBlank = FALSE;
            while (1) {
                scan = status.ScanLine;
                if (g_Mother.GetDevice()->GetRasterStatus(0, &status))
                    break;
                if (status.InVBlank)
                    break;
            }
        }
    } else {
        if (getActiveWait().wait > 0)
            getActiveWait().wait--;
    }
    presentStart = getTime();
    BeforePresent();
    if (FAILED(g_Mother.GetDevice()->Present(nullptr, nullptr, nullptr, nullptr))) {
        g_Mother.releaseSurfaces();
        g_Sprt->resetTextures();
        if (!g_Mother.GetDevice()->Reset(&g_Mother.present)) {
            g_Sprt->reloadTextures();
            g_Mother.initSurfaces();
            ResetRenderState();
            g_Mother.stateB2c = 2;
        }
    }
    AfterPresent();
    double presented = getTime();
    if (getActiveWait().wait > 0) {
        timeBeginPeriod(1);
        Sleep(getActiveWait().wait);
        timeEndPeriod(1);
    }
    presentEnd = getTime();
}

int MainInf::MainLoopAuto()
{
    if (g_Main.flags.autoPresent) {
        while (frameTime > updateTime)
            updateTime += FRAME_INTERVAL;
    }
    {
        g_Sprt->flush();
        g_Mother.setCamera(2);
        int result = g_Func->runCalc();
        if (result == 0) {
            g_Mother.SyncCloseSubThread();
            return 1;
        } else if (result == -1) {
            g_Mother.SyncCloseSubThread();
            return 2;
        }
        calcCount++;
        if (g_Mother.config.frameSkip + 1 <= calcCount) {
            g_Mother.GetDevice()->BeginScene();
            g_Sprt->initDraw();
            g_Mother.fogEnabled = 255;
            g_Mother.setModeFogOff();
            g_Func->runDraw();
            g_Sprt->flush();
            g_Mother.GetDevice()->SetTexture(0, nullptr);
            g_Mother.GetDevice()->EndScene();
            calcCount = 0;
            AutoPresent();
        }
        g_Mother.frameTime = getTime() - frameTime;
        EndFrame();
    }
    return 0;
}

int MainInf::MainLoopTimer()
{
    frameTime = getTime();
    if (previousFrame > frameTime)
        updateTime = frameTime;
    previousFrame = frameTime;
    if ((updateTime - frameTime) * 1000.0 >= 1.5)
        Sleep(1);
    if (frameTime > updateTime) {
        while (frameTime > updateTime)
            updateTime += FRAME_INTERVAL;
        g_Sprt->flush();
        g_Mother.setCamera(2);
        int result = g_Func->runCalc();
        if (result == 0) {
            g_Mother.SyncCloseSubThread();
            return 1;
        } else if (result == -1) {
            g_Mother.SyncCloseSubThread();
            return 2;
        }
        calcCount++;
        if (g_Mother.config.frameSkip + 1 <= calcCount) {
            g_Mother.GetDevice()->BeginScene();
            g_Sprt->initDraw();
            g_Mother.fogEnabled = 255;
            g_Mother.setModeFogOff();
            g_Func->runDraw();
            g_Sprt->flush();
            g_Mother.GetDevice()->SetTexture(0, nullptr);
            g_Mother.GetDevice()->EndScene();
            calcCount = 0;
            Blit();
        }
        g_Mother.frameTime = getTime() - frameTime;
        EndFrame();
    }
    return 0;
}

int MainInf::MainLoopVSync()
{
    if (1) {
        g_Sprt->flush();
        g_Mother.setCamera(2);
        int result = g_Func->runCalc();
        if (result == 0) {
            g_Mother.SyncCloseSubThread();
            return 1;
        } else if (result == -1) {
            g_Mother.SyncCloseSubThread();
            return 2;
        }
        calcCount++;
        if (g_Mother.config.frameSkip + 1 <= calcCount) {
            g_Mother.GetDevice()->BeginScene();
            g_Sprt->initDraw();
            g_Mother.fogEnabled = 255;
            g_Mother.setModeFogOff();
            g_Func->runDraw();
            g_Sprt->flush();
            g_Mother.GetDevice()->SetTexture(0, nullptr);
            g_Mother.GetDevice()->EndScene();
            calcCount = 0;
            BlitSync();
        }
        g_Mother.frameTime = getTime() - frameTime;
        EndFrame();
    }
    return 0;
}

int d3dCreate()
{
    g_Mother.SetDirect3D(Direct3DCreate9(D3D_SDK_VERSION));
    if (!g_Mother.GetDirect3D()) {
        g_Log.addLogError("Direct3D オブジェクトは何故か作成出来なかった\r\n");
        return 1;
    }
    DEVMODE mode = {};
    mode.dmPelsWidth = 0;
    EnumDisplaySettings(nullptr, ENUM_CURRENT_SETTINGS, &mode);
    g_Main.desktopWidth = mode.dmPelsWidth;
    g_Main.desktopHeight = mode.dmPelsHeight;
    g_Main.windowWidth = g_Main.desktopWidth;
    g_Main.windowHeight = g_Main.desktopHeight;
    return 0;
}

void ResetRenderState()
{
    g_Mother.GetDevice()->SetRenderState(D3DRS_ZENABLE, TRUE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_LIGHTING, FALSE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_Mother.GetDevice()->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
    g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);
    g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHAREF, 1);
    g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGENABLE, TRUE);
    {
        float density = 1.0f;
        g_Mother.GetDevice()->SetRenderState(D3DRS_FOGDENSITY, *(DWORD *)&density);
    }
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGCOLOR, 0xffa0a0a0);
    float distance = 1000.0f;
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGSTART, *(DWORD *)&distance);
    distance = 5000.0f;
    g_Mother.GetDevice()->SetRenderState(D3DRS_FOGEND, *(DWORD *)&distance);
    g_Mother.GetDevice()->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSW, D3DTADDRESS_CLAMP);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    if (g_Sprt) {
        g_Sprt->resetBlend();
        g_Sprt->resetBlendMode();
        g_Sprt->resetDrawPath();
        g_Sprt->resetSpriteTexture();
        g_Sprt->resetTextureFilter();
    }
}

int MainInf::initWindow(HINSTANCE app)
{
    const wchar_t *title = isJapanese()
        ? L"東方錦上京　～ Fossilized Wonder. ver 1.00c"
        : L"TH20 - Fossilized Wonder. ver 1.00c";
    WNDCLASS wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hInstance = app;
    wc.lpfnWndProc = procWindow;
    active = true;
    inactive = false;
    wc.lpszClassName = L"BASE";
    RegisterClass(&wc);
    setWindowMode(g_Mother.config.displayMode);
    g_Mother.present.Windowed = getWindowMode() >= WINDOW_640;
    if (g_Mother.config.frameSkip == 0 && g_Mother.config.latency == INPUT_AUTO)
        flags.autoPresent = 1;
    else
        flags.autoPresent = 0;
    waits[FRAME_WAIT_DEFAULT].init(15);
    waits[FRAME_WAIT_MENU].init(12);
    waits[FRAME_WAIT_GAME].init(12);
    waits[FRAME_WAIT_SHORT].init(8);
    waitIndex = FRAME_WAIT_DEFAULT;
    setWindowSize(1);

    if (!g_Mother.IsWindowed()) {
        int w = windowWidth;
        int h = windowHeight;
        setWindow(CreateWindow(L"BASE", title, WS_POPUP | WS_VISIBLE, 0, 0, w, h, nullptr, nullptr, app, nullptr));
    } else if (g_Main.getWindowMode() != BORDERLESS_DOT && g_Main.getWindowMode() != BORDERLESS_MAX) {
        RECT rect = {0, 0, windowWidth, windowHeight};
        const DWORD style = WS_VISIBLE | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
        AdjustWindowRectEx(&rect, style, FALSE, 0);
        window = CreateWindow(L"BASE", title, style, g_Mother.config.windowX, g_Mother.config.windowY,
                              rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, app, nullptr);
        ShowWindow(window, SW_SHOW);
        InvalidateRect(window, nullptr, TRUE);
        UpdateWindow(window);
    } else {
        const DWORD style = WS_POPUP;
        window = CreateWindowEx(WS_EX_APPWINDOW, L"BASE", title, style, 0, 0, windowWidth, windowHeight,
                                nullptr, nullptr, app, nullptr);
        SetWindowLong(window, GWL_STYLE, 0);
        ShowWindow(window, SW_SHOW);
        InvalidateRect(window, nullptr, TRUE);
        UpdateWindow(window);
    }
    GetWindowRect(window, &g_Mother.windowRect);
    g_Mother.window = window;
    if (!window)
        return 1;
    return 0;
}

LRESULT CALLBACK procWindow(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        if (!g_Main.flags.painted) {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(window, &ps);
            HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(dc, &ps.rcPaint, brush);
            DeleteObject(brush);
            EndPaint(window, &ps);
            g_Main.flags.painted = 1;
        }
        break;
        break;
    case WM_ACTIVATEAPP:
        g_Main.active = wParam ? true : false;
        if (g_Main.active) {
            g_Main.inactive = false;
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        } else {
            g_Main.inactive = true;
            SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        }
        break;
    case WM_DISPLAYCHANGE:
        if (!g_Mother.IsWindowed())
            Sleep(3000);
        g_Main.state6c = 300;
        break;
        break;
    case WM_SYSCOMMAND:
        switch (wParam & 0xfff0) {
        case SC_KEYMENU:
            return 1;
        case SC_MOUSEMENU:
            return 1;
        }
        break;
    case WM_SIZE:
        if (g_Main.flags.running) {
            switch (wParam) {
            case SIZE_MINIMIZED:
                break;
            case SIZE_MAXIMIZED:
                g_Main.setDisplayChanged(1);
                switch (g_Main.getWindowMode()) {
                case WINDOW_640: g_Main.setWindowMode(FULL_640); break;
                case WINDOW_960: g_Main.setWindowMode(FULL_960); break;
                case WINDOW_1280:
                default: g_Main.setWindowMode(FULL_1280); break;
                case WINDOW_1920: g_Main.setWindowMode(FULL_1280); break;
                }
                break;
            }
        }
        break;
    case WM_SYSKEYDOWN:
        switch (wParam) {
        case VK_RETURN:
            g_Main.setDisplayChanged(1);
            switch (g_Main.getWindowMode()) {
            case WINDOW_640: g_Main.setWindowMode(FULL_640); break;
            case WINDOW_960: g_Main.setWindowMode(FULL_960); break;
            case WINDOW_1280: g_Main.setWindowMode(FULL_1280); break;
            case WINDOW_1920: g_Main.setWindowMode(FULL_1280); break;
            case WINDOW_2560: g_Main.setWindowMode(FULL_1280); break;
            case FULL_640: g_Main.setWindowMode(WINDOW_640); break;
            case FULL_960: g_Main.setWindowMode(WINDOW_960); break;
            case FULL_1280:
                if (g_Mother.config.sizeIndex == SCREEN_2560)
                    g_Main.setWindowMode(WINDOW_2560);
                else if (g_Mother.config.sizeIndex == SCREEN_1920)
                    g_Main.setWindowMode(WINDOW_1920);
                else
                    g_Main.setWindowMode(WINDOW_1280);
                break;
            case BORDERLESS_DOT:
            case BORDERLESS_MAX:
                switch (g_Mother.config.sizeIndex) {
                case SCREEN_640: g_Main.setWindowMode(WINDOW_640); break;
                case SCREEN_960: g_Main.setWindowMode(WINDOW_960); break;
                case SCREEN_1280: g_Main.setWindowMode(WINDOW_1280); break;
                case SCREEN_1920: g_Main.setWindowMode(WINDOW_1920); break;
                case SCREEN_2560: g_Main.setWindowMode(WINDOW_2560); break;
                case SCREEN_DESKTOP: g_Main.setWindowMode(WINDOW_1280); break;
                }
                break;
            }
            break;
        }
        break;
    case WM_SETCURSOR:
        if (!g_Mother.IsWindowed() || g_Main.getWindowMode() == BORDERLESS_DOT ||
            g_Main.getWindowMode() == BORDERLESS_MAX) {
            if (g_Main.inactive) {
                SetCursor(LoadCursor(nullptr, IDC_ARROW));
                do {} while (ShowCursor(TRUE) < 0);
            } else {
                do {} while (ShowCursor(FALSE) >= 0);
                SetCursor(nullptr);
            }
        } else {
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
            ShowCursor(TRUE);
        }
        return 1;
    case WM_CLOSE:
        g_Mother.flags.closing = 1;
        return 1;
    }
    return DefWindowProc(window, message, wParam, lParam);
}

int createDevice(D3DPRESENT_PARAMETERS *present)
{
    g_Mother.flags.hardwareVertexProcessing = 0;
    if (g_Mother.isForceRef()) {
        goto reference;
    }
    if (!g_Mother.GetDirect3D()->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_Main.getWindow(),
                                             D3DCREATE_HARDWARE_VERTEXPROCESSING, present,
                                             g_Mother.getDeviceAddress())) {
        g_Mother.flags.hardwareVertexProcessing = 1;
        return 0;
    }
    if (!g_Mother.GetDirect3D()->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_Main.getWindow(),
                                             D3DCREATE_SOFTWARE_VERTEXPROCESSING, present,
                                             g_Mother.getDeviceAddress()))
        return 0;
reference:
    if (!g_Mother.GetDirect3D()->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_REF, g_Main.getWindow(),
                                             D3DCREATE_SOFTWARE_VERTEXPROCESSING, present,
                                             g_Mother.getDeviceAddress()))
        return 0;
    return 1;
}

int d3dResetDevice(int reset)
{
    int retry = 0;
    D3DPRESENT_PARAMETERS params = g_Mother.present;
    if (g_Mother.config.latency == INPUT_FAST) {
        g_Main.flags.autoPresent = 0;
        params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    } else
        params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    unsigned i;
again:
    for (i = 0; i < _countof(deviceSizes); ++i) {
        if (i == 0 && (g_Main.getWindowMode() == BORDERLESS_DOT || g_Main.getWindowMode() == BORDERLESS_MAX)) {
            params.BackBufferWidth = g_Main.backBufferWidth;
            params.BackBufferHeight = g_Main.backBufferHeight;
            goto create;
        }
        if (deviceSizes[i][0] < g_Main.width || deviceSizes[i][1] < g_Main.height)
            continue;
        params.BackBufferWidth = deviceSizes[i][0];
        params.BackBufferHeight = deviceSizes[i][1];
        g_Main.backBufferWidth = params.BackBufferWidth;
        g_Main.backBufferHeight = params.BackBufferHeight;
create:
        if (!reset) {
            if (createDevice(&params)) {
                g_Mother.ReleaseDevice();
                continue;
            }
        } else {
            HRESULT hr = g_Mother.GetDevice()->Reset(&params);
            if (hr != D3D_OK)
                continue;
        }
        HDC dc = GetDC(g_Main.getWindow());
        int refresh = GetDeviceCaps(dc, VREFRESH);
        ReleaseDC(g_Main.getWindow(), dc);
        if (refresh != 60) {
            // This first sample does not reject the display mode.
        }
        break;
    }
    if (i >= _countof(deviceSizes)) {
        if (!retry) {
            retry = 1;
            goto again;
        }
        if (!reset) {
            g_Log.addLogError("Direct3D の初期化に失敗、この解像度には対応してません\r\n");
            g_Mother.ReleaseD3D();
        }
        return -1;
    }
    HDC dc = GetDC(g_Main.getWindow());
    int refresh = GetDeviceCaps(dc, VREFRESH);
    ReleaseDC(g_Main.getWindow(), dc);
    if (refresh != 60) {
        g_Main.flags.autoPresent = 0;
        params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    }
    g_Mother.present = params;
    HRESULT hr = g_Mother.GetDevice()->Reset(&params);
    if (hr != D3D_OK)
        return 0;
    g_Log.addLog("解像度 %d %dで起動します\r\n", params.BackBufferWidth, params.BackBufferHeight);
    return 0;
}

int MainInf::d3dInitDevice()
{
    D3DPRESENT_PARAMETERS params;
    D3DDISPLAYMODE mode;
    std::memset(&params, 0, sizeof(params));
    g_Mother.GetDirect3D()->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode);
    if (mode.Format == D3DFMT_X8R8G8B8)
        mode.Format = D3DFMT_A8R8G8B8;
    g_Mother.desktopMode = mode;
    if (g_Mother.IsWindowed() && mode.RefreshRate != 60)
        g_Main.flags.autoPresent = 0;
    if (g_Main.state88)
        g_Mother.noVSync = 1;
    if (!g_Mother.IsWindowed()) {
        if (g_Mother.Force16Bit() == 1) {
            params.BackBufferFormat = D3DFMT_R5G6B5;
            g_Mother.config.colorFormat = DISPLAY_16BIT;
        } else if (g_Mother.config.colorFormat == DISPLAY_FIRST_RUN) {
            params.BackBufferFormat = D3DFMT_A8R8G8B8;
            g_Mother.config.colorFormat = DISPLAY_32BIT;
            g_Log.addLog("初回起動、画面を 32Bits で初期化しました\r\n");
        } else if (g_Mother.config.colorFormat == DISPLAY_32BIT)
            params.BackBufferFormat = D3DFMT_A8R8G8B8;
        else
            params.BackBufferFormat = D3DFMT_R5G6B5;

        if (!g_Mother.noVSync) {
            if (g_Main.flags.autoPresent)
                params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
            else if (g_Mother.config.latency == INPUT_FAST)
                params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
            else
                params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
            params.SwapEffect = D3DSWAPEFFECT_DISCARD;
        } else {
            params.FullScreen_RefreshRateInHz = 0;
            params.SwapEffect = D3DSWAPEFFECT_DISCARD;
            params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
        }
    } else {
        params.BackBufferFormat = mode.Format;
        if (mode.Format == D3DFMT_X8R8G8B8)
            params.BackBufferFormat = D3DFMT_A8R8G8B8;
        params.SwapEffect = D3DSWAPEFFECT_DISCARD;
        if (g_Mother.config.latency == INPUT_FAST || mode.RefreshRate != 60) {
            params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
            g_Main.flags.autoPresent = 0;
        } else if (g_Main.flags.autoPresent)
            params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        params.Windowed = TRUE;
    }
    params.EnableAutoDepthStencil = TRUE;
    params.AutoDepthStencilFormat = D3DFMT_D16;
    params.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    g_Mother.flags.bit1 = 1;
    g_Mother.stateB38 = 1;
    g_Mother.present = params;
    if (d3dResetDevice(0))
        return 1;

    g_Mother.GetDevice()->GetDeviceCaps(&g_Mother.caps);
    if (!(g_Mother.caps.TextureOpCaps & D3DTEXOPCAPS_ADD))
        g_Log.addLog("D3DTEXOPCAPS_ADD をサポートしていません、色加算エミュレートモードで動作します\r\n");
    if (g_Mother.caps.MaxTextureWidth <= 256)
        g_Log.addLog("512 以上のテクスチャをサポートしていません。殆どの絵がボケて表示されます。\r\n");
    if (!g_Mother.Force16Bit()) {
        if (!g_Mother.GetDirect3D()->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                params.BackBufferFormat, 0, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8))
            g_Mother.flags.supportsA8R8G8B8 = 1;
        else {
            g_Mother.flags.supportsA8R8G8B8 = 0;
            g_Mother.config.flags.force16BitTextures = 1;
            g_Log.addLog("D3DFMT_A8R8G8B8 をサポートしていません、減色モードで動作します\r\n");
        }
    }
    g_Main.quit = 0;
    ResetRenderState();
    g_Mother.stateB3c = 0;
    return 0;
}

int checkInstance(HINSTANCE)
{
    instanceMutex = CreateMutex(nullptr, TRUE, L"th20 App");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        g_Log.addLogError("二つは起動できません\r\n");
        return -1;
    } else {
        wchar_t path[MAX_PATH + 1];
        wchar_t title[MAX_PATH + 1];
        STARTUPINFO info = {sizeof(STARTUPINFO)};
        GetModuleFileName(nullptr, path, MAX_PATH);
        GetConsoleTitle(title, MAX_PATH);
        GetStartupInfo(&info);
    }
    if (!instanceMutex)
        return -1;
    return 0;
}

INT_PTR CALLBACK SelectDisplayProc(HWND window, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        if (g_Mother.config.flags.askOnStartup)
            SendMessage(GetDlgItem(window, IDC_ASK_STARTUP), BM_SETCHECK, BST_CHECKED, 0);
        SendMessage(GetDlgItem(window, displayControls[g_Mother.config.displayMode]), BM_SETCHECK, BST_CHECKED, 0);
        g_Main.flags.dialogState = DISPLAY_SELECT;
        RegisterJoystick(window);
        return FALSE;
    case WM_INPUT: {
        UINT size;
        GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
        BYTE *data = new BYTE[size];
        if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, data, &size, sizeof(RAWINPUTHEADER)) == size) {
            RAWINPUT *raw = reinterpret_cast<RAWINPUT *>(data);
            if (raw->header.dwType == RIM_TYPEHID) {
                auto report = raw->data.hid.bRawData;
                int button = report[1];
                if (button) {
                    // The original uses the scalar form at both exits of this handler.
                    delete data;
                    goto play;
                }
            }
        }
        delete data;
        return FALSE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_PLAY:
play:
            SaveDisplaySettings();
            g_Main.flags.dialogState = DISPLAY_PLAY;
            if (IsWindow(g_Main.getDialog()))
                DestroyWindow(g_Main.getDialog());
            g_Main.setDialog(nullptr);
            return TRUE;
            break;
        default:
            return FALSE;
        }
    case WM_CLOSE:
        if (g_Main.flags.dialogState == DISPLAY_SELECT)
            g_Main.flags.dialogState = DISPLAY_CANCEL;
        DestroyWindow(g_Main.getDialog());
        g_Main.setDialog(nullptr);
        break;
    default:
        return DefWindowProc(window, msg, wParam, lParam);
    }
    return TRUE;
}

void ShowDisplayDialog(HINSTANCE)
{
    int disabled[DISPLAY_MODE_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (g_Mother.config.flags.askOnStartup || (GetKeyState(VK_SHIFT) & 0x80) ||
        (GetKeyState(VK_CONTROL) & 0x80)) {
        int selected = 0;
        if (isJapanese())
            g_Main.setDialog(CreateDialog(g_Main.getInstance(), MAKEINTRESOURCE(IDD_DISPLAY), nullptr, SelectDisplayProc));
        else
            g_Main.setDialog(CreateDialog(g_Main.getInstance(), MAKEINTRESOURCE(IDD_DISPLAY_EN), nullptr, SelectDisplayProc));

        DEVMODE mode = {};
        mode.dmPelsWidth = 0;
        EnumDisplaySettings(nullptr, ENUM_CURRENT_SETTINGS, &mode);
        if (mode.dmPelsWidth < 2560 || mode.dmPelsHeight < 1920) {
            disabled[IDC_WINDOW2560 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_WINDOW2560), FALSE);
        }
        if (mode.dmPelsWidth < 1920 && mode.dmPelsHeight < 1440) {
            disabled[IDC_WINDOW1920 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_WINDOW1920), FALSE);
        }
        if (mode.dmPelsWidth < 1280 && mode.dmPelsHeight < 960) {
            disabled[IDC_WINDOW1280 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_WINDOW1280), FALSE);
            disabled[IDC_FULL1280 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_FULL1280), FALSE);
        }
        if (mode.dmPelsWidth < 960 && mode.dmPelsHeight < 720) {
            disabled[IDC_WINDOW960 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_WINDOW960), FALSE);
            disabled[IDC_FULL960 - IDC_DOT] = 1;
            EnableWindow(GetDlgItem(g_Main.getDialog(), IDC_FULL960), FALSE);
        }
        for (int i = 0; i < DISPLAY_MODE_COUNT; i++) {
            if (IsDlgButtonChecked(g_Main.getDialog(), dialogOrder[i]) == BST_CHECKED) {
                selected = i;
                break;
            }
        }
        if (!IsWindow(g_Main.getDialog())) {
            DebugPrint("Invalid window handle.\n");
            return;
        }
        ShowWindow(g_Main.getDialog(), SW_SHOW);
        MSG message;
        while (true) {
            GetJoyPad();
            if (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (IsDialogMessage(g_Main.getDialog(), &message))
                    continue;
                TranslateMessage(&message);
                DispatchMessage(&message);
            }
            if (PAD_PRESS(2, PAD_CONFIRM)) {
                SaveDisplaySettings();
                g_Main.flags.dialogState = DISPLAY_PLAY;
                DestroyWindow(g_Main.getDialog());
                g_Main.setDialog(nullptr);
                return;
            }
            if (PAD_REPEAT(2, PAD_DOWN) && selected < DISPLAY_MODE_COUNT - 1) {
                selected++;
                while (disabled[selected])
                    selected++;
                CheckRadioButton(g_Main.getDialog(), IDC_DOT, IDC_WINDOW640, dialogOrder[selected]);
            }
            if (PAD_REPEAT(2, PAD_UP) && selected > 0) {
                selected--;
                while (disabled[selected])
                    selected--;
                CheckRadioButton(g_Main.getDialog(), IDC_DOT, IDC_WINDOW640, dialogOrder[selected]);
            }
            if (!g_Main.getDialog())
                return;
            Sleep(6);
        }
    }
}
