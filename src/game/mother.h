#pragma once
#include "../core/camera.h"
#include "../core/config.h"
#include "../core/main.h"
#include "../core/sprtlib.h"
#include "../core/thread.h"
#include <dinput.h>

class LoadingInf;

enum SceneMode : int {
    SCENE_UNINITIALIZED = -2, SCENE_NONE, SCENE_INIT, SCENE_LOADING, SCENE_MODE2,
    SCENE_EXIT, SCENE_TITLE, SCENE_GAME = 7, SCENE_MODE8,
    SCENE_RESTART = 10, SCENE_RESTART_REPLAY, SCENE_NEXT_STAGE, SCENE_REPLAY,
    SCENE_CONTINUE, SCENE_ENDING, SCENE_RANKING, SCENE_ERROR,
    SCENE_RESTART19 = 19, SCENE_RESTART22 = 22, SCENE_RETRY = 24
};

struct MotherFlag {
    unsigned hardwareVertexProcessing : 1 = 0;
    unsigned bit1 : 1 = 0;
    unsigned supportsA8R8G8B8 : 1 = 0;
    unsigned deviceReset : 1 = 0;
    unsigned bit4 : 1 = 0;
    unsigned closing : 2 = 0;
    unsigned bit7 : 1 = 1;
    unsigned bit8 : 1 = 0;
    unsigned bit9 : 1 = 0;
    unsigned bit10 : 1 = 0;
    unsigned bit11 : 1 = 1;
    unsigned joystickPresent : 1 = 0;
    unsigned bit13 : 1 = 0;
};

// Names of fields without an identifying call or diagnostic remain provisional.
class MotherInf {
public:
    MotherInf() noexcept = default;
    HINSTANCE instance = nullptr;
    IDirect3D9 *d3d = nullptr;
    IDirect3DDevice9 *device = nullptr;
    RECT windowRect = {};
    DIDEVCAPS inputCaps = {};
    HWND window = nullptr;
    D3DXMATRIX view;
    D3DXMATRIX projection;
    D3DVIEWPORT9 viewport = {};
    D3DPRESENT_PARAMETERS present = {};
    D3DPRESENT_PARAMETERS windowed = {};
    D3DPRESENT_PARAMETERS fullscreen = {};
    D3DDISPLAYMODE desktopMode = {};
    IDirect3DSurface9 *renderSurface = nullptr;
    IDirect3DSurface9 *compositeSurface = nullptr;
    IDirect3DSurface9 *backBuffer = nullptr;
    IDirect3DSurface9 *surface4 = nullptr;
    SprtInf *mainBlit = nullptr;
    SprtInf *secondBlit = nullptr;
    SprtInf *thirdBlit = nullptr;
    SprtInf *gameBlit = nullptr;
    SprtInf *menuBlit = nullptr;
    int spriteMode = 0;
    SprtID spriteID;
    ConfigInf config;
    CameraInf camera[6];
    CameraInf *currentCamera = nullptr;
    int stateB04 = 0;
    SceneMode previousMode = SCENE_UNINITIALIZED;
    SceneMode currentMode = SCENE_UNINITIALIZED;
    SceneMode lastMode = SCENE_UNINITIALIZED;
    int stateB14 = 0;
    int gameStart = 0;
    int stateB1c = 0;
    int stateB20 = 0;
    int stateB24 = 0;
    int stateB28 = 0;
    int stateB2c = 0;
    int stateB30 = 0;
    int noVSync = 0;
    int stateB38 = 0;
    int stateB3c = 0;
    SprtGroupInf *screenGroup = nullptr;
    int stateB44 = 0;
    MotherFlag flags;
    unsigned seed = 0;
    int stateB50 = 0;
    D3DCAPS9 caps;
    BYTE *snapshotPixels = nullptr;
    int snapshotPitch = 0;
    char snapshotPath[MAX_PATH] = {};
    ThreadInf subThread;
    ThreadInf saveThread;
    int threadResult;
    int stateDb4 = 0;
    int fogEnabled = 0;
    int zWriteEnabled = 0;
    unsigned int fileSize;
    void *fileData = nullptr;
    LoadingInf *loading = nullptr;
    int stateDcc = 0;
    int stateDd0 = 0;
    int stateDd4 = 0;
    double frameTime = 0;
    D3DCOLOR clearColor = 0;

    SprtID stripScreen(int count, int script);
    SprtID stripField(int count, int script);
    SceneMode getMode() { return currentMode; }
    SprtGroupInf *getScreenGroup() { return screenGroup; }
    void initTaskMode() { previousMode = SCENE_UNINITIALIZED; currentMode = SCENE_INIT; }
    void setScene(SceneMode mode) { currentMode = mode; }
    void setScreenMode(SceneMode mode) {
        if (!flags.bit9)
            currentMode = mode;
        else
            currentMode = SCENE_MODE2;
    }
    int changeMode();
    void motherStop();
    static int motherInit(void *param);
    static int motherCalc(void *param);
    static int motherDrawBegin(void *param);
    static int motherDrawFirst(void *param);
    static int BlitMain(void *param);
    static int motherDrawSecond(void *param);
    static int Blit2(void *param);
    static int motherDrawThird(void *param);
    static int Blit3(void *param);
    static int motherDrawToBackBuffer(void *param);
    static int BlitBackBuffer(void *param);
    static int motherDrawEnd(void *param);
    void SetInstance(HINSTANCE h) { instance = h; }
    void SetDirect3D(IDirect3D9 *p) { d3d = p; }
    IDirect3D9 *GetDirect3D() { return d3d; }
    int IsWindowed() { return present.Windowed; }
    IDirect3DDevice9 **getDeviceAddress() { return &device; }
    int isForceRef() { return config.flags.useReferenceDevice; }
    int isDisableFog() { return config.flags.disableFog; }
    int isWinInputOnly() { return config.flags.noDirectInput; }
    int getPreloadBGM() { return config.flags.preloadBGM; }
    int MusicLoad(int index, const char *name);
    int MusicPlay(int index, int track);
    int MusicStop();
    int MusicFade(float duration);
    int isDisableVSync() { return config.flags.noVSync; }
    int isDisableAutoFont() { return config.flags.noFontDetect; }
    int Force16Bit() { return 0; }
    void ReleaseD3D() {
        if (d3d) {
            d3d->Release();
            d3d = nullptr;
        }
    }
    void ReleaseDevice() {
        if (device) {
            device->Release();
            device = nullptr;
        }
    }
    void releaseSurfaces();
    void initSurfaces();
    int snapshot(const char *name);
    int loadConfig(const char *name);
    int saveConfig();
    IDirect3DDevice9 *GetDevice() { return device; }
    void initCamera();
    void initRenderOffset();
    void setRenderOffset(int x, int y);
    HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value);
    HRESULT setModeFogOn();
    HRESULT setModeFogOff();
    HRESULT setZWriteOn();
    HRESULT setZWriteOff();
    void cameraCalc(CameraInf *camera, D3DVIEWPORT9 *viewport);
    void cameraApply(CameraInf *camera);
    void camera3D(CameraInf *camera);
    void setCameraStage(int id) {
        currentCamera = &camera[id];
        cameraCalc(currentCamera, &currentCamera->viewport);
        camera3D(currentCamera);
        device->SetViewport(&currentCamera->deviceViewport);
        g_Sprt->offsetX = float(currentCamera->offsetX);
        g_Sprt->offsetY = float(currentCamera->offsetY);
        stateB04 = 0;
        g_Sprt->shakeX = currentCamera->shift[2].x;
        g_Sprt->shakeY = currentCamera->shift[2].y;
    }
    void setCameraForPlayer(int id, int slot) {
        currentCamera = &camera[id];
        slot = 0;
        cameraCalc(currentCamera, &currentCamera->deviceViewport);
        cameraApply(currentCamera);
        device->SetViewport(&currentCamera->deviceViewport);
        g_Sprt->offsetX = float(currentCamera->offsetX);
        g_Sprt->offsetY = float(currentCamera->offsetY);
        g_Sprt->shakeX = currentCamera->shift[0].x;
        g_Sprt->shakeY = currentCamera->shift[0].y;
    }
    void setCameraField(int id, int slot) { setCameraForPlayer(id, slot); }
    void setCamera(int id) {
        currentCamera = &camera[id];
        cameraCalc(currentCamera, &currentCamera->viewport);
        cameraApply(currentCamera);
        device->SetViewport(&currentCamera->deviceViewport);
        g_Sprt->offsetX = float(currentCamera->offsetX);
        g_Sprt->offsetY = float(currentCamera->offsetY);
        g_Sprt->shakeX = currentCamera->shift[2].x;
        g_Sprt->shakeY = currentCamera->shift[2].y;
        stateB04 = 0;
    }
    int isWindowBorderless() { return config.displayMode == BORDERLESS_DOT || config.displayMode == BORDERLESS_MAX; }
    template<class Func>
    int StartSubThread(Func &&fn, void *param) {
        DebugPrint("StartSubThread\n");
        std::lock_guard lock(g_Mutex.getMutex(LOCK_THREAD));
        subThread.Start(fn,param);
        return 0;
    }
    void SyncCloseSubThread();
    void CloseTransitionNow();
    void CloseTransition();
};

extern MotherInf g_Mother;
inline int isGameStart() { return g_Mother.gameStart; }
extern void (*g_DrawFirst)();
extern void (*g_DrawSecond)();
int startMother();
int motherEnd(MotherInf *mother);
