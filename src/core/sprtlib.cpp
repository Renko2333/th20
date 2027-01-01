#include "core/stdafx.h"
#include "angle.h"
#include "func.h"
#include "../game/game.h"
#include "../game/fps.h"
#include "log.h"
#include "filectrl.h"
#include "grpfont.h"
#include "random.h"
#include <cstdarg>
#include <filesystem>
#include <cmath>
#include "../game/mother.h"
#include <d3dx9.h>

int SprtInf::draw()
{
    return g_Sprt->drawSprt(this);
}

void SprtInf::setPriority(int n)
{
    layer = n;
    PrepareChild();
    if (layer >= LAYER_INGAME_EFFECT_DEATH_START &&
        layer <= LAYER_INGAME_ENTITY_EFFECT)
    {
        flags.origin = 1;
    }
    else if (layer >= LAYER_INGAME_HUD_START &&
             layer <= LAYER_INGAME_HUD_ASCII_FRONT)
    {
        flags.origin = 2;
    }
    else
    {
        flags.origin = 0;
    }
    if ((layer >= LAYER_INGAME_HUD_START && layer <= LAYER_HUD_MENU2) ||
        (layer >= LAYER_OVERLAY_SCREEN_START && layer <= LAYER_OVERLAY_MENU2))
    {
        if (!flags.fixedScaleMode)
        {
            flags.scaleMode = 1;
        }
    }
}

FVector &SprtInf::getOrigin()
{
    return world;
}

Vector2 &SprtInf::getScale()
{
    return scale;
}

BYTE SprtInf::getAlpha()
{
    return rgba.a;
}

void SprtInf::setRGB(DWORD rgb)
{
    rgba.value = (rgba.value & 0xff000000) | (rgb & 0xffffff);
}

void SprtInf::setRotateXValue(float x)
{
    rotation.x = x;
    flags.rotationDirty = 1;
}

void SprtInf::setRotateYValue(float y)
{
    rotation.y = y;
    flags.rotationDirty = 1;
}

void SprtInf::setRotateZValue(float z)
{
    rotation.z = z;
    flags.rotationDirty = 1;
}

void SprtInf::setRotateX(float x)
{
    setRotateXValue(x);
}

void SprtInf::setRotateY(float y)
{
    setRotateYValue(y);
}

void SprtInf::setRotateZ(float value)
{
    setRotateZValue(value);
}

void SprtInf::setDraw()
{
    flags.active = 1;
    if (children[1].Next())
    {
        for (auto item : *children[1].Next())
        {
            (**item)->setDraw();
        }
    }
}

FVector &SprtInf::getPositionAbs(FVector &out)
{
    out = world + position + offset;
    if (parent && !flags.independent)
    {
        if (flags.rotateWithParent)
        {
            rotatePointXY(out, out, parent->getSprtAngle());
        }
        FVector base;
        parent->getPositionAbs(base);
        out += base;
    }
    return out;
}

void SprtInf::deleteData()
{
    if (data)
    {
        g_Memory->debug_free(data);
    }
    data = nullptr;
    dataSize = 0;
    DELETE_OBJECT(func);
    id = 0;
    pc = -1;
    if (state550)
    {
        // Invariant failure in the original cleanup path.
        while (1)
        {
            id = 0;
        }
    }
}

void SprtInf::freeData()
{
    if (data)
    {
        FREE_OBJECT(data);
        dataSize = 0;
    }
}

FVector &SprtID::getOffset()
{
    return getSprtSafe()->getOffset();
}

FVector &SprtID::getPosition()
{
    return getSprtSafe()->getPosition();
}

float SprtID::getScaleW()
{
    return getSprtSafe()->getSprtScaleW();
}

float SprtID::getScaleH()
{
    return getSprtSafe()->getSprtScaleH();
}

FVector &SprtID::getRenderedPosition(FVector &out)
{
    return getSprtSafe()->getScreenVector(out);
}

SprtInf *SprtID::getChild(int script, int index)
{
    auto sprt = getSprt();
    return sprt ? sprt->getChild(script, index) : nullptr;
}

SprtInf *SprtInf::getChild(int number, int n)
{
    auto item = &children[1];
    while (item)
    {
        auto child = item->getData();
        if (child && child != this)
        {
            if (child->originalScript == number || number == -1)
            {
                if (n == 0)
                {
                    return child;
                }
                --n;
            }
            if (child->children[1].Next())
            {
                auto found = child->getChild(number, n);
                if (found)
                {
                    return found;
                }
            }
            if (originalScript == -2 && !item->Next())
            {
                return item->getData();
            }
        }
        item = item->Next();
    }
    return nullptr;
}

SprtID SprtID::getChildID(int script, int index)
{
    SprtID none;
    auto sprt = getSprt();
    none = 0;
    return sprt ? sprt->getChildID(script, index) : none;
}

SprtID SprtInf::getChildID(int number, int n)
{
    auto child = getChild(number, n);
    if (child)
    {
        return child->id;
    }
    SprtID none;
    none = 0;
    return none;
}

void SprtCtrlInf::sendInterrupt(SprtID id, int event)
{
    auto sprt = getSprt(id);
    if (!sprt)
    {
        return;
    }
    for (auto item : sprt->children[1])
    {
        (**item)->sendInterrupt(event);
    }
}

void SprtID::sendInterrupt(int event)
{
    g_Sprt->sendInterrupt(*this, event);
}

void SprtCtrlInf::sendInterruptNow(SprtID id, int event)
{
    auto sprt = getSprt(id);
    if (!sprt)
    {
        return;
    }
    for (auto item : sprt->children[1])
    {
        (**item)->sendInterrupt(event);
        (**item)->anim();
    }
}

void SprtID::sendInterruptNow(int event)
{
    g_Sprt->sendInterruptNow(*this, event);
}

void SprtID::setCalcFunc(SprtCalcFunc fn)
{
    getSprtSafe()->setCalcFunc(fn);
}

void SprtID::setCalcOn()
{
    auto sprt = g_Sprt->getSprt(*this);
    if (!sprt)
    {
        return;
    }
    sprt->setCalcOn();
}

void SprtInf::setCalcOn()
{
    flags.disabled = 0;
    if (children[1].Next())
    {
        for (auto item : *children[1].Next())
        {
            (**item)->setCalcOn();
        }
    }
}

void SprtID::setCalcStop()
{
    auto sprt = g_Sprt->getSprt(*this);
    if (!sprt)
    {
        return;
    }
    sprt->setCalcStop();
}

void SprtInf::setCalcStop()
{
    flags.disabled = 1;
    if (children[1].Next())
    {
        for (auto item : *children[1].Next())
        {
            (**item)->setCalcStop();
        }
    }
}

void SprtID::setColor(DWORD value)
{
    auto sprt = getSprt();
    if (sprt)
    {
        sprt->setColor(value);
    }
}

void SprtID::setDraw()
{
    auto sprt = g_Sprt->getSprt(*this);
    if (!sprt)
    {
        return;
    }
    sprt->setDraw();
}

void SprtID::setHidden()
{
    auto sprt = g_Sprt->getSprt(*this);
    if (!sprt)
    {
        return;
    }
    sprt->setHidden();
}

void SprtInf::setHidden()
{
    flags.active = 0;
    if (children[1].Next())
    {
        for (auto item : *children[1].Next())
        {
            (**item)->setHidden();
        }
    }
}

void SprtCtrlInf::setErase(SprtInf *sprt)
{
    if (!sprt)
    {
        return;
    }
    sprt->deleteState = SprtInf::EraseRequested;
    if (sprt->children[1].Next())
    {
        for (auto item : *sprt->children[1].Next())
        {
            setErase(**item);
        }
    }
}

void SprtCtrlInf::setErase(SprtID id)
{
    auto sprt = getSprt(id);
    setErase(sprt);
}

void SprtID::setErase()
{
    g_Sprt->setErase(*this);
    id = 0;
}

void SprtCtrlInf::setOrigin(SprtID id, const FVector &pos)
{
    auto sprt = getSprt(id);
    if (!sprt)
    {
        return;
    }
    sprt->world = pos;
}

void SprtID::setOrigin(const FVector &pos)
{
    g_Sprt->setOrigin(*this, pos);
}

void SprtInf::setOriginDirect(const FVector &p)
{
    g_Sprt->setOriginDirect(this, p);
}

SprtID SprtListInf::add(SprtInf *sprt)
{
    sprt->list = this;
    normal.Insert(&sprt->link);
    return g_Sprt->getNewID(sprt);
}

SprtID SprtListInf::addFirst(SprtInf *sprt)
{
    sprt->list = this;
    normal.InsertFirst(&sprt->link);
    return g_Sprt->getNewID(sprt);
}

SprtID SprtListInf::addFrontLast(SprtInf *sprt)
{
    sprt->list = this;
    front.Insert(&sprt->link);
    return g_Sprt->getNewID(sprt);
}

SprtID SprtListInf::addFrontFirst(SprtInf *sprt)
{
    sprt->list = this;
    front.InsertFirst(&sprt->link);
    return g_Sprt->getNewID(sprt);
}

static int sprtCalc(void *p)
{
    if (g_Game && g_Game->isPaused() && g_Game->isStopped())
    {
        return FUNC_NEXT;
    }
    return static_cast<SprtCtrlInf *>(p)->Calc();
}

static int sprtCalcFront(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->CalcFront();
}

static int sprtDraw_BACK0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BACK0);
}

static int sprtDraw_BACK1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BACK1);
}

static int sprtDraw_BACK_TOP(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BACK_TOP);
}

static int sprtDraw_INGAME_EFFECT_DEATH_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_EFFECT_DEATH_START);
}

static int sprtDraw_BACK_CARD(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BACK_CARD);
}

static int sprtDraw_INGAME_EFFECT_LINE(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_EFFECT_LINE);
}

static int sprtDraw_INGAME_ENEMY_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_ENEMY_START);
}

static int sprtDraw_ENEMY0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_ENEMY0);
}

static int sprtDraw_ENEMY1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_ENEMY1);
}

static int sprtDraw_ENEMY2(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_ENEMY2);
}

static int sprtDraw_ENEMY3(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_ENEMY3);
}

static int sprtDraw_INGAME_EFFECT_SPARK(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_EFFECT_SPARK);
}

static int sprtDraw_INGAME_ENTITY_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_ENTITY_START);
}

static int sprtDraw_PLAYER_UNDERLAY(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_PLAYER_UNDERLAY);
}

static int sprtDraw_PLAYER_OPTION(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_PLAYER_OPTION);
}

static int sprtDraw_BACK_ITEM(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BACK_ITEM);
}

static int sprtDraw_FRONT_ITEM(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_FRONT_ITEM);
}

static int sprtDraw_FRONT_LASER(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_FRONT_LASER);
}

static int sprtDraw_BULLET_FRONT(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_BULLET_FRONT);
}

static int sprtDraw_INGAME_ENTITY_EFFECT(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_ENTITY_EFFECT);
}

static int sprtDraw_INGAME_HUD_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_HUD_START);
}

static int sprtDraw_INGAME_HUD_SCORE(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_HUD_SCORE);
}

static int sprtDraw_INGAME_HUD_ASCII_BACK(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_HUD_ASCII_BACK);
}

static int sprtDraw_INGAME_HUD_ASCII_FRONT(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_HUD_ASCII_FRONT);
}

static int sprtDraw_INGAME_FRAME_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_FRAME_START);
}

static int sprtDraw_INGAME_FRAME1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_INGAME_FRAME1);
}

static int sprtDraw_HUD_SCREEN_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_SCREEN_START);
}

static int sprtDraw_MESH_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_MESH_START);
}

static int sprtDraw_MESH1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_MESH1);
}

static int sprtDraw_HUD_SCREEN1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_SCREEN1);
}

static int sprtDraw_HUD_TEXT0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_TEXT0);
}

static int sprtDraw_HUD_TEXT1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_TEXT1);
}

static int sprtDraw_HUD_FIELD0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_FIELD0);
}

static int sprtDraw_HUD_FIELD1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_FIELD1);
}

static int sprtDraw_HUD_MENU0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_MENU0);
}

static int sprtDraw_HUD_MENU1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_MENU1);
}

static int sprtDraw_HUD_MENU2(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_MENU2);
}

static int sprtDraw_HUD_FINAL0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_FINAL0);
}

static int sprtDraw_HUD_FINAL1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_HUD_FINAL1);
}

static int sprtDraw_OVERLAY_SCREEN_START(void *p)
{
    g_Sprt->resetCamera();
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_SCREEN_START);
}

static int sprtDraw_OVERLAY_SCREEN1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_SCREEN1);
}

static int sprtDraw_OVERLAY_TEXT0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_TEXT0);
}

static int sprtDraw_OVERLAY_TEXT1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_TEXT1);
}

static int sprtDraw_OVERLAY_FIELD0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_FIELD0);
}

static int sprtDraw_OVERLAY_FIELD1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_FIELD1);
}

static int sprtDraw_OVERLAY_MENU0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_MENU0);
}

static int sprtDraw_OVERLAY_MENU1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_MENU1);
}

static int sprtDraw_OVERLAY_MENU2(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_MENU2);
}

static int sprtDraw_OVERLAY_FINAL0(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_FINAL0);
}

static int sprtDraw_OVERLAY_FINAL1(void *p)
{
    return static_cast<SprtCtrlInf *>(p)->Draw(LAYER_OVERLAY_FINAL1);
}

SprtCtrlInf::SprtCtrlInf() noexcept
{
    g_Quad[0].rhw = g_Quad[1].rhw = g_Quad[2].rhw = g_Quad[3].rhw = 1;
    g_Quad[0].u = 0;
    g_Quad[0].v = 0;
    g_Quad[1].u = 1;
    g_Quad[1].v = 0;
    g_Quad[2].u = 0;
    g_Quad[2].v = 1;
    g_Quad[3].u = 1;
    g_Quad[3].v = 1;
    g_ColorQuad[0].rhw = g_ColorQuad[1].rhw = g_ColorQuad[2].rhw =
        g_ColorQuad[3].rhw = 1;
    g_ColorQuad[0].u = 0;
    g_ColorQuad[0].v = 0;
    g_ColorQuad[1].u = 1;
    g_ColorQuad[1].v = 0;
    g_ColorQuad[2].u = 0;
    g_ColorQuad[2].v = 1;
    g_ColorQuad[3].u = 1;
    g_ColorQuad[3].v = 1;
    vertexBuffer = nullptr;
    lastTextureID = -1;
    cachedBlend = 0;
    blendMode = 0;
    textureFactor = 1;
    drawPath = DRAW_NONE;
    state6000e10 = 0xff;
    colorMode = 0;
    for (int i = 0; i < 4; ++i)
    {
        request[i].group = -1;
    }

    freeList.InitData(nullptr);
    for (auto &slot : pool)
    {
        if (&slot - &pool[0] < DynamicIndex)
        {
            slot.sprite.Reset();
            slot.sprite.ResetCallbacks();
            slot.sprite.index = &slot - &pool[0];
            slot.used = false;
            slot.index = &slot - &pool[0];
            slot.link.InitData(&slot);
            freeList.InsertAfter(&slot.link);
        }
    }
    state6000710 = 0;
    createCalcFunc(44, sprtCalc, this);
    createCalcFunc(14, sprtCalcFront, this);
    createDrawFunc(5, sprtDraw_BACK0, this);
    createDrawFunc(7, sprtDraw_BACK1, this);
    createDrawFunc(9, sprtDraw_BACK_TOP, this);
    createDrawFunc(11, sprtDraw_BACK_CARD, this);
    createDrawFunc(10, sprtDraw_INGAME_EFFECT_DEATH_START, this);
    createDrawFunc(13, sprtDraw_INGAME_EFFECT_LINE, this);
    createDrawFunc(16, sprtDraw_INGAME_ENEMY_START, this);
    createDrawFunc(18, sprtDraw_ENEMY0, this);
    createDrawFunc(20, sprtDraw_ENEMY1, this);
    createDrawFunc(21, sprtDraw_ENEMY2, this);
    createDrawFunc(22, sprtDraw_ENEMY3, this);
    createDrawFunc(24, sprtDraw_INGAME_EFFECT_SPARK, this);
    createDrawFunc(27, sprtDraw_INGAME_ENTITY_START, this);
    createDrawFunc(28, sprtDraw_PLAYER_UNDERLAY, this);
    createDrawFunc(33, sprtDraw_PLAYER_OPTION, this);
    createDrawFunc(34, sprtDraw_BACK_ITEM, this);
    createDrawFunc(37, sprtDraw_FRONT_ITEM, this);
    createDrawFunc(40, sprtDraw_FRONT_LASER, this);
    createDrawFunc(43, sprtDraw_BULLET_FRONT, this);
    createDrawFunc(46, sprtDraw_INGAME_ENTITY_EFFECT, this);
    createDrawFunc(49, sprtDraw_INGAME_HUD_START, this);
    createDrawFunc(50, sprtDraw_INGAME_HUD_SCORE, this);
    createDrawFunc(60, sprtDraw_INGAME_HUD_ASCII_BACK, this);
    createDrawFunc(62, sprtDraw_INGAME_HUD_ASCII_FRONT, this);
    createDrawFunc(64, sprtDraw_INGAME_FRAME_START, this);
    createDrawFunc(65, sprtDraw_INGAME_FRAME1, this);
    createDrawFunc(68, sprtDraw_MESH_START, this);
    createDrawFunc(69, sprtDraw_MESH1, this);
    createDrawFunc(76, sprtDraw_HUD_TEXT0, this);
    createDrawFunc(78, sprtDraw_HUD_TEXT1, this);
    createDrawFunc(98, sprtDraw_HUD_MENU0, this);
    createDrawFunc(100, sprtDraw_HUD_MENU1, this);
    createDrawFunc(103, sprtDraw_HUD_MENU2, this);
    createDrawFunc(105, sprtDraw_HUD_FINAL0, this);
    createDrawFunc(107, sprtDraw_HUD_FINAL1, this);
    createDrawFunc(73, sprtDraw_HUD_SCREEN1, this);
    createDrawFunc(72, sprtDraw_HUD_SCREEN_START, this);
    createDrawFunc(81, sprtDraw_HUD_FIELD0, this);
    createDrawFunc(83, sprtDraw_HUD_FIELD1, this);
    createDrawFunc(63, sprtDraw_OVERLAY_SCREEN_START, this);
    createDrawFunc(74, sprtDraw_OVERLAY_SCREEN1, this);
    createDrawFunc(77, sprtDraw_OVERLAY_TEXT0, this);
    createDrawFunc(79, sprtDraw_OVERLAY_TEXT1, this);
    createDrawFunc(80, sprtDraw_OVERLAY_FIELD0, this);
    createDrawFunc(82, sprtDraw_OVERLAY_FIELD1, this);
    createDrawFunc(99, sprtDraw_OVERLAY_MENU0, this);
    createDrawFunc(101, sprtDraw_OVERLAY_MENU1, this);
    createDrawFunc(104, sprtDraw_OVERLAY_MENU2, this);
    createDrawFunc(106, sprtDraw_OVERLAY_FINAL0, this);
    createDrawFunc(108, sprtDraw_OVERLAY_FINAL1, this);
    g_Mother.GetDevice()->SetVertexShader(nullptr);
    state6000714 = 0;
}

SprtCtrlInf::~SprtCtrlInf()
{
    lists[0].End();
}

const D3DFORMAT SprtCtrlInf::textureFormats[] = {
    D3DFMT_UNKNOWN,  D3DFMT_A8R8G8B8, D3DFMT_A8R8G8B8,
    D3DFMT_A8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_A8R8G8B8,
    D3DFMT_A8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_A8R8G8B8};
const int SprtCtrlInf::textureBytes[] = {4, 4, 4, 4, 4, 4, 4, 4, 4};

void SprtGroupInf::setSpriteData(int i, SprtDataInf *src)
{
    sprites[i] = *src;
    sprites[i].u1 = sprites[i].x / sprites[i].textureWidth;
    sprites[i].u2 = sprites[i].right / sprites[i].textureWidth;
    sprites[i].v1 = sprites[i].y / sprites[i].textureHeight;
    sprites[i].v2 = sprites[i].bottom / sprites[i].textureHeight;
    sprites[i].width = (sprites[i].right - sprites[i].x) / src->scaleX;
    sprites[i].height = (sprites[i].bottom - sprites[i].y) / src->scaleY;
}

int SprtCtrlInf::createTarget(SprtGroupTexInf *info, int width, int height)
{
    info->flags.type = SprtGroupTexInf::RenderTarget;
    if (g_Mother.GetDevice()->CreateTexture(
            width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8,
            D3DPOOL_DEFAULT, &info->texture, nullptr))
    {
        DebugPrint("error D3DXCreateTexture\n");
    }
    info->pixelSize =
        g_Mother.present.BackBufferFormat == D3DFMT_A8R8G8B8 ? 4 : 2;
    return 0;
}

int SprtCtrlInf::createDynamic(SprtGroupTexInf *info, int width, int height,
                               int format)
{
    info->flags.type = SprtGroupTexInf::Dynamic;
    if (g_Mother.GetDevice()->CreateTexture(
            width, height, 1, D3DUSAGE_DYNAMIC, textureFormats[format],
            D3DPOOL_DEFAULT, &info->texture, nullptr))
    {
        DebugPrint("error D3DXCreateTexture\n");
    }
    info->pixelSize = textureBytes[format];
    return width * height * textureBytes[format];
}

int SprtGroupInf::PreLoad(const char *filename)
{
    char buffer[MAX_PATH];
    sprintf_s(buffer, "%s", filename);
    auto source = (SprtHeader *)fileLoad(buffer, nullptr, 0);
    if (!source)
    {
        return -1;
    }
    int numTextures = 0;
    int numScripts = 0;
    int numSprites = 0;
    int index = 0;
    file = source;
    std::filesystem::path path(filename);
    name = path.filename().string<char>();
    stem = path.stem().string<char>();
    const SprtHeader *header = source;
    for (;;)
    {
        ++numTextures;
        numScripts += header->scriptCount;
        numSprites += header->spriteCount;
        if (!header->nextOffset)
        {
            break;
        }
        header = (const SprtHeader *)((const BYTE *)header + header->nextOffset);
    }
    textureCount = numTextures;
    textures = NEW_ARRAY(SprtGroupTexInf, numTextures);
    sprites = NEW_ARRAY(SprtDataInf, numSprites);
    scripts = NEW_ARRAY(int*, numScripts);

    scriptCount = numScripts;
    spriteCount = numSprites;

    header = source;
    for (;;)
    {
        int result = g_Sprt->preloadTexture(this, index, header);
        if (result < 0)
        {
            return 0;
        }

        ++index;
        if (!header->nextOffset)
        {
            break;
        }
        header = (const SprtHeader *)((const BYTE *)header + header->nextOffset);
    }

    templates = NEW_ARRAY(SprtInf, numScripts);

    return 0;
}

SprtGroupInf *SprtCtrlInf::preloadTextureGroup(
    int group,
    const char *filename)
{
    DebugPrint("::preloadAnim : %s\n", filename);

    if (group >= GroupCount)
    {
        g_Log.addLogError("テクスチャ格納先が足りません\r\n");
        return nullptr;
    }

    SprtGroupInf *p;
    {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE_LOAD));

        p = groups.at(group) = NEW_OBJECT(SprtGroupInf);
        p->id = group;
    }
    if (p->PreLoad(filename))
    {
        DELETE_OBJECT(p);
        return nullptr;
    }
    return p;
}

SprtGroupInf *SprtCtrlInf::readAnim(
    int group,
    const char *filename)
{
    return preloadAnim(group, filename);
}

SprtGroupInf *SprtCtrlInf::preloadAnim(
    int group,
    const char *filename)
{
    if (getSprtGroup(group))
    {
        DebugPrint("::preloadAnim already : %s\n", filename);

        return getSprtGroup(group);
    }

    SprtGroupInf *p = preloadTextureGroup(group, filename);

    if (!p)
    {
        return nullptr;
    }

    p->state = 1;

    while (p->state && !g_Mother.flags.closing)
    {
        Sleep(1);
    }

    DebugPrint("::preloadAnimEnd : %s\n", filename);

    return p;
}

int SprtCtrlInf::preloadTexture(
    SprtGroupInf *group,
    int index,
    const void *data)
{
    const int textureByName = 0;

    if (!data)
    {
        g_Log.addLogError("アニメが読み込めません。データが失わ"
                          "れてるか壊れています\r\n");
        return -1;
    }

    const SprtHeader *header = (const SprtHeader *)data;

    if (header->version != SprtHeader::Version)
    {
        g_Log.addLogError("アニメのバージョンが違います\r\n");

        return -1;
    }

    if (header->textureSource == textureByName)
    {
        const char *name = (const char *)header + header->nameOffset;

        if (name[0] != '@')
        {
            char buffer[MAX_PATH];
            sprintf_s(buffer, "%s", name);
            unsigned size;
            void *image = fileLoad(buffer, &size, 1);

            if (!image)
            {
                g_Log.addLogError(
                    "テクスチャ %s "
                    "が読み込めません。データが失われてるか壊れ"
                    "ています\r\n",
                    name);
                return -1;
            }

            group->textures[index].dataSize = size;
            group->textures[index].data = image;
        }
    }

    return 1;
}

bool SprtCtrlInf::isLoaded()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE_LOAD));

    if (g_Mother.flags.closing)
    {
        return true;
    }

    for (auto &group : groups)
    {
        if (group)
        {
            if (group->unload)
            {
                return false;
            }
            else if (group->state)
            {
                return false;
            }
        }
    }

    return true;
}

int SprtCtrlInf::pollLoad()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE_LOAD));
    g_FPS->start(1);

    for (auto &group : groups)
    {
        if (group)
        {
            if (group->unload)
            {
                deleteSprtGroup(group->id);
                group->unload = 0;
            }
            else if (group->state)
            {
                if (!postloadAnim(group))
                {
                    return -1;
                }

                g_FPS->stop(1);

                if (g_FPS->getStopTime(1) > 1.0 / 65.0)
                {
                    return 0;
                }
            }
        }
    }

    return 0;
}

SprtGroupInf *SprtCtrlInf::postloadAnim(SprtGroupInf *group)
{
    DebugPrint("::postloadAnim : %d\n", group->id);
    auto data = group->file;

    int n = 0;

    int script = 0;

    int sprite = 0;

    int textureIndex = 0;

    int loaded = 0;
    SprtHeader *header = data;

    for (;;)
    {
        if (n == group->state - 1)
        {
            int result = postloadTexture(
                group,
                textureIndex,
                sprite,
                script,
                header);
            if (result < 0)
            {
                DebugPrint(
                    "Error ::postload: %s\n",
                    group->name.c_str());
                group->state = 0;

                return nullptr;
            }
            ++loaded;
        }

        sprite += header->spriteCount;
        script += header->scriptCount;
        ++textureIndex;

        if (!header->nextOffset)
        {
            break;
        }

        header =
            (SprtHeader *)((BYTE *)header + header->nextOffset);
        ++n;

        if (n == group->state || loaded)
        {
            group->state++;

            return group;
        }
    }

    for (int i = 0; i < group->scriptCount; ++i)
    {
        group->templates[i].Reset();
        group->templates[i].ResetCallbacks();
        group->setAnim(&group->templates[i], i);
        group->templates[i].scriptTime = -1;
        group->templates[i].age = -1;
        group->templates[i].anim();
    }

    group->state = 0;

    return group;
}

int SprtCtrlInf::postloadTexture(
    SprtGroupInf *group,
    int index,
    int sprite,
    int script,
    void *data)
{
    const int textureByName = 0;

    if (!data)
    {
        DebugPrint(
            "アニメが読み込めません。データが失われてるか壊れて"
            "います %s\n",
            group->name.c_str());
        return -1;
    }

    SprtHeader *header = (SprtHeader *)data;

    if (header->version != SprtHeader::Version)
    {
        g_Log.addLogError(
            "アニメのバージョンが違います %s\n",
            group->name.c_str());
        return -1;
    }

    group->textures[index].header = header;

    if (header->textureSource == textureByName)
    {
        const char *name = (char *)header + header->nameOffset;

        if (name[0] == '@')
        {
            if (name[1] == 'R')
            {
                header->width = (unsigned short)g_Main.width;
                header->height = (unsigned short)g_Main.height;
                createTarget(
                    &group->textures[index],
                    g_Main.width,
                    g_Main.height);
            }
            else
            {
                group->textureBytes += createDynamic(
                    &group->textures[index],
                    header->width,
                    header->height,
                    header->format);
            }
        }
        else
        {
            int bytes = postloadTextureFile(
                &group->textures[index],
                header->format,
                0,
                header->width,
                header->height,
                header->x,
                header->y,
                header->imageWidth,
                header->imageHeight);
            if (bytes < 0)
            {
                DebugPrint(
                    "テクスチャ %s が作成できません。\n",
                    group->name.c_str());
                return -1;
            }
            else
            {
                group->textureBytes += bytes;
            }
        }
    }
    else
    {
        int bytes = loadEmbeddedTexture(
            &group->textures[index],
            (BYTE *)header + header->textureOffset,
            header->format,
            header->width,
            header->height);
        if (bytes < 0)
        {
            DebugPrint(
                "テクスチャ %s が作成できません。\n",
                group->name.c_str());
            return -1;
        }
        else
        {
            group->textureBytes += bytes;
        }
    }

    D3DSURFACE_DESC desc;
    group->textures[index].texture->GetLevelDesc(0, &desc);
    {
        SprtDataInf entry;

        int *offset = (int *)&header[1];

        int i;

        for (i = 0; i < header->spriteCount; ++i, ++offset)
        {
            SprtFileData *s =
                (SprtFileData *)((BYTE *)header + *offset);
            entry.groupID = group->id;
            entry.textureID = group->getTextureID(index);
            entry.textureIndex = index;
            entry.scaleX = float(desc.Width) / header->width;
            entry.scaleY = float(desc.Height) / header->height;
            entry.x = s->x * entry.scaleX;
            entry.y = s->y * entry.scaleY;
            entry.right = (s->x + s->width) * entry.scaleX;
            entry.bottom = (s->y + s->height) * entry.scaleY;
            entry.textureWidth = float(desc.Width);
            entry.textureHeight = float(desc.Height);
            entry.pivotX = s->pivotX;
            entry.pivotY = s->pivotY;
            entry.factorX = s->factorX;
            entry.factorY = s->factorY;
            entry.angle = s->angle;
            group->setSpriteData(sprite, &entry);
            ++sprite;
        }

        for (i = 0; i < header->scriptCount; ++i, offset += 2)
        {
            group->scripts[script] =
                (int *)((BYTE *)header + offset[1]);
            ++script;
        }
    }

    return 1;
}

int getTextureFormat(int format)
{
    if (g_Mother.Force16Bit())
    {
        if (SprtCtrlInf::textureFormats[format] ==
                D3DFMT_A8R8G8B8 ||
            SprtCtrlInf::textureFormats[format] ==
                D3DFMT_UNKNOWN)
        {
            format = 5;
        }
        else if (
            SprtCtrlInf::textureFormats[format] ==
            D3DFMT_R8G8B8)
        {
            format = 3;
        }
    }

    return format;
}

int SprtCtrlInf::loadTexture(
    SprtGroupTexInf *info,
    const void *data,
    unsigned length,
    int format,
    int,
    int embedded)
{
    format = getTextureFormat(format);
    info->dataSize = length;
    info->flags.type = SprtGroupTexInf::Image;
    {
        IDirect3DSurface9 *surface = nullptr;
        info->texture->GetSurfaceLevel(0, &surface);

        if (!embedded)
        {
            D3DXLoadSurfaceFromFileInMemory(
                surface,
                nullptr,
                nullptr,
                data,
                length,
                nullptr,
                D3DX_FILTER_NONE,
                0,
                nullptr);
        }
        else
        {
            const SprtHeader *header = (const SprtHeader *)data;
            const SprtTextureHeader *image =
                (const SprtTextureHeader *)((const BYTE *)data +
                                      header->textureOffset);
            RECT src;
            src.left = 0;
            src.top = 0;
            src.right = image->width;
            src.bottom = image->height;
            D3DXLoadSurfaceFromFileInMemory(
                surface,
                nullptr,
                nullptr,
                (const BYTE *)data + header->textureOffset +
                    sizeof(SprtTextureHeader),
                length,
                nullptr,
                D3DX_FILTER_NONE,
                0,
                nullptr);
        }

        surface->Release();
    }

    updateTexture(info->texture);
    info->pixelSize = textureBytes[format];

    return 0;
}

int SprtCtrlInf::postloadTextureFile(
    SprtGroupTexInf *info,
    int format,
    int,
    int width,
    int height,
    int x,
    int y,
    int imageWidth,
    int imageHeight)
{
    format = getTextureFormat(format);
    info->flags.type = SprtGroupTexInf::Image;

    int w = width > imageWidth ? imageWidth : width;

    int h = height > imageHeight ? imageHeight : height;
    RECT src;
    src.left = x;
    src.top = y;
    src.right = x + w;
    src.bottom = y + h;

    if (info->header->highResolution && g_Main.scale < 2.0f)
    {
        width = int(width * g_Main.scale * 0.5f);
        height = int(height * g_Main.scale * 0.5f);
    }

    RECT dst;
    dst.left = 0;
    dst.top = 0;
    dst.right = width;
    dst.bottom = height;
    D3DXCreateTexture(
        g_Mother.GetDevice(),
        width,
        height,
        1,
        0,
        textureFormats[format],
        D3DPOOL_MANAGED,
        &info->texture);
    IDirect3DSurface9 *surface = nullptr;
    info->texture->GetSurfaceLevel(0, &surface);

    if (D3DXLoadSurfaceFromFileInMemory(
            surface,
            nullptr,
            &dst,
            info->data,
            info->dataSize,
            &src,
            info->header->highResolution && g_Main.scale < 2.0f
                ? D3DX_FILTER_TRIANGLE | D3DX_FILTER_MIRROR_U |
                      D3DX_FILTER_MIRROR_V
                : D3DX_FILTER_NONE,
            0,
            nullptr))
    {
        if (surface)
        {
            surface->Release();
            surface = nullptr;
        }

        return -1;
    }

    if (surface)
    {
        surface->Release();
        surface = nullptr;
    }

    updateTexture(info->texture);
    info->pixelSize = textureBytes[format];

    return width * height * textureBytes[format];
}

int SprtCtrlInf::loadEmbeddedTexture(
    SprtGroupTexInf *info,
    const void *data,
    int format,
    int width,
    int height)
{
    IDirect3DSurface9 *surface = nullptr;
    format = getTextureFormat(format);
    info->flags.type = SprtGroupTexInf::Image;
    const SprtTextureHeader *header = (const SprtTextureHeader *)data;
    RECT src;
    src.left = 0;
    src.top = 0;
    src.right = header->width;
    src.bottom = header->height;
    RECT dst;
    dst.left = 0;
    dst.top = 0;
    dst.right = header->width;
    dst.bottom = header->height;

    if (info->header->highResolution && g_Main.scale < 2.0f)
    {
        dst.right = LONG(dst.right * g_Main.scale * 0.5f);
        dst.bottom = LONG(dst.bottom * g_Main.scale * 0.5f);
        width = int(width * g_Main.scale * 0.5f);
        height = int(height * g_Main.scale * 0.5f);
    }

    if (D3DXCreateTexture(
            g_Mother.GetDevice(),
            width,
            height,
            1,
            0,
            textureFormats[format],
            D3DPOOL_MANAGED,
            &info->texture))
    {
        goto error;
    }

    info->texture->GetSurfaceLevel(0, &surface);
    D3DXIMAGE_INFO image;
    D3DXLoadSurfaceFromFileInMemory(
        surface,
        nullptr,
        &dst,
        (const BYTE *)data + sizeof(SprtTextureHeader),
        header->size,
        nullptr,
        info->header->highResolution && g_Main.scale < 2.0f
            ? D3DX_FILTER_TRIANGLE | D3DX_FILTER_MIRROR_U |
                  D3DX_FILTER_MIRROR_V
            : D3DX_FILTER_NONE,
        0,
        &image);
    info->pixelSize = textureBytes[format];

    if (surface)
    {
        surface->Release();
        surface = nullptr;
    }

    return width * height * textureBytes[format];
error:
    if (surface)
    {
        surface->Release();
        surface = nullptr;
    }

    return -1;
}

void SprtCtrlInf::initVertexBuffer()
{
    quad[0].position.x = quad[2].position.x = -128;
    quad[1].position.x = quad[3].position.x = 128;
    quad[0].position.y = quad[1].position.y = -128;
    quad[2].position.y = quad[3].position.y = 128;
    quad[0].position.z = quad[1].position.z =
        quad[2].position.z = quad[3].position.z = 0;
    quad[0].u = quad[2].u = 0;
    quad[1].u = quad[3].u = 1;
    quad[0].v = quad[1].v = 0;
    quad[2].v = quad[3].v = 1;
    g_WorldQuad[0].position = quad[0].position;
    g_WorldQuad[1].position = quad[1].position;
    g_WorldQuad[2].position = quad[2].position;
    g_WorldQuad[3].position = quad[3].position;
    g_WorldQuad[0].u = quad[0].u;
    g_WorldQuad[0].v = quad[0].v;
    g_WorldQuad[1].u = quad[1].u;
    g_WorldQuad[1].v = quad[1].v;
    g_WorldQuad[2].u = quad[2].u;
    g_WorldQuad[2].v = quad[2].v;
    g_WorldQuad[3].u = quad[3].u;
    g_WorldQuad[3].v = quad[3].v;

    sprtVERTEX2 *vertices = nullptr;
    g_Mother.GetDevice()->CreateVertexBuffer(
        sizeof(quad) * 9,
        0,
        sprtVERTEX2::FVF,
        D3DPOOL_MANAGED,
        &vertexBuffer,
        nullptr);
    void *data;
    vertexBuffer->Lock(0, 0, &data, 0);
    vertices = (sprtVERTEX2 *)data;

    if (!vertices)
    {
        return;
    }

    std::memcpy(&vertices[0], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y += 128;
    }

    std::memcpy(&vertices[12], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y -= 256;
    }

    std::memcpy(&vertices[24], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.x += 128;
    }

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y += 128;
    }

    std::memcpy(&vertices[4], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y += 128;
    }

    std::memcpy(&vertices[16], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y -= 256;
    }

    std::memcpy(&vertices[28], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.x -= 256;
    }

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y += 128;
    }

    std::memcpy(&vertices[8], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y += 128;
    }

    std::memcpy(&vertices[20], quad, sizeof(quad));

    for (int i = 0; i < 4; ++i)
    {
        quad[i].position.y -= 256;
    }

    std::memcpy(&vertices[32], quad, sizeof(quad));

    vertexBuffer->Unlock();
    g_Mother.GetDevice()->SetStreamSource(
        0,
        vertexBuffer,
        0,
        sizeof(sprtVERTEX2));
}

void SprtGroupInf::Release()
{
    if (file)
    {
        g_Sprt->setEraseGroup(this, false);

        for (int i = 0; i < textureCount; ++i)
        {
            g_Sprt->deleteTexture(&textures[i]);
        }

        DELETE_ARRAY(textures);
        DELETE_ARRAY(sprites);
        DELETE_ARRAY(scripts);

        FREE_OBJECT(data);
        FREE_OBJECT(file);

        DELETE_ARRAY(templates);
    }
}

void SprtCtrlInf::setEraseGroup(SprtGroupInf *group, bool keep)
{
    if (!group)
    {
        return;
    }

    for (int i = 0; i < 1; ++i)
    {
        for (auto item : lists[i].normal)
        {
            if ((**item)->group == group->id &&
                (!keep || !(**item)->flags.keep))
            {
                (**item)->deleteState = SprtInf::EraseRequested;
            }
            else if (
                (**item)->spriteGroup == group->id &&
                (!keep || !(**item)->flags.keep))
            {
                (**item)->deleteState = SprtInf::EraseRequested;
            }
        }

        for (auto item : lists[i].front)
        {
            if ((**item)->group == group->id &&
                (!keep || !(**item)->flags.keep))
            {
                (**item)->deleteState = SprtInf::EraseRequested;
            }
            else if (
                (**item)->spriteGroup == group->id &&
                (!keep || !(**item)->flags.keep))
            {
                (**item)->deleteState = SprtInf::EraseRequested;
            }
        }
    }
}

void SprtCtrlInf::deleteSprtGroup(int group)
{
    if (group < 0 || unsigned(group) >= groups.size())
    {
        return;
    }

    if (groups.at(group))
    {
        groups[group]->Release();
        DELETE_OBJECT(groups[group]);
        groups[group] = nullptr;
    }
}

void SprtCtrlInf::deleteTexture(SprtGroupTexInf *info)
{
    if (info->texture)
    {
        info->texture->Release();
        info->texture = nullptr;
    }

    if (info->data)
    {
        FREE_OBJECT(info->data);
    }
}

void SprtCtrlInf::captureTexture(const CopyRequestInf *req)
{
    if (!groups[req->group]->textures[req->texture].texture)
    {
        return;
    }

    flush();
    IDirect3DSurface9 *surface;

    if (groups[req->group]
            ->textures[req->texture]
            .texture->GetSurfaceLevel(0, &surface))
    {
        return;
    }

    RECT src = {
        req->srcX,
        req->srcY,
        req->srcX + req->srcWidth,
        req->srcY + req->srcHeight};
    RECT dst = {
        req->dstX,
        req->dstY,
        req->dstX + req->dstWidth,
        req->dstY + req->dstHeight};
    if (D3DXLoadSurfaceFromSurface(
            surface,
            nullptr,
            &dst,
            g_Mother.backBuffer,
            nullptr,
            &src,
            D3DX_FILTER_POINT,
            0))
    {
        surface->Release();
        return;
    }

    groups[req->group]
        ->textures[req->texture]
        .texture->AddDirtyRect(nullptr);
    surface->Release();
}

void SprtCtrlInf::copySurface(
    int group,
    int index,
    IDirect3DSurface9 *src,
    const RECT *dstRect,
    const RECT *srcRect,
    int noise)
{
    if (!groups[group]->textures[index].texture)
    {
        return;
    }

    flush();
    IDirect3DSurface9 *surface;

    if (groups[group]->textures[index].texture->GetSurfaceLevel(
            0,
            &surface))
    {
        return;
    }

    if (D3DXLoadSurfaceFromSurface(
            surface,
            nullptr,
            dstRect,
            src,
            nullptr,
            srcRect,
            D3DX_FILTER_POINT,
            0))
    {
        surface->Release();
        return;
    }

    if (noise == 1)
    {
        D3DLOCKED_RECT rect;
        HRESULT result = surface->LockRect(
            &rect,
            dstRect,
            0);

        if (result)
        {
            surface->Release();
            return;
        }

        SprtTint *row = (SprtTint *)rect.pBits;

        for (int i = 0; i < dstRect->right - dstRect->left; ++i)
        {
            SprtTint *pixel = row;
            SprtTint color;

            for (int j = 0; j < dstRect->bottom - dstRect->top;
                 ++j)
            {
                color = *pixel;
                pixel->g = BYTE(
                    color.g -
                    color.g * g_EffectRandom.Char() / 0x300);
                pixel->b = BYTE(
                    color.b -
                    color.b * g_EffectRandom.Char() / 0x300);
                pixel->r = BYTE(
                    color.r -
                    color.r * g_EffectRandom.Char() / 0x500);
                pixel->a = 255;
                ++pixel;
            }

            row += rect.Pitch / sizeof(SprtTint);
        }

        surface->UnlockRect();
    }

    surface->Release();
}

void SprtCtrlInf::setCamera(SprtLayer layer, int index)
{
    if (layer == LAYER_SCREEN_STRIP)
    {
        g_Mother.setCameraForPlayer(3, index);
        g_Mother.setModeFogOff();
        camera = index + 1;
    }
    else if (layer == LAYER_STAGE0 || layer == LAYER_STAGE1)
    {
        g_Mother.setCamera(3);
        g_Mother.setModeFogOff();
        camera = 13;
    }
    else if (
        layer <= LAYER_BACK_TOP || (layer >= LAYER_STAGE_BACK &&
                                    layer <= LAYER_FIELD_STRIP))
    {
        camera = 0;
    }
    else if (layer <= LAYER_INGAME_EFFECT_LINE)
    {
        if (camera != index + 1)
        {
            g_Mother.setCameraForPlayer(0, index);
            g_Mother.setModeFogOff();
            camera = index + 1;
        }
    }
    else if (layer <= LAYER_INGAME_EFFECT_SPARK)
    {
        if (camera != index + 3)
        {
            g_Mother.setCameraForPlayer(0, index);
            g_Mother.setModeFogOff();
            camera = index + 3;
        }
    }
    else if (layer <= LAYER_INGAME_ENTITY_EFFECT)
    {
        if (camera != index + 5)
        {
            g_Mother.setCameraForPlayer(0, index);
            g_Mother.setModeFogOff();
            camera = index + 5;
        }
    }
    else if (layer <= LAYER_INGAME_HUD_ASCII_FRONT)
    {
        if (camera != index + 7)
        {
            g_Mother.setCameraField(1, index);
            g_Mother.setZWriteOff();
            g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
        }
    }
    else if (layer <= LAYER_INGAME_FRAME1)
    {
        if (camera != 9)
        {
            g_Mother.setCamera(4);
            g_Mother.setZWriteOff();
            g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
            g_Sprt->shakeX = 0;
            g_Sprt->shakeY = 0;
            camera = 9;
        }
    }
    else if (
        layer <= LAYER_HUD_TEXT1 ||
        (layer >= LAYER_HUD_MENU0 &&
         layer <= LAYER_HUD_MENU2) ||
        (layer >= LAYER_OVERLAY_SCREEN_START &&
         layer <= LAYER_OVERLAY_TEXT1) ||
        (layer >= LAYER_OVERLAY_MENU0 &&
         layer <= LAYER_OVERLAY_MENU2))
    {
        if (camera != 10)
        {
            g_Mother.setCamera(2);
            g_Mother.setZWriteOff();
            g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
            g_Sprt->shakeX = 0;
            g_Sprt->shakeY = 0;
            camera = 10;
        }
    }
    else if (
        (layer >= LAYER_HUD_FIELD0 &&
         layer <= LAYER_HUD_FIELD1) ||
        (layer >= LAYER_OVERLAY_FIELD0 &&
         layer <= LAYER_OVERLAY_FIELD1))
    {
        if (camera != index + 11)
        {
            g_Mother.setCameraField(5, index);
            g_Mother.setZWriteOff();
            g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
            g_Sprt->shakeX = 0;
            g_Sprt->shakeY = 0;
            camera = index + 11;
        }
    }
}

SprtID SprtGroupInf::sprtNew(
    const char *expected,
    int script,
    int layer,
    SprtInf **out)
{
    return sprtNew(
        expected,
        script,
        nullptr,
        0,
        layer,
        0,
        out);
}

SprtID SprtGroupInf::sprtNew(
    const char *expected,
    int script,
    const FVector *pos,
    float angle,
    int layer,
    int options,
    SprtInf **out)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    ++created;
    SprtInf *sprt = g_Sprt->getNewSprt();

    if (out)
    {
        *out = sprt;
    }

    if (expected && stem != expected)
    {
        DebugPrint("期待しているスプライトとスプライトグループ"
                   "が異なります\n");
    }

    SprtListInf *list = &g_Sprt->getList(0);

    int player = 0;

    if ((options & SPRT_SECOND_LIST) || g_Sprt->getCurrentList())
    {
        player = 1;
        list = &g_Sprt->getList(1);
    }

    setInitialState(sprt, script);
    sprt->list = list;
    sprt->flags.linked = 1;

    if (layer >= 0)
    {
        sprt->layer = layer;

        if (layer <= LAYER_INGAME_HUD_ASCII_FRONT)
        {
            sprt->flags.origin = 1;
        }
    }

    if (pos || (options & SPRT_KEEP_WORLD))
    {
        if (options & SPRT_FIELD_POS)
        {
            if (pos)
            {
                sprt->world.x =
                    FIELD_CENTER_X + pos->x;
                sprt->world.y = pos->y + FIELD_TOP;
                sprt->world.z = pos->z;
            }
        }
        else if (pos)
        {
            sprt->world = *pos;
        }
    }
    else
    {
        sprt->world = FVector(0, 0, 0);

        if (pos)
        {
            sprt->position = *pos;
        }
    }

    sprt->rotation.z = angle;

    if (options & SPRT_FRONT)
    {
        sprt->flags.front = 1;
    }
    else
    {
        sprt->flags.front = 0;
    }

    sprt->anim();

    FVector position;
    sprt->getScreenVector(position);
    SprtID result;
    sprt->createFlags = options;

    if ((options & SPRT_FRONT) && (options & SPRT_INSERT_FIRST))
    {
        result = list->addFrontFirst(sprt);
        sprt->flags.animMode = SprtFlag::IgnoreStop;
    }
    else if (options & SPRT_FRONT)
    {
        result = list->addFrontLast(sprt);
        sprt->flags.animMode = SprtFlag::IgnoreStop;
    }
    else if (options & SPRT_INSERT_FIRST)
    {
        result = list->addFirst(sprt);
    }
    else
    {
        result = list->add(sprt);
    }

    return result;
}

SprtID SprtGroupInf::sprtNewChild(
    int script,
    SprtInf *owner,
    int options)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    ++created;
    SprtInf *sprt = g_Sprt->getNewSprt();

    auto list = owner->list;
    sprt->layer = owner->layer;
    sprt->flags.linked = 1;
    sprt->world = FVector(0, 0, 0);
    sprt->list = list;

    if (options & SPRT_FRONT)
    {
        sprt->flags.front = 1;
    }
    else
    {
        sprt->flags.front = 0;
    }

    initSprite(sprt, script, owner);
    SprtID result;
    sprt->createFlags = options;

    if (list)
    {
        if ((options & SPRT_FRONT) && (options & SPRT_INSERT_FIRST))
        {
            result = list->addFrontFirst(sprt);
            sprt->flags.animMode = SprtFlag::IgnoreStop;
        }
        else if (options & SPRT_FRONT)
        {
            result = list->addFrontLast(sprt);
            sprt->flags.animMode = SprtFlag::IgnoreStop;
        }
        else if (options & SPRT_INSERT_FIRST)
        {
            result = list->addFirst(sprt);
        }
        else
        {
            result = list->add(sprt);
        }
    }

    owner->children[1].InsertAfter(&sprt->children[0]);

    return result;
}

SprtID SprtGroupInf::sprtNewRelative(
    int script,
    SprtInf *owner,
    int options)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    ++created;
    SprtInf *sprt = g_Sprt->getNewSprt();

    auto list = owner->list;
    setInitialState(sprt, script);
    sprt->list = list;
    sprt->layer = owner->layer;
    sprt->flags.linked = 1;
    sprt->flags.inheritColor = owner->flags.inheritColor;

    if (options & SPRT_FRONT)
    {
        sprt->flags.front = 1;
    }
    else
    {
        sprt->flags.front = 0;
    }

    owner->getPositionAbs(sprt->world);
    sprt->rotation.x = owner->rotation.x;
    sprt->rotation.y = owner->rotation.y;
    sprt->rotation.z = owner->rotation.z;
    sprt->offset = owner->position;
    sprt->anim();
    SprtID result;
    sprt->createFlags = options;

    if (list)
    {
        if ((options & SPRT_FRONT) && (options & SPRT_INSERT_FIRST))
        {
            result = list->addFrontFirst(sprt);
            sprt->flags.animMode = SprtFlag::IgnoreStop;
        }
        else if (options & SPRT_FRONT)
        {
            result = list->addFrontLast(sprt);
            sprt->flags.animMode = SprtFlag::IgnoreStop;
        }
        else if (options & SPRT_INSERT_FIRST)
        {
            result = list->addFirst(sprt);
        }
        else
        {
            result = list->add(sprt);
        }
    }

    return result;
}

SprtID SprtCtrlInf::getNewID(SprtInf *sprt)
{
    generation++;
    generation &= 0xffff;

    if (generation == 0)
    {
        generation++;
    }

    sprt->id = (generation << IndexBits) | (sprt->index & IndexMask);

    return sprt->id;
}

SprtInf *SprtCtrlInf::getSprt(SprtID id)
{
    if (id == 0)
        return nullptr;

    if ((id & IndexMask) == DynamicIndex)
    {
        for (int i = 0; i < 1; ++i)
        {
            LinkInf<SprtInf *> *item;
            item = lists[i].normal.Find(
                [id](LinkInf<SprtInf *> &entry) {
                    return entry.getData()->id == id;
                });

            if (item)
            {
                return item->getData();
            }

            item = lists[i].front.Find(
                [id](LinkInf<SprtInf *> &entry) {
                    return entry.getData()->id == id;
                });

            if (item)
            {
                return item->getData();
            }
        }

        id = 0;
    }
    else
    {
        int index = id & IndexMask;

        if (!pool[index].used)
        {
            id = 0;

            return nullptr;
        }

        if (pool[index].sprite.id != id)
        {
            id = 0;

            return nullptr;
        }

        return &pool[index].sprite;
    }

    return nullptr;
}

SprtInf *SprtID::getSprt()
{
    auto sprt = g_Sprt->getSprt(*this);

    if (!sprt)
    {
        id = 0;
    }

    return sprt;
}

SprtInf *SprtID::getSprtSafe()
{
    auto sprt = getSprt();

    return sprt ? sprt : &g_Sprt->fallback;
}

void SprtID::changeScript(int script)
{
    auto sprt = g_Sprt->getSprt(*this);

    if (sprt)
    {
        auto group = sprt->getAnimGroup();
        sprt->setEraseFlag();
        *this = group->sprtNew(nullptr, script);
        sprt->group = group->getID();
        sprt->spriteGroup = group->getID();
    }
}

void SprtID::changeSprite(int index)
{
    auto sprt = g_Sprt->getSprt(*this);

    if (sprt)
    {
        auto group = sprt->getAnimGroup();
        group->changeSprite(sprt, index);
    }
}

void SprtInf::changeSprite(int number)
{
    if (getAnimGroup())
    {
        auto animGroup = getAnimGroup();
        animGroup->changeSprite(this, number);
    }
}

void SprtCtrlInf::setRotateZ(SprtID id, float z)
{
    auto sprt = getSprt(id);

    if (!sprt)
    {
        return;
    }

    sprt->setRotateZValue(z);
}

void SprtID::setRotateZ(float z)
{
    g_Sprt->setRotateZ(*this, z);
}

void SprtCtrlInf::setScale(SprtID id, float x, float y)
{
    auto sprt = getSprt(id);

    if (!sprt)
    {
        return;
    }

    sprt->scale.x = x;
    sprt->scale.y = y;
}

void SprtCtrlInf::setScale2(SprtID id, float x, float y)
{
    auto sprt = getSprt(id);

    if (!sprt)
    {
        return;
    }

    sprt->scale2.x = x;
    sprt->scale2.y = y;
}

void SprtID::setScale(float x, float y)
{
    g_Sprt->setScale(*this, x, y);
}

void SprtID::setScale2(float x, float y)
{
    g_Sprt->setScale2(*this, x, y);
}

void SprtID::setUserData(void *p)
{
    getSprtSafe()->userData = p;
}

void SprtCtrlInf::setClosing(
    SprtInf *sprt,
    LinkListInf<SprtInf *> *list)
{
    if (sprt->children[1].Next())
    {
        for (auto item : *sprt->children[1].Next())
        {
            setClosing(**item, list);
        }
    }

    if (sprt->deleteState != SprtInf::Closing)
    {
        sprt->deleteLink.InitData(sprt);
        list->Insert(&sprt->deleteLink);
    }

    sprt->deleteState = SprtInf::Closing;
    sprt->parent = nullptr;
    sprt->owner = nullptr;
    sprt->state554 = 0;
    sprt->state550 = 0;
    sprt->children[0].Cut();
}

void SprtListInf::End()
{
    for (auto item : normal)
    {
        g_Sprt->deleteSprt(**item);
    }

    for (auto item : front)
    {
        g_Sprt->deleteSprt(**item);
    }
}

int SprtCtrlInf::Calc()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    lists[0].Calc();

    return FUNC_NEXT;
}

int SprtCtrlInf::CalcFront()
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));
    spriteCount = 0;
    lists[0].CalcFront();

    return FUNC_NEXT;
}

void SprtListInf::Calc()
{
    LinkListInf<SprtInf *> deleted;
    deleted.Init(nullptr);

    for (auto item : normal)
    {
        (**item)->state554 = 0;
        (**item)->state550 = 0;

        if ((**item)->deleteState == SprtInf::EraseRequested)
        {
            g_Sprt->setClosing(**item, &deleted);
        }
        else if ((**item)->deleteState == SprtInf::Keep)
        {
            if ((**item)->anim())
            {
                g_Sprt->setClosing(**item, &deleted);
            }
        }
    }

    for (auto item : deleted)
    {
        g_Sprt->deleteSprt(**item);
    }
}

void SprtListInf::CalcFront()
{
    LinkListInf<SprtInf *> deleted;
    deleted.Init(nullptr);

    for (auto item : front)
    {
        (**item)->state554 = 0;
        (**item)->state550 = 0;

        if ((**item)->deleteState == SprtInf::EraseRequested)
        {
            g_Sprt->setClosing(**item, &deleted);
        }
        else if ((**item)->deleteState == SprtInf::Keep)
        {
            if ((**item)->anim())
            {
                g_Sprt->setClosing(**item, &deleted);
            }
        }
    }

    for (auto item : deleted)
    {
        g_Sprt->deleteSprt(**item);
    }
}

int SprtCtrlInf::Draw(SprtLayer layer)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));

    for (int i = 0; i < 1; ++i)
    {
        int count = lists[i].DrawList(layer);

        if (count)
        {
            setCamera(layer, i);
            lists[i].Draw();
        }

        count = lists[i].DrawListFront(layer);

        if (count)
        {
            setCamera(layer, i);
            lists[i].Draw();
        }
    }

    return FUNC_NEXT;
}

void SprtListInf::Draw()
{
    for (auto item : drawing)
    {
        g_Sprt->drawSprt(**item);
        g_Sprt->spriteCount++;
    }
}

int SprtListInf::DrawList(SprtLayer layer)
{
    int count = 0;
    drawing.Init(nullptr);

    for (auto item : normal)
    {
        if ((**item)->deleteState == SprtInf::Keep)
        {
            int n = (**item)->layer;

            if (n >= LAYER_OVERLAY_SCREEN1 &&
                n <= LAYER_OVERLAY_MENU2)
            {
                n -= LAYER_OVERLAY_SCREEN1 - LAYER_HUD_SCREEN1;
            }
            else if (n == LAYER_OVERLAY_SCREEN_START)
            {
                n = LAYER_HUD_SCREEN_START;
            }

            if (n == layer)
            {
                (**item)->drawLink.InitData(**item);
                drawing.Insert(&(**item)->drawLink);
                count++;
            }
        }
    }

    return count;
}

void SprtGroupTexInf::Clear()
{
    IDirect3DSurface9 *surface;
    texture->GetSurfaceLevel(0, &surface);

    if (!surface)
    {
        return;
    }

    D3DSURFACE_DESC desc;
    surface->GetDesc(&desc);
    D3DLOCKED_RECT rect;
    surface->LockRect(
        &rect,
        nullptr,
        0);
    std::memset(rect.pBits, 0, rect.Pitch * desc.Height);
    surface->UnlockRect();

    if (surface)
    {
        surface->Release();
        surface = nullptr;
    }
}

SIZE SprtCtrlInf::Text(
    SprtInf *sprt,
    DWORD color,
    DWORD edge,
    int font,
    int x,
    int spacing,
    bool *complete,
    std::function<void()> callback,
    const char *format,
    ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));

    char text[1280];
    va_list args;
    va_start(args, format);
    vsprintf_s(text, format, args);
    va_end(args);

    auto tile = sprt->getTileData();
    RECT rect;
    rect.left = sprt->sourceLeft;
    rect.top = sprt->sourceTop;
    rect.right = sprt->sourceRight;
    rect.bottom = sprt->sourceBottom;
    sprt->flags.visible = 1;

    return setFontTexture(
        getTexture(tile->textureID),
        tile,
        x * 2,
        color,
        edge,
        text,
        sprt->flags.noTextOutline,
        font,
        spacing * 2,
        &rect,
        complete,
        callback);
}

SIZE SprtCtrlInf::TextCenter(
    SprtInf *sprt,
    DWORD color,
    DWORD edge,
    int font,
    int spacing,
    bool *complete,
    std::function<void()> callback,
    const char *format,
    ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));

    float size = fontSize[font];

    char text[1280];
    va_list args;
    va_start(args, format);
    vsprintf_s(text, format, args);
    va_end(args);

    auto tile = sprt->getTileData();
    RECT rect;
    rect.left = sprt->sourceLeft;
    rect.top = sprt->sourceTop;
    rect.right = sprt->sourceRight;
    rect.bottom = sprt->sourceBottom;
    sprt->flags.visible = 1;

    return setFontTexture(
        getTexture(tile->textureID),
        tile,
        int(tile->width / 2 -
            strlen(text) * (size * 2 - 1) / 4),
        color,
        edge,
        text,
        sprt->flags.noTextOutline,
        font,
        spacing * 2,
        &rect,
        complete,
        callback);
}

SIZE SprtCtrlInf::TextRight(
    SprtInf *sprt,
    DWORD color,
    DWORD edge,
    int font,
    int spacing,
    bool *complete,
    std::function<void()> callback,
    const char *format,
    ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SPRITE));

    float size = fontSize[font];

    char text[1280];
    va_list args;
    va_start(args, format);
    vsprintf_s(text, format, args);
    va_end(args);

    auto tile = sprt->getTileData();
    RECT rect;
    rect.left = sprt->sourceLeft;
    rect.top = sprt->sourceTop;
    rect.right = sprt->sourceRight;
    rect.bottom = sprt->sourceBottom;
    sprt->flags.visible = 1;

    return setFontTexture(
        getTexture(tile->textureID),
        tile,
        int(tile->width - strlen(text) * (size * 2 - 1) / 2),
        color,
        edge,
        text,
        sprt->flags.noTextOutline,
        font,
        spacing * 2,
        &rect,
        complete,
        callback);
}

SIZE SprtCtrlInf::setFontTexture(
    IDirect3DTexture9 *tex,
    SprtDataInf *,
    int x,
    DWORD color,
    DWORD edge,
    const char *text,
    int plain,
    int font,
    int spacing,
    const RECT *rect,
    bool *complete,
    std::function<void()> callback)
{
    if (!plain)
    {
        return grpPrint(
            rect,
            x,
            color,
            edge,
            text,
            tex,
            font,
            spacing,
            1,
            complete,
            callback);
    }
    else
    {
        return grpPrint(
            rect,
            x,
            color,
            0,
            text,
            tex,
            font,
            spacing,
            0,
            complete,
            callback);
    }
}

int SprtListInf::DrawListFront(SprtLayer layer)
{
    int count = 0;
    drawing.Init(nullptr);

    for (auto item : front)
    {
        if ((**item)->deleteState == SprtInf::Keep)
        {
            int n = (**item)->layer;

            if (n >= LAYER_HUD_SCREEN1 && n <= LAYER_HUD_MENU2)
            {
                n += LAYER_OVERLAY_SCREEN1 - LAYER_HUD_SCREEN1;
            }
            else if (n == LAYER_HUD_SCREEN_START)
            {
                n = LAYER_OVERLAY_SCREEN_START;
            }
            else
            {
                n = LAYER_OVERLAY_TEXT0;
            }

            if (n == layer)
            {
                (**item)->drawLink.InitData(**item);
                drawing.Insert(&(**item)->drawLink);
                count++;
            }
        }
    }

    return count;
}

SprtInf *SprtCtrlInf::getNewSprt()
{
    if (freeList.Next())
    {
        auto slot = freeList.Next()->getData();
        slot->link.Cut();
        slot->sprite.index = slot->index;
        slot->used = true;

        slot->sprite.Reset();
        slot->sprite.ResetCallbacks();
        slot->sprite.parent = nullptr;
        slot->sprite.owner = nullptr;
        slot->sprite.link.InitData(&slot->sprite);
        slot->sprite.children[0].InitData(&slot->sprite);
        slot->sprite.children[1].InitData(&slot->sprite);

        return &slot->sprite;
    }
    else
    {
        auto sprt = NEW_OBJECT(SprtInf);
        sprt->Reset();
        sprt->ResetCallbacks();
        sprt->index = DynamicIndex;

        return sprt;
    }
}

int SprtCtrlInf::isPooled(SprtInf *sprt)
{
    return sprt >= &pool[0].sprite &&
           sprt <= &pool[PoolSize - 1].sprite;
}

int SprtCtrlInf::deleteSprt(SprtInf *sprt)
{
    if (sprt->func)
    {
        sprt->func->Finish();
        DELETE_OBJECT(sprt->func);
    }

    sprt->freeData();
    sprt->link.Cut();
    sprt->deleteLink.Cut();
    sprt->parent = nullptr;
    sprt->owner = nullptr;

    if (isPooled(sprt))
    {
        pool[sprt->index].used = false;
        freeList.InsertAfter(&pool[sprt->index].link);
        sprt->deleteData();
        sprt->id = 0;
    }
    else
    {
        DELETE_OBJECT(sprt);
    }

    return 0;
}
