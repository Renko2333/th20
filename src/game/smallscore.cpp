#include "core/stdafx.h"
#include "smallscore.h"
#include "ascii.h"
#include "player.h"
#include "mother.h"
#include "../core/debug.h"

static int nextBonus;

SmallScoreInf::SmallScoreInf() noexcept
{
    DebugPrint("initialize SmallScoreInf\n");
}

SmallScoreInf::~SmallScoreInf()
{
    DebugPrint("shutdown SmallScoreInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
}

int SmallScoreInf::Init(int index)
{
    group = g_Ascii->group;
    calc = createCalcFuncStop(25, calcFunc, this);
    draw = createDrawFuncStop(51, drawFunc, this);
    group->initSpriteData(&sprite, 289);
    sprite.flags.origin = 2;
    sprite.flags.scaleMode = 3;
    setSlot(index);
    g_GameData.GetSlot(index)->SetSmallScore(this);
    return 0;
}

void SmallScoreInf::NewBonus(const FVector &pos, int value, float multiplier,
                             DWORD color)
{
    if (nextBonus >= 5)
        nextBonus = 0;
    auto entry = &scores[13 + nextBonus];
    entry->active = true;
    entry->bonus = value;
    entry->multiplier = multiplier;
    entry->color = color;
    entry->time = 0;
    entry->position = pos;
    ++nextBonus;
}

void endSmallScore(int player)
{
    g_GameData.GetSlot(player)->deleteSmallScore();
}

SmallScoreInf *startSmallScore(int player)
{
    auto score = NEW_OBJECT(SmallScoreInf);
    if (!score)
        return nullptr;
    if (score->Init(player))
        goto error;
    return score;
error:
    if (score) {
        DELETE_OBJECT(score);
    }
    return nullptr;
}

void SmallScoreInf::New(const FVector &pos, int value, DWORD color)
{
    if (next >= 10)
        next = 0;
    auto entry = &scores[next];
    entry->active = true;
    int n = 0;
    if (value >= 0) {
        while (value) {
            entry->digits[n++] = value%10;
            value /= 10;
        }
    } else
        entry->digits[n++] = 10;
    if (!n)
        entry->digits[n++] = 0;
    entry->count = BYTE(n);
    entry->color = color;
    entry->time = 0;
    entry->position = pos;
    entry->speed = 1;
    ++next;
}

int SmallScoreInf::calcFunc(void *p)
{
    return static_cast<SmallScoreInf *>(p)->Calc();
}

int SmallScoreInf::drawFunc(void *p)
{
    return static_cast<SmallScoreInf *>(p)->Draw();
}

int SmallScoreInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    auto entry = scores;
    for (int i = 0; i < 13; ++i, ++entry) {
        if (!entry->active)
            continue;
        entry->position.y -= entry->speed*g_GameSpeed.Get();
        entry->speed *= .95f;
        entry->time++;
        if (entry->time > 60)
            entry->active = false;
    }
    for (int i = 0; i < 5; ++i, ++entry) {
        if (!entry->active)
            continue;
        entry->time++;
        if (entry->time > 60) {
            int alpha = (entry->color&0xff000000)>>24;
            alpha -= 4;
            if (alpha <= 0)
                entry->active = false;
            else
                entry->color = (alpha<<24)|(entry->color & 0xffffff);
        }
    }
    return FUNC_NEXT;
}

int SmallScoreInf::Draw()
{
    g_Sprt->setCamera(LAYER_INGAME_HUD_SCORE,player);
    auto entry = scores;
    FVector pos;
    if (!g_Mother.isDisableFog())
        g_Mother.setModeFogOff();
    int i;
    for (i = 0; i < 13; ++i, ++entry) {
        if (!entry->active)
            continue;
        float spacing;
        if (entry->time < 8)
            spacing = 8/entry->time.GetFloat();
        else
            spacing = 8;
        sprite.setOriginX(entry->position.x-entry->count*spacing/2);
        sprite.setOriginY(entry->position.y);
        sprite.setColor(entry->color);
        float dx = slot->getPlayer()->getPosition().x-entry->position.x;
        float dy = slot->getPlayer()->getPosition().y-entry->position.y;
        int alpha = int(dx*dx+dy*dy);
        if (alpha > 128*128)
            alpha = 255;
        else if (alpha > 64*64)
            alpha = (alpha-64*64)*128/(128*128-64*64)+128;
        else
            alpha = 128;
        BYTE *digit = &entry->digits[entry->count-1];
        for (int n = entry->count; n > 0; --n) {
            if (entry->time < 52-n*2 || *digit == 10) {
                sprite.setTile(289+*digit);
                sprite.setRGBA_A(BYTE(alpha));
            } else if (entry->time < 56-n*2) {
                sprite.setTile(300+*digit);
                sprite.setRGBA_A(BYTE(alpha));
            } else if (entry->time < 60-n*2) {
                sprite.setTile(310+*digit);
                sprite.setRGBA_A(BYTE(alpha));
            } else
                goto advance;
            sprite.setSpan(sprite.getTileData()->width);
            g_Sprt->draw2D(&sprite);
advance:
            sprite.getOrigin().x += spacing;
            --digit;
        }
    }
    for (i = 0; i < 5; ++i, ++entry) {
        if (!entry->active)
            continue;
        g_Ascii->setStyle(2);
        g_Ascii->setLayer(2);
        g_Ascii->setColor(entry->color);
        g_Ascii->setAnchor(0,0);
        pos = entry->position;
        pos.x += 192.f+32;
        pos.y += 16;
        if (entry->bonus >= 0) {
            g_Ascii->Printf(pos,"BONUS %.1f",entry->multiplier);
            pos.y += 11;
            g_Ascii->Printf(pos,"%d",entry->bonus);
        } else
            g_Ascii->Printf(pos,"NO BONUS");
        g_Ascii->setColor(0xffffffff);
        g_Ascii->setLayer(0);
        g_Ascii->setStyle(0);
        g_Ascii->setAnchor(1,1);
    }
    return FUNC_NEXT;
}
