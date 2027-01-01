#include "core/stdafx.h"
#include "mother.h"
#include "field.h"
#include "fps.h"
#include "game.h"
#include "loading.h"
#include "score.h"
#include "scenes.h"
#include "../core/input.h"
#include "../core/random.h"
#include "../core/sound.h"
#include "../pack/_ArcMngr.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

MotherInf g_Mother;
void (*g_DrawFirst)();
void (*g_DrawSecond)();

int startMother()
{
    MotherInf *mother = &g_Mother;
    mother->initTaskMode();
    mother->stateB14 = 0;
    funcChainInf *chain = g_Func->newFunc(MotherInf::motherCalc);
    chain->setArg(mother);
    chain->setOnAdd(MotherInf::motherInit);
    chain->setFuncActive();
    if (int result = g_Func->RegisterCalc(chain, 1))
        return result;

    createDrawFunc(1, MotherInf::motherDrawBegin, mother);
    createDrawFunc(14, MotherInf::motherDrawFirst, mother);
    createDrawFunc(15, MotherInf::BlitMain, mother);
    createDrawFunc(25, MotherInf::motherDrawSecond, mother);
    createDrawFunc(26, MotherInf::Blit2, mother);
    createDrawFunc(47, MotherInf::motherDrawThird, mother);
    createDrawFunc(48, MotherInf::Blit3, mother);
    createDrawFunc(66, MotherInf::motherDrawToBackBuffer, mother);
    createDrawFunc(67, MotherInf::BlitBackBuffer, mother);
    createDrawFunc(110, MotherInf::motherDrawEnd, mother);
    g_Mother.GetDevice()->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &g_Mother.backBuffer);
    return 0;
}

int assetCheck()
{
    if (g_Archive.Open("th20.dat")) {
        char filename[128];
        unsigned size;
        sprintf_s(filename, sizeof(filename), "th20_%.4x%c.ver", 0x100, 'a');
        g_Mother.fileData = fileLoad(filename, &size, 0);
        g_Mother.fileSize = size;
        if (!g_Mother.fileData) {
            g_Log.addLogError("error : データとゲームのバージョンが違います\r\n");
            return -1;
        }
    }
    else {
        g_Log.addLogError("error : データファイルが存在しません\r\n");
        return -1;
    }
    return 0;
}

void MotherInf::camera3D(CameraInf *cam)
{
    if (g_Sprt)
        g_Sprt->flush();
    FVector forward = cam->forward;
    FVector eye = cam->eyeOffset + cam->eye;
    FVector target = forward + eye;
    D3DXMatrixLookAtLH(&cam->view, (D3DXVECTOR3 *)&eye, (D3DXVECTOR3 *)&target, (D3DXVECTOR3 *)&cam->up);
    D3DXMatrixPerspectiveFovLH(&cam->projection, cam->fov, float(cam->viewport.Width) / float(cam->viewport.Height), 30, 8000);
    g_Mother.GetDevice()->SetTransform(D3DTS_VIEW, &cam->view);
    g_Mother.GetDevice()->SetTransform(D3DTS_PROJECTION, &cam->projection);
    Cross(&cam->side,&forward,&cam->up);
    GetNormal(&cam->side,&cam->side);
}

void MotherInf::cameraApply(CameraInf *cam)
{
    if (g_Sprt)
        g_Sprt->flush();
    g_Mother.GetDevice()->SetTransform(D3DTS_VIEW, &cam->view);
    g_Mother.GetDevice()->SetTransform(D3DTS_PROJECTION, &cam->projection);
    if (g_Sprt) {
        g_Sprt->shakeX = cam->shift[0].x;
        g_Sprt->shakeY = cam->shift[0].y;
    }
}

void MotherInf::cameraCalc(CameraInf *cam, D3DVIEWPORT9 *vp)
{
    D3DXVECTOR3 eye(float(vp->X) + float(vp->Width) / 2, float(vp->Y) + float(vp->Height) / 2,
                    float(vp->Height / 2) / tanf(cam->fov / 2));
    D3DXVECTOR3 target(float(cam->viewport.X) + float(cam->viewport.Width) / 2,
                       float(cam->viewport.Y) + float(cam->viewport.Height) / 2, 0);
    D3DXVECTOR3 up(0, -1, 0);
    D3DXMatrixLookAtLH(&cam->view, &eye, &target, &up);
    D3DXMatrixPerspectiveFovLH(&cam->projection, cam->fov, float(vp->Width) / float(vp->Height), 1, 10000);
}

void MotherInf::initCamera()
{
    CameraInf *cam = &camera[2];
    cam->eye = FVector(0, 0, 0);
    cam->direction = FVector(0, 0, 0);
    cam->up = FVector(0, 1, 0);
    cam->fov = D3DX_PI / 6;
    cam->viewport.X = 0;
    cam->viewport.Y = 0;
    cam->viewport.Width = g_Main.width;
    cam->viewport.Height = g_Main.height;
    cam->viewport.MinZ = 0;
    cam->viewport.MaxZ = 1;
    cam->mode = 2;
    cam->eyeOffset = FVector(0, 0, 0);
    cam->directionOffset = FVector(0, 0, 0);
    cam->width = g_Main.width;
    cam->height = g_Main.height;
    cam->offsetX = 0;
    cam->offsetY = 0;
    cam->deviceViewport = cam->viewport;
    cam->deviceViewport.X = cam->offsetX;
    cam->deviceViewport.Y = cam->offsetY;
    cam->deviceViewport.Width = g_Main.width;
    cam->deviceViewport.Height = g_Main.height;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);

    cam = &camera[0];
    *cam = camera[2];
    cam->mode = 0;
    cam->offsetX = 0;
    cam->offsetY = 0;
    cam->viewport.X = g_Main.width / 2 - int((FIELD_WIDTH + FIELD_MARGIN) / 2);
    cam->viewport.Y = g_Main.height / 2 - int((FIELD_HEIGHT + FIELD_MARGIN) / 2);
    cam->viewport.Width = int(FIELD_WIDTH + FIELD_MARGIN);
    cam->viewport.Height = int(FIELD_HEIGHT + FIELD_MARGIN);
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);

    cam = &camera[1];
    *cam = camera[0];
    cam->mode = 1;
    cam->offsetX = 0;
    cam->offsetY = 0;
    cam->viewport.X = int(FIELD_LEFT * g_Main.scale);
    cam->viewport.Y = int(FIELD_TOP * g_Main.scale);
    cam->viewport.Width = int(FIELD_WIDTH * g_Main.scale);
    cam->viewport.Height = int(FIELD_HEIGHT * g_Main.scale);
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);

    cam = &camera[4];
    *cam = camera[0];
    cam->mode = 1;
    cam->offsetX = camera[2].offsetX;
    cam->offsetY = camera[2].offsetY;
    cam->viewport.X = cam->offsetX;
    cam->viewport.Y = cam->offsetY;
    cam->viewport.Width = g_Main.width;
    cam->viewport.Height = g_Main.height;
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);

    cam = &camera[5];
    *cam = camera[2];
    cam->mode = 1;
    cam->offsetX = camera[2].offsetX + int(FIELD_LEFT * g_Main.scale) + int(FIELD_WIDTH * g_Main.scale) / 2;
    cam->offsetY = camera[2].offsetY + int(FIELD_TOP * g_Main.scale);
    cam->viewport.X = camera[2].offsetX + int(FIELD_LEFT * g_Main.scale);
    cam->viewport.Y = camera[2].offsetY + int(FIELD_TOP * g_Main.scale);
    cam->viewport.Width = camera[2].offsetX + int(FIELD_WIDTH * g_Main.scale);
    cam->viewport.Height = camera[2].offsetY + int(FIELD_HEIGHT * g_Main.scale);
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);

    cam = &camera[3];
    *cam = camera[0];
    cam->mode = 3;
    cam->offsetX = 0;
    cam->offsetY = 0;
    cam->viewport.X = int((g_Main.width - (FIELD_WIDTH + FIELD_MARGIN)) / 2);
    cam->viewport.Y = int((g_Main.height - (FIELD_HEIGHT + FIELD_MARGIN)) / 2);
    cam->viewport.Width = int(FIELD_WIDTH + FIELD_MARGIN);
    cam->viewport.Height = int(FIELD_HEIGHT + FIELD_MARGIN);
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);
}

int MotherInf::motherInit(void *)
{
    assetCheck();
    g_GameSpeed = 1.0f;
    g_Mother.clearColor = 0xff000000;
    g_Mother.initCamera();
    g_Mother.initRenderOffset();
    g_Mother.seed = timeGetTime();
    g_GameRandom.Init(g_Mother.seed);
    g_EffectRandom.Init(g_Mother.seed);
    g_SubRandom.Init(g_Mother.seed / 2);
    g_ReserveRandom.Init(g_Mother.seed / 3);
    FPSInf::start();
    InputInf::start();
    g_Sprt->initVertexBuffer();
    g_Mother.mainBlit = NEW_OBJECT(SprtInf);
    g_Mother.secondBlit = NEW_OBJECT(SprtInf);
    g_Mother.thirdBlit = NEW_OBJECT(SprtInf);
    g_Mother.gameBlit = NEW_OBJECT(SprtInf);
    g_Mother.menuBlit = NEW_OBJECT(SprtInf);
    g_DrawFirst = nullptr;
    g_DrawSecond = nullptr;
    return 0;
}

int motherEnd(MotherInf *)
{
    DebugPrint("shutdown MotherInf\n");
    while (g_Sound.Process()) {}

    g_Mother.saveThread.Join();
    g_Mother.SyncCloseSubThread();

    if (g_Mother.fileData) {
        FREE_OBJECT(g_Mother.fileData);
        g_Mother.fileData = nullptr;
    }

    g_Mother.motherStop();
    FPSInf::end(g_FPS);
    InputInf::end(g_Input);
    DebugPrint("VertexBuffer delete\n");
    g_Sprt->deleteVertexBuffer();
    DebugPrint("Sound Stop\n");
    g_Sound.addCommand(4, 0, "dummy");
    g_Archive.Close();
    DELETE_OBJECT(g_Mother.mainBlit);
    DELETE_OBJECT(g_Mother.secondBlit);
    DELETE_OBJECT(g_Mother.thirdBlit);
    DELETE_OBJECT(g_Mother.gameBlit);
    DELETE_OBJECT(g_Mother.menuBlit);
    return 0;
}

int MotherInf::motherCalc(void *param)
{
    if (static_cast<MotherInf *>(param)->flags.closing == 1 && !static_cast<MotherInf *>(param)->subThread.isJoinable())
        g_Mother.setScene(SCENE_EXIT);
    g_Sound.Process();
    g_Sound.FadeUpdate();
    g_Input->Calc();
    if (g_Sprt->pollLoad())
        return FUNC_RETURN_ZERO;
    if (g_Main.getDisplayWait())
        g_Main.addDisplayWait(-1);
    if (g_Main.getDisplayWait()) {
        // No action remains in the release executable.
    }
    if (static_cast<MotherInf *>(param)->threadResult) {
        if (static_cast<MotherInf *>(param)->threadResult == 2)
            return FUNC_RETURN_ZERO;
        return FUNC_NEXT;
    }
    int result = static_cast<MotherInf *>(param)->changeMode();
    if (result != FUNC_NEXT)
        return result;
    return FUNC_NEXT;
}

void MotherInf::motherStop()
{
    g_GameData.setReset(0);
    g_GameData.setInternal1(0);
    if (!g_Mother.flags.closing)
        g_Mother.flags.closing = 1;
    DeleteTask(g_KeyConfig);
    DeleteTask(g_Option);
    GameInf::end(g_Game);
    DeleteTask(g_Title);
    DeleteTask(g_Loading);
    DeleteTask(g_Ending);
    DeleteTask(g_Replay);
    endEffect(0);
    endWeaponStone(0);
    DeleteTask(g_Help);
    DeleteTask(g_Notice);
    DeleteTask(g_StageClear);
}

void MotherInf::releaseSurfaces()
{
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
    g_Mother.renderSurface = nullptr;
}

void MotherInf::initSurfaces()
{
    if (!renderSurface) {
        if (!backBuffer) {
            if (GetDevice()->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer))
                return;
        }
        screenGroup->getTexture(0)->GetSurfaceLevel(0, &renderSurface);
        screenGroup->getTexture(1)->GetSurfaceLevel(0, &compositeSurface);
        if (!mainBlit->isVisible()) {
            if (g_Main.width == 640) {
                screenGroup->initSprite(mainBlit, 0, nullptr);
                screenGroup->initSprite(secondBlit, 7, nullptr);
                screenGroup->initSprite(thirdBlit, 4, nullptr);
                screenGroup->initSprite(gameBlit, 10, nullptr);
                screenGroup->initSprite(menuBlit, 13, nullptr);
            }
            else if (g_Main.width == 960) {
                screenGroup->initSprite(mainBlit, 1, nullptr);
                screenGroup->initSprite(secondBlit, 8, nullptr);
                screenGroup->initSprite(thirdBlit, 5, nullptr);
                screenGroup->initSprite(gameBlit, 11, nullptr);
                screenGroup->initSprite(menuBlit, 14, nullptr);
            }
            else if (g_Main.width == 1280) {
                screenGroup->initSprite(mainBlit, 2, nullptr);
                screenGroup->initSprite(secondBlit, 9, nullptr);
                screenGroup->initSprite(thirdBlit, 6, nullptr);
                screenGroup->initSprite(gameBlit, 12, nullptr);
                screenGroup->initSprite(menuBlit, 15, nullptr);
            }
        }
        if (g_Main.scale == 1.5f)
            thirdBlit->setModeFilter(0);
    } else {
        camera[3] = camera[0];
    }
}

void MotherInf::setRenderOffset(int x, int y)
{
    CameraInf *cam = &camera[2];
    cam->offsetX = x;
    cam->offsetY = y;
    cam->deviceViewport = cam->viewport;
    cam->deviceViewport.X = cam->offsetX;
    cam->deviceViewport.Y = cam->offsetY;
    cam->deviceViewport.Width = g_Main.width;
    cam->deviceViewport.Height = g_Main.height;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);

    cam = &camera[5];
    cam->offsetX = x + int(FIELD_OFFSET_X * g_Main.scale) + int(FIELD_WIDTH * g_Main.scale) / 2;
    cam->offsetY = y + int(FIELD_TOP * g_Main.scale);
    cam->viewport.X = x + int(FIELD_OFFSET_X * g_Main.scale);
    cam->viewport.Y = y + int(FIELD_TOP * g_Main.scale);
    cam->viewport.Width = int(FIELD_WIDTH * g_Main.scale);
    cam->viewport.Height = int(FIELD_HEIGHT * g_Main.scale);
    cam->deviceViewport = cam->viewport;
    cam->topLeft.x = float(cam->deviceViewport.X);
    cam->topLeft.y = float(cam->deviceViewport.Y);
    cam->bottomRight.x = float(cam->deviceViewport.X) + float(cam->deviceViewport.Width);
    cam->bottomRight.y = float(cam->deviceViewport.Y) + float(cam->deviceViewport.Height);
    cameraCalc(cam, &cam->viewport);
}

int CaptureThread(void *);

int MotherInf::snapshot(const char *name)
{
    saveThread.Join();
    IDirect3DSurface9 *surface = nullptr;
    DebugPrint("SnapShot! %s\n", name);
    device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &surface);
    if (!surface)
        return -1;
    strcpy_s(snapshotPath, MAX_PATH, name);
    switch (present.BackBufferFormat) {
    case D3DFMT_R5G6B5:
        DebugPrint("16bit は取り込めない\r\n");
        g_Log.addLog("16bit は取り込めない\r\n");
        goto end;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    {
        D3DLOCKED_RECT rect;
        surface->LockRect(&rect, nullptr, 0);
        g_Mother.snapshotPixels = ALLOCATE(BYTE, rect.Pitch * g_Main.backBufferHeight);
        std::memcpy(g_Mother.snapshotPixels, rect.pBits,
                    rect.Pitch * g_Main.backBufferHeight);
        g_Mother.snapshotPitch = rect.Pitch;
        surface->UnlockRect();

        g_Mother.saveThread.Start(CaptureThread, nullptr);
        break;
    }
    default:
        g_Log.addLog("error : snapShotScreen\n");
        return 1;
    }

end:
    if (surface)
    {
        surface->Release();
        surface = nullptr;
    }
    return 0;
}

int GetEncoderClsid(const wchar_t *mime, CLSID *clsid);

void SavePNG(HBITMAP bitmap, const char *name)
{
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);

    auto image = Gdiplus::Bitmap::FromHBITMAP(bitmap, nullptr);

    wchar_t path[MAX_PATH + 1] = {};
    MultiByteToWideChar(932, 0, name, -1, path, MAX_PATH);

    CLSID clsid;
    if (GetEncoderClsid(L"image/png", &clsid))
    {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_FILE));
        image->Save(path, &clsid);
    }

    delete image;

    Gdiplus::GdiplusShutdown(token);
}

int GetEncoderClsid(const wchar_t *mime, CLSID *clsid)
{
    UINT count = 0;
    UINT size = 0;

    Gdiplus::GetImageEncodersSize(&count, &size);

    if (!size)
        return 0;

    // GetImageEncodersSize returns a byte count. The allocation here uses it as an element count.
    auto codecs = NEW_ARRAY(Gdiplus::ImageCodecInfo, size);
    if (!codecs)
        return 0;

    Gdiplus::GetImageEncoders(count, size, codecs);
    for (UINT i = 0; i < count; ++i) {
        if (!wcscmp(codecs[i].MimeType, mime)) {
            *clsid = codecs[i].Clsid;
            DELETE_ARRAY(codecs);
            return 1;
        }
    }
    DELETE_ARRAY(codecs);
    return 0;
}

int CaptureThread(void *)
{
    auto info = NEW_OBJECT(BITMAPINFO);
    BITMAPFILEHEADER header = {};
    std::memset(&header, 0, sizeof(header));
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    header.bfSize = header.bfOffBits;
    int stride = g_Main.width * 3;
    header.bfSize += stride * g_Main.height;
    info->bmiHeader.biBitCount = 24;
    info->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info->bmiHeader.biWidth = g_Main.width;
    info->bmiHeader.biHeight = g_Main.height;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biCompression = BI_RGB;

    BYTE *src = g_Mother.snapshotPixels;
    RGBTRIPLE *dst;
    HDC dc = GetDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(dc, info, DIB_RGB_COLORS, (void **)&dst, nullptr, 0);
    src = src + g_Mother.camera[2].offsetX * 4 + g_Mother.camera[2].offsetY * g_Mother.snapshotPitch;
    for (int y = g_Main.height - 1; y > -1; --y) {
        RGBQUAD *pixel = (RGBQUAD *)(src + g_Mother.snapshotPitch * y);
        for (int x = 0; x < g_Main.width; ++x) {
            dst->rgbtRed = pixel->rgbRed;
            dst->rgbtGreen = pixel->rgbGreen;
            dst->rgbtBlue = pixel->rgbBlue;
            pixel++;
            dst++;
        }
    }
    SavePNG(bitmap, g_Mother.snapshotPath);
    DeleteObject(bitmap);
    FREE_OBJECT(info);
    FREE_OBJECT(g_Mother.snapshotPixels);
    ReleaseDC(nullptr, dc);
    return 0;
}

int MotherInf::loadConfig(const char *name)
{
    unsigned size;
    g_Mother.config = ConfigInf();
    std::filesystem::path dir(g_Main.dataPath);
    dir /= name;
    std::string file = dir.string();
    const char *filename = file.c_str();
    auto loaded = (ConfigInf *)fileLoad(filename, &size, 1);
    if (!loaded) {
        g_Log.addLog("コンフィグデータが見つからないので初期化しました\r\n");
reset:
        g_Mother.config = ConfigInf();
    } else {
        if (loaded->size != sizeof(ConfigInf)) {
            DebugPrint("Attention : コンフィグファイルのバージョンが変わりました\n");
            FREE_OBJECT(loaded);
            goto reset;
        }
        g_Mother.config = *loaded;
        FREE_OBJECT(loaded);
        if (g_Mother.config.colorFormat >= DISPLAY_COLOR_COUNT ||
            g_Mother.config.soundMode >= 3 ||
            g_Mother.config.effectsEnabled >= 2 ||
            g_Mother.config.displayMode >= DISPLAY_MODE_COUNT ||
            g_Mother.config.frameSkip >= 3 ||
            g_Mother.config.option7d >= 3 ||
            g_Mother.config.version != ConfigInf::Version ||
            size != sizeof(ConfigInf))
            goto reset;
    }
    noVSync = 0;
    if (isDisableFog())
        g_Log.addLog("フォグの使用を抑制します\r\n");
    if (Force16Bit())
        g_Log.addLog("16Bit のテクスチャの使用を強制します\r\n");
    if (IsWindowed())
        g_Log.addLog("ウィンドウモードで起動します\r\n");
    if (isForceRef())
        g_Log.addLog("リファレンスラスタライザを強制します\r\n");
    if (isWinInputOnly())
        g_Log.addLog("パッド、キーボードの入力に DirectInput を使用しません\r\n");
    if (getPreloadBGM())
        g_Log.addLog("ＢＧＭをメモリに読み込みます\r\n");
    if (isDisableVSync()) {
        g_Log.addLog("垂直同期を取りません\r\n");
        g_Mother.noVSync = 1;
    }
    if (isDisableAutoFont())
        g_Log.addLog("文字描画の環境を自動検出しません\r\n");
    if (fileSave(filename, &g_Mother.config, sizeof(ConfigInf))) {
        g_Log.addLogError("ファイルが書き出せません %s\r\n", name);
        g_Log.addLogError("フォルダが書込み禁止属性になっているか、ディスクがいっぱいいっぱいになってませんか？\r\n");
        return -1;
    }
    return 0;
}

int MotherInf::saveConfig()
{
    std::filesystem::path path(g_Main.dataPath);
    path /= "th20.cfg";
    std::string file = path.string();
    const char *name = file.c_str();
    if (fileSave(name,&g_Mother.config,sizeof(ConfigInf))) {
        g_Log.addLogError("ファイルが書き出せません %s\r\n","th20.cfg");
        return -1;
    }
    return 0;
}

void MotherInf::SyncCloseSubThread()
{
    DebugPrint("SyncCloseSubThread\n");
    subThread.Finish();
    subThread.Join();
}

void MotherInf::initRenderOffset()
{
    float x = float(g_Main.backBufferWidth - g_Main.width) / 2;
    float y = float(g_Main.backBufferHeight - g_Main.height) / 2;
    DebugPrint("RenderOffet %f, %f\n", x, y);
    g_Mother.setRenderOffset(int(x), int(y));
}

HRESULT MotherInf::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    g_Sprt->flush();
    return device->SetRenderState(state, value);
}

HRESULT MotherInf::setModeFogOff()
{
    if (fogEnabled != 0) {
        g_Sprt->flush();
        fogEnabled = 0;
        return device->SetRenderState(D3DRS_FOGENABLE, FALSE);
    } else
        return D3D_OK;
}

HRESULT MotherInf::setModeFogOn()
{
    if (fogEnabled != 1) {
        g_Sprt->flush();
        fogEnabled = 1;
        return device->SetRenderState(D3DRS_FOGENABLE, TRUE);
    } else
        return D3D_OK;
}

HRESULT MotherInf::setZWriteOff()
{
    if (zWriteEnabled != 0) {
        g_Sprt->flush();
        zWriteEnabled = 0;
        return device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    } else
        return D3D_OK;
}

HRESULT MotherInf::setZWriteOn()
{
    if (zWriteEnabled != 1) {
        g_Sprt->flush();
        zWriteEnabled = 1;
        return device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    } else
        return D3D_OK;
}

int MotherInf::changeMode()
{
    if (previousMode != currentMode) {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_TIME));
        lastMode = previousMode;
        DebugPrint("scene %d -> %d\r\n", previousMode, currentMode);
        clearColor = 0xff000000;
        switch (currentMode) {
        case SCENE_INIT:
            currentMode = SCENE_LOADING;
            if (!(loading = LoadingInf::start())) {
                currentMode = SCENE_EXIT;
                goto finish;
            }
            break;
        case SCENE_TITLE:
            switch (previousMode) {
            case SCENE_LOADING:
            case SCENE_MODE2:
                startTitle();
                break;
            case SCENE_GAME:
                GameInf::end(g_Game);
                startTitle();
                break;
            case SCENE_ENDING:
                DeleteTask(g_Ending);
                startTitle();
            }
            break;
        case SCENE_RANKING:
            switch (previousMode) {
            case SCENE_GAME:
                GameInf::end(g_Game);
                currentMode = SCENE_TITLE;
                g_TitleMode = TITLE_MODE_RANKING;
                startTitle();
                break;
            case SCENE_ENDING:
                DeleteTask(g_Ending);
                [[fallthrough]];
            case SCENE_MODE2:
                currentMode = SCENE_TITLE;
                g_TitleMode = TITLE_MODE_RANKING;
                startTitle();
            }
            break;
        case SCENE_GAME:
            switch (previousMode) {
            case SCENE_TITLE:
                DeleteTask(g_Title);
            }
            gameStart = 1;
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_REPLAY:
            switch (previousMode) {
            case SCENE_TITLE:
                DeleteTask(g_Title);
            }
            currentMode = SCENE_GAME;
            gameStart = 1;
            GameInf::start(REPLAY_PLAYBACK);
            break;
        case SCENE_NEXT_STAGE: {
            ReplayMode mode = g_Game->isReplay();
            gameStart = 0;
            switch (previousMode) {
            case SCENE_GAME:
                GameInf::end(g_Game);
            }
            currentMode = SCENE_GAME;
            GameInf::start(mode);
            break;
        }
        case SCENE_RESTART:
            GameInf::end(g_Game);
            currentMode = SCENE_GAME;
            gameStart = 1;
            stateB1c = 0;
            getGamePlayData()->resetStage();
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_RETRY:
            if (getGamePlayData()->getStage() != getGamePlayData()->getStartStage())
                currentMode = SCENE_GAME;
            GameInf::end(g_Game);
            if (getGamePlayData()->getStage() == getGamePlayData()->getStartStage())
                currentMode = SCENE_GAME;
            gameStart = 1;
            stateB1c = 0;
            getGamePlayData()->resetStage();
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_RESTART22:
            GameInf::end(g_Game);
            currentMode = SCENE_GAME;
            getGamePlayData()->resetStage();
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_RESTART_REPLAY:
            GameInf::end(g_Game);
            gameStart = 1;
            stateB1c = 0;
            currentMode = SCENE_GAME;
            getGamePlayData()->resetStage();
            GameInf::start(REPLAY_PLAYBACK);
            break;
        case SCENE_RESTART19:
            GameInf::end(g_Game);
            gameStart = 1;
            stateB1c = 1;
            currentMode = SCENE_GAME;
            getGamePlayData()->resetStage();
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_CONTINUE:
            GameInf::end(g_Game);
            gameStart = 1;
            currentMode = SCENE_GAME;
            GameInf::start(REPLAY_RECORD);
            break;
        case SCENE_ENDING:
            switch (previousMode) {
            case SCENE_GAME:
                GameInf::end(g_Game);
            }
            startEnding();
            break;
        case SCENE_EXIT:
finish:
            motherStop();
            return FUNC_RETURN_ZERO;
        case SCENE_ERROR:
            motherStop();
            return FUNC_RETURN_ERROR;
        }
        previousMode = currentMode;
    }
    return FUNC_NEXT;
}

int MotherInf::motherDrawBegin(void *param)
{
    if (g_Mother.renderSurface) {
        g_Mother.GetDevice()->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
        if (g_Mother.GetDevice()->SetRenderTarget(0, g_Mother.renderSurface))
            DebugPrint("error SetRenderTarget\n");
        g_Mother.GetDevice()->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, g_Mother.clearColor, 1.0f, 0);
    }
    else {
        g_Mother.GetDevice()->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, g_Mother.clearColor, 1.0f, 0);
    }
    g_Sprt->resetBoundTile();
    g_Sprt->resetSpriteTexture();
    g_Sprt->resetBlendMode();
    g_Sprt->resetBlend();
    g_Sprt->resetColor();
    g_Sprt->resetTextureFilter();
    g_Sprt->resetDrawTint();
    g_Sprt->releaseSampler();
    g_Sprt->resetMode();
    g_Sprt->shakeY = 0;
    g_Sprt->shakeX = 0;
    g_Sprt->resetDrawPath();
    static_cast<MotherInf *>(param)->setCamera(2);
    return FUNC_NEXT;
}

int MotherInf::motherDrawFirst(void *)
{
    if (g_Mother.renderSurface) {
        {
            g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
            g_Sprt->flush();
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);

            sprtVERTEX3 v[4];
            v[0].position = v[1].position = v[2].position = v[3].position =
                FVector(float(g_Mother.camera[3].viewport.X), float(g_Mother.camera[3].viewport.Y), 0);
            v[1].position.x += float(g_Mother.camera[3].viewport.Width);
            v[2].position.y += float(g_Mother.camera[3].viewport.Height);
            v[3].position.x += float(g_Mother.camera[3].viewport.Width);
            v[3].position.y += float(g_Mother.camera[3].viewport.Height);
            v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1;
            v[0].color = 0xff000000;
            v[1].color = 0xff000000;
            v[2].color = 0xff000000;
            v[3].color = 0xff000000;
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
            g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(sprtVERTEX3));
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            g_Sprt->resetBlend();
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);
        }
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderTarget(0, g_Mother.compositeSurface);
        D3DRECT rect;
        rect.x1 = g_Mother.camera[3].viewport.X;
        rect.y1 = g_Mother.camera[3].viewport.Y;
        rect.x2 = g_Mother.camera[3].viewport.X + g_Mother.camera[3].viewport.Width;
        rect.y2 = g_Mother.camera[3].viewport.Y + g_Mother.camera[3].viewport.Height;
        g_Mother.GetDevice()->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, g_Mother.clearColor, 1.0f, 0);
    }
    return FUNC_NEXT;
}

int MotherInf::BlitMain(void *)
{
    if (g_Mother.renderSurface) {
        if (!g_DrawFirst) {
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            g_Mother.setZWriteOff();
            g_Mother.setCamera(3);
            g_Mother.mainBlit->draw();
            g_Mother.mainBlit->setColor(0xffffffff);
            g_Sprt->Draw(LAYER_SCREEN_STRIP);
            g_Sprt->flush();
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        }
        else
            g_DrawFirst();
    }
    return FUNC_NEXT;
}

int MotherInf::motherDrawSecond(void *)
{
    if (g_Mother.renderSurface) {
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderTarget(0, g_Mother.renderSurface);
        D3DRECT rect;
        rect.x1 = g_Mother.camera[3].viewport.X;
        rect.y1 = g_Mother.camera[3].viewport.Y;
        rect.x2 = g_Mother.camera[3].viewport.X + g_Mother.camera[3].viewport.Width;
        rect.y2 = g_Mother.camera[3].viewport.Y + g_Mother.camera[3].viewport.Height;
        g_Mother.GetDevice()->Clear(1, &rect, D3DCLEAR_ZBUFFER, g_Mother.clearColor, 1.0f, 0);
    }
    return FUNC_NEXT;
}

int MotherInf::Blit2(void *)
{
    if (g_Mother.renderSurface) {
        if (!g_DrawSecond) {
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            g_Mother.setZWriteOff();
            g_Mother.setCamera(3);
            g_Mother.secondBlit->draw();
            g_Mother.secondBlit->setColor(0xffffffff);
            g_Sprt->flush();
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        }
        else
            g_DrawSecond();
    }
    return FUNC_NEXT;
}

int MotherInf::motherDrawThird(void *)
{
    if (g_Mother.renderSurface) {
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderTarget(0, g_Mother.compositeSurface);
        D3DRECT rect;
        rect.x1 = g_Mother.camera[1].viewport.X;
        rect.y1 = g_Mother.camera[1].viewport.Y;
        rect.x2 = g_Mother.camera[1].viewport.X + g_Mother.camera[1].viewport.Width;
        rect.y2 = g_Mother.camera[1].viewport.Y + g_Mother.camera[1].viewport.Height;
        g_Mother.GetDevice()->Clear(1, &rect, D3DCLEAR_ZBUFFER, g_Mother.clearColor, 1.0f, 0);
    }
    return FUNC_NEXT;
}

int MotherInf::Blit3(void *)
{
    if (g_Mother.renderSurface) {
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_Mother.setZWriteOff();
        g_Mother.thirdBlit->draw();
        g_Sprt->flush();
        g_Mother.thirdBlit->setColor(0xffffffff);
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    }
    return FUNC_NEXT;
}

int MotherInf::motherDrawToBackBuffer(void *)
{
    g_Sprt->flush();
    g_Mother.GetDevice()->SetRenderTarget(0, g_Mother.backBuffer);
    g_Mother.GetDevice()->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xff000000, 1.0f, 0);
    return FUNC_NEXT;
}

int MotherInf::BlitBackBuffer(void *)
{
    if (g_Mother.renderSurface) {
        g_Sprt->setCamera(LAYER_HUD_TEXT1, 0);
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        if (g_Mother.getMode() == SCENE_GAME || g_Mother.getMode() == SCENE_NEXT_STAGE) {
            g_Mother.gameBlit->draw();
            g_Mother.gameBlit->setColor(0xffffffff);
        }
        else {
            g_Mother.menuBlit->draw();
            g_Mother.menuBlit->setColor(0xffffffff);
        }
        g_Sprt->flush();
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    }
    return FUNC_NEXT;
}

int MotherInf::motherDrawEnd(void *)
{
    g_Sprt->flush();
    for (int i = 0; i < 3; ++i) {
        g_Mother.camera[3].shift[i].x = 0;
        g_Mother.camera[3].shift[i].y = 0;
        g_Mother.camera[2].shift[i].x = 0;
        g_Mother.camera[2].shift[i].y = 0;
        g_Mother.camera[0].shift[i].x = 0;
        g_Mother.camera[0].shift[i].y = 0;
        g_Mother.camera[1].shift[i].x = 0;
        g_Mother.camera[1].shift[i].y = 0;
    }
    return FUNC_NEXT;
}

SprtID MotherInf::stripScreen(int count, int script)
{
    auto id = g_Mother.screenGroup->sprtNew(nullptr, script, LAYER_SCREEN_STRIP);
    auto sprt = id.getSprt();
    sprt->allocData(sizeof(sprtVERTEXC) * count * 2);
    if (count > 2) {
        sprt->flags.drawMode = 12;
        sprt->flags.textureMode = 3;
        sprt->getParams().i0 = count;
        auto v = (sprtVERTEXC *)sprt->getVertexData();
        for (int i = 0; i < count * 2; ++i) {
            v->position.z = 0;
            v->rhw = 1;
            v->color = 0xffffffff;
            ++v;
        }
    }
    else
        sprt->flags.drawMode = 0;
    return id;
}

int MotherInf::MusicPlay(int index, int track)
{
    if (g_Mother.getPreloadBGM())
        g_Sound.addCommand(4,0,"dummy");
    g_Sound.addCommand(2,index,"dummy");
    g_Score->getScoreSystem()->unlocked[track] = 1;
    return 0;
}

SprtID MotherInf::stripField(int count, int script)
{
    auto id = g_Mother.screenGroup->sprtNew(nullptr, script, LAYER_FIELD_STRIP);
    auto sprt = id.getSprt();
    sprt->allocData(sizeof(sprtVERTEXC) * count * 2);
    if (count > 2) {
        sprt->flags.drawMode = 12;
        sprt->getParams().i0 = count;
        auto v = (sprtVERTEXC *)sprt->getVertexData();
        for (int i = 0; i < count * 2; ++i) {
            v->position.z = 0;
            v->rhw = 1;
            v->color = 0xffffffff;
            ++v;
        }
    }
    else
        sprt->flags.drawMode = 0;
    return id;
}

int MotherInf::MusicLoad(int index, const char *name)
{
    {
        char file[256];
        strcpy_s(file,256,name);
        char *ext = file+strlen(file);
        ext[0] = '.';
        ext[1] = 'w';
        ext[2] = 'a';
        ext[3] = 'v';
        ext[4] = 0;
        g_Sound.addCommand(1,index,file);
    }
    return 1;
}

int MotherInf::MusicStop()
{
    if (g_Mother.getPreloadBGM())
        g_Sound.addCommand(4,0,"dummy");
    else
        g_Sound.addCommand(3,0,"dummy");
    return 0;
}

static SprtID transition[3];
static int transitionActive;

void MotherInf::CloseTransition()
{
    if (stateDb4 == 1) {
        g_Sprt->sendInterrupt(transition[0],2);
        g_Sprt->sendInterrupt(transition[1],2);
        g_Sprt->sendInterrupt(transition[2],2);
        transition[0] = 0;
        transition[1] = 0;
        transition[2] = 0;
        stateDb4 = 2;
    }
    if (transitionActive)
        transitionActive = 0;
}

void MotherInf::CloseTransitionNow()
{
    if (stateDb4 == 1) {
        g_Sprt->sendInterrupt(transition[0],1);
        g_Sprt->sendInterrupt(transition[1],1);
        g_Sprt->sendInterrupt(transition[2],1);
        transition[0] = 0;
        transition[1] = 0;
        transition[2] = 0;
        stateDb4 = 0;
    }
    if (transitionActive)
        transitionActive = 0;
}

int MotherInf::MusicFade(float duration)
{
    {
        float time;
        if (g_GameSpeed.Get() == 0)
            time = duration;
        else if (g_GameSpeed.Get() > 1)
            time = duration;
        else
            time = duration/g_GameSpeed.Get();
        g_Sound.addCommand(5,int(time),"");
    }
    return 0;
}
