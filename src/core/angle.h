#pragma once
#include "vector.h"
#include <cmath>

constexpr float PI = 3.14159265f;

inline float getPolarAngle(const Vector2 &v) { return atan2f(v.y,v.x); }

inline Radian &Radian::operator=(const Vector2 &v)
{
    value = getPolarAngle(v);
    return *this;
}

inline float getAbs(float x) { return x < 0 ? -x : x; }

void rotatePointXY(FVector &dst, const FVector &src, float angle);
void rotatePointXY(Vector2 &dst, const Vector2 &src, float angle);

inline float getLengthSq(const FVector &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline float getLength(const FVector &v)
{
    return sqrtf(getLengthSq(v));
}

inline void GetNormal(Vector2 *dst, const Vector2 *src)
{
    float length = sqrtf(src->x * src->x + src->y * src->y);
    if (getAbs(length) < 0.01f)
        *dst = *src;
    else {
        dst->x = src->x / length;
        dst->y = src->y / length;
    }
}

inline void Cross(FVector *dst, const FVector *a, const FVector *b)
{
    dst->x = a->y*b->z - a->z*b->y;
    dst->y = a->z*b->x - a->x*b->z;
    dst->z = a->x*b->y - a->y*b->x;
}

inline void GetNormal(FVector *dst, const FVector *src)
{
    float length = sqrtf(src->x * src->x + src->y * src->y + src->z * src->z);
    if (getAbs(length) < 0.01f)
        *dst = *src;
    else {
        dst->x = src->x / length;
        dst->y = src->y / length;
        dst->z = src->z / length;
    }
}

inline void GetNormalScale(Vector2 *dst, const Vector2 *src, float size)
{
    float length = sqrtf(src->x * src->x + src->y * src->y);
    if (getAbs(length) < 0.01f)
        *dst = *src * size;
    else
        *dst = *src / length * size;
}

inline void GetNormalScale(FVector *dst, const FVector *src, float size)
{
    float length = sqrtf(src->x * src->x + src->y * src->y + src->z * src->z);
    if (getAbs(length) < 0.01f)
        *dst = *src * size;
    else
        *dst = *src / length * size;
}

inline float normalizeAngle(float angle)
{
    if (angle > PI) {
        int count = 0;
        do {
            angle -= PI * 2;
            if (count++ > 32)
                break;
        } while (angle > PI);
    }
    else if (angle < -PI) {
        int count = 0;
        do {
            angle += PI * 2;
            if (count++ > 32)
                break;
        } while (angle < -PI);
    }
    return angle;
}

inline float normalizeAngleAdd(float angle, float delta)
{
    return normalizeAngle(angle + delta);
}

inline float subAngle(float a, float b)
{
    if (a - b > PI)
        return a - (PI * 2 + b);
    if (b - a > PI)
        return a - (b - PI * 2);
    return a - b;
}

inline Radian Radian::operator-(const Radian &a) const
{
    return Radian(subAngle(value, a.value));
}

void rotatePoints(FVector *dst, const FVector *src, float angle, int count);
void rotatePoints(Vector2 *dst, const Vector2 *src, float angle, int count);

inline Radian &Radian::operator=(float angle)
{
    value = normalizeAngle(angle);
    return *this;
}

inline Radian &Radian::operator+=(const Radian &angle)
{
    value = normalizeAngle(value + angle.value);
    return *this;
}

inline Radian &Radian::operator+=(float angle)
{
    value = normalizeAngle(value + angle);
    return *this;
}

inline Radian &Radian::operator-=(float angle)
{
    value = normalizeAngle(value - angle);
    return *this;
}

inline Radian &Radian::operator*=(float scale)
{
    value = normalizeAngle(value * scale);
    return *this;
}

inline Radian::Radian(float angle)
{
    value = normalizeAngle(angle);
}

inline void setSpeedXY(FVector &out, float angle, float radius)
{
    out.x = std::cos(angle) * radius;
    out.y = std::sin(angle) * radius;
}

inline void setSpeedXY(Vector2 &out, float angle, float radius)
{
    out.x = std::cos(angle) * radius;
    out.y = std::sin(angle) * radius;
}

inline void setSpeedXY(float &x, float &y, float angle, float radius)
{
    x = std::cos(angle) * radius;
    y = std::sin(angle) * radius;
}

inline void Radian::getVector(FVector &out, const FVector *base, float radius)
{
    setSpeedXY(out,value,radius);
    if (base)
        out += *base;
}
