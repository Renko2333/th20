#include "core/stdafx.h"
#include "../core/sound.h"
#include "option.h"
#include "mother.h"
#include "ascii.h"
#include "scenes.h"
#include "../core/main.h"
#include "../core/pad.h"
#include "../core/screen.h"

OptionTaskInf *g_Option;

OptionTaskInf::OptionTaskInf() noexcept
{
    DebugPrint("initialize OptionInf\n");
    g_Option = this;
}

OptionTaskInf::~OptionTaskInf()
{
    DebugPrint("shutdown OptionInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Option = nullptr;
    g_Mother.saveConfig();
}

int OptionTaskInf::Init(const FVector &pos)
{
    calc = createCalcFunc(10, calcFunc, this);
    draw = createDrawFunc(94, drawFunc, this);
    Play();
    select = Screen;
    select.setLoop(1);
    timer = 0;
    shake = 0;
    flash = 0;
    position = pos;
    return 0;
}

void OptionTaskInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
}

int OptionTaskInf::calcFunc(void *p)
{
    return static_cast<OptionTaskInf *>(p)->Calc();
}

int OptionTaskInf::drawFunc(void *p)
{
    return static_cast<OptionTaskInf *>(p)->Draw();
}

OptionTaskInf *startOption(const FVector &pos)
{
    auto p = NEW_OBJECT(OptionTaskInf);
    if (!p)
    {
        return nullptr;
    }
    if (p->Init(pos))
    {
        goto error;
    }
    return p;
error:
    if (p)
    {
        DELETE_OBJECT(p);
    }
    return nullptr;
}

void OptionTaskInf::setVolume()
{
    g_Sound.musicVolume = g_Mother.config.musicVolume;
    g_Sound.VolumeUpdate();
    g_Sound.effectVolume = g_Mother.config.effectVolume;
    float volume = float(g_Sound.musicVolume)/100;
    if (g_Sound.effectVolume) {
        volume = 1-volume;
        volume *= volume;
        volume *= volume;
        volume = 1-volume;
        g_Sound.level = int(5000*volume)-5000;
    } else
        g_Sound.level = -10000;
}

int OptionTaskInf::Calc()
{
    if (g_KeyConfig)
        return FUNC_NEXT;
    switch (phase) {
    case Prepare:
        select.SetCount(ItemCount);
        select = Screen;
        setPhase(Delay);
        [[fallthrough]];
    case Delay:
        if (timer > 6)
            setPhase(Select);
        break;
    case Select:
        select.setPrevious();
        if (PAD_REPEAT(2,PAD_UP))
            select--;
        if (PAD_REPEAT(2,PAD_DOWN))
            select++;
        if (select.Passed()) {
            g_Sound.Play(10,0);
            shake = 8;
        }
        if (select == EffectVolume && timer.IsMultiple(60))
            g_Sound.Play(2,0);
        if (PAD_REPEAT(2,PAD_LEFT)) {
            switch (select.Get()) {
            case MusicVolume:
                if (g_Mother.config.musicVolume < 5)
                    g_Mother.config.musicVolume = 0;
                else
                    g_Mother.config.musicVolume -= 5;
                setVolume();
                break;
            case EffectVolume:
                if (g_Mother.config.effectVolume < 5)
                    g_Mother.config.effectVolume = 0;
                else
                    g_Mother.config.effectVolume -= 5;
                setVolume();
                break;
            case Screen:
                screenNew(SCREEN_HOLD,10,0,0,0);
                phase = ChangeDisplay;
                timer = 0;
                switch (g_Main.getWindowMode()) {
                case WINDOW_640: g_Main.setWindowMode(FULL_640); break;
                case WINDOW_960: g_Main.setWindowMode(FULL_960); break;
                case WINDOW_1280: g_Main.setWindowMode(FULL_1280); break;
                case WINDOW_1920: g_Main.setWindowMode(FULL_1280); break;
                case WINDOW_2560: g_Main.setWindowMode(FULL_1280); break;
                case FULL_640:
                case FULL_960:
                case FULL_1280: g_Main.setWindowMode(BORDERLESS_MAX); break;
                case BORDERLESS_MAX: g_Main.setWindowMode(BORDERLESS_DOT); break;
                case BORDERLESS_DOT:
                    switch (g_Mother.config.sizeIndex) {
                    case SCREEN_640: g_Main.setWindowMode(WINDOW_640); break;
                    case SCREEN_960: g_Main.setWindowMode(WINDOW_960); break;
                    case SCREEN_1280: g_Main.setWindowMode(WINDOW_1280); break;
                    case SCREEN_1920: g_Main.setWindowMode(WINDOW_1920); break;
                    case SCREEN_2560: g_Main.setWindowMode(WINDOW_2560); break;
                    case SCREEN_DESKTOP: g_Main.setWindowMode(WINDOW_1280); break;
                    }
                }
            }
        }
        if (PAD_REPEAT(2,PAD_RIGHT)) {
            switch (select.Get()) {
            case MusicVolume:
                g_Mother.config.musicVolume += 5;
                if (g_Mother.config.musicVolume > 100)
                    g_Mother.config.musicVolume = 100;
                setVolume();
                break;
            case EffectVolume:
                g_Mother.config.effectVolume += 5;
                if (g_Mother.config.effectVolume > 100)
                    g_Mother.config.effectVolume = 100;
                setVolume();
                break;
            case Screen:
                screenNew(SCREEN_HOLD,10,0,0,0);
                phase = ChangeDisplay;
                timer = 0;
                switch (g_Main.getWindowMode()) {
                case WINDOW_640:
                case WINDOW_960:
                case WINDOW_1280:
                case WINDOW_1920:
                case WINDOW_2560: g_Main.setWindowMode(BORDERLESS_DOT); break;
                case BORDERLESS_DOT: g_Main.setWindowMode(BORDERLESS_MAX); break;
                case BORDERLESS_MAX:
                    switch (g_Mother.config.sizeIndex) {
                    case SCREEN_640: g_Main.setWindowMode(FULL_640); break;
                    case SCREEN_960: g_Main.setWindowMode(FULL_960); break;
                    case SCREEN_1280:
                    case SCREEN_1920:
                    case SCREEN_2560:
                    case SCREEN_DESKTOP: g_Main.setWindowMode(FULL_1280); break;
                    }
                    break;
                case FULL_640: g_Main.setWindowMode(WINDOW_640); break;
                case FULL_960: g_Main.setWindowMode(WINDOW_960); break;
                case FULL_1280:
                    switch (g_Mother.config.sizeIndex) {
                    case SCREEN_640: g_Main.setWindowMode(WINDOW_640); break;
                    case SCREEN_960: g_Main.setWindowMode(WINDOW_960); break;
                    case SCREEN_1280: g_Main.setWindowMode(WINDOW_1280); break;
                    case SCREEN_1920: g_Main.setWindowMode(WINDOW_1920); break;
                    case SCREEN_2560: g_Main.setWindowMode(WINDOW_2560); break;
                    case SCREEN_DESKTOP: g_Main.setWindowMode(WINDOW_1280); break;
                    }
                }
            }
        }
        if (PAD_PRESS(2,PAD_CANCEL)) {
            if (select.Get() == Quit)
                goto quit;
            else
                select = Quit;
        }
        if (inGame && PAD_PRESS(2,PAD_PAUSE))
            goto quit;
        if (PAD_PRESS(2,PAD_CONFIRM)) {
            switch (select.Get()) {
            case Defaults:
                g_Mother.config.musicVolume = 100;
                g_Mother.config.effectVolume = 80;
                g_Sound.Play(7,0);
                break;
            case Quit:
quit:
                g_Sound.Play(9,0);
                setPhase(Closing);
                break;
            case KeyConfig:
                timer = 0;
                phase = OpenKeyConfig;
                flash = 30;
                g_Sound.Play(7,0);
            }
        }
        break;
    case ChangeDisplay:
        if (timer > 3) {
            g_Main.setDisplayChanged(1);
            phase = Select;
            timer = 0;
        }
        break;
    case OpenKeyConfig:
        if (timer > 30) {
            switch (select.Get()) {
            case KeyConfig:
                startKeyConfig(position);
                phase = Prepare;
            }
        }
        break;
    case Closing:
        if (timer >= 10) {
            g_Mother.config.Save();
            DeleteTask(this);
            return FUNC_NEXT;
        }
    }
    timer++;
    if (shake > 0)
        shake--;
    if (flash > 0)
        flash--;
    return FUNC_NEXT;
}

int OptionTaskInf::Draw()
{
    static const char *optionNames[10] = {"Screen","BGM Vol","SE Vol","Key Config","Default","Quit"};
    static const char *displayNames[DISPLAY_MODE_COUNT] = {
        "フルスクリーン  640 * 480","フルスクリーン  960 * 720","フルスクリーン 1280 * 960",
        "ウィンドウ      640 * 480","ウィンドウ      960 * 720","ウィンドウ     1280 * 960",
        "ウィンドウ     1920 * 1440","ウィンドウ     2560 * 1920",
        "ボーダーレスウィンドウ (Dot by Dot) ＊おすすめ","ボーダーレスウィンドウ"
    };

    if (g_KeyConfig)
        return FUNC_NEXT;
    g_Ascii->setStyle(7);
    FVector pos = position;
    FVector saved;
    g_Ascii->setAnchor(0,1);
    pos.x += 168;
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    g_Ascii->Printf(pos,"Option");
    pos.y += 28;
    g_Ascii->setColor(0xffffffff);
    pos.x -= 168;
    pos.y += 12;
    g_Ascii->setAnchor(1,1);
    for (int i = 0; i < ItemCount; ++i) {
        saved = pos;
        ApplyMenuColor(pos,i,select,flash.Get(),shake.Get());
        g_Ascii->Printf(pos,optionNames[i]);
        pos.x += 240;
        g_Ascii->setAnchor(0,1);
        switch (i) {
        case Screen:
            switch (g_Main.getWindowMode()) {
            case WINDOW_640:
            case WINDOW_960:
            case WINDOW_1280:
            case WINDOW_1920:
            case WINDOW_2560:
                g_Ascii->Printf(pos,"Window");
                break;
            case FULL_640:
            case FULL_960:
            case FULL_1280:
                g_Ascii->Printf(pos,"FullScreen");
                break;
            case BORDERLESS_DOT:
                g_Ascii->Printf(pos,"BorderlessDBD");
                break;
            case BORDERLESS_MAX:
                g_Ascii->Printf(pos,"Borderless");
            }
            break;
        case MusicVolume:
            g_Ascii->Printf(pos,"%d%%",g_Mother.config.musicVolume);
            break;
        case EffectVolume:
            g_Ascii->Printf(pos,"%d%%",g_Mother.config.effectVolume);
        }
        g_Ascii->setAnchor(1,1);
        pos = saved;
        pos.y += 28;
    }
    g_Ascii->setStyle(0);
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setFont(3);
    g_Ascii->setColor(0xffc0c080);
    g_Ascii->setColor2(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    g_Ascii->setAnchor(0,0);
    switch (select.Get()) {
    case Screen:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"画面の設定を変更します");
        g_Ascii->JPrintf(FVector(position.x+168,position.y+320,0),displayNames[g_Main.getWindowMode()]);
        break;
    case MusicVolume:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"音楽の音量を変更します");
        break;
    case EffectVolume:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"効果音の音量を変更します");
        break;
    case KeyConfig:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"コントローラーの設定を変更します");
        break;
    case Defaults:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"初期設定に戻します");
        break;
    case Quit:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"設定画面から戻ります");
    }
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setScale(1,1);
    g_Ascii->setAnchor(1,1);
    return FUNC_NEXT;
}
