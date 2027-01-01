#include "core/stdafx.h"
#include "sprtlib.h"
#include "angle.h"
#include "color.h"
#include "main.h"
#include <cmath>
#include "../game/mother.h"
#include <d3dx9.h>

void SprtCtrlInf::initDraw()
{
    quadCount = 0;
    vertexStart = vertexEnd = vertex;
    state7c00e7c = 0;
    diffuseEnd = diffuseStart = diffuse;
}

void SprtCtrlInf::flush()
{
    if (quadCount) {
        g_Mother.GetDevice()->SetFVF(sprtVERTEXC::FVF);
        g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLELIST, quadCount * 2, vertexStart, sizeof(sprtVERTEXC));
        vertexStart = vertexEnd;
        quadCount = 0;
        drawCount++;
    }
}

void SprtCtrlInf::setBlendMode(SprtInf *sprt)
{
    if (cachedBlend != sprt->flags.blendMode) {
        flush();
        cachedBlend = sprt->flags.blendMode;
        g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
        g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
        g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);
        switch (cachedBlend) {
        default:
        case 0:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 1:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 2:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
            break;
        case 3:
            g_Mother.GetDevice()->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 4:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVDESTCOLOR);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCCOLOR);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 6:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVSRCCOLOR);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 5:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 7:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVDESTALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            break;
        case 8:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_MIN);
            break;
        case 9:
            g_Mother.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            g_Mother.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            g_Mother.GetDevice()->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_MAX);
            break;
        }
    }
    if (cachedFilter != sprt->flags.filter) {
        flush();
        cachedFilter = sprt->flags.filter;
        if (!cachedFilter) {
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        }
        else {
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        }
    }
    if (cachedU != sprt->flags.addressU) {
        flush();
        cachedU = sprt->flags.addressU;
        switch (cachedU) {
        case 0:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
            break;
        case 1:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
            break;
        case 2:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
            break;
        }
    }
    if (cachedV != sprt->flags.addressV) {
        flush();
        cachedV = sprt->flags.addressV;
        switch (cachedV) {
        case 0:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
            break;
        case 1:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
            break;
        case 2:
            g_Mother.GetDevice()->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
            break;
        }
    }
    ++blendCalls;
}

void SprtCtrlInf::setTextureMode(TextureStage mode)
{
    if (mode != textureMode) {
        flush();
        switch (mode) {
        default:
        case MODULATE_DIFFUSE:
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            break;
        case MODULATE_FACTOR:
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            break;
        case DIFFUSE_ONLY:
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            break;
        case DIFFUSE_ALPHA:
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
            g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            break;
        }
        textureMode = mode;
    }
}

void rotatePoint(FVector &pos, float x, float y, float s, float c, float dx, float dy)
{
    pos.x = x * c - y * s + dx;
    pos.y = x * s + y * c + dy;
}

int SprtCtrlInf::DrawBox(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax, int ay)
{
    if (&diffuseStart[4] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    flush();
    float s = sinf(angle);
    float c = cosf(angle);
    float px[4] = {};
    float py[4] = {};
    switch (ax) {
    case 1:
        px[0] = px[2] = 0;
        px[1] = px[3] = w;
        break;
    case 0:
        px[0] = px[2] = -w * 0.5f;
        px[1] = px[3] = w * 0.5f;
        break;
    case 2:
        px[0] = px[2] = -w;
        px[1] = px[3] = 0;
        break;
    }
    switch (ay) {
    case 1:
        py[0] = py[1] = 0;
        py[2] = py[3] = h;
        break;
    case 0:
        py[0] = py[1] = -h * 0.5f;
        py[2] = py[3] = h * 0.5f;
        break;
    case 2:
        py[0] = py[1] = -h;
        py[2] = py[3] = 0;
        break;
    }
    rotatePoint(v[0].position, px[0], py[0], s, c, x, y);
    rotatePoint(v[1].position, px[1], py[1], s, c, x, y);
    rotatePoint(v[2].position, px[2], py[2], s, c, x, y);
    rotatePoint(v[3].position, px[3], py[3], s, c, x, y);
    v[0].position.z = v[1].position.z = v[2].position.z = v[3].position.z = 0;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    v[1].position.x += offsetX;
    v[1].position.y += offsetY;
    v[2].position.x += offsetX;
    v[2].position.y += offsetY;
    v[3].position.x += offsetX;
    v[3].position.y += offsetY;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1;
    v[0].color = v[2].color = a;
    v[1].color = v[3].color = b;
    g_Mother.setZWriteOff();
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += 4;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawBoxBlur(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax, int ay)
{
    DWORD outsideA = (a & 0xffffff) | (((a >> 24) >> 1) << 24);
    DWORD outsideB = (b & 0xffffff) | (((b >> 24) >> 1) << 24);
    DrawBox(x, y, w + 1, h + 1, angle, outsideA, outsideB, ax, ay);
    DrawBox(x, y, w, h, angle, a, b, ax, ay);
    return 0;
}

int SprtCtrlInf::DrawBoxRound(float x, float y, float w, float h, float r, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = -PI;
    float step = PI * 2 / n;
    flush();
    v[0].position.x = x;
    v[0].position.y = y;
    v[0].position.z = 0;
    v[0].rhw = 1;
    v[0].color = a;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    ++v;
    w -= r * 2;
    h -= r * 2;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, r);
        v->position.z = 0;
        v->rhw = 1;
        if (i < n / 4 || i == n) {
            v->position.x -= w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 2 / 4) {
            v->position.x += w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 3 / 4) {
            v->position.x += w / 2;
            v->position.y += h / 2;
        }
        else if (i < n) {
            v->position.x -= w / 2;
            v->position.y += h / 2;
        }
        v->color = b;
        rotatePointXY(v->position, v->position, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawBoxRoundLine(float x, float y, float w, float h, float r, float angle, int n, DWORD a)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = -PI;
    float step = PI * 2 / n;
    flush();
    w -= r * 2;
    h -= r * 2;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, r);
        v->position.z = 0;
        v->rhw = 1;
        if (i < n / 4 || i == n) {
            v->position.x -= w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 2 / 4) {
            v->position.x += w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 3 / 4) {
            v->position.x += w / 2;
            v->position.y += h / 2;
        }
        else if (i < n) {
            v->position.x -= w / 2;
            v->position.y += h / 2;
        }
        v->color = a;
        rotatePointXY(v->position, v->position, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 1;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawBoxRoundRing(float x, float y, float w, float h, float r, float thick, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = -PI;
    float step = PI * 2 / n;
    flush();
    float half = thick / 2;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, r - half);
        v->position.z = 0;
        v->rhw = 1;
        if (i < n / 4 || i == n) {
            v->position.x -= w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 2 / 4) {
            v->position.x += w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 3 / 4) {
            v->position.x += w / 2;
            v->position.y += h / 2;
        }
        else if (i < n) {
            v->position.x -= w / 2;
            v->position.y += h / 2;
        }
        v->color = a;
        rotatePointXY(v->position, v->position, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        setSpeedXY(v->position, current, r + half);
        v->position.z = 0;
        v->rhw = 1;
        if (i < n / 4 || i == n) {
            v->position.x -= w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 2 / 4) {
            v->position.x += w / 2;
            v->position.y -= h / 2;
        }
        else if (i < n * 3 / 4) {
            v->position.x += w / 2;
            v->position.y += h / 2;
        }
        else if (i < n) {
            v->position.x -= w / 2;
            v->position.y += h / 2;
        }
        v->color = b;
        rotatePointXY(v->position, v->position, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, n * 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n * 2 + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawBoxWire(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax, int ay)
{
    if (&diffuseStart[5] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    flush();
    float s = sinf(angle);
    float c = cosf(angle);
    float px[4] = {};
    float py[4] = {};
    switch (ax) {
    case 1:
        px[0] = px[2] = 0;
        px[1] = px[3] = w;
        break;
    case 0:
        px[0] = px[2] = -w * 0.5f;
        px[1] = px[3] = w * 0.5f;
        break;
    case 2:
        px[0] = px[2] = -w;
        px[1] = px[3] = 0;
        break;
    }
    switch (ay) {
    case 1:
        py[0] = py[1] = 0;
        py[2] = py[3] = h;
        break;
    case 0:
        py[0] = py[1] = -h * 0.5f;
        py[2] = py[3] = h * 0.5f;
        break;
    case 2:
        py[0] = py[1] = -h;
        py[2] = py[3] = 0;
        break;
    }
    rotatePoint(v[0].position, px[0], py[0], s, c, x, y);
    rotatePoint(v[1].position, px[1], py[1], s, c, x, y);
    rotatePoint(v[3].position, px[2], py[2], s, c, x, y);
    rotatePoint(v[2].position, px[3], py[3], s, c, x, y);
    v[4].position = v[0].position;
    v[0].position.z = v[1].position.z = v[2].position.z = v[3].position.z = v[4].position.z = 0;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    v[1].position.x += offsetX;
    v[1].position.y += offsetY;
    v[2].position.x += offsetX;
    v[2].position.y += offsetY;
    v[3].position.x += offsetX;
    v[3].position.y += offsetY;
    v[4].position.x += offsetX;
    v[4].position.y += offsetY;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = v[4].rhw = 1;
    v[0].color = v[3].color = v[4].color = a;
    v[1].color = v[2].color = b;
    g_Mother.setZWriteOff();
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += 5;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawTriangle(float x, float y, float w, float h, float angle, DWORD a, DWORD b, int ax, int ay)
{
    if (&diffuseStart[3] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    flush();
    float s = sinf(angle);
    float c = cosf(angle);
    float px[3] = {};
    float py[3] = {};
    switch (ax) {
    case 1:
        px[0] = px[2] = 0;
        px[1] = w;
        break;
    case 0:
        px[0] = px[2] = -w / 3;
        px[1] = w * 2 / 3;
        break;
    case 2:
        px[0] = px[2] = -w;
        px[1] = 0;
        break;
    }
    switch (ay) {
    case 1:
        py[0] = 0;
        py[1] = h / 2;
        py[2] = h;
        break;
    case 0:
        py[0] = -h * 0.5f;
        py[1] = 0;
        py[2] = h * 0.5f;
        break;
    case 2:
        py[0] = -h;
        py[1] = -h / 2;
        py[2] = 0;
        break;
    }
    rotatePoint(v[0].position, px[0], py[0], s, c, x, y);
    rotatePoint(v[1].position, px[1], py[1], s, c, x, y);
    rotatePoint(v[2].position, px[2], py[2], s, c, x, y);
    v[0].position.z = v[1].position.z = v[2].position.z = 0;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    v[1].position.x += offsetX;
    v[1].position.y += offsetY;
    v[2].position.x += offsetX;
    v[2].position.y += offsetY;
    v[0].rhw = v[1].rhw = v[2].rhw = 1;
    v[0].color = v[2].color = a;
    v[1].color = b;
    g_Mother.setZWriteOff();
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += 3;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawLine(float x, float y, float w, float angle, DWORD a, DWORD b, int ax, int)
{
    if (&diffuseStart[2] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    flush();
    float s = sinf(angle);
    float c = cosf(angle);
    float px[2] = {};
    float py[2] = {};
    switch (ax) {
    case 1:
        px[0] = 0;
        px[1] = w;
        break;
    case 0:
        px[0] = -w * 0.5f;
        px[1] = w * 0.5f;
        break;
    case 2:
        px[0] = -w;
        px[1] = 0;
        break;
    }
    py[0] = py[1] = 0;
    rotatePoint(v[0].position, px[0], py[0], s, c, x, y);
    rotatePoint(v[1].position, px[1], py[1], s, c, x, y);
    v[0].position.z = v[1].position.z = 0;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    v[1].position.x += offsetX;
    v[1].position.y += offsetY;
    // The line path has the same five rhw stores as the closed outline.
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = v[4].rhw = 1;
    v[0].color = a;
    v[1].color = b;
    g_Mother.setZWriteOff();
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, 1, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawFillPolygon(int n, const FVector &origin, const Vector2 *points, const EffectColor *colors)
{
    if (&diffuseStart[n + 1] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 3)
        return 0;
    auto v = diffuseStart;
    flush();
    for (int i = 0; i < n; ++i) {
        v->position.x = points->x + origin.x;
        v->position.y = points->y + origin.y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = colors->value;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++points;
        ++colors;
        ++v;
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, n - 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawLineStrip(int n, const FVector &origin, const Vector2 *points, const EffectColor *colors)
{
    if (&diffuseStart[n + 1] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    flush();
    for (int i = 0; i < n; ++i) {
        v->position.x = points->x + origin.x;
        v->position.y = points->y + origin.y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = colors->value;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++points;
        ++colors;
        ++v;
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, n - 1, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawLineThick(int n, const FVector &origin, const Vector2 *points, const EffectColor *colors,
                               float width, bool closed)
{
    if (&diffuseStart[n + 1] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    flush();
    Vector2 dir, other;
    width /= 2;
    for (int i = 0; i < n; ++i) {
        if (i == 0) {
            dir = points[1] - points[0];
            if (closed) {
                other = points[0] - points[n - 1];
                dir += other;
            }
        }
        else if (i == n - 1) {
            dir = points[n - 1] - points[n - 2];
            if (closed) {
                dir = points[1] - points[0];
                other = points[0] - points[n - 1];
                dir += other;
            }
        }
        else {
            dir = points[i] - points[i - 1];
            other = points[i + 1] - points[i];
            dir += other;
        }
        rotatePointXY(other, dir, -PI / 2);
        GetNormal(&dir, &other);
        dir *= width;

        v->position.x = points[i].x + origin.x + dir.x;
        v->position.y = points[i].y + origin.y + dir.y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = colors->value;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        v->position.x = points[i].x + origin.x - dir.x;
        v->position.y = points[i].y + origin.y - dir.y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = colors->value;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        ++colors;
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, n * 2 - 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawPoint(float x, float y, DWORD a)
{
    if (&diffuseStart[0] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    flush();
    v[0].position.x = x + offsetX;
    v[0].position.y = y + offsetY;
    v[0].position.z = 0;
    v[0].rhw = 1;
    v[0].color = a;
    g_Mother.setZWriteOff();
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_POINTLIST, 1, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart++;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawCircle(float x, float y, float radius, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    auto v = diffuseStart;
    float current = angle;
    flush();
    v[0].position.x = x;
    v[0].position.y = y;
    v[0].position.z = 0;
    v[0].rhw = 1;
    v[0].color = a;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    ++v;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, radius);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawCircleLine(float x, float y, float radius, float angle, int n, DWORD a)
{
    if (&diffuseStart[n + 1] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    flush();
    auto v = diffuseStart;
    float current = angle;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, radius);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 1;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawCircleRing(float x, float y, float radius, float thickness, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n * 2 + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    flush();
    auto v = diffuseStart;
    float current = angle;
    float inner = radius - thickness / 2;
    float outer = radius + thickness / 2;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, inner);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        setSpeedXY(v->position, current, outer);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, n * 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n * 2 + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawEllipse(float x, float y, float rx, float ry, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = angle;
    flush();
    v[0].position.x = x;
    v[0].position.y = y;
    v[0].position.z = 0;
    v[0].rhw = 1;
    v[0].color = a;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    FVector point;
    ++v;
    float step = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        point.x = cosf(current) * rx;
        point.y = sinf(current) * ry;
        rotatePointXY(v->position, point, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawEllipseLine(float x, float y, float rx, float ry, float angle, int n, DWORD a, DWORD)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = angle;
    flush();
    FVector point;
    float step = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        point.x = cosf(current) * rx;
        point.y = sinf(current) * ry;
        rotatePointXY(v->position, point, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 1;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawEllipseRing(float x, float y, float rx, float ry, float thickness, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = angle;
    flush();
    FVector point;
    float step = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        point.x = (rx - thickness / 2) * cosf(current);
        point.y = (ry - thickness / 2) * sinf(current);
        rotatePointXY(v->position, point, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        point.x = (rx + thickness / 2) * cosf(current);
        point.y = (ry + thickness / 2) * sinf(current);
        rotatePointXY(v->position, point, angle);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, step);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, n * 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n * 2 + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawStar(float x, float y, float r1, float r2, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    auto v = diffuseStart;
    float current = angle;
    flush();
    v[0].position.x = x;
    v[0].position.y = y;
    v[0].position.z = 0;
    v[0].rhw = 1;
    v[0].color = a;
    v[0].position.x += offsetX;
    v[0].position.y += offsetY;
    ++v;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, i % 2 == 0 ? r1 : r2);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 2;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawStarLine(float x, float y, float r1, float r2, float angle, int n, DWORD a)
{
    if (&diffuseStart[n + 1] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    flush();
    auto v = diffuseStart;
    float current = angle;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, i % 2 == 0 ? r1 : r2);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_LINESTRIP, n, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n + 1;
    ++drawCount;
    return 0;
}

int SprtCtrlInf::DrawStarRing(float x, float y, float r1, float r2, float thickness, float angle, int n, DWORD a, DWORD b)
{
    if (&diffuseStart[n * 2 + 2] >= &diffuse[_countof(diffuse)])
        return 0;
    if (n < 2)
        return 0;
    flush();
    auto v = diffuseStart;
    float current = angle;
    float inner1 = r1 - thickness / 2;
    float outer1 = r1 + thickness / 2;
    float inner2 = r2 - thickness / 2;
    float outer2 = r2 + thickness / 2;
    angle = PI * 2 / n;
    for (int i = 0; i < n + 1; ++i) {
        setSpeedXY(v->position, current, i % 2 == 0 ? inner1 : inner2);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = a;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        setSpeedXY(v->position, current, i % 2 == 0 ? outer1 : outer2);
        v->position.x += x;
        v->position.y += y;
        v->position.z = 0;
        v->rhw = 1;
        v->color = b;
        v->position.x += offsetX;
        v->position.y += offsetY;
        ++v;
        current = normalizeAngleAdd(current, angle);
    }
    drawPath = DRAW_2D;
    setTextureMode(DIFFUSE_ONLY);
    g_Mother.GetDevice()->SetFVF(sprtVERTEX3::FVF);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, n * 2, diffuseStart, sizeof(sprtVERTEX3));
    diffuseStart += n * 2 + 2;
    ++drawCount;
    return 0;
}

float SprtInf::getScaleW()
{
    float factor = 1.0f;
    if (parent && !flags.independent)
        factor = parent->getScaleW();
    return scale.x * factor;
}

float SprtInf::getScaleH()
{
    float factor = 1.0f;
    if (parent && !flags.independent)
        factor = parent->getScaleH();
    return scale.y * factor;
}

float SprtInf::getScale2W()
{
    float factor = 1.0f;
    if (parent && !flags.independent)
        factor = parent->getScale2W();
    return scale2.x * factor;
}

static FVector quadCenter;
const float SprtCtrlInf::quadAnchors[2][3][4] = {
    {{-0.5f, 0.5f, -0.5f, 0.5f}, {0, 1, 0, 1}, {-1, 0, -1, 0}},
    {{-0.5f, -0.5f, 0.5f, 0.5f}, {0, 0, 1, 1}, {-1, -1, 0, 0}}
};

void SprtCtrlInf::calcQuad(SprtInf *sprt, FVector &a, FVector &b, FVector &c, FVector &d)
{
    const float *ax = quadAnchors[0][sprt->flags.anchorX];
    const float *ay = quadAnchors[1][sprt->flags.anchorY];
    auto data = sprt->getTileData();
    float dx = data->pivotX - sprt->anchor.x;
    float dy = data->pivotY - sprt->anchor.y;
    float sx = sprt->scale.x * sprt->scale2.x;
    float sy = sprt->scale.y * sprt->scale2.y;
    if (sprt->owner && !sprt->flags.independent) {
        sx *= sprt->owner->scale.x * sprt->owner->scale2.x;
        sy *= sprt->owner->scale.y * sprt->owner->scale2.y;
    }
    if (sprt->flags.scaleMode == 1 || sprt->flags.scaleMode == 5) {
        sx *= g_Main.scale;
        sy *= g_Main.scale;
    }
    else if (sprt->flags.scaleMode == 2 || sprt->flags.scaleMode == 6) {
        sx *= g_Main.scale * 0.5f;
        sy *= g_Main.scale * 0.5f;
    }
    a.x = (ax[0] * sprt->dimensions.x - dx) * data->factorX * sx;
    a.y = (ay[0] * sprt->dimensions.y - dy) * data->factorY * sy;
    b.x = (ax[1] * sprt->dimensions.x - dx) * data->factorX * sx;
    b.y = (ay[1] * sprt->dimensions.y - dy) * data->factorY * sy;
    c.x = (ax[2] * sprt->dimensions.x - dx) * data->factorX * sx;
    c.y = (ay[2] * sprt->dimensions.y - dy) * data->factorY * sy;
    d.x = (ax[3] * sprt->dimensions.x - dx) * data->factorX * sx;
    d.y = (ay[3] * sprt->dimensions.y - dy) * data->factorY * sy;
    sprt->getScreenVector(quadCenter);
    a += quadCenter;
    b += quadCenter;
    c += quadCenter;
    d += quadCenter;
    a.z = b.z = c.z = d.z = sprt->position.z + sprt->world.z + sprt->offset.z;
}

void SprtCtrlInf::calcRotatedQuad(SprtInf *sprt, FVector &a, FVector &b, FVector &c, FVector &d)
{
    auto data = sprt->getTileData();
    Radian angle = sprt->getSpriteRotation().z + data->angle;
    {
        float s = sinf(angle);
        float cosine = cosf(angle);
        const float *ax = quadAnchors[0][sprt->flags.anchorX];
        const float *ay = quadAnchors[1][sprt->flags.anchorY];
        float dx = data->pivotX - sprt->anchor.x;
        float dy = data->pivotY - sprt->anchor.y;
        float sx = sprt->scale.x * sprt->scale2.x;
        float sy = sprt->scale.y * sprt->scale2.y;
        if (sprt->owner && !sprt->flags.independent) {
            sx *= sprt->owner->scale.x * sprt->owner->scale2.x;
            sy *= sprt->owner->scale.y * sprt->owner->scale2.y;
        }
        if (sprt->flags.scaleMode == 1 || sprt->flags.scaleMode == 5) {
            sx *= g_Main.scale;
            sy *= g_Main.scale;
        }
        else if (sprt->flags.scaleMode == 2 || sprt->flags.scaleMode == 6) {
            sx *= g_Main.scale * 0.5f;
            sy *= g_Main.scale * 0.5f;
        }
        float x[4], y[4];
        x[0] = (ax[0] * sprt->dimensions.x - dx) * data->factorX * sx;
        y[0] = (ay[0] * sprt->dimensions.y - dy) * data->factorY * sy;
        x[1] = (ax[1] * sprt->dimensions.x - dx) * data->factorX * sx;
        y[1] = (ay[1] * sprt->dimensions.y - dy) * data->factorY * sy;
        x[2] = (ax[2] * sprt->dimensions.x - dx) * data->factorX * sx;
        y[2] = (ay[2] * sprt->dimensions.y - dy) * data->factorY * sy;
        x[3] = (ax[3] * sprt->dimensions.x - dx) * data->factorX * sx;
        y[3] = (ay[3] * sprt->dimensions.y - dy) * data->factorY * sy;
        sprt->getScreenVector(d);
        rotatePoint(a, x[0], y[0], s, cosine, d.x, d.y);
        rotatePoint(b, x[1], y[1], s, cosine, d.x, d.y);
        rotatePoint(c, x[2], y[2], s, cosine, d.x, d.y);
        rotatePoint(d, x[3], y[3], s, cosine, d.x, d.y);
    }
    a.z = b.z = c.z = d.z = sprt->position.z + sprt->world.z + sprt->offset.z;
}

int SprtCtrlInf::draw2D(SprtInf *sprt)
{
    calcQuad(sprt, g_ColorQuad[0].position, g_ColorQuad[1].position, g_ColorQuad[2].position, g_ColorQuad[3].position);
    return draw2DVertices(sprt, 1);
}

int SprtCtrlInf::draw2DRaw(SprtInf *sprt)
{
    calcQuad(sprt, g_ColorQuad[0].position, g_ColorQuad[1].position, g_ColorQuad[2].position, g_ColorQuad[3].position);
    return draw2DVertices(sprt, 0);
}

int SprtCtrlInf::QueueQuad(const sprtVERTEXC (&vertices)[4])
{
    if (&vertexEnd[0] >= &vertex[_countof(vertex) - 6])
        return 1;
    vertexEnd[0] = vertices[0];
    vertexEnd[1] = vertexEnd[3] = vertices[1];
    vertexEnd[2] = vertexEnd[4] = vertices[2];
    vertexEnd[5] = vertices[3];
    vertexEnd += 6;
    ++quadCount;
    return 0;
}

BYTE colorMultiply(BYTE a, BYTE b)
{
    unsigned value = unsigned(a * b) / 255;
    return BYTE(value);
}

BYTE colorTint(BYTE a, BYTE b)
{
    unsigned value = unsigned(a * b) >> 7;
    if (value >= 256)
        value = 255;
    return BYTE(value);
}

union DrawColor {
    DWORD color;
    ColorChannels channels;
};

#define MODULATE(dst, src, fn) \
    (dst).r = fn((dst).r, (src).r); \
    (dst).g = fn((dst).g, (src).g); \
    (dst).b = fn((dst).b, (src).b); \
    (dst).a = fn((dst).a, (src).a)

int SprtCtrlInf::draw2DVertices(SprtInf *sprt, int align)
{
    float x = shakeX + offsetX;
    float y = shakeY + offsetY;
    g_ColorQuad[0].position.x += x;
    g_ColorQuad[0].position.y += y;
    g_ColorQuad[1].position.x += x;
    g_ColorQuad[1].position.y += y;
    g_ColorQuad[2].position.x += x;
    g_ColorQuad[2].position.y += y;
    g_ColorQuad[3].position.x += x;
    g_ColorQuad[3].position.y += y;
    if (align & 1) {
        g_ColorQuad[0].position.x = g_ColorQuad[2].position.x = std::round(g_ColorQuad[0].position.x) - 0.5f;
        g_ColorQuad[0].position.y = g_ColorQuad[1].position.y = std::round(g_ColorQuad[0].position.y) - 0.5f;
        g_ColorQuad[1].position.x = g_ColorQuad[3].position.x = std::round(g_ColorQuad[1].position.x) - 0.5f;
        g_ColorQuad[2].position.y = g_ColorQuad[3].position.y = std::round(g_ColorQuad[2].position.y) - 0.5f;
    }
    if ((g_ColorQuad[0].position.x < g_Mother.currentCamera->topLeft.x &&
         g_ColorQuad[1].position.x < g_Mother.currentCamera->topLeft.x &&
         g_ColorQuad[2].position.x < g_Mother.currentCamera->topLeft.x &&
         g_ColorQuad[3].position.x < g_Mother.currentCamera->topLeft.x) ||
        (g_ColorQuad[0].position.y < g_Mother.currentCamera->topLeft.y &&
         g_ColorQuad[1].position.y < g_Mother.currentCamera->topLeft.y &&
         g_ColorQuad[2].position.y < g_Mother.currentCamera->topLeft.y &&
         g_ColorQuad[3].position.y < g_Mother.currentCamera->topLeft.y) ||
        (g_ColorQuad[0].position.x > g_Mother.currentCamera->bottomRight.x &&
         g_ColorQuad[1].position.x > g_Mother.currentCamera->bottomRight.x &&
         g_ColorQuad[2].position.x > g_Mother.currentCamera->bottomRight.x &&
         g_ColorQuad[3].position.x > g_Mother.currentCamera->bottomRight.x) ||
        (g_ColorQuad[0].position.y > g_Mother.currentCamera->bottomRight.y &&
         g_ColorQuad[1].position.y > g_Mother.currentCamera->bottomRight.y &&
         g_ColorQuad[2].position.y > g_Mother.currentCamera->bottomRight.y &&
         g_ColorQuad[3].position.y > g_Mother.currentCamera->bottomRight.y))
        return 0;
    auto data = sprt->getTileData();
    if (lastTextureID != data->textureID) {
        lastTextureID = data->textureID;
        flush();
        g_Mother.GetDevice()->SetTexture(0, getTexture(lastTextureID));
    }
    if (drawPath != DRAW_2D) {
        flush();
        drawPath = DRAW_2D;
    }
    if (!(align & 2)) {
        DrawColor a, b;
        switch (sprt->flags.gradient) {
        default:
            break;
        case 0:
        case 1:
            a.color = sprt->flags.gradient == 0 ? sprt->rgba.value : sprt->rgba2.value;
            if (sprt->flags.inheritColor && sprt->owner) {
                b.color = sprt->owner->inheritedColor;
                MODULATE(a.channels, b.channels, colorTint);
            }
            sprt->inheritedColor = a.color;
            if (tintEnabled) {
                MODULATE(a.channels, tint, colorTint);
            }
            g_ColorQuad[0].color = a.color;
            g_ColorQuad[1].color = a.color;
            g_ColorQuad[2].color = a.color;
            g_ColorQuad[3].color = a.color;
            break;
        case 2:
        case 3:
            a.color = sprt->rgba.value;
            b.color = sprt->rgba2.value;
            if (tintEnabled) {
                MODULATE(a.channels, tint, colorTint);
                MODULATE(b.channels, tint, colorTint);
            }
            if (sprt->flags.gradient == 2) {
                g_ColorQuad[0].color = a.color;
                g_ColorQuad[1].color = b.color;
                g_ColorQuad[2].color = a.color;
                g_ColorQuad[3].color = b.color;
            }
            else {
                g_ColorQuad[0].color = a.color;
                g_ColorQuad[1].color = a.color;
                g_ColorQuad[2].color = b.color;
                g_ColorQuad[3].color = b.color;
            }
            break;
        case 4:
            a.color = sprt->rgba.value;
            b.color = sprt->rgba2.value;
            MODULATE(a.channels, b.channels, colorMultiply);
            if (sprt->flags.inheritColor && sprt->owner) {
                b.color = sprt->owner->inheritedColor;
                MODULATE(a.channels, b.channels, colorTint);
            }
            sprt->inheritedColor = a.color;
            if (tintEnabled) {
                MODULATE(a.channels, tint, colorTint);
            }
            g_ColorQuad[0].color = a.color;
            g_ColorQuad[1].color = a.color;
            g_ColorQuad[2].color = a.color;
            g_ColorQuad[3].color = a.color;
            break;
        }
    }
    setBlend(sprt);
    setTextureMode(sprt->flags.textureMode != DIFFUSE_ALPHA ? MODULATE_DIFFUSE : DIFFUSE_ALPHA);
    g_ColorQuad[0].u = sprt->uv[0].x + sprt->uShift;
    g_ColorQuad[1].u = g_ColorQuad[0].u + sprt->size.x * sprt->uvScale.x;
    g_ColorQuad[2].u = sprt->uv[2].x + sprt->uShift;
    g_ColorQuad[3].u = g_ColorQuad[2].u + sprt->size.x * sprt->uvScale.x;
    g_ColorQuad[0].v = sprt->uv[0].y + sprt->vShift;
    g_ColorQuad[2].v = g_ColorQuad[0].v + sprt->size.y * sprt->uvScale.y;
    g_ColorQuad[1].v = sprt->uv[1].y + sprt->vShift;
    g_ColorQuad[3].v = g_ColorQuad[1].v + sprt->size.y * sprt->uvScale.y;
    QueueQuad(g_ColorQuad);
    return 0;
}

void SprtCtrlInf::rotateVertex(FVector &pos, float x, float y, float s, float c, float dx, float dy)
{
    pos.x = x * c - y * s + dx;
    pos.y = x * s + y * c + dy;
}

int SprtCtrlInf::draw3D(SprtInf *sprt)
{
    if (draw3DCalc(sprt))
        return -1;
    return draw2DVertices(sprt, 0);
}

int SprtCtrlInf::draw3DCalc(SprtInf *sprt)
{
    float angle = sprt->getSpriteRotation().z;
    float s = sinf(angle);
    float c = cosf(angle);
    D3DXMATRIX world;
    D3DXVECTOR3 center, unit, diff;
    D3DXVECTOR3 origin(0, 0, 0);
    static_cast<D3DMATRIX &>(world) = identityMatrix;
    world.m[3][0] = sprt->position.x + sprt->world.x + sprt->offset.x;
    world.m[3][1] = sprt->position.y + sprt->world.y + sprt->offset.y;
    world.m[3][2] = sprt->position.z + sprt->world.z + sprt->offset.z;
    D3DXVec3Project(&center, &origin, &g_Mother.currentCamera->viewport,
                    &g_Mother.currentCamera->projection, &g_Mother.currentCamera->view, &world);
    if (center.z < 0 || center.z > 1)
        return -1;
    D3DXVec3Project(&unit, (D3DXVECTOR3 *)&g_Mother.currentCamera->side,
                    &g_Mother.currentCamera->viewport, &g_Mother.currentCamera->projection,
                    &g_Mother.currentCamera->view, &world);
    diff = unit - center;
    float x = D3DXVec3Length(&diff) * 0.5f;
    float w = x * sprt->dimensions.x * sprt->scale.x * sprt->scale2.x;
    float h = x * sprt->dimensions.y * sprt->scale.y * sprt->scale2.y;
    x = center.x;
    float y = center.y;
    g_ColorQuad[0].position.z = g_ColorQuad[1].position.z =
        g_ColorQuad[2].position.z = g_ColorQuad[3].position.z = center.z;
    {
        const float *ax = quadAnchors[0][sprt->flags.anchorX];
        const float *ay = quadAnchors[1][sprt->flags.anchorY];
        rotateVertex(g_ColorQuad[0].position, ax[0] * w, ay[0] * h, s, c, x, y);
        rotateVertex(g_ColorQuad[1].position, ax[1] * w, ay[1] * h, s, c, x, y);
        rotateVertex(g_ColorQuad[2].position, ax[2] * w, ay[2] * h, s, c, x, y);
        rotateVertex(g_ColorQuad[3].position, ax[3] * w, ay[3] * h, s, c, x, y);
    }
    return 0;
}

#define FOG_RGB(out, src, t) \
    (out).b = BYTE((src).b - BYTE(((src).b - int(g_Mother.currentCamera->fog.color[0])) * t)); \
    (out).g = BYTE((src).g - BYTE(((src).g - int(g_Mother.currentCamera->fog.color[1])) * t)); \
    (out).r = BYTE((src).r - BYTE(((src).r - int(g_Mother.currentCamera->fog.color[2])) * t))

int SprtCtrlInf::draw3DFog(SprtInf *sprt)
{
    if (draw3DCalc(sprt))
        return -1;
    FVector rel;
    float range = g_Mother.currentCamera->fog.start - g_Mother.currentCamera->fog.end;
    rel = sprt->position + sprt->world + sprt->offset - g_Mother.currentCamera->eye;
    if (sprt->flags.origin && !sprt->owner) {
        rel.x += float(g_Main.width) / 2;
        rel.y += (float(g_Main.height) - FIELD_HEIGHT) / 2;
    }
    float distance = getLength(rel);
    float fade;
    DrawColor a, b;
    switch (sprt->flags.gradient) {
    default:
        break;
    case 0:
    case 1:
        a.color = sprt->flags.gradient == 0 ? sprt->rgba.value : sprt->rgba2.value;
        if (tintEnabled) {
            MODULATE(a.channels, tint, colorTint);
        }
        if (distance > g_Mother.currentCamera->fog.start) {
            fade = (g_Mother.currentCamera->fog.start - distance) / range;
            if (fade >= 1)
                return -1;
            FOG_RGB(g_ColorQuad[0].rgba, a.channels, fade);
            g_ColorQuad[0].rgba.a = BYTE(a.channels.a * (1.0f - fade * fade * fade));
        }
        else
            g_ColorQuad[0].color = a.color;
        if (sprt->flags.nearFade) {
            if (distance <= sprt->fadeEnd)
                return -1;
            if (distance < sprt->fadeStart) {
                fade = (sprt->fadeStart - distance) / (sprt->fadeStart - sprt->fadeEnd);
                g_ColorQuad[0].rgba.a = BYTE(g_ColorQuad[0].rgba.a * (1.0f - fade));
            }
        }
        g_ColorQuad[1].color = g_ColorQuad[0].color;
        g_ColorQuad[2].color = g_ColorQuad[0].color;
        g_ColorQuad[3].color = g_ColorQuad[0].color;
        break;
    case 2:
    case 3:
        a.color = sprt->rgba.value;
        b.color = sprt->rgba2.value;
        if (tintEnabled) {
            MODULATE(a.channels, tint, colorTint);
            MODULATE(b.channels, tint, colorTint);
        }
        if (distance > g_Mother.currentCamera->fog.start) {
            distance = (g_Mother.currentCamera->fog.start - distance) / range;
            if (distance >= 1)
                return -1;
            FOG_RGB(g_ColorQuad[0].rgba, a.channels, distance);
            g_ColorQuad[0].rgba.a = BYTE(a.channels.a * (1.0f - distance));
            FOG_RGB(g_ColorQuad[3].rgba, b.channels, distance);
            g_ColorQuad[3].rgba.a = BYTE(b.channels.a * (1.0f - distance));
        }
        else {
            g_ColorQuad[0].color = a.color;
            g_ColorQuad[3].color = b.color;
        }
        if (sprt->flags.gradient == 2) {
            g_ColorQuad[2].color = g_ColorQuad[0].color;
            g_ColorQuad[1].color = g_ColorQuad[3].color;
        }
        else {
            g_ColorQuad[1].color = g_ColorQuad[0].color;
            g_ColorQuad[2].color = g_ColorQuad[3].color;
        }
        break;
    case 4:
        a.color = sprt->rgba.value;
        b.color = sprt->rgba2.value;
        MODULATE(a.channels, b.channels, colorMultiply);
        if (tintEnabled) {
            MODULATE(a.channels, tint, colorTint);
        }
        if (distance > g_Mother.currentCamera->fog.start) {
            distance = (g_Mother.currentCamera->fog.start - distance) / range;
            if (distance >= 1)
                return -1;
            FOG_RGB(g_ColorQuad[0].rgba, a.channels, distance);
            g_ColorQuad[0].rgba.a = BYTE(a.channels.a * (1.0f - distance * distance * distance));
        }
        else
            g_ColorQuad[0].color = a.color;
        g_ColorQuad[1].color = g_ColorQuad[0].color;
        g_ColorQuad[2].color = g_ColorQuad[0].color;
        g_ColorQuad[3].color = g_ColorQuad[0].color;
        break;
    }
    return draw2DVertices(sprt, 2);
}
#undef FOG_RGB

#define ROTATE_AXIS(axis, radians) \
    if ((radians) != 0.0) { \
        D3DXMatrixRotation##axis(&rotation, (radians)); \
        D3DXMatrixMultiply(sprt->transform, sprt->transform, &rotation); \
    }

int SprtCtrlInf::draw3DWorld(SprtInf *sprt)
{
    D3DXMATRIX rotation, world, uv;
    if (!sprt->isVisible())
        return -1;
    if (!sprt->flags.active)
        return -1;
    if (!sprt->rgba.a)
        return -1;
    if (quadCount)
        flush();
    if (sprt->flags.noZWrite)
        g_Mother.setZWriteOff();
    else
        g_Mother.setZWriteOn();

    if (!sprt->flags.fixedTransform) {
        sprt->transform = sprt->baseMatrix;
        sprt->transform.m[0][0] *= sprt->scale.x * sprt->scale2.x;
        sprt->transform.m[1][1] *= sprt->scale.y * sprt->scale2.y;
        sprt->flags.scaleDirty = 0;
        if (sprt->flags.scaleMode == 1 || sprt->flags.scaleMode == 5) {
            sprt->transform.m[0][0] *= g_Main.scale;
            sprt->transform.m[1][1] *= g_Main.scale;
        }
        else if (sprt->flags.scaleMode == 2 || sprt->flags.scaleMode == 6) {
            sprt->transform.m[0][0] *= g_Main.scale * 0.5f;
            sprt->transform.m[1][1] *= g_Main.scale * 0.5f;
        }
        FVector a = sprt->getSpriteRotation();
        switch (sprt->flags.rotationOrder) {
        case 0:
            ROTATE_AXIS(X, a.x);
            ROTATE_AXIS(Y, a.y);
            ROTATE_AXIS(Z, a.z);
            break;
        case 1:
            ROTATE_AXIS(X, a.x);
            ROTATE_AXIS(Z, a.z);
            ROTATE_AXIS(Y, a.y);
            break;
        case 2:
            ROTATE_AXIS(Y, a.y);
            ROTATE_AXIS(X, a.x);
            ROTATE_AXIS(Z, a.z);
            break;
        case 3:
            ROTATE_AXIS(Y, a.y);
            ROTATE_AXIS(Z, a.z);
            ROTATE_AXIS(X, a.x);
            break;
        case 4:
            ROTATE_AXIS(Z, a.z);
            ROTATE_AXIS(X, a.x);
            ROTATE_AXIS(Y, a.y);
            break;
        case 5:
            ROTATE_AXIS(Z, a.z);
            ROTATE_AXIS(Y, a.y);
            ROTATE_AXIS(X, a.x);
            break;
        }
        sprt->flags.rotationDirty = 0;
    }
    world = *sprt->transform;
    world.m[3][0] = sprt->position.x + sprt->world.x + sprt->offset.x -
                    sprt->anchor.x * sprt->scale.x * sprt->scale2.x;
    world.m[3][1] = sprt->position.y + sprt->world.y + sprt->offset.y -
                    sprt->anchor.y * sprt->scale.y * sprt->scale2.y;
    sprt->getTargetPosition(*(FVector *)world.m[3]);
    setBlendMode(sprt);
    DrawColor source;
    source.color = sprt->flags.gradient ? sprt->rgba2.value : sprt->rgba.value;
    if (tintEnabled) {
        MODULATE(source.channels, tint, colorTint);
    }
    if (textureFactor != source.color) {
        flush();
        textureFactor = source.color;
        g_Mother.GetDevice()->SetRenderState(D3DRS_TEXTUREFACTOR, textureFactor);
    }
    world.m[3][2] = sprt->position.z + sprt->world.z + sprt->offset.z;
    g_Mother.GetDevice()->SetTransform(D3DTS_WORLD, &world);
    auto entry = sprt->getTileData();
    if (lastTextureID != entry->textureID) {
        lastTextureID = entry->textureID;
        flush();
        g_Mother.GetDevice()->SetTexture(0, getTexture(lastTextureID));
    }
    if (lastTile != entry || sprt->uShift != 0.0f || sprt->vShift != 0.0f ||
        sprt->uvScale.x != 1.0f || sprt->uvScale.y != 1.0f) {
        lastTile = entry;
        uv = *sprt->uvMatrix;
        uv.m[2][0] = sprt->uv[0].x + sprt->uShift;
        uv.m[2][1] = sprt->uv[0].y + sprt->vShift;
        uv.m[0][0] *= sprt->uvScale.x;
        uv.m[1][1] *= sprt->uvScale.y;
        g_Mother.GetDevice()->SetTransform(D3DTS_TEXTURE0, &uv);
    }
    if (drawPath != DRAW_WORLD) {
        g_Mother.GetDevice()->SetStreamSource(0, vertexBuffer, 0, sizeof(sprtVERTEX2));
        g_Mother.GetDevice()->SetFVF(sprtVERTEX2::FVF);
        drawPath = DRAW_WORLD;
    }
    setTextureMode(MODULATE_FACTOR);
    int anchor = sprt->flags.anchorY * 3 + sprt->flags.anchorX;
    g_Mother.GetDevice()->DrawPrimitive(D3DPT_TRIANGLESTRIP, anchor * 4, 2);
    return 0;
}

#undef ROTATE_AXIS
#undef MODULATE

int SprtCtrlInf::draw3DTransform(SprtInf *sprt)
{
    draw3DTransformCalc(sprt);
    int result = draw2DVertices(sprt, 0);
    g_ColorQuad[0].rhw = g_ColorQuad[1].rhw = g_ColorQuad[2].rhw = g_ColorQuad[3].rhw = 1.0f;
    return result;
}

int SprtCtrlInf::draw3DTransformCalc(SprtInf *sprt)
{
    D3DXMATRIX world, rotation;
    if (!sprt->flags.fixedTransform) {
        sprt->transform = sprt->baseMatrix;
        sprt->transform.m[0][0] *= sprt->scale.x * sprt->scale2.x;
        sprt->transform.m[1][1] *= sprt->scale.y * sprt->scale2.y;
        sprt->flags.scaleDirty = 0;
        FVector a = sprt->getSpriteRotation();
        if (a.x != 0.0) {
            D3DXMatrixRotationX(&rotation, a.x);
            D3DXMatrixMultiply((D3DXMATRIX *)&sprt->transform, (D3DXMATRIX *)&sprt->transform, &rotation);
        }
        if (a.y != 0.0) {
            D3DXMatrixRotationY(&rotation, a.y);
            D3DXMatrixMultiply((D3DXMATRIX *)&sprt->transform, (D3DXMATRIX *)&sprt->transform, &rotation);
        }
        if (a.z != 0.0) {
            D3DXMatrixRotationZ(&rotation, a.z);
            D3DXMatrixMultiply((D3DXMATRIX *)&sprt->transform, (D3DXMATRIX *)&sprt->transform, &rotation);
        }
        sprt->flags.rotationDirty = 0;
    }
    static_cast<D3DMATRIX &>(world) = sprt->transform;
    world.m[3][0] += sprt->world.x + sprt->position.x + sprt->offset.x;
    if (sprt->flags.origin && !sprt->owner) {
        world.m[3][0] += float(g_Main.width) / 2;
        world.m[3][1] += (float(g_Main.height) - FIELD_HEIGHT) / 2;
    }
    world.m[3][1] += sprt->world.y + sprt->position.y + sprt->offset.y;
    world.m[3][2] = sprt->position.z + sprt->world.z + sprt->offset.z;
    if (sprt->owner && !sprt->flags.independent) {
        world.m[3][0] += sprt->owner->world.x + sprt->owner->position.x + sprt->owner->offset.x;
        world.m[3][1] += sprt->owner->world.y + sprt->owner->position.y + sprt->owner->offset.y;
        world.m[3][2] += sprt->owner->world.z + sprt->owner->position.z + sprt->owner->offset.z;
    }

    // This local quad is constructed even though only the matrix is retained.
    FVector corners[4];
    switch (sprt->flags.anchorX) {
    default:
    case 1:
        corners[0].x = corners[2].x = 0;
        corners[1].x = corners[3].x = 256;
        break;
    case 0:
        corners[0].x = corners[2].x = -128;
        corners[1].x = corners[3].x = 128;
        break;
    case 2:
        corners[0].x = corners[2].x = -256;
        corners[1].x = corners[3].x = 0;
        break;
    }
    switch (sprt->flags.anchorY) {
    default:
    case 1:
        corners[0].y = corners[1].y = 0;
        corners[2].y = corners[3].y = 256;
        break;
    case 0:
        corners[0].y = corners[1].y = -128;
        corners[2].y = corners[3].y = 128;
        break;
    case 2:
        corners[0].y = corners[1].y = -256;
        corners[2].y = corners[3].y = 0;
        break;
    }
    corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0;
    worldMatrix = world;
    return 0;
}

int SprtCtrlInf::drawTriangleFan(SprtInf *sprt, sprtVERTEXC *data, int count)
{
    if (count < 3)
        return -1;
    if (quadCount)
        flush();
    if (!sprt->flags.verticesOffset) {
        sprt->flags.verticesOffset = 1;
        auto v = data;
        for (int i = 0; i < count; ++i) {
            v->position.x += offsetX;
            v->position.y += offsetY;
            ++v;
        }
    }
    if (drawPath != DRAW_TRIANGLES) {
        g_Mother.GetDevice()->SetFVF(sprtVERTEXC::FVF);
        drawPath = DRAW_TRIANGLES;
    }
    setBlend(sprt);
    auto entry = sprt->getTileData();
    if (lastTextureID != entry->textureID) {
        lastTextureID = entry->textureID;
        g_Mother.GetDevice()->SetTexture(0, getTexture(lastTextureID));
    }
    g_Mother.setZWriteOff();
    if (drawPath != DRAW_2D) {
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        drawPath = DRAW_2D;
    }
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, count - 2, data, sizeof(sprtVERTEXC));
    return 0;
}

int SprtCtrlInf::drawTriangleStrip(SprtInf *sprt, sprtVERTEXC *data, int count)
{
    if (count < 3)
        return -1;
    if (!sprt->isVisible())
        return -1;
    if (!sprt->flags.active)
        return -1;
    if (!sprt->rgba.a)
        return -1;
    if (quadCount)
        flush();
    if (!sprt->flags.verticesOffset) {
        sprt->flags.verticesOffset = 1;
        auto v = data;
        for (int i = 0; i < count; ++i) {
            v->position.x += offsetX;
            v->position.y += offsetY;
            ++v;
        }
    }
    auto entry = sprt->getTileData();
    if (lastTextureID != entry->textureID) {
        lastTextureID = entry->textureID;
        g_Mother.GetDevice()->SetTexture(0, getTexture(lastTextureID));
    }
    if (drawPath != DRAW_TRIANGLES) {
        g_Mother.GetDevice()->SetFVF(sprtVERTEXC::FVF);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        drawPath = DRAW_TRIANGLES;
    }
    setBlend(sprt);
    setTextureMode(sprt->flags.textureMode != DIFFUSE_ALPHA ? MODULATE_DIFFUSE : DIFFUSE_ALPHA);
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, count - 2, data, sizeof(sprtVERTEXC));
    return 0;
}

int SprtCtrlInf::drawMesh(SprtInf *sprt, sprtVERTEX2C *data, int count)
{
    D3DXMATRIX rotation, world;
    if (!sprt->isVisible())
        return -1;
    if (!sprt->flags.active)
        return -1;
    if (count <= 2)
        return -1;
    if (quadCount)
        flush();
    if (!sprt->flags.noZWrite)
        g_Mother.setZWriteOn();
    else
        g_Mother.setZWriteOff();

    sprt->baseMatrix = identityMatrix;
    sprt->transform = sprt->baseMatrix;
    sprt->transform.m[0][0] *= sprt->scale.x * sprt->scale2.x;
    sprt->transform.m[1][1] *= sprt->scale.y * sprt->scale2.y;
    sprt->flags.scaleDirty = 0;
    if (sprt->rotation.x != 0.0) {
        D3DXMatrixRotationX(&rotation, sprt->rotation.x);
        D3DXMatrixMultiply(sprt->transform, sprt->transform, &rotation);
    }
    if (sprt->rotation.y != 0.0) {
        D3DXMatrixRotationY(&rotation, sprt->rotation.y);
        D3DXMatrixMultiply(sprt->transform, sprt->transform, &rotation);
    }
    if (sprt->rotation.z != 0.0) {
        D3DXMatrixRotationZ(&rotation, sprt->rotation.z);
        D3DXMatrixMultiply(sprt->transform, sprt->transform, &rotation);
    }
    sprt->flags.rotationDirty = 0;
    static_cast<D3DMATRIX &>(world) = sprt->transform;
    world.m[3][0] = sprt->position.x + sprt->world.x + sprt->offset.x;
    if (!sprt->flags.origin && !sprt->owner) {
        world.m[3][0] += g_Main.getOffsetX();
        world.m[3][1] += g_Main.getOffsetY();
    }
    world.m[3][1] = sprt->position.y + sprt->world.y + sprt->offset.y;
    world.m[3][2] = sprt->position.z + sprt->world.z + sprt->offset.z;
    g_Mother.GetDevice()->SetTransform(D3DTS_WORLD, &world);
    setBlendMode(sprt);
    auto entry = sprt->getTileData();
    if (lastTextureID != entry->textureID) {
        lastTextureID = entry->textureID;
        g_Mother.GetDevice()->SetTexture(0, getTexture(lastTextureID));
    }
    if (lastTile != entry || sprt->uShift != 0.0f || sprt->vShift != 0.0f ||
        sprt->uvScale.x != 1.0f || sprt->uvScale.y != 1.0f) {
        lastTile = entry;
        D3DMATRIX uv = sprt->uvMatrix;
        uv.m[2][0] = sprt->uv[0].x + sprt->uShift;
        uv.m[2][1] = sprt->uv[0].y + sprt->vShift;
        uv.m[0][0] *= sprt->uvScale.x;
        uv.m[1][1] *= sprt->uvScale.y;
        g_Mother.GetDevice()->SetTransform(D3DTS_TEXTURE0, &uv);
    }
    setTextureMode(MODULATE_FACTOR);
    if (drawPath != DRAW_MESH) {
        g_Mother.GetDevice()->SetFVF(sprtVERTEX2C::FVF);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        g_Mother.GetDevice()->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        drawPath = DRAW_MESH;
    }
    g_Mother.GetDevice()->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, count - 2, data, sizeof(sprtVERTEX2C));
    return 0;
}

int SprtCtrlInf::draw3DTransformFog(SprtInf *sprt)
{
    draw3DTransformCalc(sprt);
    Vector4 vertices[4];
    FVector rel;
    float range = g_Mother.currentCamera->fog.start - g_Mother.currentCamera->fog.end;
    DrawColor source;
    source.color = sprt->flags.gradient ? sprt->rgba2.value : sprt->rgba.value;
    for (int i = 0; i < 4; ++i) {
        D3DXVec3Transform((D3DXVECTOR4 *)&vertices[i], (D3DXVECTOR3 *)&quad[i].position, (D3DXMATRIX *)&worldMatrix);
        rel.x = vertices[i].x - g_Mother.currentCamera->eye.x;
        rel.y = vertices[i].y - g_Mother.currentCamera->eye.y;
        rel.z = vertices[i].z - g_Mother.currentCamera->eye.z;
        float distance = getLength(rel);
        if (distance > g_Mother.currentCamera->fog.start) {
            distance = (g_Mother.currentCamera->fog.start - distance) / range;
            if (distance >= 1) {
                g_ColorQuad[i].color = g_Mother.currentCamera->fog.packed;
                g_ColorQuad[i].rgba.a = source.channels.a;
            }
            else {
                g_ColorQuad[i].rgba.b = BYTE(source.channels.b - BYTE((source.channels.b - g_Mother.currentCamera->fog.color[0]) * distance));
                g_ColorQuad[i].rgba.g = BYTE(source.channels.g - BYTE((source.channels.g - g_Mother.currentCamera->fog.color[1]) * distance));
                g_ColorQuad[i].rgba.r = BYTE(source.channels.r - BYTE((source.channels.r - g_Mother.currentCamera->fog.color[2]) * distance));
                g_ColorQuad[i].rgba.a = source.channels.a;
            }
        }
        else
            g_ColorQuad[i].color = source.color;
    }
    int result = draw2DVertices(sprt, 2);
    g_ColorQuad[0].rhw = g_ColorQuad[1].rhw = g_ColorQuad[2].rhw = g_ColorQuad[3].rhw = 1.0f;
    return result;
}

int SprtCtrlInf::draw2DRotated(SprtInf *sprt)
{
    calcRotatedQuad(sprt, g_ColorQuad[0].position, g_ColorQuad[1].position, g_ColorQuad[2].position, g_ColorQuad[3].position);
    return draw2DVertices(sprt, 0);
}

int SprtCtrlInf::drawSprt(SprtInf *sprt)
{
    if (!sprt->flags.active)
        return -1;
    if (sprt->func)
        sprt->func->Draw();
    if (!sprt->isVisible())
        return -1;
    if (sprt->deleteState != SprtInf::Keep)
        return -1;
    g_Mother.setZWriteOff();
    switch (sprt->flags.drawMode) {
    case 0:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw2D(sprt);
    case 1:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw2DRotated(sprt);
    case 4:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw3D(sprt);
    case 5:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw3DTransform(sprt);
    case 6:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw3DFog(sprt);
    case 7:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw3DTransformFog(sprt);
    case 8:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw3DWorld(sprt);
    case 15:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        g_Mother.setModeFogOn();
        draw3DWorld(sprt);
        g_Mother.setModeFogOff();
        return 0;
    case 9:
    case 12:
    case 13:
    case 14:
        return drawTriangleStrip(sprt, (sprtVERTEXC *)sprt->data, sprt->vars.i0 * 2);
    case 11:
        return drawTriangleFan(sprt, (sprtVERTEXC *)sprt->data, sprt->vars.i0 * 2);
    case 24:
    case 25:
        return drawMesh(sprt, (sprtVERTEX2C *)sprt->data, sprt->vars.i0 * 2);
    case 47:
        return drawMesh(sprt, (sprtVERTEX2C *)sprt->data, sprt->vars.i0 * 2);
    case 48:
        g_Mother.setModeFogOn();
        drawMesh(sprt, (sprtVERTEX2C *)sprt->data, 3);
        g_Mother.setModeFogOff();
        return 0;
    case 2:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw2DRaw(sprt);
    case 3:
        if (!sprt->rgba.a && !sprt->rgba2.a)
            return -1;
        return draw2DRotated(sprt);

    case 16: case 17: case 18: case 19: case 20: case 21: case 22:
    case 26: case 27: case 28: case 29: case 30:
    case 31: case 32: case 33: case 34: case 35: case 36:
    case 37: case 38: case 39: case 40: case 41:
    case 42: case 43: case 44: case 45: case 46:
        FVector pos;
        float angle = sprt->getSprtAngle();
        float w = sprt->getSprtWidth();
        float h = sprt->getSprtHeight();
        float radiusX;
        sprt->getScreenVector(pos);
        if (sprt->owner && !sprt->flags.independent)
            angle += sprt->owner->getSprtAngle();
        setBlendMode(sprt);
        if (sprt->flags.scaleMode == 1 || sprt->flags.scaleMode == 5) {
            w *= g_Main.scale;
            h *= g_Main.scale;
        }
        else if (sprt->flags.scaleMode == 2 || sprt->flags.scaleMode == 6) {
            w *= g_Main.scale * 0.5f;
            h *= g_Main.scale * 0.5f;
        }
        switch (sprt->flags.drawMode) {
        case 26:
            DrawLine(pos.x, pos.y, w, angle, sprt->getColor(),
                sprt->flags.gradient ? sprt->getColor2() : sprt->getColor(), sprt->flags.anchorX,
                sprt->flags.anchorY);
            break;
        case 16:
            DrawBox(pos.x, pos.y, w, h, angle, sprt->getColor(), sprt->getColor(),
                sprt->flags.anchorX, sprt->flags.anchorY);
            break;
        case 27:
            DrawBoxWire(pos.x, pos.y, w, h, angle, sprt->getColor(),
                sprt->flags.gradient ? sprt->getColor2() : sprt->getColor(), sprt->flags.anchorX,
                sprt->flags.anchorY);
            break;
        case 20:
            DrawBox(pos.x, pos.y, w, h, angle, sprt->getColor(), sprt->getColor2(),
                sprt->flags.anchorX, sprt->flags.anchorY);
            break;
        case 21:
            DrawBoxBlur(pos.x, pos.y, w, h, angle, sprt->getColor(), sprt->getColor(),
                sprt->flags.anchorX, sprt->flags.anchorY);
            break;
        case 22:
            DrawBoxBlur(pos.x, pos.y, w, h, angle, sprt->getColor(), sprt->getColor2(),
                sprt->flags.anchorX, sprt->flags.anchorY);
            break;
        case 37:
            DrawBoxRound(pos.x, pos.y, w, h, sprt->vars.f0, angle, sprt->vars.i0, sprt->getColor(),
                sprt->getColor2());
            break;
        case 38:
            DrawBoxRoundLine(pos.x, pos.y, w, h, sprt->vars.f0, angle, sprt->vars.i0,
                sprt->getColor());
            break;
        case 39:
            DrawBoxRoundRing(pos.x, pos.y, w - sprt->vars.f0 * 2, h - sprt->vars.f0 * 2,
                sprt->vars.f0, sprt->vars.f1, angle, sprt->vars.i0, sprt->getColor(),
                sprt->getColor2());
            break;
        case 40:
            DrawBoxRoundRing(pos.x, pos.y, w - sprt->vars.f0 * 2, h - sprt->vars.f0 * 2,
                sprt->vars.f0 + sprt->vars.f1 / 2, sprt->vars.f1, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 41:
            DrawBoxRoundRing(pos.x, pos.y, w - sprt->vars.f0 * 2, h - sprt->vars.f0 * 2,
                sprt->vars.f0 - sprt->vars.f1 / 2, sprt->vars.f1, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 28:
            DrawTriangle(pos.x, pos.y, w, h, angle, sprt->getColor(), sprt->getColor2(),
                sprt->flags.anchorX, sprt->flags.anchorY);
            break;
        case 17:
            DrawCircle(pos.x, pos.y, w, angle, sprt->vars.i0, sprt->getColor(), sprt->getColor2());
            break;
        case 31:
            DrawEllipse(pos.x, pos.y, sprt->getScale2W(), w, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 33:
            DrawEllipseLine(pos.x, pos.y, sprt->getScale2W(), w, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 34:
            DrawEllipseRing(pos.x, pos.y, sprt->getScale2W(), w, h, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 35:
            radiusX = sprt->getScale2W();
            DrawEllipseRing(pos.x, pos.y, sprt->getScale2W() + h / 2, w + h / 2, h, angle,
                sprt->vars.i0, sprt->getColor(), sprt->getColor2());
            break;
        case 36:
            radiusX = sprt->getScale2W();
            DrawEllipseRing(pos.x, pos.y, sprt->getScale2W() - h / 2, w - h / 2, h, angle,
                sprt->vars.i0, sprt->getColor(), sprt->getColor2());
            break;
        case 18:
            DrawCircleLine(pos.x, pos.y, w, angle, sprt->vars.i0, sprt->getColor());
            break;
        case 19:
            DrawCircleRing(pos.x, pos.y, w, h, angle, sprt->vars.i0, sprt->getColor(), sprt->getColor2());
            break;
        case 29:
            DrawCircleRing(pos.x, pos.y, w + h / 2, h, angle, sprt->vars.i0, sprt->getColor(),
                sprt->getColor2());
            break;
        case 30:
            DrawCircleRing(pos.x, pos.y, w - h / 2, h, angle, sprt->vars.i0, sprt->getColor(),
                sprt->getColor2());
            break;
        case 32:
            DrawPoint(pos.x, pos.y, sprt->getColor());
            break;
        case 42:
            DrawStar(pos.x, pos.y, w, sprt->getScale2W(), angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 43:
            DrawStarLine(pos.x, pos.y, w, sprt->getScale2W(), angle, sprt->vars.i0,
                sprt->getColor());
            break;
        case 44:
            DrawStarRing(pos.x, pos.y, w, sprt->getScale2W(), h, angle, sprt->vars.i0,
                sprt->getColor(), sprt->getColor2());
            break;
        case 45:
            DrawStarRing(pos.x, pos.y, w + h / 2, sprt->getScale2W() + h / 2, h, angle,
                sprt->vars.i0, sprt->getColor(), sprt->getColor2());
            break;
        case 46:
            DrawStarRing(pos.x, pos.y, w - h / 2, sprt->getScale2W() - h / 2, h, angle,
                sprt->vars.i0, sprt->getColor(), sprt->getColor2());
        }
    }
    return 0;
}

void SprtInf::getPoint(FVector (&v)[4])
{
    switch (flags.drawMode) {
    case 0:
        g_Sprt->calcQuad(this, v[0], v[1], v[2], v[3]);
        break;
    case 1:
        g_Sprt->calcRotatedQuad(this, v[0], v[1], v[2], v[3]);
        break;
    case 2:
    case 3:
        g_Sprt->calcQuad(this, v[0], v[1], v[2], v[3]);
        break;
    }
}
