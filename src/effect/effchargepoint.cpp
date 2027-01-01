#include "core/stdafx.h"
#include "effchargepoint.h"
#include "factory.h"
#include "../core/random.h"
#include "../game/playdata.h"

int EffectChargePointInf::Init(EffectParam *, int)
{
    timer = 0;
    return 0;
}

int EffectChargePointInf::Finish()
{
    for (int i = 0; i < Count; ++i)
    {
        auto part = particles[i].getSprt();
        if (!part)
        {
            continue;
        }
        part->setEraseFlag();
    }
    return 0;
}

int EffectChargePointInf::ReceiveEvent(int n)
{
    switch (n)
    {
    case 1:
        timer += 300;
        break;
    }
    return 0;
}

int NewChargePoint(SprtInf *sprite, void *arg, int player)
{
    auto effect = NEW_OBJECT(EffectChargePointInf, sprite);
    return effect->Init((EffectParam *)arg, player);
}

int EffectChargePointInf::Calc()
{
    SprtInf *part;
    FVector begin, end, v0, v1, delta;
    int count = 0;
    int player = 0;
    FVector origin = sprite->getOrigin();
    center = origin;
    farPoint = origin;
    bend = origin;
    setSpeedXY(delta, sprite->getSprtAngle(), 300);
    delta.z = 0;
    farPoint += delta;
    setSpeedXY(delta, sprite->getSprtAngle() + sprite->getParams().z, 150);
    delta.z = 0;
    bend += delta;

    if (timer.Passed() && timer < Frames) {
        int base = timer * PerFrame;
        particles[base] = getEffect(player)->getSprtGroup(EffectInf::MainGroup)->startPlayerSprt("effect", 149, nullptr, 0, player);
        particles[base + 1] = getEffect(player)->getSprtGroup(EffectInf::MainGroup)->startPlayerSprt("effect", 149, nullptr, 0, player);
        particles[base + 2] = getEffect(player)->getSprtGroup(EffectInf::MainGroup)->startPlayerSprt("effect", 149, nullptr, 0, player);
        particles[base + 3] = getEffect(player)->getSprtGroup(EffectInf::MainGroup)->startPlayerSprt("effect", 150, nullptr, 0, player);
        SprtTint tint{sprite->getRGB().value};
        part = particles[base].getSprt();
        if (part) {
            part->setColor(tint.value);
            part->getParams().i0 = sprite->getParams().i0;
        }
        part = particles[base + 1].getSprt();
        if (part) {
            part->setColor(tint.value);
            part->getParams().i0 = sprite->getParams().i0;
        }
        part = particles[base + 2].getSprt();
        if (part) {
            part->setColor(tint.value);
            part->getParams().i0 = sprite->getParams().i0;
        }
        tint.r = BYTE(300 - tint.r);
        tint.g = BYTE(300 - tint.g);
        tint.b = BYTE(300 - tint.b);
        part = particles[base + 3].getSprt();
        if (part) {
            part->setColor(tint.value);
            part->getParams().i0 = sprite->getParams().i0;
        }
    }

    for (int i = 0; i < Count; ++i) {
        part = particles[i].getSprt();
        if (!part)
            continue;
        part->setAnimSpeed(sprite->getAnimSpeed());
        if (phase[i] == Start) {
            begin = farPoint;
            setSpeedXY(delta, g_EffectRandom.GetRandAngle(), g_EffectRandom.GetRandFloat() * 150);
            delta.z = 0;
            begin += delta;
            end = bend;
            setSpeedXY(delta, g_EffectRandom.GetRandAngle(), g_EffectRandom.GetRandFloat() * 50);
            delta.z = 0;
            end += delta;

            delta = end - begin;
            GetNormal(&v1, &delta);
            delta = center - end;
            GetNormal(&v0, &delta);
            v1 += v0;
            GetNormalScale(&v1, &v1, g_EffectRandom.GetRandFloat() * 200 + 200);
            delta = end - begin;
            GetNormalScale(&v0, &delta, g_EffectRandom.GetRandFloat() * 100 + 100);
            part->setInterpCurve(sprite->getParams().i0, begin, v0, end, v1);
            midpoint[i] = end;
            tangent[i] = v1;
            phase[i] = ToBend;
        }
        else if (part->getAge() >= sprite->getParams().i0 + 1 && phase[i] == ToBend) {
            end = sprite->getOrigin();
            setSpeedXY(delta, g_EffectRandom.GetRandAngle(), g_EffectRandom.GetRandFloat() * 20);
            delta.z = 0;
            end += delta;
            setSpeedXY(v0, g_EffectRandom.GetRandAngle(), g_EffectRandom.GetRandFloat() * 20);
            v0.z = 0;
            part->setInterpCurve(sprite->getParams().i0, midpoint[i], tangent[i], end, v0);
            phase[i] = ToCenter;
        }
        ++count;
    }
    if (!count)
        return -1;
    timer++;
    return 0;
}
