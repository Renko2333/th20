#include "core/stdafx.h"
#include "sprtlib.h"
#include "angle.h"
#include "main.h"
#include "random.h"
#include <cmath>
#include "../game/mother.h"
#include "../game/game.h"
#include "../game/ascii.h"
#include "../game/effect.h"
#include <d3dx9.h>

SprtGroupInf *SprtInf::getAnimGroup()
{
    return g_Sprt->getSprtGroup(group);
}

float SprtInf::getAnimSpeed()
{
    if (parent && !flags.independent)
        return parent->getAnimSpeed();
    else
        return slowdown;
}

SprtDataInf *SprtInf::getTileData(int i)
{
    return getDataGroup()->getTileData(i);
}

int SprtGroupInf::FindTexture(const char *filename)
{
    char path[MAX_PATH];
    sprintf_s(path, "%s", filename);
    char *name = path + strlen(path);
    while (name > path && name[-1] != '/' && name[-1] != '\\')
        --name;

    const SprtHeader *header = file;
    for (int i = 0; i < textureCount; i++) {
        const char *texture = (const char *)header + header->nameOffset;
        if (!strcmp(texture, name))
            return i;
        if (!header->nextOffset)
            break;
        header = (const SprtHeader *)((const BYTE *)header + header->nextOffset);
    }
    return -1;
}

int SprtGroupInf::selectSprite(SprtInf *sprt, int index)
{
    if (!file)
        return -1;
    sprt->spriteNo = index;
    auto entry = getTileData(index);
    sprt->uv[0].x = sprt->uv[2].x = entry->u1;
    sprt->uv[1].x = sprt->uv[3].x = entry->u2;
    sprt->uv[0].y = sprt->uv[1].y = entry->v1;
    sprt->uv[2].y = sprt->uv[3].y = entry->v2;
    sprt->size.x = entry->u2 - entry->u1;
    sprt->size.y = entry->v2 - entry->v1;
    sprt->dimensions.x = entry->width;
    sprt->dimensions.y = entry->height;
    sprt->baseMatrix = identityMatrix;
    sprt->uvMatrix = identityMatrix;
    sprt->baseMatrix.m[0][0] = sprt->dimensions.x / 256;
    sprt->baseMatrix.m[1][1] = sprt->dimensions.y / 256;
    sprt->uvMatrix.m[0][0] = sprt->dimensions.x / entry->textureWidth * entry->scaleX;
    sprt->uvMatrix.m[1][1] = sprt->dimensions.y / entry->textureHeight * entry->scaleY;
    sprt->transform = sprt->baseMatrix;
    sprt->sourceLeft = int(entry->x);
    sprt->sourceTop = int(entry->y);
    sprt->sourceRight = int(entry->right);
    sprt->sourceBottom = int(entry->bottom);
    return 0;
}

void SprtInf::setSourceRect(float x, float y, float width, float height)
{
    auto entry = getTileData(spriteNo);
    uv[0].x = uv[2].x = entry->u1 + x / entry->textureWidth;
    uv[1].x = uv[3].x = entry->u1 + (x + width) / entry->textureWidth;
    uv[0].y = uv[1].y = entry->v1 + y / entry->textureHeight;
    uv[2].y = uv[3].y = entry->v1 + (y + height) / entry->textureHeight;
    size.x = uv[1].x - uv[0].x;
    size.y = uv[2].y - uv[0].y;
    dimensions.x = width;
    dimensions.y = height;
    baseMatrix = identityMatrix;
    uvMatrix = identityMatrix;
    baseMatrix.m[0][0] = dimensions.x / 256;
    baseMatrix.m[1][1] = dimensions.y / 256;
    uvMatrix.m[0][0] = dimensions.x / entry->textureWidth * entry->scaleX;
    uvMatrix.m[1][1] = dimensions.y / entry->textureHeight * entry->scaleY;
    transform = baseMatrix;
    sourceLeft = int(entry->x + x);
    sourceTop = int(entry->y + y);
    sourceRight = int(entry->x + x + width);
    sourceBottom = int(entry->y + y + height);
}

FVector &SprtInf::getSpriteVector(FVector &v, int useRotation, int useScale)
{
    if (parent && !flags.independent)
        parent->getSpriteVector(v, flags.rotateWithParent, flags.scaleWithParent);
    if (useRotation)
        rotatePointXY(v, v, getSprtAngle());
    if (useScale) {
        v.x *= getSprtScaleW();
        v.y *= getSprtScaleH();
    }
    return v;
}

void setScreenUV(Vector2 &uv, const FVector &pos)
{
    uv.x = pos.x / 640;
    uv.y = pos.y / 480;
    if (uv.x < 0)
        uv.x = 0;
    if (uv.y < 0)
        uv.y = 0;
}

void SprtGroupInf::initSpriteScript(SprtInf *sprt, int index)
{
    if (!scripts[index] || state) {
        std::memset(sprt, 0, sizeof(SprtInf));
        return;
    }
    sprt->originalScript = short(index);
    sprt->group = id;
    sprt->spriteGroup = id;
    sprt->flags.anchor = 0;
    sprt->flags.animMode = SprtFlag::InitScript;
    sprt->script = index;
    sprt->pc = 0;
    sprt->age = 0;
    sprt->scriptTime = 0;
    sprt->flags.visible = 0;
    sprt->calcFunc = nullptr;
    g_Sprt->animate(sprt);
    ++g_Sprt->scriptsStarted;
    if (sprt->flags.animMode == SprtFlag::InitScript)
        sprt->flags.animMode = SprtFlag::FollowStop;
}

void SprtInf::sendInterrupt(int event)
{
    if (func)
        func->ReceiveEvent(event);
    interrupt = event;
}

void SprtInf::setSpeedAngle(float x, float y, float z)
{
    angularVelocity.x = x;
    angularVelocity.y = y;
    angularVelocity.z = z;
    flags.hasVelocity = 1;
}

void SprtInf::setSpeedZoom(float x, float y)
{
    scaleVelocity.x = x;
    scaleVelocity.y = y;
    flags.hasVelocity = 1;
}

void SprtInf::calcIncrements()
{
    if (angularVelocity.x != 0) {
        rotation.x = normalizeAngleAdd(rotation.x, angularVelocity.x * g_GameSpeed.Get());
        flags.rotationDirty = 1;
    }
    if (angularVelocity.y != 0) {
        rotation.y = normalizeAngleAdd(rotation.y, angularVelocity.y * g_GameSpeed.Get());
        flags.rotationDirty = 1;
    }
    if (angularVelocity.z != 0) {
        rotation.z = normalizeAngleAdd(rotation.z, angularVelocity.z * g_GameSpeed.Get());
        flags.rotationDirty = 1;
    }
    if (scaleVelocity.y != 0) {
        scale.y += scaleVelocity.y * g_GameSpeed.Get();
        flags.scaleDirty = 1;
    }
    if (scaleVelocity.x != 0) {
        scale.x += scaleVelocity.x * g_GameSpeed.Get();
        flags.scaleDirty = 1;
    }
    if (uSpeed != 0) {
        uShift += uSpeed * g_GameSpeed.Get();
        if (uShift >= 2)
            uShift -= 2;
        else if (uShift < 0)
            uShift += 2;
    }
    if (vSpeed != 0) {
        vShift += vSpeed * g_GameSpeed.Get();
        if (vShift >= 2)
            vShift -= 2;
        else if (vShift < 0)
            vShift += 2;
    }
}

int *SprtInf::getAddr(int *arg, unsigned short mask, int argNo)
{
    if (!(mask & (1 << argNo)))
        return arg;
    switch (arg[0]) {
    default:
        break;
    case 10000: return &vars.i0;
    case 10001: return &vars.i1;
    case 10002: return &vars.i2;
    case 10003: return &vars.i3;
    case 10008: return &vars.i4;
    case 10009: return &vars.i5;
    case 10029: return &vars.limit;
    }
    return arg;
}

float *SprtInf::getAddrFloat(float *arg, unsigned short mask, int argNo)
{
    if (!(mask & (1 << argNo)))
        return arg;
    switch (int(arg[0])) {
    default:
        break;
    case 10004: return &vars.f0;
    case 10005: return &vars.f1;
    case 10006: return &vars.f2;
    case 10007: return &vars.f3;
    case 10013: return &position.x;
    case 10014: return &position.y;
    case 10015: return &position.z;
    case 10023: return &rotation.x;
    case 10024: return &rotation.y;
    case 10025: return &rotation.z;
    case 10033: return &vars.x;
    case 10034: return &vars.y;
    case 10035: return &vars.z;
    case 10027: return &vars.scale;
    case 10028: return &vars.angle;
    }
    return arg;
}

int SprtInf::getValue(int key)
{
    switch (key) {
    default:
        break;
    case 10000: return vars.i0;
    case 10001: return vars.i1;
    case 10002: return vars.i2;
    case 10003: return vars.i3;
    case 10004: return int(vars.f0);
    case 10005: return int(vars.f1);
    case 10006: return int(vars.f2);
    case 10007: return int(vars.f3);
    case 10033: return int(vars.x);
    case 10034: return int(vars.y);
    case 10035: return int(vars.z);
    case 10008: return vars.i4;
    case 10009: return vars.i5;
    case 10027: return int(vars.scale);
    case 10028: return int(vars.angle);
    case 10029: return vars.limit;
    case 10022: return g_EffectRandom.Rand(vars.limit);
    }
    return key;
}

float SprtInf::getValueFloat(float key)
{
    switch (int(key)) {
    default:
        break;
    case 10000: return float(vars.i0);
    case 10001: return float(vars.i1);
    case 10002: return float(vars.i2);
    case 10003: return float(vars.i3);
    case 10004: return vars.f0;
    case 10005: return vars.f1;
    case 10006: return vars.f2;
    case 10007: return vars.f3;
    case 10033: return vars.x;
    case 10034: return vars.y;
    case 10035: return vars.z;
    case 10008: return float(vars.i4);
    case 10009: return float(vars.i5);
    case 10011: return g_EffectRandom.GetRandFloat(vars.scale);
    case 10012: return g_EffectRandom.GetRandSigned(vars.scale);
    case 10010: return g_EffectRandom.GetRandSigned(vars.angle);
    case 10013: return position.x;
    case 10014: return position.y;
    case 10015: return position.z;
    case 10023: return rotation.x;
    case 10024: return rotation.y;
    case 10025: return rotation.z;
    case 10026: return getSpriteRotation().z;
    case 10016: return g_Mother.camera[3].eye.x + g_Mother.camera[3].eyeOffset.x;
    case 10017: return g_Mother.camera[3].eye.y + g_Mother.camera[3].eyeOffset.y;
    case 10018: return g_Mother.camera[3].eye.z + g_Mother.camera[3].eyeOffset.z;
    case 10019: return g_Mother.camera[3].forward.x;
    case 10020: return g_Mother.camera[3].forward.y;
    case 10021: return g_Mother.camera[3].forward.z;
    case 10027: return vars.scale;
    case 10028: return vars.angle;
    case 10029: return float(vars.limit);
    case 10022: return float(g_EffectRandom.Rand());
    case 10031: return g_EffectRandom.GetRandFloat(vars.scale);
    case 10032: return g_EffectRandom.GetRandSigned(vars.scale);
    case 10030: return g_EffectRandom.GetRandSigned(vars.angle);
    }
    return key;
}

SprtGroupInf *SprtInf::getDataGroup()
{
    return g_Sprt->getSprtGroup(spriteGroup);
}

SprtDataInf *SprtInf::getTileData()
{
    return getDataGroup()->getTileData(spriteNo);
}

void SprtStateInf::duplicateState(const SprtStateInf *src)
{
    std::memcpy(this, src, sizeof(*this));
}

void SprtGroupInf::setInitialState(SprtInf *sprt, int index)
{
    sprt->ResetDelete();
    sprt->ResetCallbacks();
    sprt->duplicateState(&templates[index]);
    sprt->age = 0;
    sprt->scriptTime = 0;
}

void SprtGroupInf::initSprite(SprtInf *sprt, int index, SprtInf *parent)
{
    setInitialState(sprt, index);
    if (parent) {
        sprt->flags.inheritColor = parent->flags.inheritColor;
        sprt->PrepareChild();
        sprt->owner = parent;
        if (parent->parent)
            parent = parent->parent;
        sprt->list = parent->list;
        sprt->parent = parent;
    } else {
        sprt->owner = nullptr;
        sprt->parent = nullptr;
    }
    sprt->anim();
}

void SprtGroupInf::initSprite(SprtInf *sprt, int index)
{
    initSprite(sprt, index, nullptr);
}

int SprtGroupInf::setAnim(SprtInf *sprt, int script)
{
    if (!scripts[script]) {
        std::memset(sprt, 0, sizeof(SprtInf));
        return -1;
    }
    sprt->Reset();
    sprt->ResetCallbacks();
    sprt->originalScript = short(script);
    sprt->group = id;
    sprt->spriteGroup = id;
    sprt->flags.anchor = 0;
    sprt->flags.animMode = SprtFlag::InitScript;
    sprt->script = script;
    sprt->pc = 0;
    sprt->age = 0;
    sprt->scriptTime = 0;
    sprt->flags.visible = 0;
    return 0;
}

FVector &SprtInf::getScreenVector(FVector &out)
{
    out = world + position + offset;
    getTargetPosition(out);
    return out;
}

FVector &SprtInf::getTargetPosition(FVector &pos)
{
    if (flags.scaleMode == 1 || flags.scaleMode == 3)
        pos *= g_Main.getWindowScale();
    else if (flags.scaleMode == 2 || flags.scaleMode == 4)
        pos *= g_Main.getWindowScale() * 0.5f;
    if (parent && !flags.independent) {
        if (flags.rotateWithParent)
            rotatePointXY(pos, pos, parent->getSprtAngle());
        if (flags.scaleWithParent) {
            pos.x *= parent->getSprtScaleW();
            pos.y *= parent->getSprtScaleH();
        }
        FVector base;
        parent->getScreenVector(base);
        pos += base;
    }
    else if (flags.origin) {
        if (flags.origin == 1) {
            pos.x += g_Main.getScreenCenter();
            pos.y += g_Main.getScreenTop();
        }
        else {
            pos.x += g_Main.getScreenCenterScaled();
            pos.y += g_Main.getScreenTopScaled();
        }
    }
    return pos;
}

FVector &SprtInf::getSpriteRotation()
{
    totalRotation = rotation;
    if (parent && !flags.independent) {
        totalRotation += parent->getSpriteRotation();
        rotation.x = normalizeAngle(rotation.x);
        rotation.y = normalizeAngle(rotation.y);
        rotation.z = normalizeAngle(rotation.z);
    }
    return totalRotation;
}

void SprtInf::setInterpAlpha(int frames, int type, BYTE begin, BYTE end)
{
    int a = begin;
    int b = end;
    alphaChange.start(frames, type, a, b);
}

void SprtInf::setInterpAlpha2(int frames, int type, BYTE begin, BYTE end)
{
    int a = begin;
    int b = end;
    alphaChange2.start(frames, type, a, b);
    if (!flags.gradient)
        flags.gradient = 1;
}

void SprtInf::setInterpColor(int frames, int type, const RGBColor &begin, const RGBColor &end)
{
    RGBInt a(begin);
    RGBInt b(end);
    colorChange.start(frames, type, a, b);
}

void SprtInf::setInterpColor2(int frames, int type, const RGBColor &begin, const RGBColor &end)
{
    RGBInt a(begin);
    RGBInt b(end);
    colorChange2.start(frames, type, a, b);
    if (!flags.gradient)
        flags.gradient = 1;
}

void SprtInf::setInterpScale(int frames, int type, const Vector2 &begin, const Vector2 &end)
{
    zoom.start(frames, type, begin, end);
}

void SprtInf::setInterpScale2(int frames, int type, const Vector2 &begin, const Vector2 &end)
{
    zoom2.start(frames, type, begin, end);
}

void SprtInf::setInterpUV(int frames, int type, const Vector2 &begin, const Vector2 &end)
{
    uvChange.start(frames, type, begin, end);
}

void SprtInf::calcInterpolation()
{
    if (move.length()) {
        if (!flags.moveOffset)
            position = move.Update();
        else
            offset = move.Update();
    }
    if (colorChange.length()) {
        colorChange.Update();
        rgba.r = BYTE(colorChange.getSmoothValue().r);
        rgba.g = BYTE(colorChange.getSmoothValue().g);
        rgba.b = BYTE(colorChange.getSmoothValue().b);
    }
    if (alphaChange.length())
        rgba.a = BYTE(alphaChange.Update());
    if (zoom.length()) {
        scale = zoom.Update();
        flags.scaleDirty = 1;
    }
    if (zoom2.length()) {
        scale2 = zoom2.Update();
        flags.scaleDirty = 1;
    }
    if (uvChange.length()) {
        uvScale = uvChange.Update();
        flags.uvDirty = 1;
    }
    if (rotate.length()) {
        rotation = rotate.Update();
        flags.rotationDirty = 1;
    }
    if (angleChange.length()) {
        rotation.z = angleChange.Update();
        flags.rotationDirty = 1;
    }
    if (colorChange2.length()) {
        colorChange2.Update();
        rgba2.r = BYTE(colorChange2.getSmoothValue().r);
        rgba2.g = BYTE(colorChange2.getSmoothValue().g);
        rgba2.b = BYTE(colorChange2.getSmoothValue().b);
    }
    if (alphaChange2.length())
        rgba2.a = BYTE(alphaChange2.Update());
    if (uSpeedChange.length())
        uSpeed = uSpeedChange.Update();
    if (vSpeedChange.length())
        vSpeed = vSpeedChange.Update();
}

// The argument mask is per instruction. Assignment targets can point to the operand itself.
#define ARG_I(n) ((cmd->mask & (1 << (n))) ? getValue(cmd->i[n]) : cmd->i[n])
#define ARG_F(n) ((cmd->mask & (1 << (n))) ? getValueFloat(cmd->f[n]) : cmd->f[n])
#define VAR_I(n) (*getAddr(&cmd->i[n], cmd->mask, n))
#define VAR_F(n) (*getAddrFloat(&cmd->f[n], cmd->mask, n))

int SprtInf::anim()
{
    if (flags.disabled)
        return 0;

    float speed = g_GameSpeed.Get();
    if (flags.ignoreSpeed)
        g_GameSpeed = 1;
    if (getAnimSpeed() > 0) {
        g_GameSpeed = speed - getAnimSpeed() * speed;
        if (g_GameSpeed.Get() < 0)
            g_GameSpeed = 0;
    }

    if (func && func->Calc())
        goto remove;
    if (calcFunc && calcFunc(this))
        goto remove;
    if (pc < 0)
        goto done;
    if (flags.scriptPaused)
        goto done;
    age++;

    SprtInstruction *cmd;
    if (interrupt) {
        cmd = (SprtInstruction *)(getAnimGroup()->getAnimScript(script) + pc);
        goto handleInterrupt;
    }
    if (flags.animMode == SprtFlag::FollowStop && g_Game && g_Game->isStopped())
        goto done;

    while ((cmd = (SprtInstruction *)(getAnimGroup()->getAnimScript(script) + pc))->frame <= scriptTime.Get()) {
        switch (cmd->code) {
        default:
            break;
        case -1:
        case 1:
            flags.visible = 0;
            pc = -1;
            goto remove;
        case 2:
            pc = -1;
            goto done;
        case 432:
            flags.ignoreSpeed = BYTE(ARG_I(0));
            break;
        case 500:
            getAnimGroup()->sprtNewChild(ARG_I(0), this, 0);
            break;
        case 505: {
            SprtID child = getAnimGroup()->sprtNewChild(ARG_I(0), this, flags.front ? SPRT_FRONT : 0);
            SprtInf *p = child.getSprt();
            p->offset.x = ARG_F(1);
            p->offset.y = ARG_F(2);
            break;
        }
        case 510: {
            SprtID child = getAnimGroup()->sprtNewChild(ARG_I(0), this,
                flags.front ? (SPRT_FRONT | SPRT_INSERT_FIRST) : SPRT_INSERT_FIRST);
            SprtInf *p = child.getSprt();
            p->offset.x = ARG_F(1);
            p->offset.y = ARG_F(2);
            break;
        }
        case 502:
            getAnimGroup()->sprtNewChild(ARG_I(0), this, SPRT_INSERT_FIRST);
            break;
        case 501:
            getAnimGroup()->sprtNewChild(ARG_I(0), this, SPRT_FRONT);
            break;
        case 503:
            getAnimGroup()->sprtNewChild(ARG_I(0), this, SPRT_FRONT | SPRT_INSERT_FIRST);
            break;
        case 509:
            if (owner)
                vars = owner->vars;
            break;
        case 506: {
            SprtID child = getAnimGroup()->sprtNewRelative(ARG_I(0), this, 0);
            SprtInf *p = child.getSprt();
            FVector pos{ARG_F(1), ARG_F(2), 0};
            getSpriteVector(pos, 1, 1);
            p->offset.x = pos.x;
            p->offset.y = pos.y;
            break;
        }
        case 504:
            getAnimGroup()->sprtNewRelative(ARG_I(0), this, 0);
            break;
        case 508:
            getEffect(0)->New(ARG_I(0), this, this);
            break;
        case 319: {
            flags.visible = 1;
            int number;
            if (getSprtAngle() > -(PI / 4) && getSprtAngle() < PI / 4)
                number = ARG_I(0);
            else if (getSprtAngle() >= PI / 4 && getSprtAngle() < PI / 2 + PI / 4)
                number = ARG_I(3);
            else if (getSprtAngle() <= -(PI / 4) && getSprtAngle() > -(PI / 2) - PI / 4)
                number = ARG_I(2);
            else
                number = ARG_I(1);
            if (valueFunc)
                number = valueFunc(this, number);
            if (number < 0)
                g_Ascii->getSprtGroup()->selectSprite(this, 288);
            else
                getAnimGroup()->selectSprite(this, number);
            spriteFrame = scriptTime.Get();
            break;
        }
        case 300: {
            flags.visible = 1;
            int number;
            if (valueFunc)
                number = valueFunc(this, ARG_I(0));
            else
                number = ARG_I(0);
            if (number < 0)
                g_Ascii->getSprtGroup()->selectSprite(this, 288);
            else
                getAnimGroup()->selectSprite(this, number);
            spriteFrame = scriptTime.Get();
            break;
        }
        case 301: {
            flags.visible = 1;
            int number;
            if (valueFunc)
                number = valueFunc(this, ARG_I(0) + g_EffectRandom.Rand() % ARG_I(1));
            else
                number = ARG_I(0) + g_EffectRandom.Rand() % ARG_I(1);
            if (number < 0)
                g_Ascii->getSprtGroup()->selectSprite(this, 288);
            else
                getAnimGroup()->selectSprite(this, number);
            spriteFrame = scriptTime.Get();
            break;
        }

        case 402:
            scale.x = ARG_F(0);
            scale.y = ARG_F(1);
            flags.scaleDirty = 1;
            break;
        case 434:
            scale2.x = ARG_F(0);
            scale2.y = ARG_F(1);
            flags.scaleDirty = 1;
            break;
        case 429:
            uvScale.x = ARG_F(0);
            uvScale.y = ARG_F(1);
            flags.uvDirty = 1;
            break;
        case 403:
            rgba.a = BYTE(ARG_I(0));
            break;
        case 404:
            rgba.r = BYTE(ARG_I(0));
            rgba.g = BYTE(ARG_I(1));
            rgba.b = BYTE(ARG_I(2));
            break;
        case 405:
            rgba2.a = BYTE(ARG_I(0));
            break;
        case 406:
            rgba2.r = BYTE(ARG_I(0));
            rgba2.g = BYTE(ARG_I(1));
            rgba2.b = BYTE(ARG_I(2));
            break;
        case 200:
            scriptTime = cmd->i[1];
            pc = cmd->i[0];
            continue;
        case 201:
            --VAR_I(0);
            if (ARG_I(0) > 0) {
                scriptTime = cmd->i[2];
                pc = cmd->i[1];
                continue;
            }
            break;
        case 308:
            flags.anchor ^= 1;
            scale.x *= -1;
            flags.scaleDirty = 1;
            break;
        case 309:
            flags.anchor ^= 2;
            scale.y *= -1;
            flags.scaleDirty = 1;
            break;
        case 440:
            if (flags.anchor & 1)
                scale.x *= -1;
            if (flags.anchor & 2)
                scale.y *= -1;
            flags.anchor = 0;
            flags.scaleDirty = 1;
            break;
        case 315:
            flags.inheritColor = cmd->b[0];
            break;
        case 316:
            flags.active = 1;
            break;
        case 317:
            flags.active = 0;
            break;
        case 439:
            flags.nearFade = BYTE(cmd->i[0]);
            fadeStart = cmd->f[1];
            fadeEnd = cmd->f[2];
            break;
        case 401:
            rotation.x = ARG_F(0);
            rotation.y = ARG_F(1);
            rotation.z = ARG_F(2);
            flags.rotationDirty = 1;
            break;
        case 415:
            setSpeedAngle(ARG_F(0), ARG_F(1), ARG_F(2));
            break;
        case 416:
            setSpeedZoom(ARG_F(0), ARG_F(1));
            break;
        case 417:
            setInterpAlpha(ARG_I(1), 0, rgba.a, cmd->b[0]);
            break;
        case 303:
            flags.blendMode = BYTE(cmd->i[0]);
            break;
        case 400:
            if (!flags.moveOffset)
                position = FVector(ARG_F(0), ARG_F(1), ARG_F(2));
            else
                offset = FVector(ARG_F(0), ARG_F(1), ARG_F(2));
            break;
        case 441:
            offset = FVector(ARG_F(0), ARG_F(1), ARG_F(2));
            break;
        case 436:
            anchor.x = ARG_F(0);
            anchor.y = ARG_F(1);
            break;
        case 437:
            flags.rotationOrder = BYTE(ARG_I(0));
            break;
        case 6:
            scriptTime.addDirect(float(-ARG_I(0)));
            break;
        case 4:
            flags.visible = 0;
            [[fallthrough]];
        case 3:
            if (!interrupt) {
                flags.waiting = 1;
                scriptTime--;
                goto update;
            }
            else {
handleInterrupt:
                int cursor = 0;
                int fallbackPC = 0;
                SprtInstruction *fallback = nullptr;
                SprtInstruction *target = (SprtInstruction *)getAnimGroup()->getAnimScript(script);
                while (!(target->code == 5 && interrupt == target->label) && target->code != -1) {
                    if (target->code == 5 && target->label == -1) {
                        fallback = target;
                        fallbackPC = cursor;
                    }
                    cursor += target->size;
                    target = (SprtInstruction *)((BYTE *)target + target->size);
                }
                interrupt = 0;
                flags.waiting = 0;
                if (target->code != 5) {
                    if (!fallback) {
                        if (cmd->code == 3) {
                            scriptTime--;
                            goto update;
                        }
                        else
                            continue;
                    }
                    target = fallback;
                    cursor = fallbackPC;
                }
                savedTime = scriptTime;
                savedPC = pc;
                cursor += target->size;
                scriptTime = target->frame;
                target = (SprtInstruction *)((BYTE *)target + target->size);
                pc = cursor;
                flags.visible = 1;
                continue;
            }
        case 7:
            scriptTime = savedTime;
            pc = savedPC;
            continue;
        case 310:
            flags.visible = bool(cmd->first);
            break;
        case 421:
            flags.anchorX = cmd->w[0];
            flags.anchorY = cmd->w[1];
            break;
        case 425:
            uSpeed = ARG_F(0);
            flags.hasVelocity = 1;
            break;
        case 426:
            vSpeed = ARG_F(0);
            flags.hasVelocity = 1;
            break;
        case 305:
            flags.noZWrite = cmd->first;
            break;
        case 306:
            flags.followShake = cmd->first;
            break;
        case 311:
            flags.filter = cmd->first;
            break;

        case 407:
            move.setLength(ARG_I(0));
            move.setStartSpeed(zeroVector);
            move.setDestSpeed(zeroVector);
            move.setType(cmd->i[1]);
            if (!flags.moveOffset)
                move.setStart(position);
            else
                move.setStart(offset);
            move.setDest({ARG_F(2), ARG_F(3), ARG_F(4)});
            move.start();
            break;
        case 433: {
            move.setLength(ARG_I(0));
            move.setStartSpeed(zeroVector);
            move.setDestSpeed(zeroVector);
            move.setType(cmd->i[1]);
            if (!flags.moveOffset)
                move.setStart(position);
            else
                move.setStart(offset);
            FVector dest;
            setSpeedXY(dest, ARG_F(2), ARG_F(3));
            dest.z = 0;
            move.setDest(dest);
            move.start();
            break;
        }
        case 420: {
            FVector beginSpeed, finishSpeed;
            beginSpeed.x = ARG_F(1);
            beginSpeed.y = ARG_F(2);
            beginSpeed.z = ARG_F(3);
            finishSpeed.x = ARG_F(7);
            finishSpeed.y = ARG_F(8);
            finishSpeed.z = ARG_F(9);
            move.setLength(ARG_I(0));
            move.setStartSpeed(beginSpeed);
            move.setDestSpeed(finishSpeed);
            move.setType(INTERP_HERMITE);
            if (!flags.moveOffset)
                move.setStart(position);
            else
                move.setStart(offset);
            move.setDest({ARG_F(4), ARG_F(5), ARG_F(6)});
            move.start();
            break;
        }
        case 408: {
            RGBColor begin(rgba.r, rgba.g, rgba.b);
            RGBColor end(BYTE(ARG_I(2)), BYTE(ARG_I(3)), BYTE(ARG_I(4)));
            setInterpColor(ARG_I(0), BYTE(cmd->i[1]), begin, end);
            break;
        }
        case 409:
            setInterpAlpha(ARG_I(0), BYTE(cmd->i[1]), rgba.a, BYTE(ARG_I(2)));
            break;
        case 413: {
            RGBColor begin(rgba2.r, rgba2.g, rgba2.b);
            RGBColor end(BYTE(ARG_I(2)), BYTE(ARG_I(3)), BYTE(ARG_I(4)));
            setInterpColor2(ARG_I(0), BYTE(cmd->i[1]), begin, end);
            break;
        }
        case 414:
            setInterpAlpha2(ARG_I(0), BYTE(cmd->i[1]), rgba2.a, BYTE(ARG_I(2)));
            break;
        case 410:
            rotate.setLength(ARG_I(0));
            rotate.setStartSpeed(zeroVector);
            rotate.setDestSpeed(zeroVector);
            rotate.setType(cmd->i[1]);
            rotate.setStart(rotation);
            rotate.setDest({ARG_F(2), ARG_F(3), ARG_F(4)});
            rotate.start();
            flags.rotationDirty = 1;
            break;
        case 411:
            angleChange.setLength(ARG_I(0));
            angleChange.setStartSpeed(Radian(0));
            angleChange.setDestSpeed(Radian(0));
            angleChange.setType(cmd->i[1]);
            angleChange.setStart(Radian(rotation.z));
            angleChange.setDest(Radian(ARG_F(2)));
            angleChange.start();
            flags.rotationDirty = 1;
            break;
        case 412:
            setInterpScale(ARG_I(0), BYTE(cmd->i[1]), scale, {ARG_F(2), ARG_F(3)});
            flags.scaleDirty = 1;
            break;
        case 435:
            setInterpScale2(ARG_I(0), BYTE(cmd->i[1]), scale2, {ARG_F(2), ARG_F(3)});
            flags.scaleDirty = 1;
            break;
        case 430:
            setInterpUV(ARG_I(0), BYTE(cmd->i[1]), uvScale, {ARG_F(2), ARG_F(3)});
            flags.uvDirty = 1;
            break;
        case 427:
            uSpeedChange.setLength(ARG_I(0));
            uSpeedChange.setStartSpeed(0);
            uSpeedChange.setDestSpeed(0);
            uSpeedChange.setType(cmd->i[1]);
            uSpeedChange.setStart(uSpeed);
            uSpeedChange.setDest(ARG_F(2));
            uSpeedChange.start();
            break;
        case 428:
            vSpeedChange.setLength(ARG_I(0));
            vSpeedChange.setStartSpeed(0);
            vSpeedChange.setDestSpeed(0);
            vSpeedChange.setType(cmd->i[1]);
            vSpeedChange.setStart(vSpeed);
            vSpeedChange.setDest(ARG_F(2));
            vSpeedChange.start();
            break;
        case 302:
            flags.drawMode = BYTE(cmd->i[0]);
            flags.textureMode = SprtCtrlInf::MODULATE_DIFFUSE;
            break;
        case 422:
            position = world;
            world.x = 0;
            world.y = 0;
            world.z = 0;
            break;

        case 600:
            flags.drawMode = 9;
            allocData(sizeof(sprtVERTEXC) * ARG_I(0) * 2);
            break;
        // Modes 47 and 48 reserve sprtVERTEXC storage and write sprtVERTEX2C vertices.
        case 633:
            flags.drawMode = 47;
            allocData(sizeof(sprtVERTEXC) * ARG_I(0) * 2);
            vars.i0 = ARG_I(0);
            break;
        case 634:
            flags.drawMode = 48;
            allocData(sizeof(sprtVERTEXC) * 3);
            vars.f0 = ARG_F(0);
            break;
        case 601:
            flags.drawMode = 13;
            allocData(sizeof(sprtVERTEXC) * ARG_I(0) * 2);
            break;
        case 602:
            flags.drawMode = 14;
            allocData(sizeof(sprtVERTEXC) * ARG_I(0) * 2);
            break;
        case 609:
            flags.drawMode = 24;
            allocData(sizeof(sprtVERTEX2C) * ARG_I(0) * 2);
            break;
        case 610:
            flags.drawMode = 25;
            allocData(sizeof(sprtVERTEX2C) * ARG_I(0) * 2);
            break;
        case 418: {
            FVector vertices[4];
            getPoint(vertices);
            setScreenUV(uv[0], vertices[0]);
            setScreenUV(uv[1], vertices[1]);
            setScreenUV(uv[2], vertices[2]);
            setScreenUV(uv[3], vertices[3]);
            size.x = uv[1].x - uv[0].x;
            size.y = uv[2].y - uv[0].y;
            break;
        }
        case 419:
            flags.screenUV = BYTE(ARG_I(0));
            break;
        case 603:
            flags.drawMode = 16;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 606:
            flags.drawMode = 20;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 607:
            flags.drawMode = 21;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 608:
            flags.drawMode = 22;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 613:
            flags.drawMode = 26;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 612:
            flags.drawMode = 27;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 604:
            flags.drawMode = 17;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1);
            break;
        case 623:
            flags.drawMode = 37;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.f0 = ARG_F(2);
            vars.i0 = ARG_I(3);
            break;
        case 624:
            flags.drawMode = 38;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.f0 = ARG_F(2);
            vars.i0 = ARG_I(3);
            break;
        case 625:
            flags.drawMode = 39;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.f0 = ARG_F(2);
            vars.f1 = ARG_F(3);
            vars.i0 = ARG_I(4);
            break;
        case 626:
            flags.drawMode = 40;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.f0 = ARG_F(2);
            vars.f1 = ARG_F(3);
            vars.i0 = ARG_I(4);
            break;
        case 627:
            flags.drawMode = 41;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.f0 = ARG_F(2);
            vars.f1 = ARG_F(3);
            vars.i0 = ARG_I(4);
            break;
        case 605:
            flags.drawMode = 18;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1);
            break;
        case 611:
            flags.drawMode = 19;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 615:
            flags.drawMode = 29;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 616:
            flags.drawMode = 30;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 617:
            flags.drawMode = 31;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1);
            break;
        case 619:
            flags.drawMode = 33;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1);
            break;
        case 620:
            flags.drawMode = 34;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 621:
            flags.drawMode = 35;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 622:
            flags.drawMode = 36;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2);
            break;
        case 628:
            flags.drawMode = 42;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1) * 2;
            break;
        case 629:
            flags.drawMode = 43;
            dimensions.x = ARG_F(0);
            vars.i0 = ARG_I(1) * 2;
            break;
        case 630:
            flags.drawMode = 44;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2) * 2;
            break;
        case 631:
            flags.drawMode = 45;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2) * 2;
            break;
        case 632:
            flags.drawMode = 46;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            vars.i0 = ARG_I(2) * 2;
            break;
        case 614:
            flags.drawMode = 28;
            dimensions.x = ARG_F(0);
            dimensions.y = ARG_F(1);
            break;
        case 618:
            flags.drawMode = 32;
            break;
        case 507:
            flags.independent = BYTE(ARG_I(0));
            break;
        case 312:
            flags.addressU = BYTE(ARG_I(0));
            flags.addressV = BYTE(ARG_I(1));
            break;
        case 313:
            flags.scaleMode = BYTE(ARG_I(0));
            flags.fixedScaleMode = 1;
            break;
        case 314:
            flags.rotateWithParent = BYTE(ARG_I(0));
            break;
        case 318:
            flags.scaleWithParent = BYTE(ARG_I(0));
            break;

        case 100: VAR_I(0) = ARG_I(1); break;
        case 101: VAR_F(0) = ARG_F(1); break;
        case 112: VAR_I(0) = ARG_I(1) + ARG_I(2); break;
        case 113: VAR_F(0) = ARG_F(1) + ARG_F(2); break;
        case 114: VAR_I(0) = ARG_I(1) - ARG_I(2); break;
        case 115: VAR_F(0) = ARG_F(1) - ARG_F(2); break;
        case 116: VAR_I(0) = ARG_I(1) * ARG_I(2); break;
        case 117: VAR_F(0) = ARG_F(1) * ARG_F(2); break;
        case 118: VAR_I(0) = ARG_I(1) / ARG_I(2); break;
        case 119: VAR_F(0) = ARG_F(1) / ARG_F(2); break;
        case 120: VAR_I(0) = ARG_I(1) % ARG_I(2); break;
        case 121: VAR_F(0) = fmodf(ARG_F(1), ARG_F(2)); break;
        case 102: VAR_I(0) += ARG_I(1); break;
        case 103: VAR_F(0) += ARG_F(1); break;
        case 104: VAR_I(0) -= ARG_I(1); break;
        case 105: VAR_F(0) -= ARG_F(1); break;
        case 106: VAR_I(0) *= ARG_I(1); break;
        case 107: VAR_F(0) *= ARG_F(1); break;
        case 108: VAR_I(0) /= ARG_I(1); break;
        case 109: VAR_F(0) /= ARG_F(1); break;
        case 110: VAR_I(0) %= ARG_I(1); break;
        case 111: VAR_F(0) = fmodf(ARG_F(0), ARG_F(1)); break;
        case 122: VAR_I(0) = g_EffectRandom.Rand(ARG_I(1)); break;
        case 123: VAR_F(0) = g_EffectRandom.GetRandFloat(ARG_F(1)); break;
        case 124: VAR_F(0) = sinf(ARG_F(1)); break;
        case 125: VAR_F(0) = cosf(ARG_F(1)); break;
        case 126: VAR_F(0) = tanf(ARG_F(1)); break;
        case 127: VAR_F(0) = acosf(ARG_F(1)); break;
        case 128: VAR_F(0) = atanf(ARG_F(1)); break;
        case 129: VAR_F(0) = normalizeAngleAdd(ARG_F(0), 0); break;
        case 130:
            setSpeedXY(VAR_F(0), VAR_F(1), ARG_F(2), ARG_F(3));
            break;
        case 131: {
            FVector v;
            float r1 = ARG_F(2);
            float r2 = ARG_F(3);
            setSpeedXY(v, g_EffectRandom.GetRandAngle(), (r2 - r1) * g_EffectRandom.GetRandSigned() + r1);
            VAR_F(0) = v.x;
            VAR_F(1) = v.y;
            break;
        }

        case 438: flags.origin = cmd->b[0]; break;
        case 431: flags.stateBit7 = cmd->b[0]; break;
        case 304: setPriority(cmd->b[0]); break;
        case 423: flags.gradient = cmd->b[0]; break;
        case 424: flags.autoRotate = cmd->b[0]; break;
        case 307: flags.linked = cmd->b[0]; break;
        case 202:
            if (ARG_I(0) == ARG_I(1))
                goto jump;
            break;
        case 203:
            if (ARG_F(0) == ARG_F(1))
                goto jump;
            break;
        case 204:
            if (ARG_I(0) != ARG_I(1))
                goto jump;
            break;
        case 205:
            if (ARG_F(0) != ARG_F(1))
                goto jump;
            break;
        case 206:
            if (ARG_I(0) < ARG_I(1))
                goto jump;
            break;
        case 207:
            if (ARG_F(0) < ARG_F(1))
                goto jump;
            break;
        case 208:
            if (ARG_I(0) <= ARG_I(1))
                goto jump;
            break;
        case 209:
            if (ARG_F(0) <= ARG_F(1))
                goto jump;
            break;
        case 210:
            if (ARG_I(0) > ARG_I(1))
                goto jump;
            break;
        case 211:
            if (ARG_F(0) > ARG_F(1))
                goto jump;
            break;
        case 212:
            if (ARG_I(0) >= ARG_I(1))
                goto jump;
            break;
        case 213:
            if (ARG_F(0) >= ARG_F(1))
                goto jump;
            break;
jump:
            scriptTime = cmd->i[3];
            pc = cmd->i[2];
            continue;
        }
        pc += cmd->size;
    }

update:
    if (flags.hasVelocity)
        calcIncrements();
    if (flags.followShake)
        world += g_Mother.camera[3].eyeDelta;
    if (flags.screenUV) {
        FVector vertices[4];
        getPoint(vertices);
        setScreenUV(uv[0], vertices[0]);
        setScreenUV(uv[1], vertices[1]);
        setScreenUV(uv[2], vertices[2]);
        setScreenUV(uv[3], vertices[3]);
        size.x = uv[1].x - uv[0].x;
        size.y = uv[2].y - uv[0].y;
    }
    calcInterpolation();
    calcVertices();
    scriptTime++;
done:
    g_GameSpeed = speed;
    return 0;
remove:
    g_GameSpeed = speed;
    return 1;
}

#undef ARG_I
#undef ARG_F
#undef VAR_I
#undef VAR_F

void SprtInf::calcVertices()
{
    switch (flags.drawMode) {
    default:
        break;
    case 9: {
        int n = vars.i0;
        float angle = rotation.z;
        float step = PI * 2 / (n - 1);
        auto v = (sprtVERTEXC *)data;
        float t = 0;
        float dt = float(vars.i1) / (n - 1);
        FVector pos;
        if (flags.drawMode == 9)
            getScreenVector(pos);
        else
            pos = {0, 0, 0};
        flags.verticesOffset = 0;
        DWORD outerColor = rgba.value;
        DWORD innerColor = flags.gradient ? rgba2.value : rgba.value;
        float outer = scale.y + scale.x * 0.5f;
        float inner = scale.y - scale.x * 0.5f;
        if (owner && !flags.independent) {
            outer *= owner->getSprtScaleW();
            inner *= owner->getSprtScaleH();
        }
        if (flags.scaleMode == 1) {
            outer *= g_Main.scale;
            inner *= g_Main.scale;
        }
        else if (flags.scaleMode == 2) {
            outer *= g_Main.scale * 0.5f;
            inner *= g_Main.scale * 0.5f;
        }
        for (int i = 0; i < n - 1; ++i) {
            v->rhw = 1;
            v->color = outerColor;
            v->u = uv[0].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, outer);
            v->position.z = 0;
            v->position += pos;
            ++v;
            v->rhw = 1;
            v->color = innerColor;
            v->u = uv[1].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, inner);
            v->position.z = 0;
            v->position += pos;
            ++v;
            t += dt;
            angle = normalizeAngleAdd(angle, step);
        }
        v[0] = ((sprtVERTEXC *)data)[0];
        v[0].v = t + vShift;
        v[1] = ((sprtVERTEXC *)data)[1];
        v[1].v = t + vShift;
        break;
    }
    case 47: {
        int n = vars.i0;
        float angle = rotation.z;
        float step = PI * 2 / (n - 1);
        auto v = (sprtVERTEX2C *)data;
        float t = 0;
        float dt = float(vars.i1) / (n - 1);
        FVector pos;
        pos = {0, 0, 0};
        flags.verticesOffset = 0;
        DWORD outerColor = rgba.value;
        DWORD innerColor = flags.gradient ? rgba2.value : rgba.value;
        float outer = vars.f1 + vars.f0 * 0.5f;
        float inner = vars.f1 - vars.f0 * 0.5f;
        if (owner && !flags.independent) {
            outer *= owner->getSprtScaleW();
            inner *= owner->getSprtScaleH();
        }
        if (flags.scaleMode == 1) {
            outer *= g_Main.scale;
            inner *= g_Main.scale;
        }
        else if (flags.scaleMode == 2) {
            outer *= g_Main.scale * 0.5f;
            inner *= g_Main.scale * 0.5f;
        }
        for (int i = 0; i < n - 1; ++i) {
            v->color = outerColor;
            v->u = uv[0].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, outer);
            v->position.z = 0;
            v->position += pos;
            ++v;
            v->color = innerColor;
            v->u = uv[1].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, inner);
            v->position.z = 0;
            v->position += pos;
            ++v;
            t += dt;
            angle = normalizeAngleAdd(angle, step);
        }
        v[0] = ((sprtVERTEX2C *)data)[0];
        v[0].v = t + vShift;
        v[1] = ((sprtVERTEX2C *)data)[1];
        v[1].v = t + vShift;
        break;
    }
    case 48: {
        auto v = (sprtVERTEX2C *)data;
        flags.verticesOffset = 0;
        DWORD top = rgba.value;
        DWORD base = flags.gradient ? rgba2.value : rgba.value;
        float radius = vars.f0;
        if (owner && !flags.independent)
            radius *= owner->getSprtScaleW();
        if (flags.scaleMode == 1)
            radius *= g_Main.scale;
        else if (flags.scaleMode == 2)
            radius *= g_Main.scale * 0.5f;
        v[0].color = top;
        v[1].color = base;
        v[2].color = base;
        v[0].u = (uv[1].x - uv[0].x) / 2 + uv[0].x + uShift;
        v[0].v = uv[0].y + vShift;
        v[1].u = uv[2].x + uShift;
        v[1].v = uv[2].y + vShift;
        v[2].u = uv[3].x + uShift;
        v[2].v = uv[3].y + vShift;
        setSpeedXY(v[0].position, -PI / 2, radius);
        setSpeedXY(v[1].position, -PI / 2 + PI * 2 / 3 * 2, radius);
        setSpeedXY(v[2].position, -PI / 2 + PI * 2 / 3, radius);
        v[0].position.z = 0;
        v[1].position.z = 0;
        v[2].position.z = 0;
        v[1].position -= v[0].position;
        v[2].position -= v[0].position;
        v[0].position = FVector(0, 0, 0);
        break;
    }
    case 13:
    case 14: {
        int n = vars.i0;
        float angle = normalizeAngle(rotation.z - rotation.x / 2);
        float step = rotation.x / (n - 1);
        auto v = (sprtVERTEXC *)data;
        float t = 0;
        float dt = float(vars.i1) / (n - 1);
        FVector pos;
        getScreenVector(pos);
        flags.verticesOffset = 0;
        if (flags.drawMode == 14)
            angle = normalizeAngle(rotation.z);
        DWORD col = flags.gradient ? rgba2.value : rgba.value;
        float outer = scale.y + scale.x * 0.5f;
        float inner = scale.y - scale.x * 0.5f;
        if (owner && !flags.independent) {
            outer *= owner->getSprtScaleW();
            inner *= owner->getSprtScaleH();
        }
        if (flags.scaleMode == 1) {
            outer *= g_Main.scale;
            inner *= g_Main.scale;
        }
        else if (flags.scaleMode == 2) {
            outer *= g_Main.scale * 0.5f;
            inner *= g_Main.scale * 0.5f;
        }
        for (int i = 0; i < n; ++i) {
            v->rhw = 1;
            v->color = col;
            v->u = uv[0].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, outer);
            v->position.z = 0;
            v->position += pos;
            ++v;
            v->rhw = 1;
            v->color = col;
            v->u = uv[1].x + uShift;
            v->v = t + vShift;
            setSpeedXY(v->position, angle, inner);
            v->position.z = 0;
            v->position += pos;
            ++v;
            t += dt;
            angle = normalizeAngleAdd(angle, step);
        }
        break;
    }
    case 24:
    case 25: {
        int n = vars.i0;
        float angle = normalizeAngle(vars.f3 - vars.f0 / 2);
        float step = vars.f0 / (n - 1);
        auto v = (sprtVERTEX2C *)data;
        float t = 0;
        float dt = float(vars.i1) / (n - 1);
        flags.verticesOffset = 0;
        DWORD col = flags.gradient ? rgba2.value : rgba.value;
        FVector pos;
        float height = vars.f1 / 2;
        float r1 = vars.f2;
        float r2 = vars.f2;
        if (flags.drawMode == 25) {
            height = 0;
            r1 -= vars.f1 / 2;
            r2 += vars.f1 / 2;
        }
        for (int i = 0; i < n; ++i) {
            setSpeedXY(pos, angle, r1);
            v->color = col;
            v->u = uv[0].x + uShift;
            v->v = t + vShift;
            v->position.x = pos.x;
            v->position.y = height;
            v->position.z = pos.y;
            ++v;
            setSpeedXY(pos, angle, r2);
            v->color = col;
            v->u = uv[1].x + uShift;
            v->v = t + vShift;
            v->position.x = pos.x;
            v->position.y = -height;
            v->position.z = pos.y;
            ++v;
            t += dt;
            angle = normalizeAngleAdd(angle, step);
        }
        break;
    }
    }
}
