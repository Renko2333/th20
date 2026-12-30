#pragma once
#include <cstring>
#include <d3dx9.h>

class FMatrix {
public:
    float m[4][4];

    FMatrix() { std::memset(this, 0, sizeof(*this)); }
    operator D3DXMATRIX *() { return (D3DXMATRIX *)this; }
    constexpr FMatrix(float x, float y, float z, float w)
        : m{{x,0,0,0}, {0,y,0,0}, {0,0,z,0}, {0,0,0,w}} {}
};
constexpr FMatrix identityMatrix(1, 1, 1, 1);
