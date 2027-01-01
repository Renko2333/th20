#include "core/stdafx.h"
#include "stonemenu.h"
#include "ascii.h"
#include "score.h"
#include "stoneenemy.h"
#include "weaponstone.h"
#include "../core/pad.h"
#include "../core/sound.h"
#include "playdata.h"
#include "stone.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include "../core/main.h"
#include <algorithm>
#include <array>
#include <sstream>
#include <string_view>

static StoneMenuInf *g_StoneMenu;

static constexpr std::string_view stoneKeys[StoneMenuInf::TextEntries] =
{
    "REIMU_MAIN_RED",
    "REIMU_WIDE_RED",
    "REIMU_NARROW_RED",
    "REIMU_SUB_RED",

    "REIMU_MAIN_RED2",
    "REIMU_WIDE_RED2",
    "REIMU_NARROW_RED2",
    "REIMU_SUB_RED2",

    "REIMU_MAIN_BLUE",
    "REIMU_WIDE_BLUE",
    "REIMU_NARROW_BLUE",
    "REIMU_SUB_BLUE",

    "REIMU_MAIN_BLUE2",
    "REIMU_WIDE_BLUE2",
    "REIMU_NARROW_BLUE2",
    "REIMU_SUB_BLUE2",

    "REIMU_MAIN_YELLOW",
    "REIMU_WIDE_YELLOW",
    "REIMU_NARROW_YELLOW",
    "REIMU_SUB_YELLOW",

    "REIMU_MAIN_YELLOW2",
    "REIMU_WIDE_YELLOW2",
    "REIMU_NARROW_YELLOW2",
    "REIMU_SUB_YELLOW2",

    "REIMU_MAIN_GREEN",
    "REIMU_WIDE_GREEN",
    "REIMU_NARROW_GREEN",
    "REIMU_SUB_GREEN",

    "REIMU_MAIN_GREEN2",
    "REIMU_WIDE_GREEN2",
    "REIMU_NARROW_GREEN2",
    "REIMU_SUB_GREEN2",

    "REIMU_MAIN_COMMON",
    "REIMU_WIDE_COMMON",
    "REIMU_NARROW_COMMON",
    "REIMU_SUB_COMMON",

    "MARISA_MAIN_RED",
    "MARISA_WIDE_RED",
    "MARISA_NARROW_RED",
    "MARISA_SUB_RED",

    "MARISA_MAIN_RED2",
    "MARISA_WIDE_RED2",
    "MARISA_NARROW_RED2",
    "MARISA_SUB_RED2",

    "MARISA_MAIN_BLUE",
    "MARISA_WIDE_BLUE",
    "MARISA_NARROW_BLUE",
    "MARISA_SUB_BLUE",

    "MARISA_MAIN_BLUE2",
    "MARISA_WIDE_BLUE2",
    "MARISA_NARROW_BLUE2",
    "MARISA_SUB_BLUE2",

    "MARISA_MAIN_YELLOW",
    "MARISA_WIDE_YELLOW",
    "MARISA_NARROW_YELLOW",
    "MARISA_SUB_YELLOW",

    "MARISA_MAIN_YELLOW2",
    "MARISA_WIDE_YELLOW2",
    "MARISA_NARROW_YELLOW2",
    "MARISA_SUB_YELLOW2",

    "MARISA_MAIN_GREEN",
    "MARISA_WIDE_GREEN",
    "MARISA_NARROW_GREEN",
    "MARISA_SUB_GREEN",

    "MARISA_MAIN_GREEN2",
    "MARISA_WIDE_GREEN2",
    "MARISA_NARROW_GREEN2",
    "MARISA_SUB_GREEN2",

    "MARISA_MAIN_COMMON",
    "MARISA_WIDE_COMMON",
    "MARISA_NARROW_COMMON",
    "MARISA_SUB_COMMON",

    "REIMU_MAIN_RED_EX",
    "REIMU_MAIN_RED2_EX",
    "REIMU_MAIN_BLUE_EX",
    "REIMU_MAIN_BLUE2_EX",

    "REIMU_MAIN_YELLOW_EX",
    "REIMU_MAIN_YELLOW2_EX",
    "REIMU_MAIN_GREEN_EX",
    "REIMU_MAIN_GREEN2_EX",

    "MARISA_MAIN_RED_EX",
    "MARISA_MAIN_RED2_EX",
    "MARISA_MAIN_BLUE_EX",
    "MARISA_MAIN_BLUE2_EX",

    "MARISA_MAIN_YELLOW_EX",
    "MARISA_MAIN_YELLOW2_EX",
    "MARISA_MAIN_GREEN_EX",
    "MARISA_MAIN_GREEN2_EX",
};

static constexpr DWORD stoneTint[] =
{
    0xffff0000,
    0xffff0000,
    0xff0000ff,
    0xff0000ff,
    0xffffff00,
    0xffffff00,
    0xff00c000,
    0xff00c000,
    0xff808080
};

int StoneMenuInf::Init(int index)
{
    DebugPrint("initialize StoneMenuInf\n");
    setSlot(index);
    g_Sprt->setFieldIndex(index);
    if (!(group = g_Sprt->readAnim(SPRT_GROUP_STONE, "stone.anm")))
    {
        g_Log.addLog("データが壊れています\r\n");
        return -1;
    }
    calc = createCalcFunc(27, calcFunc, this);
    draw = createDrawFunc(55, drawFunc, this);
    {
        char *data = (char *)fileLoad("stonetext.txt", nullptr, 0);
        std::pmr::string text(data);
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        text.erase(std::remove(text.begin(), text.end(), '\f'), text.end());
        std::istringstream stream(text);
        std::pmr::string line;
        while (std::getline(stream, line))
        {
            if (line[0] == '\\')
            {
                break;
            }
            else if (line[0] == '@')
            {
            next:
                auto keys = std::to_array(stoneKeys);
                auto iter = std::ranges::find(keys, line.substr(1));
                int number = std::distance(keys.begin(), iter);
                if (number % STONE_SLOT_COUNT == 0 && number < StandardEntries)
                {
                    std::getline(stream, line);
                    strcpy_s(names[number], sizeof(TextLine), line.c_str());
                    strcpy_s(names[number + 1], sizeof(TextLine), line.c_str());
                    strcpy_s(names[number + 2], sizeof(TextLine), line.c_str());
                    strcpy_s(names[number + 3], sizeof(TextLine), line.c_str());
                }
                if (number >= StandardEntries)
                {
                    std::getline(stream, line);
                    strcpy_s(names[number], sizeof(TextLine), line.c_str());
                }
                for (auto &s : description[number])
                {
                    s[0] = 0;
                }
                int row = 0;
                while (std::getline(stream, line))
                {
                    if (line.size() == 0 || line[0] == '#')
                    {
                        continue;
                    }
                    else if (line[0] == '\\')
                    {
                        goto finish;
                    }
                    else if (line[0] == '@')
                    {
                        goto next;
                    }
                    else
                    {
                        strcpy_s(description[number][row], sizeof(TextLine), line.c_str());
                        row++;
                        if (row >= DescriptionLines)
                        {
                            break;
                        }
                    }
                }
            }
        }
    finish:
        FREE_OBJECT(data);
    }
    return 0;
}

StoneMenuInf::~StoneMenuInf()
{
    DebugPrint("shitdown StoneMenuInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    base.setErase();
    left.setErase();
    right.setErase();
    icon.setErase();
    g_Sprt->deleteSprtGroup(SPRT_GROUP_STONE);
}

void StoneMenuInf::setSlot(int index)
{
    player = index;
    owner = g_GameData.GetSlot(player);
}

void StoneMenuInf::End()
{
    base.sendInterrupt1();
    left.sendInterrupt1();
    right.sendInterrupt1();
    icon.setErase();
    label.setErase();
    panel.setErase();
    marker.setErase();
    mode = Hidden;
    phase = Closed;
}

void StoneMenuInf::Erase()
{
    base.setErase();
    left.setErase();
    right.setErase();
    icon.setErase();
    label.setErase();
    panel.setErase();
    marker.setErase();
    mode = Hidden;
    phase = Closed;
}

StoneMenuInf *getUpgradeMenu()
{
    return g_StoneMenu;
}

StoneMenuInf::MainPreview StoneMenuInf::isAlternate()
{
    return phase == SelectStone && slot == Main ? MainList : phase == SelectSlot && slot == Main ? MainSlot : NoPreview;
}

void eraseStoneMenu(int)
{
    if (g_StoneMenu)
    {
        DELETE_OBJECT(g_StoneMenu);
    }
}

int StoneMenuInf::calcFunc(void *p)
{
    return static_cast<StoneMenuInf *>(p)->Calc();
}

int StoneMenuInf::drawFunc(void *p)
{
    return static_cast<StoneMenuInf *>(p)->Draw();
}

StoneMenuInf *startStoneMenu(int player)
{
    auto menu = NEW_OBJECT(StoneMenuInf);
    if (menu->Init(player))
    {
        goto error;
    }
    g_StoneMenu = menu;
    return menu;
error:
    if (menu)
    {
        DELETE_OBJECT(menu);
    }
    return nullptr;
}

void StoneMenuInf::Show(Display action)
{
    switch (action) {
    case SelectEquipment:
        mode = Equipment;
        if (g_GameData.getDifficulty() == 4) {
            while (!g_Score->isCleared(getCharaData(0)->getCharacter(),
                                      g_Score->getSelectedStone(STONE_MAIN,getCharaData(0)->getCharacter()))) {
                g_Score->setStone(STONE_MAIN,getCharaData(0)->getCharacter(),
                    (g_Score->getUserStone(STONE_MAIN,getCharaData(0)->getCharacter()) + 1) % MAIN_STONE_COUNT);
            }
        }
        for (auto i : StoneSlot{})
            getCharaData(0)->setStone(i,g_Score->getSelectedStone(i,getCharaData(0)->getCharacter()));
        for (auto i : StoneType{})
            g_Score->setStatsUsed(i,0);
        g_Score->addStoneUse(g_Score->getSelectedStone(STONE_NORMAL,getCharaData(0)->getCharacter()));
        g_Score->addStoneUse(g_Score->getSelectedStone(STONE_FOCUSED,getCharaData(0)->getCharacter()));
        g_Score->addStoneUse(g_Score->getSelectedStone(STONE_ATTACK,getCharaData(0)->getCharacter()));
        {
            EffectParam param;
            param.position = FVector(450,240,0);
            param.angle = 0;
            param.turn = 0;
            param.color = 0xffff0000;
            param.radius = 192;
            base = getEffect(0)->New(12,&param);
        }
        time = 0;
        slot.SetCount(PositionCount);
        base.sendInterrupt(7);
        slot = Center;
        base.setColor(stoneTint[g_Score->getUserStone(STONE_MAIN,getCharaData(0)->getCharacter())]);
        base.getSprt()->setInterpColor(20,0,base.getSprt()->getColor(),stoneTint[getCharaData(0)->getStone(STONE_MAIN)]);
        cursor = group->sprtNew("stone",27);
        phase = Opening;
        break;
    case InGame:
        time = 0;
        phase = OpenPanel;
        break;
    case RecordMarker:
        time = 0;
        phase = ShowMarker;
        marker = getSprtGroup()->sprtNewFront("stone",1,FVector(1000,800,0));
        marker.sendInterruptNow4();
        break;
    }
}

int StoneMenuInf::Calc()
{
    static constexpr DWORD gaugeColor[STONE_TYPE_COUNT] = {
        0xffff8080, 0xffff4040, 0xffc0c0ff, 0xff8080ff,
        0xffd0d040, 0xffd0d000, 0xff80ff80, 0xff40ff40, 0xffa0a0a0
    };
    time++;
    switch (phase) {
    case Reopening:
        if (time < 20)
            return FUNC_NEXT;
        phase = SelectSlot;
        time = 0;
        base.sendInterrupt(slot.Get()+7);
        left.sendInterrupt1();
        right.sendInterrupt1();
        if (slot.Get() > Center) {
            left = group->sprtNew("stone",slot.Get()+15);
            right = group->sprtNew("stone",slot.Get()+19);
        }
        goto selectSlot;
    case Opening:
        if (time < 20)
            return FUNC_NEXT;
        phase = SelectSlot;
        time = 0;
    case SelectSlot:
    selectSlot:
        slot.setPrevious();
        if (PAD_PRESS(0,PAD_UP))
            slot = slot == Attack ? Center : Main;
        if (PAD_PRESS(0,PAD_DOWN))
            slot = slot == Main ? Center : Attack;
        if (PAD_PRESS(0,PAD_LEFT))
            slot = slot == Focused ? Center : Normal;
        if (PAD_PRESS(0,PAD_RIGHT))
            slot = slot == Normal ? Center : Focused;
        if (PAD_PRESS(0,PAD_CANCEL)) {
            if (slot == Center) {
                End();
                break;
            } else
                slot = Center;
        }
        if (slot.Passed()) {
            g_Sound.Play(10,0);
            base.sendInterrupt(slot.Get()+7);
            left.sendInterrupt1();
            right.sendInterrupt1();
            guide.sendInterrupt1();
            if (slot.Get() > Center) {
                left = group->sprtNew("stone",slot.Get()+15);
                right = group->sprtNew("stone",slot.Get()+19);
                guide = group->sprtNew("stone",30);
            }
            time = 0;
        }
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            if (slot.Get() == Center) {
                g_Sound.Play(7,0);
                phase = Closing;
                time = 0;
                base.sendInterrupt(27);
            } else {
                g_Sound.Play(7,0);
                EffectParam param;
                cursor.sendInterruptNow(slot.Get()+6);
                position = cursor.getOffset();
                param.position = cursor.getPosition();
                param.offset = FVector(1,1,0);
                param.angle = 0;
                param.turn = 0;
                param.color = 0x80202020;
                param.radius = 192;
                Vector2 size;
                if (slot == Main)
                    size = {500,400};
                else
                    size = {500,480};
                icon = getEffect(0)->New(13,&param);
                icon.getSprt()->setInterpScale(20,1,{1,1},size);
                icon.getSprt()->setInterpPosition(20,1,cursor.getPosition(),cursor.getOffset());
                FVector pos = cursor.getOffset();
                if (slot == Main)
                    pos.y += 20;
                label = group->sprtNew("stone",26,pos,0,-1,nullptr);
                choice.SetCount(slot == Main ? MAIN_STONE_COUNT : STONE_TYPE_COUNT);
                choice.setLoop(1);
                selected = g_Score->getUserStone(slot-1,getCharaData(0)->getCharacter());
                choice = selected;
                label.sendInterrupt(choice.Get()+7);
                phase = SelectStone;
                time = 0;
                guide.sendInterrupt1();
            }
        }
        break;
    case SelectStone:
        choice.setPrevious();
        if (PAD_REPEAT(0,PAD_UP))
            choice--;
        if (PAD_REPEAT(0,PAD_DOWN))
            choice++;
        if (choice.Passed()) {
            g_Sound.Play(10,0);
            label.sendInterrupt(choice.Get()+7);
            if (g_GameData.getDifficulty() == 4 && slot == Main &&
                !g_Score->isCleared(getCharaData(0)->getCharacter(),choice.Get())) {
                // Keep the preview unchanged for a locked Extra stone.
            } else {
                g_Score->setStone(slot.Get()-1,getCharaData(0)->getCharacter(),choice.Get());
                getCharaData(0)->setStoneType(slot.Get()-1,choice.Get());
                getWeaponStone(0)->createWeapons(getCharaData(0)->getCharacter());
                base.sendInterrupt7(slot.Get()+5);
                base.getSprt()->setInterpColor(20,0,base.getSprt()->getColor(),stoneTint[getCharaData(0)->GetMainStone()]);
            }
        }
        if (PAD_PRESS(0,PAD_CONFIRM)) {
            int remaining = g_Score->getStoneCount(choice.Get()) - g_Score->getUsedCount(choice.Get());
            if (g_GameData.getDifficulty() == 4 && slot == Main &&
                !g_Score->isCleared(getCharaData(0)->getCharacter(),choice.Get()))
                g_Sound.Play(16,0);
            else if (remaining > 0 || slot.Get() == Main) {
                g_Sound.Play(7,0);
                goto closeList;
            } else
                g_Sound.Play(16,0);
        }
        if (PAD_PRESS(0,PAD_CANCEL)) {
            g_Sound.Play(9,0);
            choice = selected;
            g_Score->setStone(slot.Get()-1,getCharaData(0)->getCharacter(),selected);
            getCharaData(0)->SetMainType(g_Score->getSelectedStone(STONE_MAIN,getCharaData(0)->getCharacter()));
            getCharaData(0)->SetNormalType(g_Score->getSelectedStone(STONE_NORMAL,getCharaData(0)->getCharacter()));
            getCharaData(0)->SetFocusedType(g_Score->getSelectedStone(STONE_FOCUSED,getCharaData(0)->getCharacter()));
            getCharaData(0)->SetAttackType(g_Score->getSelectedStone(STONE_ATTACK,getCharaData(0)->getCharacter()));
            getWeaponStone(0)->createWeapons(getCharaData(0)->getCharacter());
            base.sendInterrupt2();
        closeList:
            for (auto i : StoneType{})
                g_Score->setStatsUsed(i,0);
            g_Score->addStoneUse(g_Score->getSelectedStone(STONE_NORMAL,getCharaData(0)->getCharacter()));
            g_Score->addStoneUse(g_Score->getSelectedStone(STONE_FOCUSED,getCharaData(0)->getCharacter()));
            g_Score->addStoneUse(g_Score->getSelectedStone(STONE_ATTACK,getCharaData(0)->getCharacter()));
            icon.sendInterrupt1();
            phase = Opening;
            time = 0;
            label.sendInterrupt1();
            base.sendInterrupt(slot.Get()+7);
            if (slot.Get() > Center)
                guide = group->sprtNew("stone",30);
        }
        break;
    case Closing:
        if (time >= 8)
            mode = Confirmed;
        if (time >= 40)
            End();
        break;
    case OpenPanel:
        if (time < 20)
            return FUNC_NEXT;
        mode = Status;
        {
            EffectParam param;
            param.position = FVector(528,350,0);
            param.angle = 0;
            param.turn = 0;
            param.color = 0xffff0000;
            param.radius = 96;
            base = getEffect(0)->NewFront(12,&param);
            base.sendInterrupt7(10);
        }
        slot.SetCount(PositionCount);
        slot = Center;
        base.sendInterrupt(slot.Get()+7);
        base.setColor(stoneTint[getCharaData(0)->GetMainStone()]);
        base.getSprt()->setInterpColor(20,0,base.getSprt()->getColor(),
            stoneTint[g_Score->getUserStone(STONE_MAIN,getCharaData(0)->getCharacter())]);
        cursor = group->sprtNew("stone",27);
        panel = group->sprtNew("stone",31);
        {
            auto bar = panel.getChild(33);
            auto back = panel.getChild(35);
            float width = getCharaData(0)->getStrikeGaugeLevel() / 200.0f;
            bar->setSourceRect(480 - 480 * width,0,480 * width,16);
            back->setSourceRect(480 - 480 * width,0,480 * width,16);
            bar->setColor(gaugeColor[getCharaData(0)->GetMainStone()]);
            bar = panel.getChild(34);
            back = panel.getChild(36);
            width = float(getCharaData(0)->getStonePowerPool()) / getCharaData(0)->getStoneTotalLimit();
            bar->setSourceRect(480 - 480 * width,0,480 * width,16);
            back->setSourceRect(480 - 480 * width,0,480 * width,16);
            bar->setColor(gaugeColor[getCharaData(0)->GetMainStone()]);
            bar = panel.getChild(32);
            bar->setColor(gaugeColor[getCharaData(0)->GetMainStone()]);
        }
        phase = UpdatePanel;
        time = 0;
    case UpdatePanel:
        {
            DWORD colors[STONE_COLOR_COUNT] = {0xf0ff1010,0xf04040ff,0xf0d0d000,0xf020ff20};
            auto bar = panel.getChild(33);
            float ratio = float(getCharaData(0)->getStrikeGauge()) / getCharaData(0)->getStrikeGaugeLimit();
            bar->setTextureScaleX(ratio);
            bar->setScaleW(ratio);
            if (getWeaponStone(0)->isStoneActive() && time % 4 == 0) {
                EffectParam param;
                ratio = getCharaData(0)->getStrikeGaugeLevel() / 200.0f * ratio;
                param.position.x = ratio * 480 + 80;
                param.position.y = 920;
                param.direction.x = -ratio * 480;
                param.direction.y = 0;
                param.color = colors[getCharaData(0)->GetMainStone()/2];
                getEffect(0)->New(14,&param);
            }
            bar = panel.getChild(34);
            ratio = float(getCharaData(0)->getStonePower()) / getCharaData(0)->getStonePowerPool();
            bar->setTextureScaleX(ratio);
            bar->setScaleW(ratio);
            bar->setRGB(gaugeColor[getStoneEnemy()->getStoneType()*2]);
            {
                auto front = panel.getChild(34);
                auto back = panel.getChild(36);
                float width = float(getCharaData(0)->getStonePowerPool()) / getCharaData(0)->getStoneTotalLimit();
                front->setSourceRect(480 - 480 * width,0,480 * width,16);
                back->setSourceRect(480 - 480 * width,0,480 * width,16);
            }
            if (getStoneEnemy()->isActive() && time % 4 == 0) {
                EffectParam param;
                param.position.x = 80;
                param.position.y = 912 - ratio * 480 * getCharaData(0)->getStonePowerPool() /
                                   getCharaData(0)->getStoneTotalLimit();
                param.direction.x = 0;
                param.direction.y = ratio * 480 * getCharaData(0)->getStonePowerPool() /
                                    getCharaData(0)->getStoneTotalLimit();
                param.color = colors[getStoneEnemy()->getStoneType()];
                getEffect(0)->New(14,&param);
            }
            if (!playerOverPanel) {
                if (getPlayer(0)->getPosition().x < -168 && getPlayer(0)->getPosition().y > 320) {
                    playerOverPanel = true;
                    panel.sendInterrupt5();
                }
            } else if (!(getPlayer(0)->getPosition().x < -160 && getPlayer(0)->getPosition().y > 304)) {
                playerOverPanel = false;
                panel.sendInterruptEnd();
            }
        }
        break;
    }
    return FUNC_NEXT;
}

int StoneMenuInf::Draw()
{
    static constexpr DWORD stoneColor[] = {
        0xffff8080, 0xffff4040, 0xffc0c0ff, 0xff8080ff,
        0xffd0d040, 0xffd0d000, 0xff80ff80, 0xff40ff40, 0xffa0a0a0
    };

    static constexpr std::string_view stoneDigits[] = {
        "０","１","２","３","４","５","６","７","８","９"
    };

    switch (phase) {
    case SelectSlot:
        if (slot.Get() == Center) {
            g_Ascii->setAnchor(2,1);
            g_Ascii->setFont(12);
            FVector pos[STONE_SLOT_COUNT] = {{420,100},{320,270},{620,270},{470,400}};
            for (int i = 0; i < STONE_SLOT_COUNT; ++i) {
                g_Ascii->setColor2(stoneColor[g_Score->getUserStone(i,getCharaData(0)->getCharacter())]);
                g_Ascii->setBackColor(0xff000000);
                g_Ascii->setColor(0xffffffff);
                int index = getCharaData(0)->getCharacter() * STONE_TYPE_COUNT * STONE_SLOT_COUNT + i +
                            g_Score->getUserStone(i,getCharaData(0)->getCharacter()) * STONE_SLOT_COUNT;
                if (i == STONE_ATTACK)
                    g_Ascii->setAnchor(1,1);
                g_Ascii->JPrintf(pos[i],names[index]);
            }
            g_Ascii->Reset();
        } else {
            g_Ascii->setAnchor(0,1);
            int index = getCharaData(0)->getCharacter() * STONE_TYPE_COUNT * STONE_SLOT_COUNT + slot.Get() - 1 +
                        g_Score->getUserStone(slot.Get()-1,getCharaData(0)->getCharacter()) * STONE_SLOT_COUNT;
            if (g_GameData.getDifficulty() == 4 && slot.Get() == Main)
                index = StandardEntries + getCharaData(0)->getCharacter() * MAIN_STONE_COUNT +
                        g_Score->getUserStone(slot.Get()-1,getCharaData(0)->getCharacter());
            g_Ascii->setFont(16);
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setColor2(0xff000000);
            g_Ascii->setBackColor(stoneColor[g_Score->getUserStone(slot.Get()-1,getCharaData(0)->getCharacter())]);
            FVector pos;
            right.getRenderedPosition(pos);
            pos /= g_Main.getWindowScale() * 0.5f;
            guide.setPosition(pos);
            pos /= 2.0f;
            int rows = 0;
            if (slot == Main) {
                int lines = 0;
                for (int i = 0; i < DescriptionLines; ++i) {
                    if (description[index][i][0])
                        ++lines;
                }
                pos.y += (DescriptionLines - lines) * 20;
            }
            g_Ascii->JPrintf(pos,names[index]);
            g_Ascii->setFont(3);
            g_Ascii->setColor2(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
            pos.y += 40;
            if (g_Score->getSelectedStone(slot.Get()-1,getCharaData(0)->getCharacter()) != STONE_COMMON) {
                for (int i = 0; i < DescriptionLines; ++i) {
                    if (time > i) {
                        if (description[index][i][0]) {
                            g_Ascii->JPrintf(pos,description[index][i]);
                            ++rows;
                        }
                        pos.y += 20;
                    }
                }
            } else {
                int main = getCharaData(0)->getCharacter() * STONE_TYPE_COUNT * STONE_SLOT_COUNT + slot.Get() - 1 +
                           g_Score->getUserStone(STONE_MAIN,getCharaData(0)->getCharacter()) * STONE_SLOT_COUNT;
                if (description[main][0][0])
                    g_Ascii->JPrintf(pos,description[main][0]);
                pos.y += 20;
                if (description[main][2][0])
                    g_Ascii->JPrintf(pos,description[main][2]);
                pos.y += 40;
                g_Ascii->setColor2(0xffc0c0c0);
                if (slot.Get() != Attack) {
                    for (int i = 0; i < 1; ++i) {
                        if (time > i) {
                            if (description[index][i][0])
                                g_Ascii->JPrintf(pos,description[index][i]);
                            pos.y += 20;
                        }
                    }
                    rows = 4;
                } else {
                    for (int i = 0; i < 2; ++i) {
                        if (time > i) {
                            if (description[index][i][0])
                                g_Ascii->JPrintf(pos,description[index][i]);
                            pos.y += 20;
                        }
                    }
                    rows = 5;
                }
            }
            g_Ascii->setFont(2);
            g_Ascii->setAnchor(1,1);
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
            guide.setScale(192.0f / 2, (rows * 40.0f + 80.0f) / 2);
        }
        break;
    case SelectStone:
        if (time > 20 && slot.Get()) {
            FVector pos = position;
            if (slot != 1) {
                g_Ascii->setAnchor(2,1);
                g_Ascii->setFont(0);
                g_Ascii->setColor(0xffa0a0a0);
                g_Ascii->setColor2(0xffffffff);
                pos.x += 240;
                pos.y -= 226;
                pos /= 2.0f;
                g_Ascii->setBackColor(0xc0000000);
                g_Ascii->JPrintf(pos,"所持数");
                pos = position;
            }
            pos.x -= 240;
            pos.y -= 210 - (slot == Main ? 20 : 0);
            pos /= 2.0f;
            int index = getCharaData(0)->getCharacter() * STONE_TYPE_COUNT * STONE_SLOT_COUNT;
            for (int i = 0; i < (slot == Main ? MAIN_STONE_COUNT : STONE_TYPE_COUNT); ++i) {
                int count = g_Score->getStoneCount(i) - g_Score->getUsedCount(i);
                g_Ascii->setAnchor(1,1);
                g_Ascii->setFont(5);
                if (count > 9)
                    count = 9;
                if (selected == i)
                    g_Ascii->setColor(0xffffffa0);
                else if (count != 0 || slot == Main || i == STONE_COMMON)
                    g_Ascii->setColor(0xffffffff);
                else
                    g_Ascii->setColor(0xff606060);
                if (g_GameData.getDifficulty() == 4 && slot == Main &&
                    !g_Score->isCleared(getCharaData(0)->getCharacter(),i))
                    g_Ascii->setColor(0xff606060);
                g_Ascii->setColor2(0xffffffff);
                g_Ascii->setBackColor(0xc0000000);
                g_Ascii->JPrintf(pos,names[index]);
                pos.x += 224;
                if (slot == Main)
                    g_Ascii->JPrintf(pos,"ー");
                else if (i == STONE_COMMON)
                    g_Ascii->JPrintf(pos,"∞");
                else
                    g_Ascii->JPrintf(pos,stoneDigits[count]);
                pos.x -= 224;
                pos.y += 24;
                index += STONE_SLOT_COUNT;
            }
            g_Ascii->setFont(2);
            g_Ascii->setAnchor(1,1);
            g_Ascii->setColor(0xffffffff);
            g_Ascii->setBackColor(0xff000000);
        }
        break;
    }
    return 1;
}
