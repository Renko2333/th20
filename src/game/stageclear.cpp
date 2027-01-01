#include "core/stdafx.h"
#include "stageclear.h"
#include "game.h"
#include "mother.h"
#include "ascii.h"
#include "../core/debug.h"
#include "../core/number.h"
#include "../core/pad.h"
#include "../core/screen.h"

StageClearInf *g_StageClear;

StageClearInf::StageClearInf() noexcept
{
    DebugPrint("initialize StageClearInf\n");
    g_StageClear = this;
}

StageClearInf::~StageClearInf()
{
    DebugPrint("shutdown StageClearInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    effect.setErase();
    g_StageClear = nullptr;
}

int StageClearInf::Init(int type)
{
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_FRONT,"fronttr.anm")))
        return -1;

    calc = createCalcFunc(45,calcFunc,this);
    draw = createDrawFunc(86,drawFunc,this);
    state = ShowBonus;
    timer = 0;
    mode = type;
    return 0;
}

int StageClearInf::Calc()
{
    switch (state) {
    case ShowBonus:
        g_Game->setClear();
        panel = group->sprtNew("front",111);
        bonus = g_GameData.getStage()*100000;
        bonus += getCharaData(0)->getTally() *
            (getCharaData(0)->getStoneCountRed()+getCharaData(0)->getStoneCountBlue()+
             getCharaData(0)->getStoneCountGreen()+getCharaData(0)->getStoneCountYellow());
        bonus += (getCharaData(0)->getStoneRankRed()+getCharaData(0)->getStoneRankBlue()+
                  getCharaData(0)->getStoneRankGreen()+getCharaData(0)->getStoneRankYellow())*100000;
        bonus -= bonus%10;
        g_GameData.addScore(bonus);
        state = Prepare;
        state1c = 0;
        g_CancelScreen = 0;
    case Prepare:
        state = Wait;
    case Wait:
        if (timer >= 120 && (PAD_PRESS(0,PAD_CONFIRM) || timer >= 300)) {
            if (g_Game)
                g_Game->state.started = 0;
            panel.setErase();
            {
                state = Closing;
                timer = 0;
            }
            g_Mother.MusicFade(2);
            break;
        }
        break;
    case Closing:
        if (timer == 10) {
            if (g_Game)
                g_Game->StageEnd();
            DeleteTask(this);
            return FUNC_NEXT;
        }
    }
    timer++;
    return FUNC_NEXT;
}

StageClearInf *startStageClear(int mode)
{
    if (g_StageClear)
        DeleteTask(g_StageClear);
    auto task = NEW_OBJECT(StageClearInf);
    if (!task)
        return nullptr;
    if (task->Init(mode))
        goto error;
    return task;
error:
    if (task) {
        DELETE_OBJECT(task);
    }
    return nullptr;
}

int StageClearInf::Draw()
{
    if (panel.isAlive() && !g_Game->isSuspended()) {
        FVector pos(224,200,0);
        g_Ascii->reset();
        g_Ascii->setAlpha(panel.getSprt()->getRGB().a);
        g_Ascii->setFont(4);
        g_Ascii->setAnchor(0,0);
        g_Ascii->JPrintf({224,200,0},"クリアステータス");
        g_Ascii->JPrintf({224,230,0},"赤の異変レベル　　　%d",getCharaData(0)->getStoneCountRed());
        g_Ascii->JPrintf({224,250,0},"青の異変レベル　　　%d",getCharaData(0)->getStoneCountBlue());
        g_Ascii->JPrintf({224,270,0},"黄の異変レベル　　　%d",getCharaData(0)->getStoneCountYellow());
        g_Ascii->JPrintf({224,290,0},"緑の異変レベル　　　%d",getCharaData(0)->getStoneCountGreen());
        char text[256];
        ToCommaString(text,256,bonus);
        g_Ascii->JPrintf({224,320,0},"クリアボーナス　　　%s",text);
        g_Ascii->setStyle(4);
        g_Ascii->reset();
    }
    if (!g_Game)
        return FUNC_NEXT;
    if (g_Game->isSuspended() || state != Wait) {
        panel.setHidden();
        return FUNC_NEXT;
    } else
        panel.setDraw();
    return FUNC_NEXT;
}
