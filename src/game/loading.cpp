#include "core/stdafx.h"
#include "loading.h"
#include "ascii.h"
#include "fps.h"
#include "mother.h"
#include "playdata.h"
#include "../core/main.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include "../core/sound.h"

class EffectInf;
class WeaponStoneInf;
class StoneMenuInf;

int LoadAllFront();
int UnloadTextures();
int ResourceHook();

EffectInf *startEffect(int player);
void endEffect(int player);

WeaponStoneInf *startWeaponStone(int player);
void endWeaponStone(int player);

StoneMenuInf *startStoneMenu(int player);
void eraseStoneMenu(int player);

void startScore();
void endScore();

int InitTrophy();
int ReleaseTrophy();

LoadingInf *g_Loading;

int InitResources()
{
    if (LoadAllFront())
    {
        return -1;
    }

    if (!startEffect(0))
    {
        return -1;
    }

    if (!startWeaponStone(0))
    {
        return -1;
    }

    if (!startStoneMenu(0))
    {
        return -1;
    }

    if (ResourceHook())
    {
        return -1;
    }

    if (ResourceHook())
    {
        return -1;
    }

    if (InitTrophy())
    {
        return -1;
    }

    if (ResourceHook())
    {
        return -1;
    }

    return 0;
}

int ReleaseResources()
{
    endEffect(0);
    endWeaponStone(0);
    eraseStoneMenu(0);

    UnloadTextures();
    ResourceHook();
    ResourceHook();
    ReleaseTrophy();
    ResourceHook();

    return 0;
}

LoadingInf::LoadingInf() noexcept
{
    DebugPrint("initialize LoadingInf\n");
    g_Loading = this;
    flag.active = 1;
}

int LoadingInf::Init()
{
    calc = createCalcFuncStop(7, calcFunc, this);
    draw = createDrawFuncStop(88, drawFunc, this);

    startScore();
    worker.Start(LoadThread, this);

    g_GameData.GetSlot(0)->SetData(getGamePlayData()->getPlayer(0));

    return 0;
}

int LoadingInf::LoadThread(LoadingInf *loading)
{
    Sleep(2000);

    DebugPrint("LoadThread 1\n");
    loading = g_Loading;

    if (!(loading->group = g_Sprt->preloadAnim(SPRT_GROUP_SIG, "sig.anm")))
    {
        goto error;
    }

    loading->draw->setFuncActive();
    loading->showLogo = 1;

    DebugPrint("LoadThread 2\n");
    g_Mother.screenGroup = g_Sprt->preloadAnim(SPRT_GROUP_TEXT, "text.anm");

    if (!g_Mother.screenGroup)
    {
        goto error;
    }

    DebugPrint("LoadThread 3\n");

    if (!AsciiInf::start())
    {
        g_Log.addLog("error : 文字の初期化に失敗しました\r\n");
        goto error;
    }

    loading->showText = 1;

    DebugPrint("LoadThread 3\n");

    if (g_Sound.LoadBGMFormat("../../bgm/thbgm.fmt"))
    {
        g_Log.addLog("error : BGM の初期化に失敗しました\r\n");
    }

    DebugPrint("LoadThread 5\n");
    g_Sound.Init(g_Main.getWindow());
    g_Sound.SetVolume();

    DebugPrint("LoadThread 6\n");

    if (fileExists("thbgm.dat"))
    {
        if (!g_Mother.getPreloadBGM())
        {
            g_Sound.StartStreaming("thbgm.dat");
        }
        else
        {
            strcpy_s(g_Sound.filename, 32, "thbgm.dat");
        }
    }

    DebugPrint("LoadThread 7\n");
    InitResources();

    while (!g_Sprt->isLoaded())
    {
        Sleep(1);
    }

    DebugPrint("loading finish\n");
    loading->calc->setFuncActive();
    g_FPS->stop(0);

    return 0;
error:
    g_Mother.setScene(SCENE_EXIT);
    loading->calc->setFuncActive();

    return 0;
}

LoadingInf::~LoadingInf()
{
    DebugPrint("shutdown LoadingInf\n");
    worker.Join();

    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);

    ReleaseResources();
    g_Sprt->deleteSprtGroup(SPRT_GROUP_SIG);
    g_Loading = nullptr;

    DeleteTask(g_Ascii);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_TEXT);
    endScore();
}

int LoadingInf::calcFunc(void *p)
{
    return static_cast<LoadingInf *>(p)->Calc();
}

int LoadingInf::drawFunc(void *p)
{
    return static_cast<LoadingInf *>(p)->Draw();
}

int LoadingInf::Calc()
{
    if (flag.active)
    {
        g_Mother.initSurfaces();
        g_Main.waitIndex = FRAME_WAIT_MENU;
        g_Ascii->Play();
        g_Mother.flags.bit9 = 0;
        g_Mother.setScene(SCENE_TITLE);
        flag.active = 0;
    }

    return FUNC_NEXT;
}

LoadingInf *LoadingInf::start()
{
    auto p = NEW_OBJECT(LoadingInf);

    if (!p)
    {
        return nullptr;
    }

    if (p->Init())
    {
        goto error;
    }

    return p;
error:
    if (p)
    {
        DELETE_OBJECT(p);
    }

    return nullptr;
}

int LoadingInf::Draw()
{
    if (showLogo == 1)
    {
        id = group->sprtNew("sig", 0);
        ++showLogo;
    }

    if (showText == 1)
    {
        g_Ascii->ShowLoading(480, 392);
        ++showText;
    }
    ++frames;

    return FUNC_NEXT;
}
