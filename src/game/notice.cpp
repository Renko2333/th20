#include "core/stdafx.h"
#include "notice.h"
#include "mother.h"
#include "stonemenu.h"
#include "../core/log.h"
#include "../core/pad.h"
#include "../core/sound.h"

NoticeInf *g_Notice;

NoticeInf::NoticeInf() noexcept
{
    DebugPrint("initialize NoticeInf\n");
    g_Notice = this;
}

void NoticeInf::sprtNew(int i) { sprites[i] = group->sprtNewFront("notice",i); }

static std::pmr::string noticeText[NOTICE_COUNT][2] = {
    {"no notice","no notice"},
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "追加の『%s』を入手した",
        " 拡散石、集中石、支援石に装備可能 "
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "霊夢『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
    {
        "魔理沙『%s』",
        " エキストラが解放された"
    },
};

int NoticeInf::Init()
{
    calc = createCalcFuncStop(16,calcFunc,this);
    draw = createDrawFuncStop(92,drawFunc,this);
    g_Mother.StartSubThread(LoadThread,nullptr);
    timer = 0;
    state = Start;
    return 0;
}

void NoticeInf::LoadThread(void *)
{
    auto group = g_Sprt->preloadAnim(SPRT_GROUP_HELP_NOTICE,"notice.anm");
    g_Notice->group = group;
    if (!group) {
        g_Log.addLog("画面構成データが見つかりません。データが壊れています\r\n");
        return;
    }
    g_Mother.subThread.Finish();
    g_Notice->calc->setFuncActive();
    g_Notice->draw->setFuncActive();
}

NoticeInf::~NoticeInf()
{
    DebugPrint("shutdown NoticeInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_HELP_NOTICE);
    g_Sprt->deleteSprtGroup(22);
    g_Notice = nullptr;
}

NoticeInf *startNotice(int number)
{
    auto p = NEW_OBJECT(NoticeInf);
    if (!p)
        return nullptr;
    if (p->Init())
        goto error;
    p->SetNumber(number);
    return p;
error:
    if (p) {
        DELETE_OBJECT(p);
    }
    return nullptr;
}

int NoticeInf::Calc()
{
    FVector pos(offsetX,0,0);
    switch (state) {
    case Start:
        state = Active;
        break;
    case Active:
        switch (page.state) {
        case ImagePageInf::Setup:
            select.SetCount(99);
            select = number;
            select.setLoop(1);
            group->getTexData(1)->Clear();
            page.state = ImagePageInf::Menu;
            g_Sound.Play(83,0);
show:
            page.state = ImagePageInf::Display;
            sprtNew(0);
            sprtNew(4);
            sprtNew(5);
            sprtNew(6);
            if (select >= NOTICE_STONE && select <= NOTICE_EXTRA - 1)
                g_Sprt->TextCenter(sprites[5].getSprt(),0xffd080,0,7,0,nullptr,[]() {},
                                    noticeText[select.Get()][0].c_str(),getUpgradeMenu()->getName(select - NOTICE_STONE));
            else if (select >= NOTICE_EXTRA && select <= NOTICE_EXTRA_MARISA - 1)
                g_Sprt->TextCenter(sprites[5].getSprt(),0xffd080,0,7,0,nullptr,[]() {},
                                    noticeText[select.Get()][0].c_str(),getUpgradeMenu()->getName(select - NOTICE_EXTRA));
            else if (select >= NOTICE_EXTRA_MARISA && select <= NOTICE_COUNT - 1)
                g_Sprt->TextCenter(sprites[5].getSprt(),0xffd080,0,7,0,nullptr,[]() {},
                                    noticeText[select.Get()][0].c_str(),getUpgradeMenu()->getName(select - NOTICE_EXTRA_MARISA));
            else
                g_Sprt->TextCenter(sprites[5].getSprt(),0xffd080,0,7,0,nullptr,[]() {},
                                    noticeText[select.Get()][0].c_str());
            g_Sprt->TextCenter(sprites[6].getSprt(),0xffd080,0,8,0,nullptr,[]() {},
                                noticeText[select.Get()][1].c_str());
            timer = 0;
            sprintf_s(page.file,"notice_%.2d.png",select.Get());
            break;
        case ImagePageInf::Reading:
            break;
        case ImagePageInf::Loaded:
            g_Sprt->loadTexture(group->getTexData(1),page.data,page.size,1,0,0);
            FREE_OBJECT(page.data);
            page.data = nullptr;
            group->getTexture(1)->PreLoad();
            sprtNew(0);
            sprtNew(4);
            page.state = ImagePageInf::Display;
            timer = 0;
        case ImagePageInf::Display:
            if (timer < 20)
                break;
            if (PAD_PRESS(2,PAD_CONFIRM)) {
                state = Closing;
                page.state = ImagePageInf::Setup;
                timer = 0;
                g_Sound.Play(7,0);
                select++;
                sendInterrupt1(4);
                sendInterrupt1(0);
            }
            break;
        case ImagePageInf::Change:
            if (timer >= 20)
                goto show;
            break;
        case ImagePageInf::StartExtra:
            extra = extraGroup->sprtNew(nullptr,1);
            page.state = ImagePageInf::DisplayExtra;
            timer = 0;
        case ImagePageInf::DisplayExtra:
            if (timer < 240)
                break;
            if (PAD_PRESS(2,PAD_CONFIRM) && select.Get() > 0) {
                state = ClosingExtra;
                page.state = ImagePageInf::Setup;
                timer = 0;
                g_Sound.Play(7,0);
                select++;
                extra.sendInterrupt1();
            }
        }
        break;
    case Closing:
        if (timer >= 30)
            finished = 1;
        break;
    case ClosingExtra:
        if (timer >= 240)
            finished = 1;
    }
    timer++;
    return FUNC_NEXT;
}
