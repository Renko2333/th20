#include "core/stdafx.h"
#include "../game/effect.h"
#include "factory.h"
#include "../core/angle.h"
#include "../game/game.h"
#include "../game/score.h"
#include "../game/stonemenu.h"
#include "../game/weaponstone.h"

struct pyramidPulse
{
    bool active = false;
    float scale = 0;
};
struct PyramidIndicator
{
    bool active;
    int delay;
};

class EffectPyramidInf : public SprtFuncBaseInf
{
  public:
    std::array<Vector2, 12> points, drawPoints;
    std::array<EffectColor, 12> colors, drawColors;
    std::array<SprtID, 4> icons;
    SprtID center, base;
    float angle = 0, radius = 0;
    EffectColor tint;
    CTimer timer, remaining;
    int selection = 0;
    bool expanded = false;
    std::array<pyramidPulse, 4> pulse;
    std::array<PyramidIndicator, 4> indicators = {};

    EffectPyramidInf(SprtInf *sprite) : SprtFuncBaseInf(sprite)
    {
    }
    int Init(EffectParam *param, int index);
    int Calc() override;
    int Draw() override;
    int ReceiveEvent(int code) override;
    int Finish() override;
};

int EffectPyramidInf::Init(EffectParam *param, int)
{
    Radian dir(param->angle);
    radius = param->radius;
    int n = 0;
    for (int i = 0; i < 4; ++i)
    {
        points[n++] = Vector2(0, 0);
        setSpeedXY(points[n++], dir, param->radius);
        dir += PI / 2;
        setSpeedXY(points[n++], dir, param->radius);
    }
    colors[0] = 0xff202020;
    colors[1] = 0x80202020;
    colors[2] = 0x80202020;
    colors[3] = 0xff808080;
    colors[4] = 0x80808080;
    colors[5] = 0x80808080;
    colors[6] = 0xfff0f0f0;
    colors[7] = 0x80f0f0f0;
    colors[8] = 0x80f0f0f0;
    colors[9] = 0xff808080;
    colors[10] = 0x80808080;
    colors[11] = 0x80808080;
    tint = param->color;
    sprite->setColor(tint.Get());
    sprite->setWorld(param->position);
    sprite->setPriority(LAYER_HUD_TEXT0);
    sprite->setDontDelete(1);
    for (int i = 0; auto &icon : icons)
    {
        icon = getUpgradeMenu()->getSprtGroup()->sprtNewFront("stone", 1,
                                                              FVector(0, 0, 0));
        icon.sendInterruptNow(getCharaData(0)->getStone(i) + 7);
        ++i;
    }
    center =
        getUpgradeMenu()->getSprtGroup()->sprtNewFront("stone", 15, FVector(0, 0, 0));
    base = getUpgradeMenu()->getSprtGroup()->sprtNewFront("stone", 0, FVector(0, 0, 0));
    timer = 0;
    remaining = -1;
    selection = 0;
    return 0;
}

int EffectPyramidInf::Finish()
{
    for (auto &icon : icons)
    {
        icon.setErase();
    }
    center.setErase();
    base.setErase();
    return 0;
}

int EffectPyramidInf::Calc()
{
    if (g_Game && !g_Game->isActive())
    {
        return 0;
    }
    timer++;
    if (remaining > 0)
    {
        remaining--;
        if (remaining <= 0)
        {
            return 1;
        }
    }

    indicators[0].active = getWeaponStone(0)->hasBaseEffect();
    indicators[1].active = getWeaponStone(0)->isNormalActive();
    indicators[2].active = getWeaponStone(0)->hasFocusEffect();
    indicators[3].active = getWeaponStone(0)->isAttackActive();
    int i = 0;
    for (auto &indicator : indicators)
    {
        if (!indicator.active)
        {
            if (indicator.delay >= 0)
            {
                if (indicator.delay == 0)
                {
                    icons[i].sendInterruptNow(28);
                }
                --indicator.delay;
            }
        }
        else if (indicator.delay < 0)
        {
            icons[i].sendInterruptNow(27);
            indicator.delay = 10;
        }
        ++i;
    }
    for (auto &p : pulse)
    {
        if (p.active)
        {
            p.scale += 0.02f;
            if (p.scale >= 1.3f)
            {
                p.scale = 0;
            }
        }
    }
    return 0;
}

int EffectPyramidInf::Draw()
{
    auto sprt = base.getSprt();
    g_Sprt->setBlendMode(sprt);
    center.setScale(base.getScaleW(), base.getScaleH());
    FVector offset, pos;
    sprt->getScreenVector(offset);
    sprite->getScreenVector(pos);
    pos += offset;
    for (auto &icon : icons)
    {
        icon.setScale2(sprt->getSprtScaleW(), sprt->getSprtScaleH());
    }

    drawPoints = points;
    for (auto &point : drawPoints)
    {
        point.x *= sprite->getSprtScaleW();
        point.y *= sprite->getSprtScaleW();
        rotatePointXY(point, point, sprite->getSprtAngle());
        point.x *= sprt->getSprtScaleW();
        point.y *= sprt->getSprtScaleW();
        rotatePointXY(point, point, sprt->getSprtAngle());
        point.x *= g_Main.getWindowScale() * 0.5f;
        point.y *= g_Main.getWindowScale() * 0.5f;
        rotatePointXY(point, point, sprt->getSprtAngle());
    }
    drawColors = colors;
    for (auto &color : drawColors)
    {
        color.RGBMix(EffectColor(sprite->getColor()));
        color.rgba.a = BYTE(DWORD(color.rgba.a) * sprite->getAlpha() >> 8);
        color.RGBMix(EffectColor(sprt->getColor()));
        color.rgba.a = BYTE(DWORD(color.rgba.a) * sprt->getAlpha() >> 8);
    }
    if (expanded)
    {
        g_Sprt->DrawCircle(pos.x, pos.y,
                           sprt->getSprtScaleW() * 112 *
                               (g_Main.getWindowScale() * 0.5f),
                           0, 8, 0x40, 0xa0000020);
    }

    g_Sprt->DrawFillPolygon(3, (Vector2 &)pos, &drawPoints.data()[0],
                            (DWORD *)&drawColors.data()[0]);
    g_Sprt->DrawFillPolygon(3, (Vector2 &)pos, &drawPoints.data()[3],
                            (DWORD *)&drawColors.data()[3]);
    g_Sprt->DrawFillPolygon(3, (Vector2 &)pos, &drawPoints.data()[6],
                            (DWORD *)&drawColors.data()[6]);
    g_Sprt->DrawFillPolygon(3, (Vector2 &)pos, &drawPoints.data()[9],
                            (DWORD *)&drawColors.data()[9]);

    float size = radius * sprt->getSprtScaleW() * sprite->getSprtScaleW() / 3;
    size *= g_Main.getWindowScale() * 0.5f;
    EffectColor shadow(0x80000000);
    shadow.rgba.a = BYTE(DWORD(shadow.rgba.a) * sprite->getAlpha() >> 8);
    if (expanded)
    {
        size *= 1.8f;
    }
    g_Sprt->DrawCircle(drawPoints[1].x + pos.x, drawPoints[1].y + pos.y,
                       selection == 3 ? size : size / 1.5f, 0, 32, shadow.Get(),
                       shadow.Get());
    g_Sprt->DrawCircle(drawPoints[4].x + pos.x, drawPoints[4].y + pos.y,
                       selection == 4 ? size : size / 1.5f, 0, 32, shadow.Get(),
                       shadow.Get());
    g_Sprt->DrawCircle(drawPoints[7].x + pos.x, drawPoints[7].y + pos.y,
                       selection == 2 ? size : size / 1.5f, 0, 32, shadow.Get(),
                       shadow.Get());
    g_Sprt->DrawCircle(drawPoints[10].x + pos.x, drawPoints[10].y + pos.y,
                       selection == 1 ? size : size / 1.5f, 0, 32, shadow.Get(),
                       shadow.Get());

    icons[2].setPosition(FVector(drawPoints[1].x + pos.x, drawPoints[1].y + pos.y, 0) /
                         (g_Main.getWindowScale() * 0.5f));
    icons[3].setPosition(FVector(drawPoints[4].x + pos.x, drawPoints[4].y + pos.y, 0) /
                         (g_Main.getWindowScale() * 0.5f));
    icons[1].setPosition(FVector(drawPoints[7].x + pos.x, drawPoints[7].y + pos.y, 0) /
                         (g_Main.getWindowScale() * 0.5f));
    icons[0].setPosition(
        FVector(drawPoints[10].x + pos.x, drawPoints[10].y + pos.y, 0) /
        (g_Main.getWindowScale() * 0.5f));
    center.setPosition(pos / (g_Main.getWindowScale() * 0.5f));
    int i = 0;
    for (auto &p : pulse)
    {
        if (p.active)
        {
            g_Sprt->DrawCircleLine(drawPoints[i * 3 + 1].x + pos.x,
                                   drawPoints[i * 3 + 1].y + pos.y, size * p.scale, 0,
                                   48, shadow.Get());
        }
        ++i;
    }
    return 0;
}

int EffectPyramidInf::ReceiveEvent(int code)
{
    base.sendInterrupt(code);
    switch (code)
    {
    case 27:
        center.sendInterrupt6();
        break;
    case 1:
        sprite->setInterpAlpha(20, 0, 0);
        remaining = 20;
        for (auto &icon : icons)
        {
            icon.sendInterrupt(code);
        }
        center.sendInterrupt(code);
        break;
    case 6:
        for (auto &icon : icons)
        {
            icon.sendInterrupt(code);
        }
        break;
    case 2:
        for (auto i : StoneSlot{})
        {
            icons[i].sendInterruptNow(
                g_Score->getSelectedStone(i, getCharaData(0)->getCharacter()) + 7);
        }
        sprite->setInterpAlpha(20, 0, 255);
        for (auto &icon : icons)
        {
            icon.sendInterrupt(code);
        }
        break;
    case 7:
    case 12:
        for (auto &icon : icons)
        {
            icon.sendInterrupt(3);
        }
        center.sendInterrupt(2);
        selection = 0;
        break;
    case 13:
        icons[0].sendInterruptNow(
            g_Score->getSelectedStone(0, getCharaData(0)->getCharacter()) + 7);
    case 8:
        icons[0].sendInterrupt(2);
        icons[1].sendInterrupt(3);
        icons[2].sendInterrupt(3);
        icons[3].sendInterrupt(3);
        center.sendInterrupt(3);
        selection = 1;
        break;
    case 14:
        icons[1].sendInterruptNow(
            g_Score->getSelectedStone(1, getCharaData(0)->getCharacter()) + 7);
    case 9:
        icons[0].sendInterrupt(3);
        icons[1].sendInterrupt(2);
        icons[2].sendInterrupt(3);
        icons[3].sendInterrupt(3);
        center.sendInterrupt(3);
        selection = 2;
        break;
    case 15:
        icons[2].sendInterruptNow(
            g_Score->getSelectedStone(2, getCharaData(0)->getCharacter()) + 7);
    case 10:
        icons[0].sendInterrupt(3);
        icons[1].sendInterrupt(3);
        icons[2].sendInterrupt(2);
        icons[3].sendInterrupt(3);
        center.sendInterrupt(3);
        selection = 3;
        break;
    case 16:
        icons[3].sendInterruptNow(
            g_Score->getSelectedStone(3, getCharaData(0)->getCharacter()) + 7);
    case 11:
        icons[0].sendInterrupt(3);
        icons[1].sendInterrupt(3);
        icons[2].sendInterrupt(3);
        icons[3].sendInterrupt(2);
        center.sendInterrupt(3);
        selection = 4;
        break;
    case 3:
        sprite->setInterpAlpha(20, 0, 96);
        for (auto &icon : icons)
        {
            icon.sendInterrupt(code);
        }
        break;
    case 17:
        expanded = true;
        center.setErase();
        base.setErase();
        base = getUpgradeMenu()->getSprtGroup()->sprtNewFront("stone", 4,
                                                              FVector(0, 0, 0));
        for (auto &icon : icons)
        {
            icon.setErase();
            icon = getUpgradeMenu()->getSprtGroup()->sprtNewFront("stone", 5,
                                                                  FVector(0, 0, 0));
        }
        for (auto i : StoneSlot{})
        {
            if (!getCharaData(0)->isEnabled(i))
            {
                icons[i].sendInterruptNowVariant(getCharaData(0)->getStone(i));
            }
            else
            {
                icons[i].sendInterruptNowVariant(getCharaData(0)->getStone(i) + 10);
            }
        }
        break;
    }
    return 0;
}

int NewPyramid(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectPyramidInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
