#include "core/stdafx.h"
#include "ascii.h"
#include "../core/grpfont.h"
#include "../core/log.h"
#include "../core/number.h"
#include "mother.h"
#include "select.h"
#include <charconv>
#include <cstdarg>
#include <ranges>

AsciiInf *g_Ascii;

AsciiInf::AsciiInf() noexcept
{
    DebugPrint("initialize AsciiInf\n");
    g_Ascii = this;
    color = 0xffffffff;
    shadowColor = 0xff000000;
    scaleX = 1;
    scaleY = 1;
    state1d8 = 0;
}

int AsciiInf::calcFunc(void *p) { return static_cast<AsciiInf *>(p)->Calc(); }
int AsciiInf::drawFunc(void *p) { return static_cast<AsciiInf *>(p)->DrawGroup(0); }
int AsciiInf::drawFunc1(void *p) { return static_cast<AsciiInf *>(p)->DrawField(); }

int AsciiInf::drawFunc2(void *p)
{
    g_Mother.setCameraForPlayer(2, 0);
    int result = static_cast<AsciiInf *>(p)->DrawGroup(2);
    g_Mother.setCamera(2);
    return result;
}

int AsciiInf::drawFunc3(void *p)
{
    g_Mother.setCamera(2);
    return static_cast<AsciiInf *>(p)->DrawGroup(3);
}

int AsciiInf::drawFunc4(void *p)
{
    g_Mother.setCamera(2);
    return static_cast<AsciiInf *>(p)->DrawGroup(4);
}

int AsciiInf::Init()
{
    const char *file;
    if (g_Main.scale <= 1.1f)
    {
        file = "ascii.anm";
    }
    else if (g_Main.scale <= 1.6f)
    {
        file = "ascii_960.anm";
    }
    else
    {
        file = "ascii1280.anm";
    }
    if (!(group = g_Sprt->preloadAnim(2, file))) {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    calc = createCalcFuncStop(8, calcFunc, this);
    draw = createDrawFuncStop(102, drawFunc, this);
    draw1 = createDrawFuncStop(61, drawFunc1, this);
    draw2 = createDrawFuncStop(84, drawFunc2, this);
    draw3 = createDrawFuncStop(75, drawFunc3, this);
    draw4 = createDrawFuncStop(85, drawFunc4, this);
    group->initSpriteData(&sprite, 0);
    group->initSpriteData(&sprite2, 98);
    textureSize.width = 2048;
    textureSize.height = 2048;
    return 0;
}

AsciiInf::~AsciiInf()
{
    DebugPrint("shutdown AsciiInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Func->deleteFunc(draw1);
    g_Func->deleteFunc(draw2);
    g_Func->deleteFunc(draw3);
    g_Func->deleteFunc(draw4);
    worker.Join();
    g_Sprt->deleteSprtGroup(2);
    g_Sprt->deleteSprtGroup(0);
    g_Ascii = nullptr;
    for (auto item : japanese)
        g_Memory->debug_delete_object<decltype(**item)>(**item);
    finishFonts();
}

void AsciiInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
    draw1->setFuncActive();
    draw2->setFuncActive();
    draw3->setFuncActive();
    draw4->setFuncActive();
}

AsciiInf *AsciiInf::start()
{
    auto ascii = NEW_OBJECT(AsciiInf);
    if (!ascii)
    {
        return nullptr;
    }
    if (ascii->Init())
    {
        goto error;
    }
    return ascii;
error:
    if (ascii)
    {
        DELETE_OBJECT(ascii);
    }
    return nullptr;
}

void AsciiInf::Printf(const FVector &pos, const char *format, ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));
    auto str = getBuffer();
    va_list args;
    va_start(args, format);
    vsprintf_s(str, 256, format, args);
    PrintfFast(pos);
    va_end(args);
}

void AsciiInf::Printf(const FVector &pos, int value)
{
    Printf(pos, "%d", value);
}

void ApplyMenuColor(FVector &pos, int index, CursorInf &select,
                    int flash, int shake)
{
    static constexpr float shakeOffset[][2] = {
        {2, 0}, {-1, 2}, {0, 2},  {3, 1}, {-3, -1},
        {2, 3}, {-2, 2}, {0, -4}, {2, 0}, {2, 0}};

    if (select.isDisabled(index))
    {
        g_Ascii->setColor(0xff808080);
        g_Ascii->setBackColor(0x40ffffff);
    }
    else if (select == index)
    {
        if (flash == 0)
        {
            g_Ascii->setColor(0xff80ffff);
            g_Ascii->setBackColor(0xff000000);
        }
        else if (flash % 4 < 2)
        {
            g_Ascii->setColor(0xff000000);
            g_Ascii->setBackColor(0xffffff80);
        }
        else
        {
            g_Ascii->setColor(0xff80ffff);
            g_Ascii->setBackColor(0xffffffff);
        }
        if (shake > 0)
        {
            pos.x += shakeOffset[shake][0] / 2;
            pos.y += shakeOffset[shake][0] / 2;
        }
    }
    else
    {
        g_Ascii->setColor(0xff608080);
        g_Ascii->setBackColor(0xff404040);
    }
}

void AsciiInf::PrintfFast(const FVector &pos, char value)
{
    auto str = getBuffer();
    str[0] = value;
    str[1] = 0;
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, int value)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));
    auto str = getBuffer();
    auto result = std::to_chars(&str[0], &str[255], value);
    *result.ptr = 0;
    PrintfFast(pos);
}

int digitFormat(char *str, int value, int width, char fill)
{
    auto result = std::to_chars(&str[0], &str[255], value);
    int length = result.ptr - str;
    int padding = width - length;
    if (padding > 0)
    {
        for (int i = 0; i < length; ++i)
        {
            str[length + padding - 1 - i] = str[length - 1 - i];
        }
        for (int i = 0; i < padding; ++i)
        {
            str[i] = fill;
        }
        str[length + padding] = 0;
    }
    else
    {
        str[length] = 0;
    }
    return length + padding;
}

void AsciiInf::PrintfFast(const FVector &pos, int value, int width,
                          char fill)
{
    auto str = getBuffer();
    digitFormat(str, value, width, fill);
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, int value,
                          std::string_view suffix)
{
    auto str = getBuffer();
    auto result = std::to_chars(&str[0], &str[255], value);
    suffix.copy(result.ptr, suffix.size(), 0);
    result.ptr[suffix.size()] = 0;
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, std::string_view text)
{
    if (count >= 320)
    {
        return;
    }
    auto str = strings[count].text;
    strcpy_s(str, 256, text.data());
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, std::string_view prefix,
                          int value, std::string_view suffix)
{
    auto str = getBuffer();
    prefix.copy(str, prefix.size(), 0);
    auto result =
        std::to_chars(&str[prefix.size()], &str[255], value);
    suffix.copy(result.ptr, suffix.size(), 0);
    result.ptr[suffix.size()] = 0;
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, std::string_view prefix,
                          int value)
{
    auto str = getBuffer();
    prefix.copy(str, prefix.size(), 0);
    auto result =
        std::to_chars(&str[prefix.size()], &str[255], value);
    result.ptr[0] = 0;
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos, long long value,
                          int digit)
{
    auto str = getBuffer();
    ToCommaString(str, 256, value * 10 + digit);
    PrintfFast(pos, str);
}

void AsciiInf::PrintfFast(const FVector &pos, float value,
                          std::string_view suffix, int precision)
{
    auto str = getBuffer();
    auto result = std::to_chars(&str[0], &str[255], value,
                                std::chars_format::fixed, precision);
    suffix.copy(result.ptr, suffix.size(), 0);
    result.ptr[suffix.size()] = 0;
    PrintfFast(pos);
}

void AsciiInf::PrintfFast(const FVector &pos)
{
    if (count >= 320)
    {
        return;
    }
    switch (style)
    {
    case 10:
        PrintfShadow(pos, 11);
        break;
    case 6:
        PrintfShadow(pos, 8);
        break;
    case 7:
        PrintfShadow(pos, 9);
        break;
    case 12:
        PrintfShadow(pos, 13);
        break;
    }
    auto record = &strings[count];
    ++count;
    record->position = pos;
    record->position *= g_Main.scale;
    record->layer = layer;
    record->color = color;
    record->scaleX = scaleX;
    record->scaleY = scaleY;
    record->align = align;
    record->style = style;
    record->state12c = shadow;
    record->lifetime = lifetime;
    record->state110 = state1fc;
    record->state138 = state1f4;
    record->state13c = state1f8;
    record->angle = angle;
}

void AsciiInf::PrintfShadow(const FVector &pos, int type)
{
    if (count + 1 >= 320)
    {
        return;
    }
    auto dst = strings[count + 1].text;
    auto src = strings[count].text;
    strcpy_s(dst, 256, src);
    DWORD savedColor = color;
    int savedStyle = style;
    color = shadowColor;
    style = type;
    PrintfFast(pos);
    color = savedColor;
    style = savedStyle;
}

void AsciiInf::CalcStrings()
{
    int next = 0;
    int i = -1;
    for (auto &str : std::ranges::subrange{
             std::counted_iterator{std::ranges::begin(strings),
                                   count > int(strings.size())
                                       ? int(strings.size())
                                       : count},
             std::default_sentinel})
    {
        ++i;
        --str.lifetime;
        if (str.lifetime >= 0)
        {
            if (next != i)
            {
                std::memcpy(&strings[next], &str,
                            sizeof(AsciiStrInf));
            }
            ++next;
        }
    }
    count = next;
}

int AsciiInf::Calc()
{
    CalcStrings();
    UpdateJapanese();
    while (pending.size())
    {
        std::function<void()> fn;
        fn = pending.front();
        pending.erase(pending.begin());
        fn();
    }
    grpPrintQueue();
    ++frame;
    return FUNC_NEXT;
}

int AsciiInf::DrawField()
{
    g_Mother.setCamera(0);
    g_Sprt->flush();
    sprite.flags.origin = 2;
    DrawGroup(1);
    sprite.flags.origin = 0;
    g_Sprt->flush();
    g_Mother.setCamera(2);
    return FUNC_NEXT;
}

int AsciiInf::DrawGroup(int target)
{
    for (auto &str : std::ranges::subrange{
             std::counted_iterator{std::ranges::begin(strings),
                                   count > int(strings.size())
                                       ? int(strings.size())
                                       : count},
             std::default_sentinel})
    {
        if (str.layer != target)
        {
            continue;
        }
        RenderString(&str);
    }
    DrawJapanese(target);
    g_Sprt->flush();
    g_Mother.setCamera(2);
    return FUNC_NEXT;
}

int AsciiInf::DrawJapanese(int target)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));
    for (auto item : japanese)
    {
        if ((**item)->layer == target)
        {
            if ((**item)->lifetime <= 0)
            {
                if ((**item)->complete)
                {
                    g_Memory->debug_delete_object<decltype(**item)>(
                        **item);
                }
                else
                {
                    (**item)->expired = true;
                }
            }
            else if ((**item)->lifetime > 0)
            {
                if (((**item)->complete && !(**item)->sharedReady) ||
                    ((**item)->sharedReady && *(**item)->sharedReady))
                {
                    (**item)->sprite.setScale(
                        (**item)->scaleX * g_Main.scale / 2,
                        (**item)->scaleY * g_Main.scale / 2);
                    (**item)->sprite.setAnchor((**item)->anchorX,
                                               (**item)->anchorY);
                    (**item)->sprite.setRotateZ((**item)->angle);
                    if ((**item)->shadow)
                    {
                        FVector pos = (**item)->position;
                        pos.x += 2 * g_Main.scale;
                        pos.y += 2 * g_Main.scale;
                        (**item)->sprite.setWorld(pos);
                        (**item)->sprite.setColor(0xc0000000);
                        if ((**item)->angle == 0)
                        {
                            g_Sprt->draw2D(&(**item)->sprite);
                        }
                        else
                        {
                            g_Sprt->draw2DRotated(&(**item)->sprite);
                        }
                    }
                    (**item)->sprite.setWorld((**item)->position);
                    (**item)->sprite.setColor((**item)->color);
                    if ((**item)->angle == 0)
                    {
                        g_Sprt->draw2D(&(**item)->sprite);
                    }
                    else
                    {
                        g_Sprt->draw2DRotated(&(**item)->sprite);
                    }
                }
                --(**item)->lifetime;
            }
        }
    }
    return 0;
}

void AsciiInf::RenderString(AsciiStrInf *str)
{
    int length = int(strlen(str->text));
    FVector offset(0, 0, 0);
    BYTE *p;
    float width, height;

    sprite.flags.visible = 1;
    sprite.flags.scaleMode = 0;
    sprite.flags.anchorX = 1;
    sprite.flags.anchorY = 1;
    sprite.setPosition(str->position);
    sprite.setBlendMode(str->state110);
    sprite.setScale(str->scaleX, str->scaleY);

    switch (str->style)
    {
    default:
    case 0:
        if (str->scaleX != 1)
        {
            sprite.flags.filter = 1;
        }
        else
        {
            sprite.flags.filter = 0;
        }
        width = state23c * str->scaleX;
        height = 14 * str->scaleY;
        break;
    case 1:
        sprite.flags.filter = 0;
        width = 6 * str->scaleX;
        height = 9 * str->scaleY;
        break;
    case 6:
    case 8:
        if (str->scaleX != 1)
        {
            sprite.flags.filter = 1;
        }
        else
        {
            sprite.flags.filter = 0;
        }
        width = 24.0f / 2 * str->scaleX;
        height = 32.0f / 2 * str->scaleY;
        break;
    case 7:
    case 9:
        if (str->scaleX != 1)
        {
            sprite.flags.filter = 1;
        }
        else
        {
            sprite.flags.filter = 0;
        }
        width = 35.0f / 2 * str->scaleX;
        height = 47.0f / 2 * str->scaleY;
        break;
    case 2:
        sprite.flags.filter = 0;
        width = 7 * str->scaleX;
        height = 10 * str->scaleY;
        break;
    case 3:
        sprite.flags.filter = 1;
        width = 7 * str->scaleX;
        height = 10 * str->scaleY;
        break;
    case 4:
    case 10:
    case 11:
        sprite.flags.filter = 0;
        width = 12 * str->scaleX;
        height = 16 * str->scaleY;
        break;
    case 5:
        sprite.flags.filter = 1;
        width = 12 * str->scaleX;
        height = 16 * str->scaleY;
        break;
    case 12:
    case 13:
        if (str->scaleX != 1)
        {
            sprite.flags.filter = 1;
        }
        else
        {
            sprite.flags.filter = 0;
        }
        width = 14.0f / 2 * str->scaleX;
        height = 23.0f / 2 * str->scaleY;
        break;
    }

    switch (str->state138)
    {
    case 0:
        switch (str->style)
        {
        case 6:
        case 7:
        case 8:
        case 9: {
            const int first =
                str->style == 6 || str->style == 8 ? 320 : 516;
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                sprite.setTile(*p + first - 32);
                w += sprite.getTileData()->width / (3 - g_Main.scale);
                ++p;
            }
            offset.x = -w * str->scaleX / 2;
            break;
        }
        case 12:
        case 13: {
            const int first = 712;
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p >= 32)
                {
                    sprite.setTile(*p - 32 + first);
                }
                else
                {
                    sprite.setTile(32 - *p + first + 97);
                }
                w += sprite.getTileData()->width / (3 - g_Main.scale);
                ++p;
            }
            offset.x = -w * str->scaleX / 2;
            break;
        }
        case 2:
        case 3: {
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p == '.')
                {
                    w += -4 * str->scaleX / 2 * g_Main.scale;
                }
                else
                {
                    w += -width / 2 * g_Main.scale;
                }
                ++p;
            }
            offset.x = w;
            break;
        }
        case 4:
        case 5:
        case 10:
        case 11: {
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p == ',')
                {
                    w += -4 * str->scaleX / 2 * g_Main.scale;
                }
                else
                {
                    w += -width / 2 * g_Main.scale;
                }
                ++p;
            }
            offset.x = w;
            break;
        }
        default:
            offset.x = -float(length) * width / 2 * g_Main.scale;
            break;
        }
        break;
    case 2:
        switch (str->style)
        {
        case 6:
        case 7:
        case 8:
        case 9: {
            const int first =
                str->style == 6 || str->style == 8 ? 320 : 516;
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                sprite.setTile(*p + first - 32);
                w += sprite.getTileData()->width / (3 - g_Main.scale);
                ++p;
            }
            offset.x = -w * str->scaleX;
            break;
        }
        case 12:
        case 13: {
            const int first = 712;
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p >= 32)
                {
                    sprite.setTile(*p - 32 + first);
                }
                else
                {
                    sprite.setTile(32 - *p + first + 97);
                }
                w += sprite.getTileData()->width / (3 - g_Main.scale);
                ++p;
            }
            offset.x = -w * str->scaleX;
            break;
        }
        case 2:
        case 3: {
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p == '.')
                {
                    w += -4 * str->scaleX * g_Main.scale;
                }
                else
                {
                    w += -width * g_Main.scale;
                }
                ++p;
            }
            offset.x = w;
            break;
        }
        case 4:
        case 5:
        case 10:
        case 11: {
            float w = 0;
            p = (BYTE *)str->text;
            while (*p)
            {
                if (*p == ',')
                {
                    w += -4 * str->scaleX * g_Main.scale;
                }
                else
                {
                    w += -width * g_Main.scale;
                }
                ++p;
            }
            offset.x = w;
            break;
        }
        default:
            offset.x = -float(length) * width * g_Main.scale;
            break;
        }
        break;
    }
    switch (str->state13c)
    {
    case 0:
        offset.y = -height / 2 * g_Main.scale;
        break;
    case 2:
        offset.y = -height * g_Main.scale;
        break;
    }

    FVector start, pos, delta;
    start = offset;
    p = (BYTE *)str->text;
    while (*p)
    {
        delta.x = 0;
        delta.y = 0;
        if (*p == '\n')
        {
            offset.x = start.x;
            offset.y += height * str->scaleY * g_Main.scale;
        }
        else if (*p == ' ')
        {
            if (str->style == 6 || str->style == 7 ||
                str->style == 8 || str->style == 9)
            {
                goto drawGlyph;
            }
            offset.x += width * g_Main.scale;
        }
        else
        {
        drawGlyph:
            switch (str->style)
            {
            case 0:
                sprite.setTile(*p - 32);
                break;
            case 1:
                sprite.setTile(*p - 32 + 98);
                break;
            case 6:
                sprite.setTile(*p - 32 + 320);
                break;
            case 7:
                sprite.setTile(*p - 32 + 516);
                break;
            case 8:
                sprite.setTile(*p - 32 + 418);
                break;
            case 9:
                sprite.setTile(*p - 32 + 614);
                break;
            case 12:
                if (*p >= 32)
                {
                    sprite.setTile(*p - 32 + 712);
                }
                else
                {
                    sprite.setTile(32 - *p + 809);
                }
                break;
            case 13:
                if (*p >= 32)
                {
                    sprite.setTile(*p - 32 + 812);
                }
                else
                {
                    sprite.setTile(32 - *p + 909);
                }
                break;
            case 2:
            case 3:
                width = 7 * str->scaleX;
                if (*p >= 'a' && *p <= 'z')
                {
                    sprite.setTile(*p - 'a' + 213);
                }
                else if (*p >= 'A' && *p <= 'Z')
                {
                    sprite.setTile(*p - 'A' + 213);
                }
                else if (*p == '/')
                {
                    sprite.setTile(206);
                }
                else if (*p == ':')
                {
                    sprite.setTile(207);
                }
                else if (*p == '-')
                {
                    sprite.setTile(208);
                }
                else if (*p == '*')
                {
                    sprite.setTile(209);
                }
                else if (*p == '%')
                {
                    sprite.setTile(210);
                }
                else if (*p == '$')
                {
                    sprite.setTile(287);
                }
                else if (*p == '.')
                {
                    sprite.setTile(211);
                    width = 4 * str->scaleX;
                }
                else if (*p == '+')
                {
                    sprite.setTile(212);
                }
                else
                {
                    sprite.setTile(*p - '0' + 196);
                }
                break;
            case 4:
            case 5:
            case 10:
            case 11: {
                int first = str->style == 10   ? 269
                            : str->style == 11 ? 254
                                               : 239;
                width = 12 * str->scaleX;
                if (*p == '/')
                {
                    sprite.setTile(first + 10);
                }
                else if (*p == '.')
                {
                    sprite.setTile(first + 11);
                }
                else if (*p == 's')
                {
                    sprite.setTile(first + 12);
                }
                else if (*p == '*')
                {
                    sprite.setTile(first + 13);
                }
                else if (*p == ',')
                {
                    sprite.setTile(first + 14);
                    width = 4 * str->scaleX;
                    delta.y = 3 * g_Main.scale;
                }
                else
                {
                    sprite.setTile(*p + first - '0');
                }
                break;
            }
            }

            if (str->style == 6 || str->style == 7 ||
                str->style == 8 || str->style == 9 ||
                str->style == 12 || str->style == 13)
            {
                width = sprite.getTileData()->width /
                        (3 - g_Main.scale) / g_Main.scale *
                        str->scaleX;
                sprite.setSize(
                    sprite.getTileData()->width / 2 * g_Main.scale,
                    sprite.getTileData()->height / 2 * g_Main.scale);
            }
            else
            {
                sprite.setSize(sprite.getTileData()->width,
                               sprite.getTileData()->height);
            }

            delta += offset;
            rotatePointXY(pos, delta, str->angle);
            pos += str->position;
            sprite.setRotateZ(str->angle);
            if (str->state12c)
            {
                sprite.setColor(str->color & 0xff000000);
                sprite.setRGBA_A(BYTE((str->color >> 24) >> 1));
                sprite.setPositionX(2 * g_Main.scale + pos.x);
                sprite.setPositionY(2 * g_Main.scale + pos.y);
                if (sprite.getSprtScaleW() == 1)
                {
                    sprite.flags.filter = 1;
                }
                else
                {
                    sprite.flags.filter = 0;
                }
                if (str->angle == 0)
                {
                    g_Sprt->draw2D(&sprite);
                }
                else
                {
                    g_Sprt->draw2DRotated(&sprite);
                }
            }
            sprite.setPositionX(pos.x);
            sprite.setPositionY(pos.y);
            sprite.setColor(str->color);
            if (str->angle == 0)
            {
                g_Sprt->draw2D(&sprite);
            }
            else
            {
                g_Sprt->draw2DRotated(&sprite);
            }
            offset.x += width * g_Main.scale;
        }
        ++p;
    }
}

void SprtInf::setRect(int left, int top, int width, int height)
{
    auto entry = getTileData();
    uv[0].x = uv[2].x = left / entry->textureWidth;
    uv[1].x = uv[3].x = (left + width) / entry->textureWidth;
    uv[0].y = uv[1].y = top / entry->textureHeight;
    uv[2].y = uv[3].y = (top + height) / entry->textureWidth;
    size.x = width / entry->textureWidth;
    size.y = height / entry->textureHeight;
    dimensions.x = float(width);
    dimensions.y = float(height);
    matrix = identityMatrix;
    matrix2 = identityMatrix;
    matrix.m[0][0] = dimensions.x / 256;
    matrix.m[1][1] = dimensions.y / 256;
    matrix2.m[0][0] =
        dimensions.x / entry->textureWidth * entry->scaleX;
    matrix2.m[1][1] =
        dimensions.y / entry->textureHeight * entry->scaleY;
    transform = matrix;
    sourceLeft = left;
    sourceTop = top;
    sourceRight = left + width;
    sourceBottom = top + height;
}

static bool intersects(int x, int y, int w, int h, int left, int top,
                       int width, int height)
{
    return x <= left + width && x + w >= left && y <= top + height &&
           y + h >= top;
}

AsciiSize AsciiInf::getTextureSpace(int width, int height)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));
    int x = 0;
    int y = 0;
retry:
    for (auto item : japanese)
    {
        if (intersects(x, y, width, height, (**item)->bounds.x,
                       (**item)->bounds.y, (**item)->bounds.width - 1,
                       (**item)->bounds.height - 1))
        {
            if ((**item)->bounds.x + (**item)->bounds.width + width <
                textureSize.width)
            {
                x = (**item)->bounds.x + (**item)->bounds.width;
            }
            else
            {
                x = 0;
                y = (**item)->bounds.y + (**item)->bounds.height + 1;
                if (y + height > textureSize.height)
                {
                    return AsciiSize(-1, -1);
                }
            }
            goto retry;
        }
    }
    return AsciiSize(x, y);
}

SprtGroupInf *AsciiInf::getScreenGroup()
{
    return g_Mother.screenGroup;
}

void AsciiInf::addTask(std::function<void()> task)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));
    pending.push_back(task);
}

void AsciiInf::PutJapanese(const FVector &pos, JapaneseStrInf *str)
{
    str->lifetime = lifetime == 0 ? 1 : lifetime;
    str->position.x = pos.x * g_Main.scale;
    str->position.y = pos.y * g_Main.scale;
    str->color = color;
    str->color2 = color2;
    str->shadowColor = shadowColor;
    str->layer = layer;
    str->scaleX = scaleX;
    str->scaleY = scaleY;
    str->anchorX = state1f4;
    str->anchorY = state1f8;
    str->angle = angle;
    str->shadow = shadow;
    str->duration = lifetime;
    str->spacing = spacing;
    sprite.flags.scaleMode = 6;
    str->link.InitData(str);
    japanese.Insert(&str->link);
}

void AsciiInf::JPrintf(const FVector &pos, std::string_view format,
                       ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_TEXT));

    char buffer[256];
    va_list args;
    va_start(args, format);
    vsprintf_s(buffer, format.data(), args);
    va_end(args);

    std::pmr::string text(buffer);
    JapaneseStrInf *found = nullptr;
    for (auto item : japanese)
    {
        // A matching string can reuse the glyphs already uploaded for this font.
        if ((**item)->text == text && (**item)->font == font)
        {
            found = **item;
            if (found->lifetime == 0)
            {
                found->position.x = pos.x * g_Main.scale;
                found->position.y = pos.y * g_Main.scale;
                found->color = color;
                found->shadowColor = shadowColor;
                found->color2 = color2;
                found->lifetime = 1;
            }
            else
            {
                auto str = NEW_OBJECT(JapaneseStrInf);
                str->font = font;
                str->size = found->size;
                str->bounds = found->bounds;

                getScreenGroup()->initSpriteData(&str->sprite, 52);
                str->sprite.setRect(str->bounds.x, str->bounds.y,
                                    str->bounds.width,
                                    str->bounds.height);

                str->text = text;
                str->complete = true;
                str->sharedReady = &found->complete;
                PutJapanese(pos, str);
            }
            break;
        }
    }

    if (!found)
    {
        auto str = NEW_OBJECT(JapaneseStrInf);
        PutJapanese(pos, str);
        getScreenGroup()->initSpriteData(&str->sprite, 27);
        str->font = font;
        if (!str->spacing)
        {
            str->size = getTextSize(text.c_str(), font);
            str->bounds.width = str->size.cx;
            str->bounds.height = str->size.cy;
        }
        else
        {
            str->size = getTextSize("仮", font);
            str->size.cx += int(text.size()) * str->spacing;
            str->bounds.width = str->size.cx;
            str->bounds.height = str->size.cy;
        }
        auto point =
            getTextureSpace(str->bounds.width, str->bounds.height);
        if (point.width < 0)
        {
            DELETE_OBJECT(str);
            return;
        }
        str->bounds.x = point.width;
        str->bounds.y = point.height;
        str->sprite.setRect(str->bounds.x, str->bounds.y,
                            str->bounds.width, str->bounds.height);
        str->complete = false;
        str->expired = false;
        str->text = text;
        addTask([str, text]() {
            std::lock_guard guard(g_Mutex.getMutex(LOCK_TEXT));
            if (str->expired)
            {
                g_Memory->debug_delete_object(str);
                return;
            }
            g_Sprt->Text(
                &str->sprite, str->color2, str->shadowColor,
                str->font, 0, str->spacing, &str->complete, []() {},
                text.c_str());
        });
    }
}
