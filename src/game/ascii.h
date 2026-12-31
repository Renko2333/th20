#pragma once
#include "sprtgroup.h"
#include "../core/angle.h"
#include "../core/sprtlib.h"
#include "../core/task.h"
#include <array>
#include <functional>
#include <list>
#include <string_view>

struct AsciiStrInf {
    char text[256] = {};
    FVector position;
    DWORD color = 0;
    int state110 = 0;
    float scaleX = 0, scaleY = 0;
    float angle = 0;
    int state120 = 0;
    int align = 0;
    int style = 0;
    int state12c = 0;
    int layer = 0, lifetime = 0;
    int state138 = 1, state13c = 1;
};

struct AsciiSize {
    int width = 0;
    int height = 0;
    AsciiSize() = default;
    AsciiSize(int w, int h) : width(w), height(h) {}
};

class JapaneseStrInf {
public:
    LinkInf<JapaneseStrInf *> link;
    SprtInf sprite;
    std::pmr::string text;
    FVector position;
    int lifetime = 0;
    int layer = 0, state628 = 0, font = 0, spacing = 0;
    SIZE size = {};
    struct { int x = 0, y = 0, width = 0, height = 0; } bounds;
    DWORD color = 0, color2 = 0, shadowColor = 0;
    float scaleX = 0, scaleY = 0;
    int anchorX = 1, anchorY = 1, state668 = 0;
    Radian angle;
    int shadow = 0, duration = 0;
    bool complete = false;
    bool *sharedReady = nullptr;
    std::atomic<bool> expired = false;
    JapaneseStrInf() noexcept {}
    ~JapaneseStrInf() { link.Cut(); }
};

class AsciiInf : public TaskInf {
public:
    SprtInf sprite, sprite2, sprite3;
    std::array<AsciiStrInf, 320> strings;
    int count = 0;
    union { DWORD color = 0xffffffff; ColorChannels rgba; };
    union { DWORD shadowColor = 0xff000000; ColorChannels shadowRGBA; };
    DWORD color2 = 0xffffffff;
    float scaleX = 1, scaleY = 1;
    int align = 0, state1d8 = 0, shadow = 0;
    int style = 0, font = 2, spacing = 0;
    int layer = 0, lifetime = 0;
    int state1f4 = 1, state1f8 = 1, state1fc = 0;
    AsciiSize textureSize;
    Radian angle = 0;
    LinkListInf<JapaneseStrInf *> japanese;
    ThreadInf worker;
    std::list<std::function<void()>> pending;
    int state23c = 9, frame = 0;
    SprtGroupInf *group = nullptr;
    SprtID loading, loading2;
    funcChainInf *draw1 = nullptr, *draw2 = nullptr, *draw3 = nullptr, *draw4 = nullptr;
    char discard[256] = {};

    AsciiInf() noexcept;
    ~AsciiInf() override;
    void Play() override;
    SprtGroupInf *getSprtGroup() { return group; }
    AsciiSize getTextureSpace(int width, int height);
    static AsciiInf *start();
    int Init();
    int Calc();
    int DrawGroup(int layer);
    int DrawField();
    int DrawJapanese(int layer);
    void RenderString(AsciiStrInf *str);
    void JPrintf(const FVector &pos, std::string_view format, ...);
    void PutJapanese(const FVector &pos, JapaneseStrInf *str);
    void addTask(std::function<void()> task);
    SprtGroupInf *getScreenGroup();
    void UpdateJapanese() {}
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    static int drawFunc1(void *p);
    static int drawFunc2(void *p);
    static int drawFunc3(void *p);
    static int drawFunc4(void *p);
    void HideLoading() { loading2.sendInterrupt1(); loading2 = 0; }
    void ShowLoading(float x, float y) {
        FVector pos(x * 2, y * 2, 0);
        if (loading2 == 0)
            loading2 = getSprtGroup()->sprtNew(nullptr, 17, pos, 0, -1, nullptr);
    }
    void setColor(DWORD value) { color = value; }
    void setColor2(DWORD value) { color2 = value; }
    void setAlpha(BYTE a) { rgba.a = a; }
    void setAlphaShadow(BYTE a) { shadowRGBA.a = a; }
    void setLayer(int value) { layer = value; }
    void setScale(float x, float y) { scaleX = x; scaleY = y; }
    void setFont(int index) { font = index; }
    void setAnchor(int x, int y) { state1f4 = x; state1f8 = y; }
    void Reset() { count = 0; }
    void setBackColor(DWORD value) { shadowColor = value; }
    void setStyle(int type) { style = type; }
    void setFlag(int n) { state1d8 = n; }
    void setDigitWidth(int n) { state23c = n; }
    void setShadow(int n) { shadow = n; }
    void setTime(int n) { lifetime = n; }
    void setRotation(float a) { angle = a; }
    void setAttr(int n) { state1fc = n; }
    void reset() {
        setColor(0xffffffff);
        setColor2(0xffffffff);
        setBackColor(0xff000000);
        setFlag(0);
        setDigitWidth(9);
        setScale(1,1);
        setShadow(0);
        setStyle(0);
        setFont(2);
        setLayer(0);
        setTime(0);
        setAnchor(1,1);
        setRotation(0);
        setAttr(0);
    }
    char *getBuffer() { return count >= 320 ? discard : strings[count].text; }
    void Printf(const FVector &pos, const char *format, ...);
    void Printf(const FVector &pos, int value);
    void PrintfFast(const FVector &pos, char value);
    void PrintfFast(const FVector &pos, int value);
    void PrintfFast(const FVector &pos, int value, int width, char fill);
    void PrintfFast(const FVector &pos, int value, std::string_view suffix);
    void PrintfFast(const FVector &pos, std::string_view text);
    void PrintfFast(const FVector &pos, std::string_view prefix, int value, std::string_view suffix);
    void PrintfFast(const FVector &pos, std::string_view prefix, int value);
    void PrintfFast(const FVector &pos, long long value, int digit);
    void PrintfFast(const FVector &pos, float value, std::string_view suffix, int precision);
    void PrintfFast(const FVector &pos);
    void PrintfShadow(const FVector &pos, int type);
    void CalcStrings();
};

extern AsciiInf *g_Ascii;

class CursorInf;
void ApplyMenuColor(FVector &pos, int index, CursorInf &select, int flash, int shake);
