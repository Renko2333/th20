#include "core/stdafx.h"
#include "card.h"
#include "background.h"
#include "bomb.h"
#include "enemy.h"
#include "field.h"
#include "front.h"
#include "gallery.h"
#include "player.h"
#include "ascii.h"
#include "score.h"
#include "game.h"
#include "replay.h"
#include "../core/sound.h"
#include <cmath>

int g_CardDifficulty[CARD_COUNT] =
{
    0,  // 0
    1,  // 1
    2,  // 2
    3,  // 3
    0,  // 4
    1,  // 5
    2,  // 6
    3,  // 7
    0,  // 8
    1,  // 9
    2,  // 10
    3,  // 11
    0,  // 12
    1,  // 13
    2,  // 14
    3,  // 15
    0,  // 16
    1,  // 17
    2,  // 18
    3,  // 19
    0,  // 20
    1,  // 21
    2,  // 22
    3,  // 23
    0,  // 24
    1,  // 25
    2,  // 26
    3,  // 27
    0,  // 28
    1,  // 29
    2,  // 30
    3,  // 31
    0,  // 32
    1,  // 33
    2,  // 34
    3,  // 35
    0,  // 36
    1,  // 37
    2,  // 38
    3,  // 39
    0,  // 40
    1,  // 41
    2,  // 42
    3,  // 43
    0,  // 44
    1,  // 45
    2,  // 46
    3,  // 47
    0,  // 48
    1,  // 49
    2,  // 50
    3,  // 51
    0,  // 52
    1,  // 53
    2,  // 54
    3,  // 55
    0,  // 56
    1,  // 57
    2,  // 58
    3,  // 59
    0,  // 60
    1,  // 61
    2,  // 62
    3,  // 63
    0,  // 64
    1,  // 65
    2,  // 66
    3,  // 67
    0,  // 68
    1,  // 69
    2,  // 70
    3,  // 71
    0,  // 72
    1,  // 73
    2,  // 74
    3,  // 75
    0,  // 76
    1,  // 77
    2,  // 78
    3,  // 79
    0,  // 80
    1,  // 81
    2,  // 82
    3,  // 83
    0,  // 84
    1,  // 85
    2,  // 86
    3,  // 87
    0,  // 88
    1,  // 89
    2,  // 90
    3,  // 91
    0,  // 92
    1,  // 93
    2,  // 94
    3,  // 95
    0,  // 96
    1,  // 97
    2,  // 98
    3,  // 99
    4,  // 100
    4,  // 101
    4,  // 102
    4,  // 103
    4,  // 104
    4,  // 105
    4,  // 106
    4,  // 107
    4,  // 108
    4,  // 109
    4,  // 110
    4,  // 111
    4,  // 112
};

// Seven stages are selected. The table has space for an eighth row.
int g_PracticeCards[8][MAX_CARD_GROUPS][CARD_GROUP_SIZE] =
{
    {
        {
            0,
            1,
            2,
            3,
            -1,
        },
        {
            4,
            5,
            6,
            7,
            -1,
        },
        {
            8,
            9,
            10,
            11,
            -1,
        },
    },
    {
        {
            12,
            13,
            14,
            15,
            -1,
        },
        {
            16,
            17,
            18,
            19,
            -1,
        },
        {
            20,
            21,
            22,
            23,
            -1,
        },
    },
    {
        {
            24,
            25,
            26,
            27,
            -1,
        },
        {
            28,
            29,
            30,
            31,
            -1,
        },
        {
            32,
            33,
            34,
            35,
            -1,
        },
        {
            36,
            37,
            38,
            39,
            -1,
        },
    },
    {
        {
            40,
            41,
            42,
            43,
            -1,
        },
        {
            44,
            45,
            46,
            47,
            -1,
        },
        {
            48,
            49,
            50,
            51,
            -1,
        },
        {
            52,
            53,
            54,
            55,
            -1,
        },
    },
    {
        {
            56,
            57,
            58,
            59,
            -1,
        },
        {
            60,
            61,
            62,
            63,
            -1,
        },
        {
            64,
            65,
            66,
            67,
            -1,
        },
        {
            68,
            69,
            70,
            71,
            -1,
        },
    },
    {
        {
            72,
            73,
            74,
            75,
            -1,
        },
        {
            76,
            77,
            78,
            79,
            -1,
        },
        {
            80,
            81,
            82,
            83,
            -1,
        },
        {
            84,
            85,
            86,
            87,
            -1,
        },
        {
            88,
            89,
            90,
            91,
            -1,
        },
        {
            92,
            93,
            94,
            95,
            -1,
        },
        {
            96,
            97,
            98,
            99,
            -1,
        },
    },
    {
        {
            100,
            -1,
        },
        {
            101,
            -1,
        },
        {
            102,
            -1,
        },
        {
            103,
            -1,
        },
        {
            104,
            -1,
        },
        {
            105,
            -1,
        },
        {
            106,
            -1,
        },
        {
            107,
            -1,
        },
        {
            108,
            -1,
        },
        {
            109,
            -1,
        },
        {
            110,
            -1,
        },
        {
            111,
            -1,
        },
        {
            112,
            -1,
        },
    },
};

// Only 88 stage numbers are present. The exact array bound is uncertain.
unsigned char g_CardStage[CARD_COUNT] =
{
    1,  // 0
    1,  // 1
    1,  // 2
    1,  // 3
    1,  // 4
    1,  // 5
    1,  // 6
    1,  // 7
    2,  // 8
    2,  // 9
    2,  // 10
    2,  // 11
    2,  // 12
    2,  // 13
    2,  // 14
    2,  // 15
    2,  // 16
    2,  // 17
    2,  // 18
    2,  // 19
    3,  // 20
    3,  // 21
    3,  // 22
    3,  // 23
    3,  // 24
    3,  // 25
    3,  // 26
    3,  // 27
    3,  // 28
    3,  // 29
    3,  // 30
    3,  // 31
    4,  // 32
    4,  // 33
    4,  // 34
    4,  // 35
    4,  // 36
    4,  // 37
    4,  // 38
    4,  // 39
    4,  // 40
    4,  // 41
    4,  // 42
    4,  // 43
    4,  // 44
    4,  // 45
    4,  // 46
    4,  // 47
    5,  // 48
    5,  // 49
    5,  // 50
    5,  // 51
    5,  // 52
    5,  // 53
    5,  // 54
    5,  // 55
    5,  // 56
    5,  // 57
    5,  // 58
    5,  // 59
    5,  // 60
    5,  // 61
    5,  // 62
    5,  // 63
    6,  // 64
    6,  // 65
    6,  // 66
    6,  // 67
    6,  // 68
    6,  // 69
    6,  // 70
    6,  // 71
    6,  // 72
    6,  // 73
    6,  // 74
    6,  // 75
    6,  // 76
    6,  // 77
    6,  // 78
    6,  // 79
    6,  // 80
    6,  // 81
    6,  // 82
    6,  // 83
    6,  // 84
    6,  // 85
    6,  // 86
    6,  // 87
};

int getCardCount(int difficulty)
{
    int count = 0;
    for (int i = 0; i < CARD_COUNT; ++i)
    {
        if (g_CardDifficulty[i] == difficulty)
        {
            ++count;
        }
    }
    return count;
}

CardInf::CardInf() noexcept
{
    DebugPrint("initialize CardInf\n");
}

CardInf::~CardInf()
{
    parts[0].setErase();
    parts[1].setErase();
    parts[2].setErase();
    DebugPrint("shutdown CardInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
}

int CardInf::Init(int index)
{
    setSlot(index);
    g_GameData.GetSlot(index)->SetCard(this);

    calc = createCalcFuncStop(40, calcFunc, this);
    draw = createDrawFuncStop(12, drawFunc, this);
    timer = 0;
    return 0;
}

int CardInf::calcFunc(void *p)
{
    return static_cast<CardInf *>(p)->Calc();
}

int CardInf::drawFunc(void *p)
{
    return static_cast<CardInf *>(p)->Draw();
}

int CardInf::Calc()
{
    if (flags.running)
    {
        ++state8c;
        if (timer >= 60 && !flags.keepBackground)
        {
            g_BackGround->Invisible();
        }
        if (timer >= 300 && !flags.fixedValue)
        {
            value -= (initialValue - initialValue / 3) / (duration - 300);
            value -= value % 10;
        }
        timer++;
        if (timer >= 120)
        {
            if (!flags.dimmed)
            {
                if ((!isUnder() && slot->getPlayer()->getPosition().y < 96) ||
                    (isUnder() && slot->getPlayer()->getPosition().y > FIELD_HEIGHT - 96))
                {
                    for (int i = 0; i < 3; ++i)
                    {
                        parts[i].sendInterrupt(3);
                    }
                    flags.dimmed = 1;
                }
            }
            else
            {
                if ((!flags.bottom && slot->getPlayer()->getPosition().y > 128) ||
                    (flags.bottom && slot->getPlayer()->getPosition().y < FIELD_HEIGHT - 128))
                {
                    for (int i = 0; i < 3; ++i)
                    {
                        parts[i].sendInterrupt(2);
                    }
                    flags.dimmed = 0;
                }
            }
        }
        if (slot->getEnemy()->getBoss(0))
        {
            position += (slot->getEnemy()->getBoss(0)->getPosition() - position) * .05f;
        }
        bonus.setOrigin(position);
        if (flags.bombActive && !slot->getBombInf()->isActive())
        {
            flags.bombActive = 0;
        }
    }
    return FUNC_NEXT;
}

void CardInf::ResetBonus()
{
    if (isActive())
    {
        if (isBonusTime())
        {
            value = 0;
            flags.eligible = 0;
            flags.bombActive = 0;
        }
        else if (slot->getBombInf()->isActive())
        {
            flags.bombActive = 1;
        }
    }
}

void CardInf::CalcTime()
{
    if (flags.running)
    {
        if (!flags.timing)
        {
            start = g_Main.getTime();
            flags.timing = 1;
        }
    }
    else if (flags.timing)
    {
        state90 = state8c;
        elapsed = g_Main.getTime() - start;
        double remainder = fmod(elapsed, 0.0167);
        elapsed -= remainder;
        if (remainder >= 0.0167 / 2)
        {
            elapsed += 0.0167;
        }
        int seconds = int(floor(elapsed));
        if (seconds >= 1000)
        {
            seconds = 999;
        }
        int fraction = int((elapsed - floor(elapsed)) * 100);
        setCardTime(seconds, fraction);
        elapsed = 0;
        flags.timing = 0;
        if (g_Game->isReplay() == 0)
        {
            g_Replay->getRecord(g_GameData.getStage())->cardTimes[sequence] = resultTime;
        }
        else
        {
            resultTime = g_Replay->getStage(g_GameData.getStage())->cardTimes[sequence];
            if (checkTime())
            {
                setCardTime(999, 99);
            }
        }
        ++sequence;
    }
}

CardInf *startCard(int index)
{
    auto card = NEW_OBJECT(CardInf);
    if (!card)
    {
        return nullptr;
    }
    if (card->Init(index))
    {
        goto error;
    }
    return card;
error:
    if (card)
    {
        DELETE_OBJECT(card);
    }
    return nullptr;
}

void CalcTimeAll()
{
    if (getCard(0))
    {
        getCard(0)->CalcTime();
    }
}

int CardInf::Draw()
{
    if (flags.running)
    {
        if (auto sprite = parts[2].getSprt())
        {
            g_Ascii->setStyle(2);
            g_Ascii->setLayer(2);
            g_Ascii->setAlpha(sprite->getRGB().a);
            if (flags.eligible)
            {
                FVector pos(266, 37, 0);
                g_Ascii->PrintfFast(pos, value, 8, ' ');
            }
            else
            {
                FVector pos(282, 37, 0);
                g_Ascii->PrintfFast(pos, "$");
            }
            FVector pos(360, 37, 0);
            int type = g_GameData.isSpellPractice() ? 1 : 0;
            if (g_Score->getPlayerTable()->cards[number].captures[type] >= 100)
            {
                g_Ascii->PrintfFast(pos, "MASTER");
            }
            else if (g_Score->getPlayerTable()->cards[number].attempts[type] >= 100)
            {
                g_Ascii->Printf(pos, "%.2d/99+",
                                g_Score->getPlayerTable()->cards[number].captures[type]);
            }
            else
            {
                g_Ascii->Printf(pos, "%.2d/%.2d",
                                g_Score->getPlayerTable()->cards[number].captures[type],
                                g_Score->getPlayerTable()->cards[number].attempts[type]);
            }
            g_Ascii->setStyle(0);
            g_Ascii->setLayer(0);
            g_Ascii->setAlpha(255);
        }
    }
    return FUNC_NEXT;
}

void CardInf::End()
{
    if (!flags.running)
    {
        return;
    }
    g_BackGround->Visible();
    parts[0].sendInterrupt1();
    parts[1].sendInterrupt1();
    parts[2].sendInterrupt1();
    flags.running = 0;
    label.setErase();
    flags.bombActive = 0;
    g_Front->setSpellCardEnd();
    bonus.setErase();
    if (flags.eligible)
    {
        g_GameData.addScore(value);
        g_Front->startBonus(FrontInf::CardCaptured, value);
        if (!g_Replay->isPlaying())
        {
            int n = g_GameData.isSpellPractice() ? 1 : 0;
            g_Score->getPlayerTable()->cards[number].addCapture(n);
            g_Score->getCurrent()->cards[number].addCapture(n);
            n = 0;
            for (int i = 0; i < CARD_COUNT; ++i)
            {
                if (g_Score->getCurrent()->cards[i].captures[0] ||
                    g_Score->getCurrent()->cards[i].captures[1])
                {
                    ++n;
                }
            }
            if (n >= CARD_COUNT)
            {
                startTrophy(TROPHY_ALL_CARDS);
            }
        }
        g_Sound.Play(46, 0);
    }
    else
    {
        g_Front->startBonus(FrontInf::CardFailed, 0);
    }
    if (isTimeOver())
    {
        g_Sound.Play(69, 0);
    }
}

void CardInf::Start(int id, char *title, int frames, int actor)
{
    timer = 0;
    number = id;
    strcpy_s(name, 64, title);
    flags.running = 1;
    flags.eligible = 1;
    flags.fixedValue = 0;
    flags.bit4 = 0;
    flags.keepBackground = 1;
    resetTimeOver();
    if (!g_Replay->isPlaying())
    {
        int type = g_GameData.isSpellPractice() ? 1 : 0;
        strcpy_s(g_Score->getPlayerTable()->cards[id].name, 192, title);
        g_Score->getPlayerTable()->cards[id].addTry(type);
        strcpy_s(g_Score->getCurrent()->cards[id].name, 192, title);
        g_Score->getCurrent()->cards[id].addTry(type);
    }
    g_Front->setSpellCard();
    flags.bombActive = 0;
    if (getBombInf(0)->isActive())
    {
        flags.bombActive = 1;
    }
    state8c = 1;
    flags.timing = 0;
    parts[0] = g_Ascii->getSprtGroup()->sprtNew(nullptr, 0);
    parts[1] = g_Ascii->getScreenGroup()->sprtNew("text", player + 22);
    parts[2] = g_Ascii->getSprtGroup()->sprtNew(nullptr, 1);
    std::pmr::string text(title);
    g_Ascii->addTask([this, text, sprite = parts[1].getSprt()]() {
        g_Sprt->TextRight(
            sprite, 0xffffff, 0xff000000, 4, 0, nullptr, [this]() { parts[1].sendInterruptNow4(); },
            text.c_str());
    });
    g_Sound.Play(33, 0);
    bonus = slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect", 6);
    if (slot->getEnemy()->getBoss(0))
    {
        position = slot->getEnemy()->getBoss(0)->getPosition();
    }
    else
    {
        position = {0, 0, 0};
    }
    bonus.setOrigin(position);
    bonus.getChild(4, 0)->getParams().i2 = frames;
    bonus.getChild(5, 0)->getParams().i2 = frames;
    duration = frames;
    int points[] = {500000, 1000000, 1500000, 2000000, 1000000};
    int total = g_GameData.getStage() * points[g_GameData.getDifficulty()];
    value = total;
    initialValue = total;
    if (initialValue >= 1000000000)
    {
        initialValue = 999999999;
    }
    slot->getEffect()->getSprtGroup(EffectInf::MainGroup)->sprtNew("effect", 13);
    int index = actor;
    int variant = id >= 88 && id <= 92 ? 1 : 0;
    if (g_Stage->actors[index].spell[variant][0] >= 0)
    {
        label = getEnemy(0)
                    ->getSprtGroup(g_Stage->actors[index].spell[variant][0])
                    ->sprtNew(nullptr, g_Stage->actors[index].spell[variant][1]);
    }
    setBackground(g_Stage->actors[index].spell[variant][2]);
    if (g_Stage->actors[actor].animation[0] != -1)
    {
        getEnemy(0)
            ->getSprtGroup(g_Stage->actors[actor].animation[0])
            ->sprtNew(nullptr, g_Stage->actors[actor].animation[1]);
    }
}

void endCard(int index)
{
    g_GameData.GetSlot(index)->deleteCard();
}
