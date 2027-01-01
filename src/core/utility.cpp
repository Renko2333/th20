#include "core/stdafx.h"
#include "angle.h"
#include "geometry.h"
#include "interpolate.h"
#include "log.h"
#include "move.h"
#include "number.h"
#include "thread.h"
#include "timer.h"
#include <charconv>
#include <windows.h>
#include <cstdio>
#include <cstdarg>

DISPLAY_DEVICEA g_DisplayDevice;
MutexCtrlInf g_Mutex;
LogInf g_Log;

const char *LogInf::addLog(const char *format, ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_LOG));
    char line[1024] = {};
    va_list args;
    va_start(args, format);
    vsprintf_s(line, format, args);
    va_end(args);
    text += line;
    return format;
}

const char *LogInf::addLogError(const char *format, ...)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_LOG));
    char line[1024] = {};
    va_list args;
    va_start(args, format);
    vsprintf_s(line, format, args);
    va_end(args);
    text += line;
    error = true;
    return format;
}

void LogInf::Finish()
{
    if (!text.empty()) {
        addLog("---------------------------------------------------------- \r\n");
        if (error) {
            wchar_t message[8000];
            MultiByteToWideChar(932, 0, text.c_str(), -1, message, 8000);
            MessageBox(nullptr, message, L"log", MB_ICONERROR);
        }
    }
}

const char *getDisplayAdapterName(int index)
{
    g_DisplayDevice.cb = sizeof(g_DisplayDevice);
    if (!EnumDisplayDevicesA(nullptr, index, &g_DisplayDevice, 0))
        return nullptr;
    return g_DisplayDevice.DeviceString;
}

GameSpeedInf g_GameSpeed;
GameSpeedInf *CTimer::speeds[] = {&g_GameSpeed};

void CTimer::Add(float amount)
{
    if (!flag.initialized) {
        Reset();
        SetMode(0);
        flag.initialized = 1;
    }
    if (flag.mode >= _countof(speeds))
        flag.mode = 0;
    auto speed = speeds[flag.mode];
    previous = current;
    if (speed) {
        if (speed->Get() > 0.99f && speed->Get() < 1.01f)
            value += amount;
        else
            value += *speed * amount;
    }
    else
        value += amount;
    current = int(value);
}

int CTimer::Tick()
{
    if (!flag.initialized) {
        Reset();
        SetMode(0);
        flag.initialized = 1;
    }
    if (flag.mode >= _countof(speeds))
        flag.mode = 0;
    auto speed = speeds[flag.mode];
    previous = current;
    if (speed) {
        if (speed->Get() > 0.99f && speed->Get() < 1.01f) {
            current++;
            value += 1.0f;
        } else {
            value += speed->Get();
            current = int(value);
        }
    } else {
        current++;
        value += 1.0f;
    }
    return current;
}

void CTimer::addDirect(float amount)
{
    previous = current;
    value += amount;
    current = int(value);
}

float CTimer::getSpeed()
{
    return speeds[flag.mode]->Get();
}

Radian Radian::operator-(float angle) const
{
    return Radian(subAngle(value, angle));
}

FVector &FVector::operator*=(Radian angle)
{
    FVector result;
    rotatePointXY(result, *this, angle);
    *this = result;
    return *this;
}

void ToCommaString(char *str, int size, long long value)
{
    if (value < 0) {
        value *= -1;
        str[0] = '-';
        ++str;
        --size;
    }
    if (value < 1000) {
        auto result = std::to_chars(&str[0], &str[size], value);
        result.ptr[0] = 0;
    } else if (value < 1000000) {
        value = value / 1000 * 10 * 1000 + value % 1000;
        auto result = std::to_chars(&str[0], &str[size], static_cast<int>(value));
        result.ptr[0] = 0;
        str[result.ptr - &str[0] - 4] = ',';
    } else if (value < 1000000000) {
        value = value / 1000000 * 100 * 1000 * 1000
              + value / 1000 % 1000 * 10 * 1000 + value % 1000;
        auto result = std::to_chars(&str[0], &str[size], value);
        result.ptr[0] = 0;
        str[result.ptr - &str[0] - 4] = ',';
        str[result.ptr - &str[0] - 8] = ',';
    } else if (value < 1000000000000LL) {
        value = value / 1000000000 * 1000 * 1000000000
              + value / 1000000 % 1000 * 100 * 1000000
              + value / 1000 % 1000 * 10 * 1000 + value % 1000;
        auto result = std::to_chars(&str[0], &str[size], value);
        result.ptr[0] = 0;
        str[result.ptr - &str[0] - 4] = ',';
        str[result.ptr - &str[0] - 8] = ',';
        str[result.ptr - &str[0] - 12] = ',';
    } else {
        value = value / 1000000000000LL % 1000 * 10000 * 1000000000000LL
              + value / 1000000000 % 1000 * 1000 * 1000000000
              + value / 1000000 % 1000 * 100 * 1000000
              + value / 1000 % 1000 * 10 * 1000 + value % 1000;
        auto result = std::to_chars(&str[0], &str[size], value);
        result.ptr[0] = 0;
        str[result.ptr - &str[0] - 4] = ',';
        str[result.ptr - &str[0] - 8] = ',';
        str[result.ptr - &str[0] - 12] = ',';
        str[result.ptr - &str[0] - 16] = ',';
    }
}

unsigned getSum(const void *buffer, unsigned length)
{
    const unsigned char *p = static_cast<const unsigned char *>(buffer);
    unsigned char sum = 0;
    while (length--) {
        sum = sum + *p;
        ++p;
    }
    return sum;
}

#define SQUARE(t) ((t) * (t))
#define CUBE(t) ((t) * (t) * (t))
#define FOURTH(t) ((t) * (t) * (t) * (t))
#define BACK(t, k) ((SQUARE((t) - (k)) / SQUARE(1 - (k)) - SQUARE(k) / SQUARE(1 - (k))) / \
                    (1 - SQUARE(k) / SQUARE(1 - (k))))

float getCurveValue(InterpolationMode mode, float time, float duration)
{
    if (duration == 0)
        return 1;
    float t = time / duration;
    switch (mode) {
    case INTERP_IN_QUAD: return SQUARE(t);
    case INTERP_OUT_QUAD: return 1 - SQUARE(1 - t);
    case INTERP_IN_CUBIC: return CUBE(t);
    case INTERP_OUT_CUBIC: return 1 - CUBE(1 - t);
    case INTERP_IN_QUART: return FOURTH(t);
    case INTERP_OUT_QUART: return 1 - FOURTH(1 - t);
    case INTERP_IN_OUT_QUAD:
        t *= 2;
        return t < 1 ? SQUARE(t) / 2 : (2 - SQUARE(2 - t)) / 2;
    case INTERP_OUT_IN_QUAD:
        t *= 2;
        return t < 1 ? 0.5f - SQUARE(1 - t) / 2 : SQUARE(t - 1) / 2 + 0.5f;
    case INTERP_IN_OUT_CUBIC:
        t *= 2;
        return t < 1 ? CUBE(t) / 2 : (2 - CUBE(2 - t)) / 2;
    case INTERP_OUT_IN_CUBIC:
        t *= 2;
        return t < 1 ? 0.5f - CUBE(1 - t) / 2 : CUBE(t - 1) / 2 + 0.5f;
    case INTERP_IN_OUT_QUART:
        t *= 2;
        return t < 1 ? FOURTH(t) / 2 : (2 - FOURTH(2 - t)) / 2;
    case INTERP_OUT_IN_QUART:
        t *= 2;
        return t < 1 ? 0.5f - FOURTH(1 - t) / 2 : FOURTH(t - 1) / 2 + 0.5f;
    case INTERP_HOLD: return 0;
    case INTERP_IMMEDIATE: return 1;
    case INTERP_OUT_SINE: return sinf(t * PI / 2);
    case INTERP_IN_SINE: return 1 - sinf(t * PI / 2 + PI / 2);
    case INTERP_OUT_IN_SINE:
        t *= 2;
        return t < 1 ? sinf(t * PI / 2) / 2 : (1 - sinf(t * PI / 2)) / 2 + 0.5f;
    case INTERP_IN_OUT_SINE:
        t *= 2;
        return t < 1 ? (1 - sinf(t * PI / 2 + PI / 2)) / 2 : sinf((t - 1) * PI / 2) / 2 + 0.5f;
    case INTERP_IN_BACK_25: t = BACK(t, .25f); return t;
    case INTERP_IN_BACK_30: t = BACK(t, .30f); return t;
    case INTERP_IN_BACK_35: t = BACK(t, .35f); return t;
    case INTERP_IN_BACK_38: t = BACK(t, .38f); return t;
    case INTERP_IN_BACK_40: t = BACK(t, .40f); return t;
    case INTERP_OUT_BACK_25: t = 1 - t; t = 1 - BACK(t, .25f); return t;
    case INTERP_OUT_BACK_30: t = 1 - t; t = 1 - BACK(t, .30f); return t;
    case INTERP_OUT_BACK_35: t = 1 - t; t = 1 - BACK(t, .35f); return t;
    case INTERP_OUT_BACK_38: t = 1 - t; t = 1 - BACK(t, .38f); return t;
    case INTERP_OUT_BACK_40: t = 1 - t; t = 1 - BACK(t, .40f); return t;
    case INTERP_LINEAR:
    default:
        return t;
    }
}

#undef BACK
#undef FOURTH
#undef CUBE
#undef SQUARE

void FVector::clipXY()
{
    x = floorf(x * 100) / 100;
    y = floorf(y * 100) / 100;
}

void FVector::clipXY(int digits)
{
    float scale = 1;
    for (int i = 0; i < digits; ++i)
        scale *= 10;
    x = floorf(x * scale) / scale;
    y = floorf(y * scale) / scale;
}

float getDistanceSq(float x, float y)
{
    return x*x + y*y;
}

float getDistanceSq(float x1, float x2, float y1, float y2)
{
    return (x1-x2)*(x1-x2) + (y1-y2)*(y1-y2);
}

float getDistanceSqPos(const FVector &a, const FVector &b)
{
    return (a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y);
}

float getDistanceSqPos(const FVector &v)
{
    return v.x*v.x + v.y*v.y;
}

float getDistance(float x, float y)
{
    return sqrtf(getDistanceSq(x, y));
}

float getDistance(float x1, float x2, float y1, float y2)
{
    return sqrtf(getDistanceSq(x1, x2, y1, y2));
}

float getDistancePos(const FVector &a, const FVector &b)
{
    return sqrtf(getDistanceSqPos(a, b));
}

float getPolarAngle(const FVector &v)
{
    return atan2f(v.y, v.x);
}

void setPolar(FVector *v, float angle, float x, float y)
{
    v->x = std::cos(angle) * x;
    v->y = std::sin(angle) * y;
}

static int getLineEquation(float *slope, float *intercept, float x1, float y1, float x2, float y2)
{
    if (getAbs(x2-x1) < 0.01f) {
        *slope = 0;
        *intercept = x1;
        return 1;
    }
    *slope = (y2-y1)/(x2-x1);
    *intercept = y1 - (y2-y1)*x1/(x2-x1);
    return 0;
}

bool isHitLineLine(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
    float a = (x1-x2)*(y3-y1) + (y1-y2)*(x1-x3);
    float b = (x1-x2)*(y4-y1) + (y1-y2)*(x1-x4);
    if (a*b > 0)
        return false;
    if (a == 0 && b == 0) {
        if (x1 > x2) {
            a = x2;
            x2 = x1;
            x1 = a;
            a = y2;
            y2 = y1;
            y1 = a;
        }
        if (x3 > x4) {
            a = x4;
            x4 = x3;
            x3 = a;
            a = y4;
            y4 = y3;
            y3 = a;
        }
        if (x4 >= x1 && y4 >= y1 && x2 >= x3 && y2 >= y3)
            return true;
        return false;
    }
    a = (x3-x4)*(y1-y3) + (y3-y4)*(x3-x1);
    b = (x3-x4)*(y2-y3) + (y3-y4)*(x3-x2);
    if (a*b > 0)
        return false;
    return true;
}

int findLineCircle(float *nearHit, float *farHit, const FVector &origin, float angle,
              const FVector &center, float radius)
{
    FVector p = center;
    p -= origin;
    rotatePointXY(p, p, -angle);
    if (getAbs(p.y) > radius || p.x < -radius || (p.x < 0 && getDistanceSqPos(p) > radius*radius)) {
        *nearHit = 0;
        *farHit = 0;
        return 0;
    }
    float s = p.y / radius;
    float cosine = sqrtf(1 - s*s);
    float dx = radius * cosine;
    *nearHit = p.x - dx;
    *farHit = p.x + dx;
    return 1;
}

int findLineIntersection(float *x, float *y, float x1, float y1, float x2, float y2,
                        float x3, float y3, float x4, float y4)
{
    if (!isHitLineLine(x1,y1,x2,y2,x3,y3,x4,y4))
        return 0;
    float a,b,c,d;
    int vertical1 = getLineEquation(&a,&b,x1,y1,x2,y2);
    int vertical2 = getLineEquation(&c,&d,x3,y3,x4,y4);
    if (!vertical1 && !vertical2) {
        *x = (d-b) / (a-c);
        *y = (d-b)*a / (a-c) + b;
    } else if (vertical1 && vertical2) {
        if (getAbs(x1-x3) < .001f) {
            *x = x1;
            *y = y1;
            return 1;
        }
        return 0;
    } else if (vertical1) {
        *x = x1;
        *y = c*x1 + d;
    } else {
        *x = x3;
        *y = a*x3 + b;
    }
    return 1;
}

bool isHitPointCircle(float x, float y, float cx, float cy, float radius)
{
    return (cx-x)*(cx-x) + (cy-y)*(cy-y) <= radius*radius;
}

bool isHitPointEllipse(float x, float y, float cx, float cy, float rx, float ry, float angle)
{
    FVector v;
    v.x = x - cx;
    v.y = y - cy;
    rotatePointXY(v, v, -angle);
    if (v.x*v.x / (rx*rx) + v.y*v.y / (ry*ry) <= 1)
        return true;
    return false;
}

bool isHitPointRect(float x, float y, float cx, float cy, float width, float height)
{
    return getAbs(x-cx) < width/2 && getAbs(y-cy) < height/2;
}

bool isInRotatedRect(float cx, float cy, float width, float height, float angle, float x, float y)
{
    FVector p;
    p.x = x - cx;
    p.y = y - cy;
    if (angle != 0)
        rotatePointXY(p, p, -angle);
    return getAbs(p.x) <= width/2 && getAbs(p.y) <= height/2;
}

bool isHitLinePolygon(float x, float y, float x2, float y2, float cx, float cy, float radius,
                  float angle, int count)
{
    FVector edge[2];
    FVector v(radius, 0, 0);
    for (int i = 0; i < count; ++i) {
        rotatePointXY(edge[0], v, angle);
        angle += PI * 2 / count;
        angle = normalizeAngle(angle);
        rotatePointXY(edge[1], v, angle);
        edge[0] += {cx,cy,0};
        edge[1] += {cx,cy,0};
        if (isHitLineLine(edge[0].x,edge[0].y,edge[1].x,edge[1].y,x,y,x2,y2))
            return true;
    }
    return false;
}

bool isHitLineStar(float x, float y, float x2, float y2, float cx, float cy, float radius,
                  float inner, float angle, int count)
{
    FVector edge[2];
    FVector v(radius, 0, 0);
    FVector w(inner, 0, 0);
    for (int i = 0; i < count*2; ++i) {
        rotatePointXY(edge[0], *(i%2 == 0 ? &v : &w), angle);
        angle += PI * 2 / count / 2;
        angle = normalizeAngle(angle);
        rotatePointXY(edge[1], *(i%2 != 0 ? &v : &w), angle);
        edge[0] += {cx,cy,0};
        edge[1] += {cx,cy,0};
        if (isHitLineLine(edge[0].x,edge[0].y,edge[1].x,edge[1].y,x,y,x2,y2))
            return true;
    }
    return false;
}

bool isHitPointPolygon(float x, float y, float cx, float cy, float radius,
                  float angle, int count)
{
    FVector edge[2];
    FVector v(radius, 0, 0);
    for (int i = 0; i < count; ++i) {
        rotatePointXY(edge[0], v, angle);
        angle += PI * 2 / count;
        angle = normalizeAngle(angle);
        rotatePointXY(edge[1], v, angle);
        edge[0] += {cx,cy,0};
        edge[1] += {cx,cy,0};
        if (isHitLineLine(edge[0].x,edge[0].y,edge[1].x,edge[1].y,x,y,cx,cy))
            return false;
    }
    return true;
}

bool isHitPointStar(float x, float y, float cx, float cy, float radius,
                  float inner, float angle, int count)
{
    FVector edge[2];
    FVector v(radius, 0, 0);
    FVector w(inner, 0, 0);
    for (int i = 0; i < count*2; ++i) {
        rotatePointXY(edge[0], *(i%2 == 0 ? &v : &w), angle);
        angle += PI * 2 / count / 2;
        angle = normalizeAngle(angle);
        rotatePointXY(edge[1], *(i%2 != 0 ? &v : &w), angle);
        edge[0] += {cx,cy,0};
        edge[1] += {cx,cy,0};
        if (isHitLineLine(edge[0].x,edge[0].y,edge[1].x,edge[1].y,x,y,cx,cy))
            return false;
    }
    return true;
}

bool isHitCirclePolygon(float x, float y, float radius, float cx, float cy, float r,
                   float angle, int count)
{
    if (isHitPointCircle(cx,cy,x,y,radius))
        return true;
    FVector v{cx-x,cy-y,0};
    GetNormalScale(&v, &v, radius);
    v += {x,y,0};
    return isHitPointPolygon(v.x,v.y,cx,cy,r,angle,count);
}

bool isHitCircleStar(float x, float y, float radius, float cx, float cy, float r,
                   float inner, float angle, int count)
{
    if (isHitPointCircle(cx,cy,x,y,radius))
        return true;
    FVector v{cx-x,cy-y,0};
    GetNormalScale(&v, &v, radius);
    v += {x,y,0};
    return isHitPointStar(v.x,v.y,cx,cy,r,inner,angle,count);
}

float findNearestPoint(const FVector &center, float length, float angle, const FVector &point, FVector *nearest)
{
    FVector p, q;
    p = point - center;
    rotatePointXY(p, p, -angle);
    if (p.x > -length / 2 && p.x < length / 2)
        q.x = p.x;
    else if (p.x > 0)
        q.x = length / 2;
    else if (p.x < 0)
        q.x = -length / 2;
    q.y = 0;
    q.z = 0;
    float distance = getDistancePos(q,p);
    rotatePointXY(q, q, angle);
    *nearest = center + q;
    return distance;
}

bool isHitRectCircle(float x, float y, float width, float height, float angle,
                float cx, float cy, float radius)
{
    FVector p;
    p.x = cx - x;
    p.y = cy - y;
    rotatePointXY(p, p, -angle);
    if (getAbs(p.x) <= width/2 + radius && getAbs(p.y) <= height/2)
        return true;
    if (getAbs(p.x) <= width/2 && getAbs(p.y) <= height/2 + radius)
        return true;
    x = p.x - width/2;
    y = p.y - height/2;
    if (x*x + y*y < radius*radius)
        return true;
    x = p.x + width/2;
    y = p.y - height/2;
    if (x*x + y*y < radius*radius)
        return true;
    x = p.x - width/2;
    y = p.y + height/2;
    if (x*x + y*y < radius*radius)
        return true;
    x = p.x + width/2;
    y = p.y + height/2;
    if (x*x + y*y < radius*radius)
        return true;
    return false;
}

bool isHitRectEllipse(float x, float y, float width, float height, float angle,
                 float cx, float cy, float rx, float ry, float rotation)
{
    float ellipseSize = (rx > ry ? rx : ry);
    float rectSize = (width > height ? width : height);
    FVector center, p;
    center.x = x - cx;
    center.y = y - cy;
    rotatePointXY(center, center, -rotation);
    FVector extent(width,height,0);
    rotatePointXY(extent, extent, normalizeAngle(angle - rotation));
    if (rectSize > ellipseSize) {
        int count = int(rx + ry) / 4;
        if (count < 8)
            count = 8;
        for (int i = 0; i < count; ++i) {
            setPolar(&p, angle, rx, ry);
            angle += PI * 2 / count;
            if (isHitPointRect(p.x, p.y, center.x, center.y, extent.x, extent.y))
                return true;
        }
    } else {
        int count = int(rectSize / 8);
        if (count < 3)
            count = 3;
        p.y = -extent.y / 2;
        for (int i = 0; i < count; ++i) {
            p.x = -extent.x / 2;
            for (int j = 0; j < count; ++j) {
                if (isHitPointEllipse(p.x + center.x, p.y + center.y, 0,0,rx,ry,0))
                    return true;
                p.x += extent.x / (count-1);
            }
            p.y += extent.y / (count-1);
        }
    }
    return false;
}

bool isHitRectPolygon(float x, float y, float width, float height, float angle,
                 float cx, float cy, float radius, float rotation, int count)
{
    if (isHitPointRect(cx,cy,x,y,width,height))
        return true;
    if (isHitPointPolygon(x,y,cx,cy,radius,rotation,count))
        return true;
    FVector p[4];
    p[0].x = -width/2;
    p[0].y = -height/2;
    p[1].x = -width/2;
    p[1].y = height/2;
    p[2].x = width/2;
    p[2].y = height/2;
    p[3].x = width/2;
    p[3].y = -height/2;
    if (angle != 0)
        rotatePoints(p, p, angle, 4);
    for (int i = 0; i < 4; ++i)
        p[i] += {x,y,0};
    if (isHitLinePolygon(p[0].x,p[0].y,p[1].x,p[1].y,cx,cy,radius,rotation,count))
        return true;
    if (isHitLinePolygon(p[1].x,p[1].y,p[2].x,p[2].y,cx,cy,radius,rotation,count))
        return true;
    if (isHitLinePolygon(p[2].x,p[2].y,p[3].x,p[3].y,cx,cy,radius,rotation,count))
        return true;
    if (isHitLinePolygon(p[3].x,p[3].y,p[0].x,p[0].y,cx,cy,radius,rotation,count))
        return true;
    return false;
}

bool isHitRectStar(float x, float y, float width, float height, float angle,
                 float cx, float cy, float radius, float inner, float rotation, int count)
{
    if (isHitPointRect(cx,cy,x,y,width,height))
        return true;
    if (isHitPointStar(x,y,cx,cy,radius,inner,rotation,count))
        return true;
    FVector p[4];
    p[0].x = -width/2;
    p[0].y = -height/2;
    p[1].x = -width/2;
    p[1].y = height/2;
    p[2].x = width/2;
    p[2].y = height/2;
    p[3].x = width/2;
    p[3].y = -height/2;
    if (angle != 0)
        rotatePoints(p, p, angle, 4);
    for (int i = 0; i < 4; ++i)
        p[i] += {x,y,0};
    if (isHitLineStar(p[0].x,p[0].y,p[1].x,p[1].y,cx,cy,radius,inner,rotation,count))
        return true;
    if (isHitLineStar(p[1].x,p[1].y,p[2].x,p[2].y,cx,cy,radius,inner,rotation,count))
        return true;
    if (isHitLineStar(p[2].x,p[2].y,p[3].x,p[3].y,cx,cy,radius,inner,rotation,count))
        return true;
    if (isHitLineStar(p[3].x,p[3].y,p[0].x,p[0].y,cx,cy,radius,inner,rotation,count))
        return true;
    return false;
}

using RectPoints = Vector2[4];

static bool isHitRectVertices(float x, float y, float width, float height, float angle, const RectPoints &points)
{
    RectPoints p;
    p[0].x = points[0].x - x;
    p[0].y = points[0].y - y;
    p[1].x = points[1].x - x;
    p[1].y = points[1].y - y;
    p[2].x = points[2].x - x;
    p[2].y = points[2].y - y;
    p[3].x = points[3].x - x;
    p[3].y = points[3].y - y;
    if (angle != 0)
        rotatePoints(p, p, -angle, 4);
    if (getAbs(p[0].x) <= width/2 && getAbs(p[0].y) <= height/2)
        return true;
    if (getAbs(p[1].x) <= width/2 && getAbs(p[1].y) <= height/2)
        return true;
    if (getAbs(p[2].x) <= width/2 && getAbs(p[2].y) <= height/2)
        return true;
    if (getAbs(p[3].x) <= width/2 && getAbs(p[3].y) <= height/2)
        return true;
    return false;
}

static constexpr int rectEdges[][2] = {{0,1}, {1,2}, {2,3}, {3,0}};

bool isHitRectRect(float x, float y, float width, float height, float angle,
              float x2, float y2, float w2, float h2, float angle2)
{
    RectPoints a, b;
    if (getDistance(x,x2,y,y2) >= getDistance(width/2,height/2) + getDistance(w2/2,h2/2))
        return false;
    a[0].x = -width/2;
    a[0].y = -height/2;
    a[1].x = -width/2;
    a[1].y = height/2;
    a[2].x = width/2;
    a[2].y = height/2;
    a[3].x = width/2;
    a[3].y = -height/2;
    if (angle != 0)
        rotatePoints(a, a, angle, 4);
    b[0].x = -w2/2;
    b[0].y = -h2/2;
    b[1].x = -w2/2;
    b[1].y = h2/2;
    b[2].x = w2/2;
    b[2].y = h2/2;
    b[3].x = w2/2;
    b[3].y = -h2/2;
    if (angle2 != 0)
        rotatePoints(b, b, angle2, 4);
    for (int i = 0; i < 4; ++i) {
        a[i].x += x;
        a[i].y += y;
        b[i].x += x2;
        b[i].y += y2;
    }
    if (isHitRectVertices(x,y,width,height,angle,b))
        return true;
    if (isHitRectVertices(x2,y2,w2,h2,angle2,a))
        return true;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (isHitLineLine(a[rectEdges[i][0]].x, a[rectEdges[i][0]].y,
                              a[rectEdges[i][1]].x, a[rectEdges[i][1]].y,
                              b[rectEdges[j][0]].x, b[rectEdges[j][0]].y,
                              b[rectEdges[j][1]].x, b[rectEdges[j][1]].y))
                return true;
        }
    }
    return false;
}

int findLineRect(FVector *first, FVector *last, const FVector &origin, float angle,
             float x, float y, float width, float height, float rotation)
{
    RectPoints p;
    Vector2 line[3];
    p[0].x = -width/2;
    p[0].y = -height/2;
    p[1].x = -width/2;
    p[1].y = height/2;
    p[2].x = width/2;
    p[2].y = height/2;
    p[3].x = width/2;
    p[3].y = -height/2;
    if (angle != 0)
        rotatePoints(p, p, rotation, 4);
    for (int i = 0; i < 4; ++i) {
        p[i].x += x;
        p[i].y += y;
    }
    line[0].x = origin.x;
    line[0].y = origin.y;
    line[1].x = 1000;
    line[1].y = 0;
    rotatePointXY(line[2], line[1], angle);
    line[1].x = line[0].x + line[2].x;
    line[1].y = line[0].y + line[2].y;
    line[0].x = line[0].x - line[2].x;
    line[0].y = line[0].y - line[2].y;
    FVector hit[2];
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        if (findLineIntersection(&hit[count].x,&hit[count].y, line[0].x,line[0].y,line[1].x,line[1].y,
                                p[rectEdges[i][0]].x,p[rectEdges[i][0]].y,
                                p[rectEdges[i][1]].x,p[rectEdges[i][1]].y)) {
            count++;
            if (count >= 2)
                break;
        }
    }
    if (count == 0)
        return 0;
    if (count == 2) {
        if (getDistanceSq(line[0].x-hit[0].x,line[0].y-hit[0].y)
          < getDistanceSq(line[0].x-hit[1].x,line[0].y-hit[1].y)) {
            first->x = hit[0].x;
            first->y = hit[0].y;
            last->x = hit[1].x;
            last->y = hit[1].y;
        } else {
            first->x = hit[1].x;
            first->y = hit[1].y;
            last->x = hit[0].x;
            last->y = hit[0].y;
        }
    } else {
        first->x = hit[0].x;
        first->y = hit[0].y;
        last->x = hit[0].x;
        last->y = hit[0].y;
    }
    return 1;
}

bool isHitCircleEllipse(float x, float y, float radius, float cx, float cy, float rx, float ry, float rotation)
{
    float major = rx > ry ? rx : ry;
    float minor = rx < ry ? rx : ry;
    if (minor > radius && isHitPointEllipse(x,y,cx,cy,rx-radius,ry-radius,rotation))
        return true;
    FVector center;
    center.x = x - cx;
    center.y = y - cy;
    rotatePointXY(center, center, -rotation);
    if (radius > major && center.x*center.x + center.y*center.y <= (radius-major)*(radius-major))
        return true;
    if (radius < 1)
        return false;
    if (major < 1)
        return false;
    FVector p;
    float angle = -PI;
    if (radius > major) {
        int count = int(rx+ry) / 4;
        if (count < 8)
            count = 8;
        for (int i = 0; i < count; ++i) {
            setPolar(&p, angle, rx, ry);
            angle += PI*2/count;
            if (isHitPointCircle(p.x,p.y,center.x,center.y,radius))
                return true;
        }
    } else {
        int count = int(radius/4);
        if (count < 8)
            count = 8;
        for (int i = 0; i < count; ++i) {
            setSpeedXY(p,angle,radius);
            angle += PI*2/count;
            if (isHitPointEllipse(p.x+center.x,p.y+center.y,0,0,rx,ry,0))
                return true;
        }
    }
    return false;
}

void MoveInf::UpdatePosition()
{
    if (flags.fixed)
        return;
    FVector delta;
    switch (flags.mode) {
    case Linear:
        delta = getVelocity();
        position += delta;
        break;
    case Circle:
        setSpeedXY(delta,angle,radius);
        delta.z = 0;
        position = getVelocity() + delta;
        break;
    case Ellipse:
        setSpeedXY(delta,normalizeAngle(angle - axis),radius);
        delta.x *= aspect;
        rotatePointXY(delta,delta,axis);
        delta.z = 0;
        position = getVelocity() + delta;
        break;
    case Wave: {
        FVector offset, previous;
        previous = position;
        waveCenter += getVelocity();
        float direction = normalizeAngle(axis + PI/2);
        setSpeedXY(offset, direction, sinf(phase) * radius * g_GameSpeed.Get());
        offset.z = 0;
        position = offset + waveCenter;
        offset = position - previous;
        angle = getPolarAngle(offset);
        break;
    }
    }
    position.clipXY();
}

void MoveInf::UpdatePositionFromCenter()
{
    if (isWave())
        waveCenter = position;
    UpdatePosition();
}

void MoveInf::UpdateVelocity()
{
    if (flags.fixed)
        return;
    float step;
    switch (flags.mode) {
    case Linear:
        setSpeedXY(getVelocity(),angle,speed * g_GameSpeed.Get());
        if (drag > 0)
            velocity -= velocity * drag;
        if (flags.turning) {
            step = rate * g_GameSpeed.Get();
            angle = step - step*drag + float(angle);
        }
        break;
    case Mode1:
        break;
    case Circle:
    case Ellipse:
        step = rate * g_GameSpeed.Get();
        radius = step - step*drag + radius;
        step = speed * g_GameSpeed.Get();
        angle = step - step*drag + float(angle);
        break;
    case Wave:
        step = rate * g_GameSpeed.Get();
        phase += step - step*drag;
        setSpeedXY(getVelocity(),axis,speed * g_GameSpeed.Get());
        setVelocityZ(0);
        break;
    }
}

void rotatePointXY(FVector &dst, const FVector &src, float angle)
{
    float s = sinf(angle);
    float c = cosf(angle);
    float x = src.x * c - src.y * s;
    dst.y = src.y * c + src.x * s;
    dst.x = x;
}

void rotatePointXY(Vector2 &dst, const Vector2 &src, float angle)
{
    float s = sinf(angle);
    float c = cosf(angle);
    float x = src.x * c - src.y * s;
    dst.y = src.y * c + src.x * s;
    dst.x = x;
}

void rotatePoints(FVector *dst, const FVector *src, float angle, int count)
{
    float s = sinf(angle);
    float c = cosf(angle);
    while (count) {
        float x = src->x * c - src->y * s;
        dst->y = src->y * c + src->x * s;
        dst->x = x;
        ++dst;
        ++src;
        --count;
    }
}

void rotatePoints(Vector2 *dst, const Vector2 *src, float angle, int count)
{
    float s = sinf(angle);
    float c = cosf(angle);
    while (count) {
        float x = src->x * c - src->y * s;
        dst->y = src->y * c + src->x * s;
        dst->x = x;
        ++dst;
        ++src;
        --count;
    }
}
