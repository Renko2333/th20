#pragma once
#include "vector.h"
#include <d3d9.h>

struct sprtVERTEX
{
    FVector position;
    float rhw = 0;
    float u = 0, v = 0;
};

struct sprtVERTEXC
{
    static constexpr DWORD FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    FVector position;
    float rhw = 0;
    union {
        DWORD color = 0xffffffff;
        ColorChannels rgba;
    };
    float u = 0, v = 0;
};

struct sprtVERTEX2
{
    static constexpr DWORD FVF = D3DFVF_XYZ | D3DFVF_TEX1;
    FVector position;
    float u = 0, v = 0;
};

struct sprtVERTEX3
{
    static constexpr DWORD FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
    FVector position;
    float rhw = 0;
    DWORD color = 0xffffffff;
};

struct sprtVERTEX2C
{
    static constexpr DWORD FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    FVector position;
    DWORD color = 0xffffffff;
    float u = 0, v = 0;
};

class SprtCtrlInf;
extern SprtCtrlInf *g_Sprt;
extern sprtVERTEX g_Quad[4];
extern sprtVERTEXC g_ColorQuad[4];
extern sprtVERTEX2C g_WorldQuad[4];
