#pragma once
#include "../core/main.h"
#include "../core/vector.h"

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
