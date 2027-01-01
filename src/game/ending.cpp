#include "core/stdafx.h"
#include "ending.h"
#include "ascii.h"
#include "game.h"
#include "mother.h"
#include "score.h"
#include "gallery.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include "../core/pad.h"
#include "../core/screen.h"
#include "../core/sound.h"

EndingInf *g_Ending;
int g_EndingIndex = -1;
static const char *g_EndingFiles[] = {
    "e00a0.msg",
    "e00a1.msg",
    "e00a2.msg",
    "e00a3.msg",
    "e00a4.msg",
    "e00a5.msg",
    "e00a6.msg",
    "e00a7.msg",
    "e01a0.msg",
    "e01a1.msg",
    "e01a2.msg",
    "e01a3.msg",
    "e01a4.msg",
    "e01a5.msg",
    "e01a6.msg",
    "e01a7.msg",
    "e00b.msg",
    "e01b.msg",
    "staff1.msg",
    "staff2.msg",
    "staff3.msg",
    "staff4.msg",
    "staff5.msg"
};

EndingInf::EndingInf() noexcept
{
    DebugPrint("initialize EndingInf\n");
}

int EndingInf::Load()
{
    return message->Load();
}

int EndingInf::Calc()
{
    if (message->Calc())
    {
        if (!flags.playback)
        {
            flags.finished = 1;
            g_Mother.setScreenMode(SCENE_RANKING);
            return FUNC_NEXT;
        }
        else
        {
            flags.finished = 1;
        }
    }
    ++frame;
    if (!message->isLoading() && !isFirstCredits() && message->isOnCredits())
    {
        if ((PAD_KEY(2, PAD_SKIP) || PAD_KEY_FRAMES(2, PAD_SHOT_BIT) >= 20) && frame % 12)
        {
            return FUNC_RESTART;
        }
    }
    return FUNC_NEXT;
}

int EndingInf::Init()
{
    g_Ending = this;
    calc = createCalcFunc(47, calcFunc, this);
    draw = createDrawFunc(87, drawFunc, this);
    g_Ascii->ShowLoading(480, 392);
    number = g_GameData.getEnding();
    flags.playback = 0;
    if (g_EndingIndex >= 0)
    {
        number = g_EndingIndex;
        g_EndingIndex = -1;
        flags.playback = 1;
    }
    else
    {
        if (!g_Score->hasEnding(number))
        {
            flags.first = 1;
        }
        if (!g_Score->hasEnding(18) || !g_Score->hasEnding(19) ||
            !g_Score->hasEnding(20) || !g_Score->hasEnding(21))
        {
            flags.firstCredits = 1;
        }
        g_Score->getScoreSystem()->endings[number] |= 1;
        if (g_GameData.getDifficulty() == 1)
        {
            g_Score->getScoreSystem()->endings[number] |= 2;
        }
        else if (g_GameData.getDifficulty() == 2)
        {
            g_Score->getScoreSystem()->endings[number] |= 4;
        }
        else if (g_GameData.getDifficulty() == 3)
        {
            g_Score->getScoreSystem()->endings[number] |= 8;
        }
        g_Score->getScoreSystem()->endings[18] = 1;
        g_Score->getScoreSystem()->endings[19] = 1;
        g_Score->getScoreSystem()->endings[20] = 1;
        g_Score->getScoreSystem()->endings[21] = 1;
    }
    file = (MessageTable *)fileLoad(getDataPath(g_EndingFiles[number]), nullptr,
                                    0);
    if (!file)
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    message = NEW_OBJECT(EndingMsgInf, ResolvePointer<MsgCommand>(file->entries[0].offset, file), number);

    if (number >= ENDING_COUNT)
    {
        message->startCredits();
    }
    return 0;
}

EndingInf::~EndingInf()
{
    DebugPrint("shutdown EndingInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    DELETE_OBJECT(message);
    message = nullptr;
    g_Sprt->deleteSprtGroup(SPRT_GROUP_ENDING);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_ENDING + 1);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_ENDING + 2);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_ENDING + 3);
    FREE_OBJECT(file);
    file = nullptr;
    g_Ending = nullptr;
    g_CancelScreen = 0;
}

MessageTable *EndingInf::read(const char *name)
{
    auto next = (MessageTable *)fileLoad(getDataPath(name), nullptr, 0);
    FREE_OBJECT(file);
    file = next;
    return file;
}

int EndingInf::LoadThread(void *)
{
    g_Ending->Load();
    return 0;
}

EndingInf *startEnding()
{
    auto p = NEW_OBJECT(EndingInf);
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

EndingMsgInf::EndingMsgInf(MsgCommand *source, int id)
{
    {
        int i = 0;
        for (auto &s : text) {
            s = g_Ascii->getScreenGroup()->sprtNew("text",76+i);
            s.getSprt()->state578 = 16;
            s.getSprt()->state579 = 16;
            s.getSprt()->flags.noTextOutline = 0;
            ++i;
        }
    }
    {
        int i = 0;
        for (auto &s : ruby) {
            s = g_Ascii->getScreenGroup()->sprtNew("text",81+i);
            s.getSprt()->state578 = 16;
            s.getSprt()->state579 = 16;
            s.getSprt()->flags.noTextOutline = 0;
            ++i;
        }
    }
    number = id;
    data = source;
    flags.bit0 = 1;
}

EndingMsgInf::~EndingMsgInf()
{
    worker.Join();
    for (auto &s : text)
        s.setErase();
    for (auto &s : ruby)
        s.setErase();
}

int EndingMsgInf::Load()
{
    groups[group] = g_Sprt->preloadAnim(SPRT_GROUP_ENDING + group,filename);
    flags.loading = 0;
    g_Ascii->HideLoading();
    return 0;
}

int EndingMsgInf::Calc()
{
    if (Anim())
        return 1;
    time++;
    return 0;
}

int EndingMsgInf::Anim()
{
    if (flags.loading)
        return 0;
    while (scriptTime.Get() >= data->time) {
        switch (data->command) {
        default:
        case Stop:
            return -1;
        case ShowLine: {
            std::pmr::string str(dialogText(data->text));
            if (!line) {
                for (int i = 0; i < LineCount; ++i) {
                    text[i].sendInterruptNow3();
                    ruby[i].sendInterruptNow3();
                }
            }
            text[line].sendInterruptNow3();
            ruby[line].sendInterruptNow3();
            if (str[0] == '|') {
                int x = atoi(&str[1]);
                char *p = strchr(&str[1],',');
                int spacing = atoi(&p[1]);
                p = strchr(&p[1],',');
                std::pmr::string annotation(&p[1]);
                g_Ascii->addTask([this,annotation,x,spacing,sprite=ruby[line].getSprt()]() {
                    g_Sprt->Text(sprite,edge,0x20ffffff,18,x,spacing,nullptr,
                                      [sprite]() { sprite->sendAnimInterrupt2(); },annotation.c_str());
                });
            } else {
                g_Ascii->addTask([this,str,sprite=text[line].getSprt()]() {
                    g_Sprt->Text(sprite,color,edge,4,0,0,nullptr,
                                      [sprite]() { sprite->sendAnimInterrupt2(); },str.c_str());
                });
                ++line;
                if (line >= LineCount)
                    line = 0;
            }
        }
            break;
        case ClearText:
            for (int i = 0; i < LineCount; ++i) {
                text[i].sendInterrupt3();
                ruby[i].sendInterrupt3();
            }
            break;
        case Wait:
            if (wait.Get() <= 0)
                wait = data->i[0];
            wait--;
            if (data->i[0] < 0)
                wait = 999;
            if (PAD_PRESS(0,PAD_CONFIRM) || wait.Get() <= 0) {
                g_Sound.Play(0,0);
                wait = 0;
                break;
            }
            if (!g_Ending->isFirst() && (PAD_KEY(0,PAD_SKIP) || PAD_KEY_FRAMES(0,PAD_SHOT_BIT) >= 20) && !(wait%6)) {
                wait = 0;
                break;
            }
            goto waiting;
        case WaitPage:
            if (wait.Get() <= 0)
                wait = data->i[0];
            wait--;
            if (PAD_PRESS(0,PAD_CONFIRM) || wait.Get() <= 0) {
                g_Sound.Play(0,0);
                wait = 0;
                line = 0;
                g_CancelScreen = 0;
                break;
            }
            if (!g_Ending->isFirst() && (PAD_KEY(0,PAD_SKIP) || PAD_KEY_FRAMES(0,PAD_SHOT_BIT) >= 20) && !(wait%6)) {
                wait = 0;
                line = 0;
                g_CancelScreen = 0;
                break;
            }
            goto waiting;
        case LoadGroup:
            g_Ascii->ShowLoading(480,392);
            g_Sprt->deleteSprtGroup(SPRT_GROUP_ENDING + data->i[0]);
            flags.loading = 1;
            filename = &data->text[4];
            group = data->i[0];
            worker.Start(EndingInf::LoadThread,this);
            data = NEXT_MSG_COMMAND(data);
            return 0;
        case ShowSprite:
            sprites[data->i[0]].setErase();
            sprites[data->i[0]] = groups[data->i[1]]->sprtNew(nullptr,data->i[2]);
            break;
        case ShowNormal:
            if (g_GameData.getDifficulty() == 1) {
                sprites[data->i[0]].setErase();
                sprites[data->i[0]] = groups[data->i[1]]->sprtNew(nullptr,data->i[2]);
            }
            break;
        case ShowHard:
            if (g_GameData.getDifficulty() == 2) {
                sprites[data->i[0]].setErase();
                sprites[data->i[0]] = groups[data->i[1]]->sprtNew(nullptr,data->i[2]);
            }
            break;
        case ShowLunatic:
            if (g_GameData.getDifficulty() == 3) {
                sprites[data->i[0]].setErase();
                sprites[data->i[0]] = groups[data->i[1]]->sprtNew(nullptr,data->i[2]);
            }
            break;
        case TextColor:
            color = data->i[0];
            edge = data->i[1];
            break;
        case PlayMusic:
            g_Mother.MusicLoad(0,data->text);
            if (!strcmp(data->text,"bgm/th20_15"))
                g_Mother.MusicPlay(0,15);
            else if (!strcmp(data->text,"bgm/th20_14"))
                g_Mother.MusicPlay(0,16);
            else
                g_Mother.MusicPlay(0,17);
            break;
        case FadeMusic:
            g_Mother.MusicFade(3);
            flags.bit0 = 0;
            break;
        case Credits:
            if (!g_Ending->isPlayback()) {
                startTrophy(number);
                for (int i = 0; i < LineCount; ++i) {
                    text[i].setErase();
                    ruby[i].setErase();
                }
                for (auto s : sprites)
                    s.setErase();
                MessageTable *file;
                if (number == ENDING_CONTINUE || number == ENDING_CONTINUE + 1) {
                    if (!(file = g_Ending->read(g_EndingFiles[22])))
                        return -1;
                } else {
                    switch (g_GameData.getDifficulty()) {
                    default:
                    case 0:
                        if (!(file = g_Ending->read(g_EndingFiles[18])))
                            return -1;
                        break;
                    case 1:
                        if (!(file = g_Ending->read(g_EndingFiles[19])))
                            return -1;
                        break;
                    case 2:
                        if (!(file = g_Ending->read(g_EndingFiles[20])))
                            return -1;
                        break;
                    case 3:
                        if (!(file = g_Ending->read(g_EndingFiles[21])))
                            return -1;
                        break;
                    }
                }
                data = (MsgCommand *)(file->entries[0].offset+std::uintptr_t(file));
                time = 0;
                scriptTime = 0;
                wait = 0;
                color = 0xffffff;
                flags.credits = 1;
            } else
                return -1;
            continue;
        case FadeIn:
            screenNew(SCREEN_FADE_IN_ALL,data->i[0],0,0,0,109);
            break;
        case FadeOut:
            screenNew(SCREEN_FADE_OUT_ALL,data->i[0],0,0,0,109);
        }
        data = NEXT_MSG_COMMAND(data);
    }
    scriptTime++;
waiting:
    return 0;
}
