#include "core/stdafx.h"
#include "scenes.h"
#include "mother.h"
#include "effect.h"
#include "../core/log.h"
#include "../core/main.h"
#include "../effect/factory.h"

struct EffectDefinition {
    short group, script;
    EffectInitFunc *init;
    // Each entry is 32 bytes. These six words are zero in all fifteen records.
    int parameters[6];
};

static EffectDefinition g_EffectTable[] =
{
    {
        EffectInf::ScreenSwitchGroup,
        0,
        NewScreenSwitch,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewChargePoint,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLine,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLine2,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewShortLine,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLineStone,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLineStone2,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLineSpark,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewFanSpark,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewLineSpark2,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewShortLine2,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewShortLine3,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewPyramid,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewMenuWindow,
        {}
    },
    {
        EffectInf::MainGroup,
        0,
        NewStoneGaugeLine,
        {}
    },
};

EffectInf::EffectInf() noexcept
{
    DebugPrint("initialize EffectInf\n");
}

int EffectInf::Init(int index)
{
    setSlot(index);
    g_GameData.GetSlot(index)->SetEffect(this);
    Load();

    calc = createCalcFuncStop(41, calcFunc, this);
    draw = createDrawFuncStop(42, drawFunc, this);
    PlayFunc();
    for (int i = 0; i < 1024; ++i)
    {
        requests[i].index = -1;
    }
    return 0;
}

int EffectInf::Load()
{
    if (!(groups[BulletGroup] = g_Sprt->readAnim(SPRT_GROUP_BULLET, "bullet.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    if (!(groups[MainGroup] = g_Sprt->readAnim(SPRT_GROUP_EFFECT, "effect.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    if (!(groups[ScreenSwitchGroup] = g_Sprt->readAnim(SPRT_GROUP_SCREEN_SWITCH, "screenswitch.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    loaded = 1;
    return 0;
}

void EffectInf::AllDelete()
{
    g_Sprt->setEraseGroup(SPRT_GROUP_EFFECT, true);
    g_Sprt->setEraseGroup(SPRT_GROUP_BULLET, true);
    requests.fill({});
}

EffectInf::~EffectInf()
{
    worker.Join();
    AllDelete();
    DebugPrint("shutdown EffectInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_EFFECT);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_BULLET);
    g_Sprt->deleteSprtGroup(SPRT_GROUP_SCREEN_SWITCH);
}

int EffectInf::calcFunc(void *p)
{
    return static_cast<EffectInf *>(p)->Calc();
}

int EffectInf::drawFunc(void *p)
{
    return static_cast<EffectInf *>(p)->Draw();
}

int EffectInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    for (int i = 0; i < 1024; ++i)
    {
        if (!active[i].sprite.getSprt())
        {
            active[i].sprite = 0;
        }
    }
    auto request = &requests[0];
    for (int i = 0; i < 1024; ++i)
    {
        if (request->index >= 0)
        {
            if (request->delay <= 0)
            {
                New(request->index, &request->copy, request->sprite);
                request->index = -1;
            }
            else
            {
                --request->delay;
            }
        }
        ++request;
    }
    return FUNC_NEXT;
}

EffectInf *startEffect(int player)
{
    auto effect = NEW_OBJECT(EffectInf);
    if (!effect)
    {
        return nullptr;
    }
    if (effect->Init(player))
    {
        goto error;
    }
    return effect;
error:
    if (effect)
    {
        DELETE_OBJECT(effect);
    }
    return nullptr;
}

void endEffect(int player)
{
    g_GameData.GetSlot(player)->deleteEffect();
}

SprtID EffectInf::New(int index, void *arg, SprtInf *sprite)
{
    auto def = &g_EffectTable[index];
    SprtID result;
    result.InitValue();

    if (def->script >= 0)
    {
        if (!sprite)
        {
            result = groups[def->group]->sprtNew(nullptr, def->script, player);
            sprite = result.getSprt();
            sprite->setDraw();
        }
        else
        {
            result = 0;
        }

        if (def->init)
        {
            def->init(sprite, arg, player);
        }
    }
    return result;
}

SprtID EffectInf::NewFront(int index, void *arg, SprtInf *sprite)
{
    auto def = &g_EffectTable[index];
    SprtID result;
    result.InitValue();

    if (def->script >= 0)
    {
        if (!sprite)
        {
            result = groups[def->group]->sprtNewFront(nullptr, def->script);
            sprite = result.getSprt();
        }
        else
        {
            result = 0;
        }

        if (def->init)
        {
            def->init(sprite, arg, player);
        }
    }
    return result;
}

void EffectInf::NewDelayed(int delay,
                           int index,
                           EffectParam *param,
                           SprtInf *sprite)
{
    auto p = &requests[0];
    for (int i = 0; i < 1024; ++i)
    {
        if (p->index < 0)
        {
            p->index = index;
            p->delay = delay;
            p->param = param;
            p->sprite = sprite;
            std::memcpy(&p->copy, param, sizeof(EffectParam));
            break;
        }
        ++p;
    }
}

void RenderMeshInf::setSlot(int index)
{
    player = index;
    slot = g_GameData.GetSlot(player);
}

void getScreenCoord(FVector point, float *u, float *v)
{
    *u = point.x / g_Main.getScreenWidth();
    *v = point.y / g_Main.getScreenHeight();
    if (*u < 0)
    {
        *u = 0;
    }
    if (*v < 0)
    {
        *v = 0;
    }
}

void RenderMeshInf::FitScreen(float x, float y, float width, float height)
{
    if (!cols)
    {
        return;
    }
    FVector pos(x, y, 0);

    float dx = width / (cols - 1.0f);
    float dy = height / (rows - 1.0f);
    auto vertex = vertices;
    auto point = sourcePoints;

    for (int i = 0; i < cols; ++i)
    {
        pos.y = y;
        for (int j = 0; j < rows; ++j)
        {
            vertex->position = *point = pos;
            getScreenCoord(*point, &vertex->u, &vertex->v);
            vertex->position.x += g_Mother.camera[2].offsetX;
            vertex->position.y += g_Mother.camera[2].offsetY;
            vertex->rhw = 1;
            vertex->color = 0xffffffff;
            pos.y += dy;
            ++point;
            ++vertex;
        }
        pos.x += dx;
    }
    buildVertices();
}

void RenderMeshInf::InitRect(float x, float y, float width, float height)
{
    if (!cols)
    {
        return;
    }
    FVector pos(x + g_Main.getPlayCenterX(player),
                y + g_Main.getPlayCenterY(player),
                0);

    float dx = width / (cols - 1.0f);
    float dy = height / (rows - 1.0f);
    auto vertex = vertices;
    auto point = sourcePoints;

    for (int i = 0; i < cols; ++i)
    {
        for (int j = 0; j < rows; ++j)
        {
            vertex->position = *point = pos;
            getScreenCoord(*point, &vertex->u, &vertex->v);
            vertex->rhw = 1;
            vertex->color = 0xffffffff;
            pos.y += dy;
            ++point;
            ++vertex;
        }
        pos.y = y + g_Main.getPlayCenterY(player);
        pos.x += dx;
    }
    buildVertices();
}

void RenderMeshInf::buildVertices()
{
    if (!cols)
    {
        return;
    }

    auto src = vertices;
    for (int i = 0; i < cols - 1; ++i)
    {
        auto dst = (sprtVERTEXC *)strips[i]->getVertexData();
        for (int j = 0; j < rows; ++j)
        {
            *dst = src[0];
            ++dst;
            *dst = src[rows];
            ++dst;
            ++src;
        }
    }
}

RenderMeshInf::RenderMeshInf(int width, int height, Space space, int index)
{
    if (!g_Mother.renderSurface)
    {
        std::memset(this, 0, sizeof(*this));
        return;
    }

    setSlot(index);
    cols = width;
    rows = height;

    stripIDs = ALLOCATE(SprtID, sizeof(SprtID) * width - 1);
    strips = ALLOCATE(SprtInf*, sizeof(SprtInf *) * width - 1);
    vertices = ALLOCATE(sprtVERTEXC, sizeof(sprtVERTEXC) * width * height);
    sourcePoints = ALLOCATE(FVector, sizeof(FVector) * width * height);
    if (space == Playfield)
    {
        root = g_Mother.stripScreen(2, 0);
        auto sprt = root.getSprt();
        sprt->userData = this;
        sprt->setHidden();
        for (int i = 0; i < cols - 1; ++i)
        {
            stripIDs[i] = g_Mother.stripScreen(height, 0);
            strips[i] = stripIDs[i].getSprt();
            strips[i]->flags.blendMode = 0;
            strips[i]->flags.origin = 0;
        }
    }
    else
    {
        int script = g_Main.width == 640 ? 13 : g_Main.width == 960 ? 14 : 15;
        root = g_Mother.stripField(2, script);
        auto sprt = root.getSprt();
        sprt->userData = this;
        sprt->setHidden();
        sprt->setPriority(LAYER_MESH_START);
        for (int i = 0; i < cols - 1; ++i)
        {
            stripIDs[i] = g_Mother.stripField(height, script);
            strips[i] = stripIDs[i].getSprt();
            strips[i]->flags.blendMode = 0;
            strips[i]->flags.origin = 0;
            strips[i]->setPriority(LAYER_MESH_START);
        }
    }
}
