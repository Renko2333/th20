#pragma once
#include "angle.h"

float getDistanceSq(float x, float y);
float getDistanceSq(float x1, float x2, float y1, float y2);
float getDistanceSqPos(const FVector &a, const FVector &b);
float getDistanceSqPos(const FVector &v);
float getDistance(float x, float y);
float getDistance(float x1, float x2, float y1, float y2);
float getDistancePos(const FVector &a, const FVector &b);
inline float getLengthXY(const FVector &v)
{
    return sqrtf(getDistanceSqPos(v));
}
inline float getRelativeAngle(const FVector &a, const FVector &b)
{
    return atan2f(b.y - a.y, b.x - a.x);
}
float getPolarAngle(const FVector &v);
void setPolar(FVector *v, float angle, float x, float y);
int getLineEquation(float *slope, float *intercept, float x1, float y1, float x2, float y2);
bool isHitLineLine(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
int findLineCircle(float *nearHit, float *farHit, const FVector &origin, float angle,
              const FVector &center, float radius);

int findLineIntersection(float *x, float *y, float x1, float y1, float x2, float y2,
                        float x3, float y3, float x4, float y4);
bool isHitPointCircle(float x, float y, float cx, float cy, float radius);
bool isHitPointEllipse(float x, float y, float cx, float cy, float rx, float ry, float angle);
bool isHitPointRect(float x, float y, float cx, float cy, float width, float height);
bool isInRotatedRect(float cx, float cy, float width, float height, float angle, float x, float y);
bool isHitLinePolygon(float x, float y, float x2, float y2, float cx, float cy, float radius,
                  float angle, int count);
bool isHitLineStar(float x, float y, float x2, float y2, float cx, float cy, float radius,
                  float inner, float angle, int count);
bool isHitPointPolygon(float x, float y, float cx, float cy, float radius,
                  float angle, int count);
bool isHitPointStar(float x, float y, float cx, float cy, float radius,
                  float inner, float angle, int count);
bool isHitCirclePolygon(float x, float y, float radius, float cx, float cy, float r,
                   float angle, int count);
bool isHitCircleStar(float x, float y, float radius, float cx, float cy, float r,
                   float inner, float angle, int count);

float findNearestPoint(const FVector &center, float length, float angle, const FVector &point, FVector *nearest);
bool isHitRectCircle(float x, float y, float width, float height, float angle,
                float cx, float cy, float radius);
bool isHitRectEllipse(float x, float y, float width, float height, float angle,
                 float cx, float cy, float rx, float ry, float rotation);

bool isHitRectPolygon(float x, float y, float width, float height, float angle,
                 float cx, float cy, float radius, float rotation, int count);
bool isHitRectStar(float x, float y, float width, float height, float angle,
                 float cx, float cy, float radius, float inner, float rotation, int count);
bool isHitRectVertices(float x, float y, float width, float height, float angle, const Vector2 *points);
bool isHitRectRect(float x, float y, float width, float height, float angle,
              float x2, float y2, float w2, float h2, float angle2);

int findLineRect(FVector *first, FVector *last, const FVector &origin, float angle,
             float x, float y, float width, float height, float rotation);
bool isHitCircleEllipse(float x, float y, float radius, float cx, float cy, float rx, float ry, float rotation);
