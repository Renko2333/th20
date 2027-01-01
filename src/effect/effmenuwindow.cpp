#include "core/stdafx.h"
#include "../core/sprtlib.h"
#include "factory.h"
#include "../core/main.h"

class EffectMenuWindowInf : public SprtFuncBaseInf
{
  public:
    FVector destination;
    FVector size;
    EffectColor color;
    int state24 = 0;
    CTimer elapsed;
    CTimer remaining;

    EffectMenuWindowInf(SprtInf *sprite) : SprtFuncBaseInf(sprite)
    {
    }
    int Init(EffectParam *param, int player);
    int Calc() override;
    int Draw() override;
    int ReceiveEvent(int code) override;
};

int EffectMenuWindowInf::Init(EffectParam *param, int)
{
    destination = param->position;
    size = param->offset;
    color = param->color;
    elapsed = 0;
    sprite->setPriority(LAYER_HUD_MENU1);
    sprite->setScaleMode(2);
    return 0;
}

int EffectMenuWindowInf::Calc()
{
    if (remaining > 0)
    {
        remaining--;
        if (remaining <= 0)
        {
            return -1;
        }
    }
    elapsed++;
    return 0;
}

int EffectMenuWindowInf::Draw()
{
    float w =
        size.x * sprite->getSprtScaleW() * (g_Main.getWindowScale() * 0.5f);
    float h =
        size.y * sprite->getSprtScaleH() * (g_Main.getWindowScale() * 0.5f);
    FVector pos;
    g_Sprt->setBlendMode(sprite);
    sprite->getScreenVector(pos);
    g_Sprt
        ->DrawBoxRound(pos.x, pos.y, w, h, 8, 0, 64, color.Get(), color.Get());
    g_Sprt->DrawBoxRoundRing(pos.x,
                             pos.y,
                             w - 8,
                             h - 8,
                             8,
                             6,
                             0,
                             32,
                             0xff808080,
                             0xffc0c0c0);
    return 0;
}

int EffectMenuWindowInf::ReceiveEvent(int code)
{
    switch (code)
    {
    case 1:
        sprite->setInterpScale(
            20,
            4,
            {sprite->getSprtScaleW(), sprite->getSprtScaleH()},
            {0, 0});
        sprite->setInterpPosition(20, 4, sprite->getPosition(), destination);
        remaining = 20;
        break;
    }
    return 0;
}

int NewMenuWindow(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectMenuWindowInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}
