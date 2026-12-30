#pragma once
#include "../core/vector.h"

#define SCREEN_WIDTH 640.0f
#define SCREEN_HEIGHT 480.0f
#define FIELD_WIDTH 384.0f
#define FIELD_HEIGHT 448.0f
#define FIELD_LEFT ((SCREEN_WIDTH - FIELD_WIDTH) / 2)
#define FIELD_TOP 16.0f
#define FIELD_MARGIN 32.0f

inline int frameOut(const FVector &pos, float w, float h)
{
    return pos.x+w <= -FIELD_WIDTH/2 || pos.x-w >= FIELD_WIDTH/2 ||
           pos.y+h <= 0.f || pos.y-h >= FIELD_HEIGHT;
}

inline int frameOut(const FVector &pos, float w, float h, float width, float height)
{
    return pos.x+w <= -width/2 || pos.x-w >= width/2 ||
           pos.y+h <= 224.f-height/2 || pos.y-h >= 224.f+height/2;
}

inline int frameOutSprite(const FVector &pos, float w, float h)
{
    return pos.x+w/2 <= -FIELD_WIDTH/2 || pos.x-w/2 >= FIELD_WIDTH/2 ||
           pos.y+h/2 <= 0.f || pos.y-h/2 >= FIELD_HEIGHT;
}

inline int frameOutTop(const FVector &pos, float w, float h)
{
    return pos.x+w/2 <= -FIELD_WIDTH/2 || pos.x-w/2 >= FIELD_WIDTH/2 ||
           pos.y+h/2 <= -64.f || pos.y-h/2 >= FIELD_HEIGHT;
}
