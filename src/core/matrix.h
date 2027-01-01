#pragma once
#include <d3dx9.h>

class FMatrix : public D3DMATRIX {
public:
    using D3DMATRIX::operator=;

    FMatrix() : D3DMATRIX{.m = {}} {}
    operator D3DXMATRIX *() { return (D3DXMATRIX *)this; }
};

constexpr D3DMATRIX identityMatrix = {
    .m = {
        {1, 0, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1}
    }
};
