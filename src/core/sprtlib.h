#pragma once
#include "interpolate.h"
#include "link.h"
#include "vector.h"
#include "angle.h"
#include "matrix.h"
#include "memory.h"
#include "thread.h"
#include <d3d9.h>
#include <string>
#include <string_view>
#include <memory_resource>

class SprtInf;
class SprtGroupInf;
class SprtDataInf;
struct SprtListInf;
typedef int (*SprtCalcFunc)(SprtInf *);
typedef int (*SprtValueFunc)(SprtInf *, int);

enum SprtLayer
{
    LAYER_BACK0 = 0,
    LAYER_BACK1 = 1,
    LAYER_BACK_TOP = 2,
    LAYER_INGAME_EFFECT_DEATH_START = 3,
    LAYER_BACK_CARD = 4,
    LAYER_INGAME_EFFECT_LINE = 5,
    LAYER_INGAME_ENEMY_START = 6,
    LAYER_ENEMY0 = 7,
    LAYER_ENEMY1 = 8,
    LAYER_ENEMY2 = 9,
    LAYER_ENEMY3 = 10,
    LAYER_INGAME_EFFECT_SPARK = 11,
    LAYER_INGAME_ENTITY_START = 12,
    LAYER_PLAYER_UNDERLAY = 13,
    LAYER_PLAYER_OPTION = 14,
    LAYER_BACK_ITEM = 15,
    LAYER_FRONT_ITEM = 16,
    LAYER_FRONT_LASER = 17,
    LAYER_BULLET_FRONT = 18,
    LAYER_INGAME_ENTITY_EFFECT = 19,
    LAYER_INGAME_HUD_START = 20,
    LAYER_INGAME_HUD_SCORE = 21,
    LAYER_INGAME_HUD_ASCII_BACK = 22,
    LAYER_INGAME_HUD_ASCII_FRONT = 23,
    LAYER_INGAME_FRAME_START = 24,
    LAYER_INGAME_FRAME1 = 25,
    LAYER_HUD_SCREEN_START = 26,
    LAYER_MESH_START = 27,
    LAYER_MESH1 = 28,
    LAYER_HUD_SCREEN1 = 29,
    LAYER_HUD_TEXT0 = 30,
    LAYER_HUD_TEXT1 = 31,
    LAYER_HUD_FIELD0 = 32,
    LAYER_HUD_FIELD1 = 33,
    LAYER_HUD_MENU0 = 34,
    LAYER_HUD_MENU1 = 35,
    LAYER_HUD_MENU2 = 36,
    LAYER_HUD_FINAL0 = 37,
    LAYER_HUD_FINAL1 = 38,
    LAYER_STAGE_BACK = 39,
    LAYER_STAGE_DEPTH = 40,
    LAYER_SCREEN_STRIP = 41,
    LAYER_FIELD_STRIP = 42,
    LAYER_STAGE0 = 43,
    LAYER_STAGE1 = 44,
    LAYER_OVERLAY_SCREEN_START = 45,
    LAYER_OVERLAY_SCREEN1 = 46,
    LAYER_OVERLAY_TEXT0 = 47,
    LAYER_OVERLAY_TEXT1 = 48,
    LAYER_OVERLAY_FIELD0 = 49,
    LAYER_OVERLAY_FIELD1 = 50,
    LAYER_OVERLAY_MENU0 = 51,
    LAYER_OVERLAY_MENU1 = 52,
    LAYER_OVERLAY_MENU2 = 53,
    LAYER_OVERLAY_FINAL0 = 54,
    LAYER_OVERLAY_FINAL1 = 55,
};

class SprtID
{
  public:
    unsigned id = 0;
    SprtID() = default;
    SprtID(unsigned n) noexcept : id(n)
    {
    }
    void operator=(int value)
    {
        id = value;
    }
    void InitValue()
    {
        id = 0;
    }
    unsigned operator++(int)
    {
        return id++;
    }
    bool operator==(const SprtID &other) const
    {
        return id == other.id;
    }
    bool operator==(int n) const
    {
        return id == unsigned(n);
    }
    bool operator!=(int n) const
    {
        return id != unsigned(n);
    }
    bool operator!=(const SprtID &other) const
    {
        return id != other.id;
    }
    unsigned operator<<(int bits) const
    {
        return id << bits;
    }
    unsigned operator&(unsigned mask) const
    {
        return id & mask;
    }
    void operator&=(unsigned mask)
    {
        id &= mask;
    }
    SprtInf *getSprt();
    SprtInf *getSprtSafe();
    bool isAlive()
    {
        return getSprt() != nullptr;
    }
    int hasSprt()
    {
        return getSprt() != nullptr;
    }
    bool isDead()
    {
        return getSprt() == nullptr;
    }
    void sendAnimInterrupt2()
    {
        sendInterruptNow(2);
    }
    void sendInterruptNow3()
    {
        sendInterruptNow(3);
    }
    FVector &getOffset();
    FVector &getPosition();
    float getScaleW();
    float getScaleH();
    FVector &getRenderedPosition(FVector &out);
    SprtInf *getChild(int script, int index = 0);
    SprtID getChildID(int script, int index = 0);
    void sendInterrupt(int event);
    void sendInterruptNow(int event);
    void sendInterrupt1()
    {
        sendInterrupt(1);
    }
    void sendInterrupt2()
    {
        sendInterrupt(2);
    }
    void sendInterrupt3()
    {
        sendInterrupt(3);
    }
    void sendInterruptEnd()
    {
        sendInterrupt(4);
    }
    void sendInterrupt5()
    {
        sendInterrupt(5);
    }
    void sendInterrupt7(int variant)
    {
        sendInterrupt(variant + 7);
    }
    void sendInterruptNow4()
    {
        sendInterruptNow(4);
    }
    void sendInterrupt6()
    {
        sendInterrupt(6);
    }
    void sendInterruptNowVariant(int index)
    {
        sendInterruptNow(index + 7);
    }
    void setCalcFunc(SprtCalcFunc fn);
    void setCalcOn();
    void setCalcStop();
    void setColor(DWORD color);
    void setDraw();
    void setHidden();
    void setErase();
    void setOrigin(const FVector &pos);
    void setPosition(const FVector &pos)
    {
        setOrigin(pos);
    }
    void changeScript(int script);
    void changeSprite(int index);
    void setRotateZ(float z);
    void setScale(float x, float y);
    void setScale2(float x, float y);
    void setUserData(void *p);
};

class SprtFuncBaseInf
{
  public:
    SprtInf *sprite = nullptr;
    SprtFuncBaseInf(SprtInf *sprite);
    virtual ~SprtFuncBaseInf()
    {
    }
    virtual int Calc()
    {
        return 0;
    }
    virtual int Draw()
    {
        return 0;
    }
    virtual int Finish()
    {
        return 0;
    }
    virtual int ReceiveEvent(int)
    {
        return 0;
    }
    virtual int Command(int)
    {
        return 0;
    }
};

struct SprtVarInf
{
    int i0 = 0, i1 = 0, i2 = 0, i3 = 0;
    float f0 = 0, f1 = 0, f2 = 0, f3 = 0;
    float x = 0, y = 0, z = 0;
    int i4 = 0, i5 = 0;
    float scale = 0, angle = 0;
    int limit = 0;
};

struct SprtInstruction
{
    short code;
    unsigned short size;
    short frame;
    unsigned short mask;
    union {
        // Only the operands present in this variable-size record may be read.
        int i[16];
        float f[16];
        unsigned short w[32];
        BYTE b[64];
        BYTE first;
        int label;
    };
};

struct SprtFlag
{
    unsigned char drawMode;
    unsigned char blendMode;
    unsigned char visible : 1;

    unsigned active : 1;
    unsigned rotationDirty : 1;
    unsigned scaleDirty : 1;
    unsigned uvDirty : 1;
    unsigned noZWrite : 1;
    unsigned rotateWithParent : 1;
    unsigned moveOffset : 1;
    unsigned stateBit7 : 1;
    unsigned ignoreSpeed : 1;
    unsigned linked : 1;
    unsigned noTextOutline : 1;
    unsigned screenUV : 1;
    unsigned independent : 1;
    unsigned stateBit13 : 5;
    unsigned front : 1;
    unsigned hasVelocity : 1;
    unsigned nearFade : 1;
    unsigned verticesOffset : 1;
    unsigned scaleWithParent : 1;
    unsigned fixedScaleMode : 1;
    unsigned inheritColor : 1;
    unsigned scriptPaused : 1;
    unsigned fixedTransform : 1;

    enum AnimMode : BYTE { IgnoreStop, FollowStop, InitScript } animMode : 2;
    unsigned char filter : 2;
    unsigned char textureMode : 2;
    unsigned char anchor : 2;

    unsigned char waiting : 1;
    unsigned char followShake : 1;
    unsigned char gradient : 3;
    unsigned char addressV : 2;

    unsigned char addressU : 2;
    unsigned char rotationOrder : 3;
    unsigned char state10 : 3;

    unsigned char origin : 2;

    unsigned char scaleMode : 8;

    int anchorX;
    int anchorY;

    unsigned char state24 : 1;
    unsigned char keep : 1;

    unsigned disabled : 1;
};

union SprtTint {
    DWORD value = 0;
    struct
    {
        BYTE b, g, r, a;
    };
};

class SprtStateInf
{
  public:
    SprtStateInf() noexcept
    {
    }
    CTimer savedTime;
    int savedPC = 0;
    int layer = 0;
    int group = 0;
    int spriteGroup = 0;
    int spriteNo = 0;
    int script = 0;
    int pc = 0;
    FVector position;
    FVector rotation;
    FVector angularVelocity;
    Vector2 scale;
    Vector2 scale2;
    Vector2 scaleVelocity;
    Vector2 uvScale;
    Vector2 dimensions;
    float uShift = 0;
    float vShift = 0;
    FVector anchor;
    InterpolateInf<FVector> move;
    InterpolateInf<RGBInt> colorChange;
    InterpolateInf<int> alphaChange;
    InterpolateInf<FVector> rotate;
    InterpolateInf<Radian> angleChange;
    InterpolateInf<Vector2> zoom;
    InterpolateInf<Vector2> zoom2;
    InterpolateInf<Vector2> uvChange;
    InterpolateInf<RGBInt> colorChange2;
    InterpolateInf<int> alphaChange2;
    InterpolateInf<float> uSpeedChange;
    InterpolateInf<float> vSpeedChange;
    Vector2 uv[4];
    Vector2 size;
    float uSpeed = 0;
    float vSpeed = 0;
    int sourceLeft = 0, sourceTop = 0, sourceRight = 0, sourceBottom = 0;
    FMatrix matrix;
    FMatrix matrix2;
    int interrupt = 0;
    int spriteFrame = 0;
    short originalScript = 0;
    SprtVarInf vars;
    FVector offset;
    SprtTint rgba{};
    SprtTint rgba2{};
    SprtFlag flags = {};
    float fadeStart = 0;
    float fadeEnd = 0;
};

class SprtInf : public SprtStateInf
{
  public:
    SprtID id;
    int index = 0;
    CTimer time;
    CTimer time2;
    SprtListInf *list = nullptr;
    LinkInf<SprtInf *> link;
    LinkInf<SprtInf *> drawLink;
    std::array<LinkInf<SprtInf *>, 2> children;
    LinkInf<SprtInf *> deleteLink;
    int state550 = 0;
    int state554 = 0;
    SprtInf *parent = nullptr;
    SprtInf *owner = nullptr;
    float slowdown = 0;
    void *data = nullptr;
    SprtFuncBaseInf *func = nullptr;
    int dataSize = 0;
    enum DeleteState { Keep, EraseRequested, Closing } deleteState = Keep;
    int createFlags = 0;
    BYTE state578 = 0;
    BYTE state579 = 0;
    FMatrix transform;
    FVector world;
    void *userData = nullptr;
    DWORD inheritedColor = 0;
    FVector totalRotation;
    SprtCalcFunc calcFunc = nullptr;
    SprtValueFunc valueFunc = nullptr;

    SprtInf() noexcept : link(this), drawLink(this), children{this, this}, deleteLink(this)
    {
    }
    ~SprtInf()
    {
        deleteData();
    }
    void Reset()
    {
        scale.x = 1;
        scale.y = 1;
        scale2.x = 1;
        scale2.y = 1;
        uvScale.x = 1;
        uvScale.y = 1;
        rgba.value = 0xffffffff;
        matrix = identityMatrix;
        flags = SprtFlag();
        flags.visible = 1;
        flags.active = 1;
        flags.animMode = SprtFlag::FollowStop;
        time.Reset();
        time2.Reset();
        vars.scale = 1;
        vars.angle = D3DX_PI;
        vars.limit = 65536;
        parent = nullptr;
        owner = nullptr;
        position = {0, 0, 0};
        offset = {0, 0, 0};
        rotation = {0, 0, 0};
        angularVelocity = {0, 0, 0};
        scale = {1, 1};
        scale2 = {1, 1};
        scaleVelocity = {0, 0};
        uvScale = {1, 1};
        dimensions = {0, 0};
        vShift = 0;
        uShift = 0;
        anchor = {0, 0, 0};
        move.Init();
        colorChange.Init();
        alphaChange.Init();
        rotate.Init();
        angleChange.Init();
        zoom.Init();
        zoom2.Init();
        uvChange.Init();
        colorChange2.Init();
        alphaChange2.Init();
        uSpeedChange.Init();
        vSpeedChange.Init();
        deleteState = Keep;
    }
    int *getAddr(int *arg, unsigned short mask, int argNo);
    float *getAddrFloat(float *arg, unsigned short mask, int argNo);
    int getValue(int key);
    float getValueFloat(float key);
    float getAnimSpeed();
    void setAnimSpeed(float rate)
    {
        slowdown = rate;
    }
    int getAge()
    {
        return time2.Get();
    }
    SprtVarInf &getParams()
    {
        return vars;
    }
    int getAnimScriptID()
    {
        return originalScript;
    }
    SprtTint &getRGB()
    {
        return rgba;
    }
    void setEraseFlag()
    {
        pc = -1;
        flags.visible = 0;
    }
    void Disable()
    {
        flags.visible = 0;
    }
    void sendAnimInterrupt(int event)
    {
        interrupt = event;
        anim();
    }
    void sendAnimInterrupt2()
    {
        sendAnimInterrupt(2);
    }
    void sendAnimInterrupt3()
    {
        sendAnimInterrupt(3);
    }
    void sendInterruptEndNow()
    {
        sendAnimInterrupt(4);
    }
    SprtGroupInf *getAnimGroup();
    void setInterpAlpha(int frames, int type, BYTE begin, BYTE end);
    void setInterpAlpha(int frames, int type, BYTE end)
    {
        int from = rgba.a;
        int to = end;
        alphaChange.start(frames, type, from, to);
    }
    void setInterpAlpha2(int frames, int type, BYTE begin, BYTE end);
    void setInterpAlpha2(int frames, int type, BYTE end)
    {
        int from = rgba2.a;
        int to = end;
        alphaChange2.start(frames, type, from, to);
        if (!flags.gradient)
        {
            flags.gradient = 1;
        }
    }

    void setInterpColor(int frames, int type, const RGBColor &begin, const RGBColor &end);
    void setInterpColor(int frames, int type, const RGBColor &end)
    {
        RGBInt a(BYTE((rgba.value >> 16) & 255),
                 BYTE((rgba.value >> 8) & 255),
                 BYTE(rgba.value & 255));
        RGBInt b(end);
        colorChange.start(frames, type, a, b);
    }
    void setInterpColor(int frames, int type, DWORD begin, DWORD end)
    {
        RGBInt a(BYTE((begin >> 16) & 255),
                 BYTE((begin >> 8) & 255),
                 BYTE(begin & 255));
        RGBInt b(BYTE((end >> 16) & 255),
                 BYTE((end >> 8) & 255),
                 BYTE(end & 255));
        colorChange.start(frames, type, a, b);
    }
    void setInterpColor2(int frames, int type, const RGBColor &begin, const RGBColor &end);
    void setInterpScale(int frames, int type, const Vector2 &begin, const Vector2 &end);
    void setInterpScale(int frames, int type, float x, float y)
    {
        Vector2 to;
        to.x = x;
        to.y = y;
        zoom.start(frames, type, getScale(), to);
    }
    void setInterpScale2(int frames, int type, const Vector2 &begin, const Vector2 &end);
    void setInterpUV(int frames, int type, const Vector2 &begin, const Vector2 &end);
    void calcInterpolation();
    void setSpeedAngle(float x, float y, float z);
    void setSpeedZoom(float x, float y);
    void calcIncrements();
    void calcVertices();
    void sendInterrupt(int event);
    void sendInterrupt1()
    {
        sendInterrupt(1);
    }
    void sendInterrupt2()
    {
        sendInterrupt(2);
    }
    void sendInterrupt3()
    {
        sendInterrupt(3);
    }
    void sendInterruptEnd()
    {
        sendInterrupt(4);
    }
    void sendInterrupt5()
    {
        sendInterrupt(5);
    }
    void sendInterrupt7(int variant)
    {
        sendInterrupt(variant + 7);
    }
    void setPriority(int n);
    void setWorld(const FVector &p)
    {
        world = p;
    }
    void setOriginX(float x)
    {
        world.x = x;
    }
    void setOriginY(float y)
    {
        world.y = y;
    }
    void setSpan(float w)
    {
        dimensions.x = w;
        flags.scaleDirty = 1;
    }
    void setOriginDirect(const FVector &p);
    void changeSprite(int index);
    void setDontDelete(int value)
    {
        flags.keep = value;
    }
    void setBlend()
    {
        flags.blendMode = 0;
    }
    void setBlendMode(int mode)
    {
        flags.blendMode = BYTE(mode);
    }
    void setBlendAdd()
    {
        flags.blendMode = 1;
    }
    void setSubBlend()
    {
        flags.blendMode = 2;
    }
    void setScaleMode(int mode)
    {
        flags.scaleMode = BYTE(mode);
    }
    void setInterpPosition(int frames, int type, const FVector &begin, const FVector &end)
    {
        move.start(frames, type, begin, end);
    }
    void setInterpCurve(int frames, const FVector &begin, const FVector &v0, const FVector &end,
                        const FVector &v1)
    {
        move.start(frames, INTERP_HERMITE, begin, end, v0, v1);
    }
    void setDraw();
    void setHidden();
    void setCalcOn();
    void setCalcStop();
    SprtInf *getChild(int script, int index = 0);
    SprtID getChildID(int script, int index = 0);
    FVector &getPositionAbs(FVector &out);
    SprtDataInf *getTileData(int i);
    void setSourceRect(float x, float y, float width, float height);
    FVector &getSpriteVector(FVector &v, int useRotation, int useScale);
    void setCalcFunc(SprtCalcFunc fn)
    {
        calcFunc = fn;
    }
    void setArgFunc(SprtValueFunc fn)
    {
        valueFunc = fn;
    }
    void ResetCallbacks()
    {
        setCalcFunc(nullptr);
        setArgFunc(nullptr);
    }
    void ResetDelete()
    {
        deleteState = Keep;
    }
    int anim();
    int draw();
    void getPoint(FVector *v);
    FVector &getScreenVector(FVector &out);
    FVector &getSpriteRotation();
    FVector &getTargetPosition(FVector &pos);
    FVector &getOriginField(FVector &out)
    {
        out = world + position + offset;
        getOriginFieldParent(out);
        return out;
    }
    FVector &getOriginFieldParent(FVector &pos)
    {
        if (parent && !flags.independent)
        {
            if (flags.rotateWithParent)
            {
                rotatePointXY(pos, pos, parent->getSprtAngle());
            }
            FVector base;
            parent->getOriginField(base);
            pos += base;
        }
        return pos;
    }
    void setColor(DWORD value)
    {
        rgba.value = value;
    }
    void setColor2(DWORD value)
    {
        rgba2.value = value;
    }
    void setRGBA_A2(BYTE value)
    {
        rgba2.a = value;
    }
    void setColorMode(BYTE n)
    {
        flags.gradient = n;
    }
    void setRGBA2(BYTE r, BYTE g, BYTE b, BYTE a)
    {
        rgba2.r = r;
        rgba2.g = g;
        rgba2.b = b;
        rgba2.a = a;
    }
    void setRGB(BYTE r, BYTE g, BYTE b)
    {
        rgba.r = r;
        rgba.g = g;
        rgba.b = b;
    }
    DWORD getColor()
    {
        return rgba.value;
    }
    DWORD getColor2()
    {
        return rgba2.value;
    }
    BYTE getAlpha();
    void setRGB(DWORD rgb);
    void setRotateXValue(float x);
    void setRotateYValue(float y);
    void setRotateX(float x);
    void setRotateY(float y);
    void setRotateZValue(float z);
    void setRotateZ(float value);
    void setPosition(const FVector &p)
    {
        position = p;
    }
    void setPositionX(float x)
    {
        position.x = x;
    }
    float getPositionY()
    {
        return position.y;
    }
    void setPositionY(float y)
    {
        position.y = y;
    }
    void setRGBA_A(BYTE alpha)
    {
        rgba.a = alpha;
    }
    void setRGBA_R(BYTE r)
    {
        rgba.r = r;
    }
    void setRGBA_G(BYTE g)
    {
        rgba.g = g;
    }
    void setRGBA_B(BYTE b)
    {
        rgba.b = b;
    }
    void setAnchor(int x, int y)
    {
        flags.anchorX = x;
        flags.anchorY = y;
    }
    void setScale(float x, float y)
    {
        scale.x = x;
        scale.y = y;
        flags.scaleDirty = 1;
    }
    void setScale2(float x, float y)
    {
        scale2.x = x;
        scale2.y = y;
        flags.scaleDirty = 1;
    }
    void setScaleW(float x)
    {
        scale.x = x;
        flags.scaleDirty = 1;
    }
    void setScaleH(float y)
    {
        scale.y = y;
        flags.scaleDirty = 1;
    }
    bool isPlaying()
    {
        return pc >= 0;
    }
    void setTextureScaleX(float x)
    {
        uvScale.x = x;
        flags.uvDirty = 1;
    }
    void setSize(float w, float h)
    {
        dimensions.x = w;
        dimensions.y = h;
        flags.scaleDirty = 1;
    }
    void setTile(int number);
    void setRect(int left, int top, int width, int height);
    float getScaleW();
    float getScaleH();
    float getScale2W();
    float getSprtWidth()
    {
        return dimensions.x * getScaleW();
    }
    float getSprtHeight()
    {
        return dimensions.y * getScaleH();
    }
    void duplicateState(SprtInf *src);
    void PrepareChild()
    {
    }
    void setModeFilter(unsigned char mode)
    {
        flags.filter = mode;
    }
    int isVisible()
    {
        return flags.visible;
    }
    SprtFuncBaseInf *SetFunc(SprtFuncBaseInf *f)
    {
        func = f;
        return f;
    }
    FVector &getPosition()
    {
        return position;
    }
    FVector &getOffset()
    {
        return offset;
    }
    FVector &getOrigin();
    Vector2 &getScale();
    float getSprtScaleW()
    {
        return scale.x;
    }
    float getSprtScaleH()
    {
        return scale.y;
    }
    float getSprtAngle()
    {
        return rotation.z;
    }
    float getRotateY()
    {
        return rotation.y;
    }
    SprtGroupInf *getDataGroup();
    SprtDataInf *getTileData();
    float getV(int i)
    {
        return uv[i].y;
    }
    int getTextureNo();

    void deleteData();
    void freeData();

    void *getUserData()
    {
        return data;
    }

    void *allocData(int bytes)
    {
        dataSize = bytes;
        data = ALLOCATE(void, bytes);
        return data;
    }
};

class SprtDataInf
{
  public:
    int id = 0;
    int texture = 0;
    int textureID = 0;
    float x = 0, y = 0;
    float right = 0, bottom = 0, textureHeight = 0;
    float textureWidth = 0, pivotX = 0, pivotY = 0, factorX = 0;
    float factorY = 0, angle = 0, u1 = 0, v1 = 0;
    float u2 = 0, v2 = 0;
    float height = 0, width = 0;
    float scaleX = 0, scaleY = 0;
};

inline void SprtInf::setTile(int number)
{
    auto tile = getTileData(number);
    spriteNo = number;
    uv[0].x = uv[2].x = tile->u1;
    uv[1].x = uv[3].x = tile->u2;
    uv[0].y = uv[1].y = tile->v1;
    uv[2].y = uv[3].y = tile->v2;
    size.x = uv[1].x - uv[0].x;
    size.y = uv[2].y - uv[0].y;
}

struct SprtHeader
{
    int version;
    unsigned short spriteCount, scriptCount;
    unsigned short state08;
    unsigned short width, height, format;
    int nameOffset;
    short x, y;
    int state18, textureOffset;
    unsigned char textureSource, state21, highResolution, state23;
    int nextOffset;
    unsigned short imageWidth, imageHeight;
    // The on-disk offset table starts exactly 64 bytes from the header.
    unsigned char extension[20];
};

struct SprtFileData
{
    int id;
    float x, y, width, height;
    float pivotX, pivotY, factorX, factorY, angle;
};

struct SprtTextureHeader
{
    int signature, format;
    short width, height;
    int size;
};

class SprtGroupTexInf
{
  public:
    IDirect3DTexture9 *texture = nullptr;
    void *data = nullptr;
    int dataSize = 0;
    int pixelSize = 0;
    SprtHeader *header = nullptr;
    struct
    {
        unsigned type : 2;
    } flags = {};
    void Clear();
};

enum SprtCreateFlag
{
    SPRT_FIELD_POS = 1,
    SPRT_INSERT_FIRST = 2,
    SPRT_FRONT = 4,
    SPRT_KEEP_WORLD = 8,
    SPRT_SECOND_LIST = 16
};

class SprtGroupInf
{
  public:
    int id = 0;
    std::pmr::string name;
    std::pmr::string stem;
    SprtHeader *file = nullptr;
    SprtInf *templates = nullptr;
    int textureCount = 0;
    int scriptCount = 0;
    int spriteCount = 0;
    SprtDataInf *sprites = nullptr;
    int **scripts = nullptr;
    SprtGroupTexInf *textures = nullptr;
    std::atomic<int> state = 0;
    int unload = 0, textureBytes = 0, created = 0;
    void *data = nullptr;
    SprtGroupInf() noexcept
    {
    }
    ~SprtGroupInf()
    {
        Release();
    }
    int PreLoad(const char *filename);
    int FindTexture(const char *filename);
    SprtID sprtNew(const char *name, int script, int layer = -1, SprtInf **out = nullptr);
    SprtID sprtNew(const char *name, int script, const FVector *pos, float angle, int layer,
                   int options, SprtInf **out);
    SprtID sprtNew(const char *expected, int script, const FVector &pos, float angle, int layer,
                   SprtInf **out)
    {
        return sprtNew(expected, script, &pos, angle, layer, 0, out);
    }
    SprtID sprtNewChild(int script, SprtInf *owner, int options);
    SprtID sprtNewRelative(int script, SprtInf *owner, int options);
    SprtID startSprt(const char *expected, int script, int layer = -1, SprtInf **out = nullptr)
    {
        return sprtNew(expected, script, nullptr, 0, layer, SPRT_INSERT_FIRST, out);
    }
    SprtID startSprt(const char *expected, int script, const FVector &pos, float angle, int layer,
                     SprtInf **out)
    {
        return sprtNew(expected, script, &pos, angle, layer, SPRT_INSERT_FIRST, out);
    }
    SprtID sprtNewWorld(const char *expected, int script, const FVector &pos, float angle, int layer,
                        SprtInf **out)
    {
        return sprtNew(expected, script, &pos, angle, layer, SPRT_KEEP_WORLD, out);
    }
    SprtID sprtNewFront(const char *expected, int script, SprtInf **out = nullptr)
    {
        return sprtNew(expected, script, nullptr, 0, -1, SPRT_FRONT, out);
    }
    SprtID sprtNewFront(const char *expected, int script, int layer, SprtInf **out)
    {
        return sprtNew(expected, script, nullptr, 0, layer, SPRT_FRONT, out);
    }
    SprtID sprtNewFront(const char *expected, int script, const FVector &pos,
                        SprtInf **out = nullptr)
    {
        return sprtNew(expected, script, &pos, 0, -1, SPRT_FRONT, out);
    }
    SprtID startPlayerSprt(const char *expected, int script, const FVector *pos, float angle,
                           int player)
    {
        return sprtNew(expected, script, pos, angle, -1, player == 1 ? SPRT_SECOND_LIST : 0, nullptr);
    }
    SprtDataInf *getTileData(int i)
    {
        return &sprites[i];
    }
    BYTE *getAnimScript(int i)
    {
        return (BYTE *)scripts[i];
    }
    int getTextureID(int i)
    {
        return (id << 8) | i;
    }
    int getID()
    {
        return id;
    }
    void setSpriteData(int i, SprtDataInf *src);
    int selectSprite(SprtInf *sprt, int index);
    int changeSprite(SprtInf *sprt, int index)
    {
        return selectSprite(sprt, index);
    }
    int initSpriteData(SprtInf *sprt, int index)
    {
        sprt->Reset();
        sprt->ResetCallbacks();
        sprt->spriteGroup = id;
        return selectSprite(sprt, index);
    }
    void initSpriteScript(SprtInf *sprt, int index);
    SprtGroupTexInf *getTexData(int i)
    {
        return &textures[i];
    }
    IDirect3DTexture9 *getTexture(int i)
    {
        return textures[i].texture;
    }
    void setInitialState(SprtInf *sprt, int index);
    void initSprite(SprtInf *sprt, int index, SprtInf *parent);
    void initSprite(SprtInf *sprt, int index);
    void Release();
    int setAnim(SprtInf *sprt, int script);
};

class SprtEntryInf
{
  public:
    SprtInf sprite;
    LinkInf<SprtEntryInf *> link;
    bool used = false;
    int index = 0;
};

struct SprtListInf
{
    LinkListInf<SprtInf *> normal;
    LinkListInf<SprtInf *> front;
    LinkListInf<SprtInf *> drawing;
    SprtID add(SprtInf *sprt);
    SprtID addFirst(SprtInf *sprt);
    SprtID addFrontLast(SprtInf *sprt);
    SprtID addFrontFirst(SprtInf *sprt);
    void Calc();
    void CalcFront();
    void End();
    int DrawList(int layer);
    int DrawListFront(int layer);
    void Draw();
};

inline int SprtInf::getTextureNo()
{
    return getDataGroup()->getTileData(spriteNo)->texture;
}

struct sprtVERTEX
{
    FVector position;
    float rhw = 0;
    float u = 0, v = 0;
};

struct sprtVERTEXC
{
    static constexpr DWORD FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    FVector position;
    float rhw = 0;
    union {
        DWORD color = 0xffffffff;
        ColorChannels rgba;
    };
    float u = 0, v = 0;
};

struct sprtVERTEX2
{
    static constexpr DWORD FVF = D3DFVF_XYZ | D3DFVF_TEX1;
    FVector position;
    float u = 0, v = 0;
};

struct sprtVERTEX3
{
    static constexpr DWORD FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
    FVector position;
    float rhw = 0;
    DWORD color = 0xffffffff;
};

struct sprtVERTEX2C
{
    static constexpr DWORD FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    FVector position;
    DWORD color = 0xffffffff;
    float u = 0, v = 0;
};

struct CopyRequestInf
{
    int group = 0;
    int texture = 0;
    int srcX = 0, srcY = 0, srcWidth = 0, srcHeight = 0;
    int dstX = 0, dstY = 0, dstWidth = 0, dstHeight = 0;
};

class SprtCtrlInf
{
  public:
    static const D3DFORMAT textureFormats[];
    static const int textureBytes[];
    static const float quadAnchors[2][3][4];
    enum TextureStage : BYTE
    {
        MODULATE_DIFFUSE,
        MODULATE_FACTOR,
        DIFFUSE_ONLY,
        DIFFUSE_ALPHA
    };
    unsigned char textureMode = 0;
    ThreadInf worker;
    int requestCount = 0;
    CopyRequestInf request[4];
    int scriptsStarted = 0;
    int stateBc = 0;
    int blendCalls = 0;
    int drawCount = 0;
    float shakeX = 0;
    float shakeY = 0;
    float offsetX = 0;
    float offsetY = 0;
    int spriteCount = 0;
    SprtInf fallback;
    int camera = 0;
    int listIndex = 0;
    std::array<SprtListInf, 1> lists;
    static constexpr int IndexBits = 16;
    static constexpr int PoolSize = 1 << IndexBits;
    static constexpr int IndexMask = PoolSize - 1;
    static constexpr int DynamicIndex = IndexMask;
    std::array<SprtEntryInf, PoolSize> pool;
    int state6000710 = 0;
    int state6000714 = 0;
    LinkInf<SprtEntryInf *> freeList;
    int state600072c = 0;
    std::array<SprtGroupInf *, 42> groups = {};
    FMatrix matrix;
    SprtInf temp;
    // The constructor leaves the word between temp and state6000e00 uninitialized.
    int state6000dfc;
    int state6000e00 = 0;
    D3DCOLOR textureFactor = 0;
    int lastSprite = 0;
    unsigned char cachedBlend = 0;
    unsigned char blendMode = 0;
    unsigned char alphaMode = 0;
    unsigned char colorMode = 0;
    unsigned char state6000e10 = 0;
    unsigned char state6000e11 = 0;
    unsigned char cachedFilter = 0;
    unsigned char cachedU = 0;
    unsigned char cachedV = 0;
    SprtDataInf *texture = nullptr;
    IDirect3DVertexBuffer9 *vertexBuffer = nullptr;
    sprtVERTEX2 quad[4];
    int quadCount = 0;
    sprtVERTEXC vertex[1048576];
    sprtVERTEXC *vertexEnd = nullptr;
    sprtVERTEXC *vertexStart = nullptr;
    int state7c00e7c = 0;
    sprtVERTEX3 diffuse[65536];
    sprtVERTEX3 *diffuseStart = nullptr;
    sprtVERTEX3 *diffuseEnd = nullptr;
    SprtID generation;
    SprtTint tint;
    int tintEnabled = 0;

    SprtCtrlInf() noexcept;
    ~SprtCtrlInf();
    void initDraw();
    void initVertexBuffer();
    void deleteVertexBuffer()
    {
        if (vertexBuffer)
        {
            vertexBuffer->Release();
            vertexBuffer = nullptr;
        }
    }
    SprtGroupInf *getSprtGroup(int group)
    {
        return groups[group];
    }
    SprtGroupInf *getSprtGroupByName(std::string_view name)
    {
        for (auto &group : groups)
        {
            if (group && name == group->name)
            {
                return group;
            }
        }
        return nullptr;
    }
    int pollLoad();
    IDirect3DTexture9 *getTexture(int id)
    {
        return groups.at(id >> 8)->textures[id & 255].texture;
    }
    SIZE setFontTexture(IDirect3DTexture9 *texture, SprtDataInf *tile, int x, DWORD color,
                        DWORD edge, const char *text, int plain, int font, int spacing,
                        const RECT *rect, bool *complete, std::function<void()> callback);
    SIZE Text(SprtInf *sprt, DWORD color, DWORD edge, int font, int x, int spacing, bool *complete,
              std::function<void()> callback, const char *format, ...);
    SIZE TextCenter(SprtInf *sprt, DWORD color, DWORD edge, int font, int spacing, bool *complete,
                    std::function<void()> callback, const char *format, ...);
    SIZE TextRight(SprtInf *sprt, DWORD color, DWORD edge, int font, int spacing, bool *complete,
                   std::function<void()> callback, const char *format, ...);
    void setClosing(SprtInf *sprt, LinkListInf<SprtInf *> *list);
    void deleteTexture(SprtGroupTexInf *info);
    void deleteSprtGroup(int group);
    void setEraseGroup(SprtGroupInf *group, bool keep);
    void setEraseGroup(int n, bool keep)
    {
        setEraseGroup(groups[n], keep);
    }
    int copyRequest(int group, int tex, int sx, int sy, int sw, int sh, int dx, int dy, int dw,
                    int dh)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (request[i].group >= 0)
            {
                continue;
            }
            request[i].group = group;
            request[i].texture = tex;
            request[i].srcX = sx;
            request[i].srcY = sy;
            request[i].srcWidth = sw;
            request[i].srcHeight = sh;
            request[i].dstX = dx;
            request[i].dstY = dy;
            request[i].dstWidth = dw;
            request[i].dstHeight = dh;
            break;
        }
        return 0;
    }
    int copyRequest(SprtID id, int x, int y, int width, int height)
    {
        auto sprt = id.getSprt();
        auto data = sprt->getTileData();
        return copyRequest(sprt->spriteGroup, sprt->getTextureNo(), x, y, width, height,
                           int(data->x), int(data->y), int(data->width), int(data->height));
    }
    void captureTexture(CopyRequestInf *req);
    void copySurface(int group, int index, IDirect3DSurface9 *src, RECT *dstRect, RECT *srcRect,
                     int noise);
    void checkCopyRequests()
    {
        for (int i = 0; i < 4; ++i)
        {
            if (request[i].group >= 0)
            {
                captureTexture(&request[i]);
                request[i].group = -1;
            }
        }
    }
    bool isLoaded();
    SprtGroupInf *readAnim(int group, const char *filename);
    SprtGroupInf *preloadAnim(int group, const char *filename);
    SprtGroupInf *preloadTextureGroup(int group, const char *filename);
    int preloadTexture(SprtGroupInf *group, int index, void *data);
    SprtGroupInf *postloadAnim(SprtGroupInf *group);
    int postloadTexture(SprtGroupInf *group, int index, int sprite, int script, void *data);
    int postloadTextureFile(SprtGroupTexInf *info, int format, int key, int width, int height,
                            int x, int y, int imageWidth, int imageHeight);
    int loadEmbeddedTexture(SprtGroupTexInf *info, void *data, int format, int width, int height);
    int loadTexture(SprtGroupTexInf *info, void *data, int length, int format, int key,
                    int embedded);
    void updateTexture(IDirect3DTexture9 *texture);
    void resetTextures()
    {
        for (auto &group : groups)
        {
            if (group)
            {
                for (int i = 0; i < group->textureCount; ++i)
                {
                    if (group->textures[i].flags.type && group->textures[i].texture)
                    {
                        group->textures[i].texture->Release();
                        group->textures[i].texture = nullptr;
                    }
                }
            }
        }
    }
    void reloadTextures()
    {
        for (auto &group : groups)
        {
            if (group)
            {
                for (int i = 0; i < group->textureCount; ++i)
                {
                    switch (group->textures[i].flags.type)
                    {
                    case 1:
                        createTarget(&group->textures[i], group->textures[i].header->width,
                                     group->textures[i].header->height);
                        break;
                    case 2:
                        createDynamic(&group->textures[i], group->textures[i].header->width,
                                      group->textures[i].header->height,
                                      group->textures[i].header->format);
                        break;
                    }
                }
            }
        }
    }
    int createTarget(SprtGroupTexInf *info, int width, int height);
    int createDynamic(SprtGroupTexInf *info, int width, int height, int format);
    void flush();
    void resetColorAlpha()
    {
        alphaMode = 0xff;
    }
    void resetBoundTexture()
    {
        texture = nullptr;
    }
    void resetSprite()
    {
        lastSprite = -1;
    }
    void resetBlendMode()
    {
        blendMode = 0xff;
    }
    void resetBlend()
    {
        cachedBlend = 11;
    }
    void resetColor()
    {
        colorMode = 0xff;
    }
    void resetTextureFilter()
    {
        state6000e10 = 0xff;
    }
    void releaseSampler()
    {
        cachedFilter = 0xff;
    }
    void resetMode()
    {
        textureMode = 0xff;
    }
    void resetDrawTint()
    {
        tintEnabled = 0;
        tint.value = 0x80808080;
    }
    void resetCamera()
    {
        camera = -1;
    }
    void setModeFilter(BYTE filter)
    {
        state6000e10 = filter;
    }
    void setColorTint(DWORD color)
    {
        tintEnabled = 1;
        tint.value = color;
    }
    void resetStats()
    {
        stateBc = 0;
        blendCalls = 0;
        scriptsStarted = 0;
        drawCount = 0;
    }
    void resetDraw()
    {
        resetColorAlpha();
        resetBoundTexture();
        resetSprite();
        resetBlendMode();
        resetBlend();
        resetColor();
        resetStats();
        resetTextureFilter();
        resetDrawTint();
        resetMode();
        shakeY = 0;
        shakeX = 0;
    }
    int getCurrentList()
    {
        return listIndex;
    }
    void setFieldIndex(int i)
    {
        listIndex = i;
    }
    SprtListInf &getList(int i)
    {
        return lists[i];
    }
    SprtID getNewID(SprtInf *sprt);
    SprtInf *getNewSprt();
    SprtInf *getSprt(SprtID id);
    void sendInterrupt(SprtID id, int event);
    void sendInterruptNow(SprtID id, int event);
    void setErase(SprtInf *sprite);
    void setErase(SprtID id);
    void setOrigin(SprtID id, const FVector &pos);
    void setOriginDirect(SprtInf *sprt, const FVector &pos)
    {
        sprt->world = pos;
    }
    void setRotateZ(SprtID id, float z);
    void setScale(SprtID id, float x, float y);
    void setScale2(SprtID id, float x, float y);
    int isPooled(SprtInf *sprt);
    int deleteSprt(SprtInf *sprt);
    int Calc();
    int CalcFront();
    int animate(SprtInf *sprt)
    {
        return sprt->anim();
    }
    int Draw(int layer);
    void setCamera(int layer, int index);
    int drawSprt(SprtInf *sprt);
    void setBlendMode(SprtInf *sprt);
    void setTextureMode(unsigned char mode);
    int draw2D(SprtInf *sprt);
    int draw2DRaw(SprtInf *sprt);
    int draw2DRotated(SprtInf *sprt);
    void calcQuad(SprtInf *sprt, FVector &a, FVector &b, FVector &c, FVector &d);
    void calcRotatedQuad(SprtInf *sprt, FVector &a, FVector &b, FVector &c, FVector &d);
    int draw2DVertices(SprtInf *sprt, int align);
    int QueueQuad(const sprtVERTEXC *vertices);
    void setBlend(SprtInf *sprt)
    {
        setBlendMode(sprt);
    }
    int draw3D(SprtInf *sprt);
    int draw3DCalc(SprtInf *sprt);
    void rotateVertex(FVector &pos, float x, float y, float s, float c, float dx, float dy);
    int draw3DTransform(SprtInf *sprt);
    int draw3DTransformCalc(SprtInf *sprt);
    int draw3DFog(SprtInf *sprt);
    int draw3DTransformFog(SprtInf *sprt);
    int draw3DWorld(SprtInf *sprt);
    int drawTriangleStrip(SprtInf *sprt, sprtVERTEXC *data, int count);
    int drawTriangleFan(SprtInf *sprt, sprtVERTEXC *data, int count);
    int drawMesh(SprtInf *sprt, sprtVERTEX2C *data, int count);
    int DrawBox(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax, int ay);
    int DrawBoxBlur(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax,
                    int ay);
    int DrawTriangle(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax,
                     int ay);
    int DrawBoxWire(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax,
                    int ay);
    int DrawLine(float x, float y, float w, float angle, DWORD a, DWORD b, int ax, int ay);
    int DrawPoint(float x, float y, DWORD a);
    int DrawFillPolygon(int n, const Vector2 &origin, const Vector2 *points, const DWORD *colors);
    int DrawLineStrip(int n, const Vector2 &origin, const Vector2 *points, const DWORD *colors);
    int DrawLineThick(int n, const Vector2 &origin, const Vector2 *points, const DWORD *colors,
                      float width, bool closed);
    int DrawCircle(float x, float y, float radius, float angle, int n, DWORD a, DWORD b);
    int DrawCircleLine(float x, float y, float radius, float angle, int n, DWORD a);
    int DrawCircleRing(float x, float y, float radius, float thickness, float angle, int n, DWORD a,
                       DWORD b);
    int DrawEllipse(float x, float y, float rx, float ry, float angle, int n, DWORD a, DWORD b);
    int DrawEllipseLine(float x, float y, float rx, float ry, float angle, int n, DWORD a, DWORD b);
    int DrawEllipseRing(float x, float y, float rx, float ry, float thickness, float angle, int n,
                        DWORD a, DWORD b);
    int DrawStar(float x, float y, float r1, float r2, float angle, int n, DWORD a, DWORD b);
    int DrawStarLine(float x, float y, float r1, float r2, float angle, int n, DWORD a);
    int DrawStarRing(float x, float y, float r1, float r2, float thickness, float angle, int n,
                     DWORD a, DWORD b);
    int DrawBoxRound(float x, float y, float w, float h, float r, float angle, int n, DWORD a,
                     DWORD b);
    int DrawBoxRoundLine(float x, float y, float w, float h, float r, float angle, int n, DWORD a);
    int DrawBoxRoundRing(float x, float y, float w, float h, float r, float thick, float angle,
                         int n, DWORD a, DWORD b);
};

extern SprtCtrlInf *g_Sprt;
extern sprtVERTEX g_Quad[4];
extern sprtVERTEXC g_ColorQuad[4];
extern sprtVERTEX2C g_WorldQuad[4];

void setScreenUV(Vector2 &uv, const FVector &pos);
