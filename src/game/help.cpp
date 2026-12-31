#include "core/stdafx.h"
#include "help.h"
#include "mother.h"
#include "../core/filectrl.h"
#include "../core/main.h"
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
    state = 0;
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
    auto data = fileLoad(g_Help->file, &g_Help->size, 0);
    g_Help->data = data;
    g_Help->stateB8 = 3;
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
    FVector pos(offset,0,0);
    switch (state) {
    case 0:
        state = 1;
        break;
    case 1:
        switch (stateB8) {
        case 0:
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
            stateB8 = 1;
        case 1:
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
                stateB8 = 2;
                timer = 0;
                sprintf_s(file,"help_%.2d.png",select.Get()+1);
                g_Mother.StartSubThread(FileReadThread,nullptr);
                for (int i = 0; i < 9; ++i)
                    sendInterrupt1(i);
                break;
            }
            if (PAD_PRESS(2,PAD_CANCEL)) {
                g_Sound.Play(9,0);
                for (int i = 0; i < 9; ++i)
                    sendInterrupt1(i);
                state = 2;
                stateB8 = 0;
                timer = 0;
                break;
            }
            break;
        case 2:
            break;
        case 3:
            g_Sprt->loadTexture(group->getTexData(1),data,size,1,0,0);
            FREE_OBJECT(data);
            data = nullptr;
            group->getTexture(1)->PreLoad();
            sprtNew(13,pos);
            stateB8 = 4;
            timer = 0;
        case 4:
            if (timer < 20)
                break;
            if (PAD_PRESS(2,PAD_DOWN) && select.Get() < 8) {
                stateB8 = 5;
                timer = 0;
                g_Sound.Play(7,0);
                select++;
                sendInterrupt(13,7);
                goto changePage;
            }
            if (PAD_PRESS(2,PAD_UP) && select.Get() > 0) {
                stateB8 = 5;
                timer = 0;
                g_Sound.Play(7,0);
                select--;
                sendInterrupt(13,8);
                goto changePage;
            }
            if (PAD_PRESS(2,PAD_CONFIRM) || PAD_PRESS(2,PAD_CANCEL)) {
                g_Sound.Play(9,0);
                stateB8 = 1;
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
        case 5:
changePage:
            if (timer >= 20)
                goto load;
        }
        break;
    case 2:
        if (timer >= 30)
            finished = 1;
    }
    timer++;
    return FUNC_NEXT;
}
