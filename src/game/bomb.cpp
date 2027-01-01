#include "core/stdafx.h"
#include "bomb.h"
#include "card.h"
#include "enemy.h"
#include "front.h"
#include "player.h"
#include "../core/debug.h"

BombFactory g_BombTable[CHARACTER_COUNT] = {startBombReimuA,startBombMarisaA};

BombInf::BombInf() noexcept
{
    DebugPrint("initialize BombInf \n");
}

BombBaseInf::~BombBaseInf()
{
    sprite.setErase();
    effect.setErase();
    getBombInf(0)->base = nullptr;
    getBombInf(0)->state = 0;
}

BombInf::~BombInf()
{
    DebugPrint("shutdown BombInf \n");
    DELETE_OBJECT(base);
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
}

int BombInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    if (base) {
        if (isActive())
            getEnemy(0)->markBomb();
        if (base->Calc())
            StopAttack();
    }
    timer++;
    return FUNC_NEXT;
}

int BombInf::Draw()
{
    if (base)
        base->Draw();
    return FUNC_NEXT;
}

int BombInf::Hit(const FVector &pos, const Vector2 *size)
{
    if (base)
        base->Hit(pos,size);
    return 0;
}

int BombBaseInf::Init(int index)
{
    setSlot(index);
    time = 0;
    hit = 0;
    slot->getCard()->ResetBonus();
    slot->getEnemy()->addBomb(1);
    move = slot->getPlayer()->getPosition();
    return 0;
}

int BombInf::Init(int index)
{
    calc = createCalcFunc(33,calcFunc,this);
    draw = createDrawFunc(44,drawFunc,this);
    timer = 0;
    base = nullptr;
    setSlot(index);
    return 0;
}

void endBomb(int index)
{
    g_GameData.GetSlot(index)->deleteBomb();
}

BombInf *startBomb(int index)
{
    auto bomb = NEW_OBJECT(BombInf);
    if (!bomb)
        return nullptr;
    if (bomb->Init(index))
        goto error;
    g_GameData.GetSlot(index)->setBomb(bomb);
    return bomb;
error:
    if (bomb) {
        DELETE_OBJECT(bomb);
    }
    return nullptr;
}

int BombInf::Start()
{
    DELETE_OBJECT(base);
    base = g_BombTable[slot->getData()->getCharacter()](player);
    base->Init(player);
    state = 1;
    timer = 0;
    slot->getData()->useBomb();
    getCharaData(0)->addStonePower(-200);
    return 0;
}

int BombInf::StopAttack()
{
    return base ? base->StopAttack() : 0;
}

int BombInf::calcFunc(void *p) { return static_cast<BombInf *>(p)->Calc(); }
int BombInf::drawFunc(void *p) { return static_cast<BombInf *>(p)->Draw(); }

bool BombInf::isAble()
{
    return slot->getData()->getBombCount() > 0 && !isActive() && g_Front && !g_Front->isMessage() &&
        slot->getEnemy() && slot->getEnemy()->getEnemyCount();
}
