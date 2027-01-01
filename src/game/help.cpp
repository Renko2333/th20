#include "core/stdafx.h"
#include "help.h"
#include "mother.h"
#include "../core/filectrl.h"
#include "../core/debug.h"
#include "../core/pad.h"
#include "../core/sound.h"
#include <cstdio>

HelpInf *g_Help;

HelpInf::HelpInf() noexcept
{
    DebugPrint("initialize HelpInf\n");
    g_Help = this;
}

void HelpInf::sprtNew(int script, const FVector &pos)
{
    sprites[script] = group->sprtNewFront("help", script, pos);
}

int HelpInf::Init()
{
    calc = createCalcFuncStop(16, calcFunc, this);
    draw = createDrawFuncStop(92, drawFunc, this);
    g_Mother.StartSubThread(GroupLoadThread, nullptr);
    timer = 0;
    state = Start;
    return 0;
}

void HelpInf::GroupLoadThread(void *)
{
    auto group = g_Sprt->preloadAnim(SPRT_GROUP_HELP_NOTICE, "help.anm");
    g_Help->group = group;
    if (!group)
    {
        return;
    }
    g_Mother.subThread.Finish();
    g_Help->calc->setFuncActive();
    g_Help->draw->setFuncActive();
}

HelpInf::~HelpInf()
{
    DebugPrint("shutdown HelpInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_HELP_NOTICE);
    g_Help = nullptr;
}

void HelpInf::FileReadThread(void *)
{
    auto data = fileLoad(g_Help->page.file, &g_Help->page.size, 0);
    g_Help->page.data = data;
    g_Help->page.state = ImagePageInf::Loaded;
    g_Mother.subThread.Finish();
}

void HelpInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
}

int HelpInf::calcFunc(void *p)
{
    return static_cast<HelpInf *>(p)->Calc();
}

int HelpInf::drawFunc(void *p)
{
    return static_cast<HelpInf *>(p)->Draw();
}

int HelpInf::Draw()
{
    return FUNC_NEXT;
}

HelpInf *startHelp()
{
    auto p = NEW_OBJECT(HelpInf);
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

int HelpInf::Calc()
{
    FVector pos(offsetX,0,0);
    switch (state) {
    case Start:
        state = Active;
        break;
    case Active:
        switch (page.state) {
        case ImagePageInf::Setup:
            select.SetCount(9);
            select = 0;
            select.setLoop(1);
            for (int i = 0; i < 9; ++i) {
                sprtNew(i,pos);
                if (select.Get() == i)
                    selectItem(i);
                else
                    sendInterrupt3(i);
            }
            group->getTexData(1)->Clear();
            page.state = ImagePageInf::Menu;
        case ImagePageInf::Menu:
            if (timer < 20)
                break;
            select.setPrevious();
            if (PAD_REPEAT(2,PAD_UP))
                select--;
            if (PAD_REPEAT(2,PAD_DOWN))
                select++;
            if (select.Passed()) {
                g_Sound.Play(10,0);
                for (int i = 0; i < 9; ++i) {
                    if (select.Get() == i)
                        selectItem(i);
                    else
                        sendInterrupt3(i);
                }
            }
            if (PAD_PRESS(2,PAD_CONFIRM)) {
                g_Sound.Play(7,0);
load:
                page.state = ImagePageInf::Reading;
                timer = 0;
                sprintf_s(page.file,"help_%.2d.png",select.Get()+1);
                g_Mother.StartSubThread(FileReadThread,nullptr);
                for (int i = 0; i < 9; ++i)
                    sendInterrupt1(i);
                break;
            }
            if (PAD_PRESS(2,PAD_CANCEL)) {
                g_Sound.Play(9,0);
                for (int i = 0; i < 9; ++i)
                    sendInterrupt1(i);
                state = Closing;
                page.state = ImagePageInf::Setup;
                timer = 0;
                break;
            }
            break;
        case ImagePageInf::Reading:
            break;
        case ImagePageInf::Loaded:
            g_Sprt->loadTexture(group->getTexData(1),page.data,page.size,1,0,0);
            FREE_OBJECT(page.data);
            page.data = nullptr;
            group->getTexture(1)->PreLoad();
            sprtNew(13,pos);
            page.state = ImagePageInf::Display;
            timer = 0;
        case ImagePageInf::Display:
            if (timer < 20)
                break;
            if (PAD_PRESS(2,PAD_DOWN) && select.Get() < 8) {
                page.state = ImagePageInf::Change;
                timer = 0;
                g_Sound.Play(7,0);
                select++;
                sendInterrupt(13,7);
                goto changePage;
            }
            if (PAD_PRESS(2,PAD_UP) && select.Get() > 0) {
                page.state = ImagePageInf::Change;
                timer = 0;
                g_Sound.Play(7,0);
                select--;
                sendInterrupt(13,8);
                goto changePage;
            }
            if (PAD_PRESS(2,PAD_CONFIRM) || PAD_PRESS(2,PAD_CANCEL)) {
                g_Sound.Play(9,0);
                page.state = ImagePageInf::Menu;
                timer = 0;
                sendInterrupt1(13);
                for (int i = 0; i < 9; ++i) {
                    sprtNew(i,pos);
                    if (select.Get() == i)
                        selectItem(i);
                    else
                        sendInterrupt3(i);
                }
                break;
            }
            break;
        case ImagePageInf::Change:
changePage:
            if (timer >= 20)
                goto load;
        }
        break;
    case Closing:
        if (timer >= 30)
            finished = 1;
    }
    timer++;
    return FUNC_NEXT;
}
