#pragma once
#include <d3dx9.h>
#include "vector.h"

struct FogInf {
    float start = 0;
    float end = 0;
    float color[4] = {};
    union { D3DCOLOR packed = 0; BYTE channels[4]; };

    FogInf() noexcept {}
    FogInf(float start, float end, float b, float g, float r, float a)
        : start(start), end(end), color{b,g,r,a} { Pack(); }
    void Pack() {
        channels[0] = BYTE(int(color[0]));
        channels[1] = BYTE(int(color[1]));
        channels[2] = BYTE(int(color[2]));
        channels[3] = BYTE(int(color[3]));
    }
    FogInf operator*(float scale) const {
        return FogInf(start*scale,end*scale,color[0]*scale,color[1]*scale,color[2]*scale,color[3]*scale);
    }
    FogInf operator+(const FogInf &other) const {
        return FogInf(start+other.start,end+other.end,color[0]+other.color[0],color[1]+other.color[1],
                      color[2]+other.color[2],color[3]+other.color[3]);
    }
    FogInf operator-(const FogInf &other) const {
        return FogInf(start-other.start,end-other.end,color[0]-other.color[0],color[1]-other.color[1],
                      color[2]-other.color[2],color[3]-other.color[3]);
    }
};

struct CameraInf {
    FVector eye;
    FVector direction;
    FVector up;
    FVector forward;
    FVector side;
    FVector eyeOffset;
    FVector directionOffset;
    float fov = 0;
    int width = 0;
    int height = 0;
    D3DXMATRIX view;
    D3DXMATRIX projection;
    D3DVIEWPORT9 viewport = {};
    int mode = 0;
    int offsetX = 0;
    int offsetY = 0;
    D3DVIEWPORT9 deviceViewport = {};
    Vector2 topLeft;
    Vector2 bottomRight;
    Vector2 shift[3];
    FVector eyeDelta;
    FogInf fog;
};
