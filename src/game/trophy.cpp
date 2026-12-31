#include "core/stdafx.h"
#include "trophy.h"
#include "score.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include "../core/sound.h"
#include <algorithm>
#include <sstream>

static TrophyInf *g_Trophy;
static TrophyMsgInf *g_TrophyMessages;
static char trophyText[TrophyMsgInf::TextSize];

TrophyInf::TrophyInf() noexcept
{
    DebugPrint("initialize TrophyInf\n");
    g_Trophy = this;
}

int TrophyInf::Init(int id)
{
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_TROPHY, "trophy.anm")))
    {
        g_Log.addLog(
            "画面構成データが見つかりません。データが壊れています\r\n");
        return -1;
    }
    calc = createCalcFunc(17, calcFunc, this);
    draw = createDrawFunc(93, drawFunc, this);
    queue.add(id);
    setState(0);
    return 0;
}

TrophyInf::~TrophyInf()
{
    DebugPrint("shutdown TrophyInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Trophy = nullptr;
}

static void entryText(BYTE *dest, std::pmr::string text)
{
    int i = 0;
    auto src = (BYTE *)&text[0];
    BYTE value = 0x77, step = 7;
    BYTE c;
    do
    {
        c = *src;
        *dest = *src ^ value;
        ++i;
        ++src;
        ++dest;
        value = value + step;
        step += 16;
    } while (c);
}

static const char *displayText(const BYTE *src)
{
    int i = 0;
    BYTE value = 0x77, step = 7;
    char c;
    do
    {
        c = *src ^ value;
        trophyText[i] = c;
        ++i;
        ++src;
        value = value + step;
        step += 16;
    } while (c);
    return trophyText;
}

void TrophyInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
}

int InitTrophy()
{
    if (!g_Sprt->readAnim(SPRT_GROUP_TROPHY, "trophy.anm"))
    {
        g_Log.addLog(
            "画面構成データが見つかりません。データが壊れています\r\n");
        return -1;
    }
    g_TrophyMessages = NEW_ARRAY(TrophyMsgInf, TROPHY_CAPACITY);
    {
        unsigned size;
        char *data = (char *)fileLoad("trophy.txt", &size, 0);
        std::pmr::string text(data);
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        text.erase(std::remove(text.begin(), text.end(), '\f'), text.end());
        std::istringstream stream(text);
        std::pmr::string line;
        while (std::getline(stream, line))
        {
            if (line.size() == 0 || line[0] == '#')
            {
                continue;
            }
            else if (line[0] == '\\')
            {
                break;
            }
            else if (line[0] == '@')
            {
                int id = std::stoi(line.substr(1).c_str());
                g_TrophyMessages[id].init();
                g_TrophyMessages[id].id = id;
                std::getline(stream, line);
                entryText(g_TrophyMessages[id].title, line);
                for (int j = 0; j < 2; ++j)
                {
                    for (int k = 0; k < TrophyMsgInf::LineCount; ++k)
                    {
                        do
                        {
                            std::getline(stream, line);
                        } while (line == "");
                        entryText(g_TrophyMessages[id].lines[j][k], line);
                    }
                }
            }
        }
        FREE_OBJECT(data);
    }
    return 0;
}

int ReleaseTrophy()
{
    DeleteTask(g_Trophy);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_TROPHY);
    DELETE_ARRAY(g_TrophyMessages);
    return 0;
}

const char *getTrophyLine(int index, int unlocked, int line)
{
    return g_TrophyMessages[index].id == index
               ? displayText(g_TrophyMessages[index].lines[unlocked][line])
               : nullptr;
}

const char *getTrophyTitle(int index)
{
    return g_TrophyMessages[index].id == index
               ? displayText(g_TrophyMessages[index].title)
               : nullptr;
}

int TrophyInf::calcFunc(void *p)
{
    return static_cast<TrophyInf *>(p)->Calc();
}
int TrophyInf::drawFunc(void *p)
{
    return static_cast<TrophyInf *>(p)->Draw();
}

TrophyInf *startTrophy(int id)
{
    if (g_Score->isTrophy(id))
    {
        return nullptr;
    }

    g_Score->setTrophy(id);
    if (g_Trophy)
    {
        g_Trophy->Add(id);
        return g_Trophy;
    }

    auto trophy = NEW_OBJECT(TrophyInf);
    if (!trophy)
    {
        return nullptr;
    }
    if (trophy->Init(id))
    {
        goto error;
    }
    return trophy;
error:
    if (trophy)
    {
        DELETE_OBJECT(trophy);
    }
    return nullptr;
}

int TrophyInf::Calc()
{
    static const char *captionText = "の実績を手に入れた";
    switch (state)
    {
    case 0:
        if (queue.getSize())
        {
            int id = queue.pull(0);
            setState(1);
            panel = group->sprtNewFront("trophy", 0);
            title = group->sprtNewFront("trophy", 7);
            caption = group->sprtNewFront("trophy", 8);
            g_Sprt->TextCenter(
                title.getSprt(), 0x80c0c0, 0, 2, 0, nullptr, []() {}, "『%s』",
                displayText(g_TrophyMessages[id].title));
            g_Sprt->TextCenter(
                caption.getSprt(), 0x80c0c0, 0, 2, 0, nullptr, []() {},
                captionText);
            g_Sound.Play(79, 0);
        }
    case 1:
        if (timer >= 240)
        {
            if (queue.getSize())
            {
                setState(0);
            }
            else
            {
                setState(2);
            }
        }
        break;
    case 2:
        panel.setErase();
        title.setErase();
        caption.setErase();
        DeleteTask(this);
        return FUNC_NEXT;
    }
    timer++;
    return FUNC_NEXT;
}
