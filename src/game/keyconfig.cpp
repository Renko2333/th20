#include "core/stdafx.h"
#include "keyconfig.h"
#include "playdata.h"
#include "mother.h"
#include "ascii.h"
#include "../core/main.h"
#include "../core/input.h"
#include "../core/sound.h"

KeyConfigTaskInf *g_KeyConfig;

int PlayDataInf::getPlayerIndex()
{
    player = std::clamp(player, 0, 1);
    return player;
}

KeyConfigTaskInf::KeyConfigTaskInf() noexcept
{
    DebugPrint("initialize KeyConfigInf\n");
    g_KeyConfig = this;
}

KeyConfigTaskInf::~KeyConfigTaskInf()
{
    DebugPrint("shutdown KeyConfigInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_KeyConfig = nullptr;
    g_Mother.saveConfig();
}

int KeyConfigTaskInf::Init(const FVector &pos)
{

    calc = createCalcFunc(10, calcFunc, this);
    draw = createDrawFunc(94, drawFunc, this);
    Play();
    select = 0;
    select.setLoop(1);
    timer = 0;
    position = pos;
    refresh = 1;
    player = 0;
    setState(0);
    return 0;
}

void KeyConfigTaskInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
}

int KeyConfigTaskInf::calcFunc(void *p)
{
    return static_cast<KeyConfigTaskInf *>(p)->Calc();
}

int KeyConfigTaskInf::drawFunc(void *p)
{
    return static_cast<KeyConfigTaskInf *>(p)->Draw();
}

void KeyConfigTaskInf::setState(int n)
{
    state = n;
    sub = 0;
    timer = 0;
}

KeyConfigTaskInf *startKeyConfig(const FVector &pos)
{
    auto p = NEW_OBJECT(KeyConfigTaskInf);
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

int KeyConfigTaskInf::Calc()
{
    switch (state) {
    case 0:
        setState(1);
        break;
    case 1:
        showPads();
        break;
    case 2:
        showKeys();
        break;
    case 3:
        if (timer >= 10) {
            DeleteTask(this);
            return FUNC_NEXT;
        }
    }
    timer++;
    if (shake > 0)
        shake--;
    return FUNC_NEXT;
}

int KeyConfigTaskInf::Draw()
{
    switch (state) {
    case 0: break;
    case 1: showPadsDraw(); break;
    case 2: showKeysDraw();
    }
    g_Ascii->setStyle(0);
    g_Ascii->setColor(0xffffffff);
    return FUNC_NEXT;
}

int KeyConfigTaskInf::showPads()
{
    switch (sub) {
    case 0:
        select.SetCount(3);
        select = player;
        devices[0] = g_Input->getSelectedDevice(0);
        devices[1] = g_Input->getSelectedDevice(1);
        flash = 0;
        setPhase(1);
    case 1:
        if (timer > 6) {
            setPhase(2);
            if (refresh) {
                g_Input->InitDevices();
                refresh = 0;
            }
        }
        break;
    case 2:
        select.setPrevious();
        if (PAD_REPEAT(2,PAD_UP))
            select--;
        if (PAD_REPEAT(2,PAD_DOWN))
            select++;
        if (select.Passed()) {
            g_Sound.Play(10,0);
            shake = 8;
        }
        switch (select.Get()) {
        case 0:
            if (PAD_PRESS(2,PAD_LEFT)) {
                devices[select.Get()]--;
                if (devices[select.Get()] < 0)
                    devices[select.Get()] = g_Input->GetCount()-1;
                g_Sound.Play(10,0);
                shake = 8;
            }
            if (PAD_PRESS(2,PAD_RIGHT)) {
                devices[select.Get()]++;
                if (devices[select.Get()] >= g_Input->GetCount())
                    devices[select.Get()] = 0;
                g_Sound.Play(10,0);
                shake = 8;
            }
            g_Input->setTargetDevice(0,devices[0]);
            if (PAD_PRESS(2,0x8010f)) {
                setPhase(3);
                flash = 0;
                g_Sound.Play(7,0);
                goto configure;
            }
            break;
        case 1:
            if (PAD_PRESS(2,0x8010f)) {
                g_Sound.Play(7,0);
                g_Input->resetKeys(0);
                g_Input->resetKeys(1);
                g_Mother.config.keys[0] = g_PadDefaults;
                g_Mother.config.keys[1] = g_PadDefaults;
                g_Input->InitDevices();
            }
            break;
        case 2:
            if (PAD_PRESS(2,0x8010f)) {
                setPhase(4);
                g_Sound.Play(7,0);
                goto done;
            }
        }
        break;
    case 3:
configure:
        flash++;
        if (timer >= 10) {
            player = select.Get();
            select.push();
            setState(2);
        }
        break;
    case 4:
done:
        g_Mother.config.device[0] = g_Input->getSelectedDevice(0);
        g_Mother.config.device[1] = g_Input->getSelectedDevice(1);
        setState(3);
    }
    return FUNC_NEXT;
}

static void loadButtons(short *out, const PadKeyInf &keys)
{
    out[0] = keys.shot;
    out[1] = keys.bomb;
    out[2] = keys.slow;
    out[3] = keys.pause;
    out[4] = keys.up;
    out[5] = keys.down;
    out[6] = keys.left;
    out[7] = keys.right;
}

static void storeButtons(const short *in, PadKeyInf &keys)
{
    keys.shot = in[0];
    keys.bomb = in[1];
    keys.slow = in[2];
    keys.pause = in[3];
    keys.up = in[4];
    keys.down = in[5];
    keys.left = in[6];
    keys.right = in[7];
}

void KeyConfigTaskInf::swapKey(int index, int button)
{
    short *keys;
    if (g_Input->getSelected(player)->isDirectInput())
        keys = pad;
    else if (g_Input->getSelected(player)->isXInput())
        keys = xinput;
    else
        keys = keyboard;
    if (keys[index] == button)
        return;
    for (int i = 0; i < (g_Input->getSelected(player)->isKeyboard() ? 8 : 4); ++i)
        if (i != index && keys[i] == button)
            keys[i] = keys[index];
    keys[index] = (short)button;
    g_Sound.Play(7,0);
    shake = 8;
}

int KeyConfigTaskInf::showKeys()
{
    short *keys;
    PadKeyInf *defaults, *config;
    if (g_Input->getSelected(player)->isDirectInput()) {
        keys = pad;
        config = &g_Input->getConfig(player)->pad;
        defaults = &g_PadDefaults.pad;
    } else if (g_Input->getSelected(player)->isXInput()) {
        keys = xinput;
        config = &g_Input->getConfig(player)->xinput;
        defaults = &g_PadDefaults.xinput;
    } else {
        keys = keyboard;
        config = &g_Input->getConfig(player)->keyboard;
        defaults = &g_PadDefaults.keyboard;
    }
    switch (sub) {
    case 0:
        if (g_Input->getSelected(player)->isKeyboard())
            select.SetCount(9);
        else
            select.SetCount(6);
        select = 0;
        flash = 0;
        setPhase(1);
        loadButtons(pad,g_Input->getConfig(player)->pad);
        loadButtons(xinput,g_Input->getConfig(player)->xinput);
        loadButtons(keyboard,g_Input->getConfig(player)->keyboard);
        setPhase(1);
    case 1:
        if (timer > 6)
            setPhase(2);
        break;
    case 2: {
        select.setPrevious();
        auto buttons = g_Input->getSelected(player)->getRawState();
        int pressed = 0;
        if (g_Input->getSelected(player)->isKeyboard()) {
            if (PAD_REPEAT(3,PAD_UP))
                select--;
            if (PAD_REPEAT(3,PAD_DOWN))
                select++;
            if (select.Passed()) {
                g_Sound.Play(10,0);
                shake = 8;
            }
            for (int i = 0; i < 72; ++i)
                if (buttons[g_AssignableKeys[i]] & 0x80)
                    pressed = 1;
            switch (select.Get()) {
            case 8:
                if (PAD_REPEAT(3,PAD_SHOT|PAD_OK))
                    pressed = 1;
                if (timer >= 15)
                    goto apply;
                break;
            default:
                if (timer >= 15) {
                    for (int i = 0; i < 72; ++i) {
                        if (buttons[g_AssignableKeys[i]] & 0x80) {
                            swapKey(select.Get(),g_AssignableKeys[i]);
                            timer = 0;
                            select++;
                            g_Sound.Play(7,0);
                            shake = 8;
                            break;
                        }
                    }
                }
            }
        } else {
            if (PAD_REPEAT(player,PAD_UP))
                select--;
            if (PAD_REPEAT(player,PAD_DOWN))
                select++;
            if (select.Passed()) {
                g_Sound.Play(10,0);
                shake = 8;
            }
            for (int i = 0; i < 31; ++i)
                if (buttons[i] & 0x80)
                    pressed = 1;
            switch (select.Get()) {
            default:
                for (int i = 0; i < 31; ++i)
                    if (buttons[i] & 0x80) {
                        swapKey(select.Get(),i);
                        break;
                    }
                break;
            case 4:
                if (pressed && timer >= 20) {
                    loadButtons(keys,*defaults);
                    g_Sound.Play(7,0);
                    timer = 0;
                }
                break;
            case 5:
apply:
                if (pressed) {
                    storeButtons(keys,*config);
                    g_Mother.config.keys[player].pad = g_Input->getConfig(player)->pad;
                    g_Mother.config.keys[player].xinput = g_Input->getConfig(player)->xinput;
                    g_Mother.config.keys[player].keyboard = g_Input->getConfig(player)->keyboard;
                    g_Sound.Play(9,0);
                    setPhase(3);
                }
            }
        }
        break;
    }
    case 3:
        flash++;
        if (timer >= 10) {
            select.pop();
            setState(1);
        }
        break;
    case 4:
        select.pop();
        setState(1);
    }
    return FUNC_NEXT;
}

int KeyConfigTaskInf::showPadsDraw()
{
    static const char *deviceNames[4] = {"Keyboard","GamePad"};

    g_Ascii->setStyle(7);
    FVector pos = position, saved;
    g_Ascii->setAnchor(0,1);
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    pos.x += 168;
    g_Ascii->Printf(pos,"Controller Select");
    pos.y += 56;
    saved = pos;
    ApplyMenuColor(pos,0,select,flash.Get(),shake.Get());
    if (g_Input->getSelectedDevice(0) < 1)
        g_Ascii->Printf(pos,"<%s> Setting",deviceNames[g_Input->getSelectedDevice(0)]);
    else
        g_Ascii->Printf(pos,"<%s%d> Setting",deviceNames[1],g_Input->getSelectedDevice(0));
    saved.y += 28;
    pos = saved;
    g_Ascii->setColor(0xffffffff);
    saved.y += 28;
    pos = saved;
    g_Ascii->setColor(0xffffffff);
    ApplyMenuColor(pos,1,select,flash.Get(),shake.Get());
    g_Ascii->Printf(pos,"KeyConfig ALL Reset");
    saved.y += 28;
    pos = saved;
    g_Ascii->setColor(0xffffffff);
    ApplyMenuColor(pos,2,select,flash.Get(),shake.Get());
    g_Ascii->Printf(pos,"Quit");
    saved.y += 64;
    pos = saved;
    g_Ascii->setColor(0xffa0a0b0);
    g_Ascii->setBackColor(0xff000000);
    g_Ascii->setStyle(0);
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setAnchor(1,1);
    g_Ascii->setFont(3);
    g_Ascii->setColor(0xffc0c080);
    g_Ascii->setColor2(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    g_Ascii->setAnchor(0,0);
    switch (select.Get()) {
    case 0:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+320,0),"左右で設定する入力機器を選択");
        break;
    case 1:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"ボタン設定を初期設定に戻します");
        break;
    case 2:
        g_Ascii->JPrintf(FVector(position.x+168,position.y+300,0),"ボタン設定から戻ります");
    }
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setScale(1,1);
    g_Ascii->setAnchor(1,1);
    return FUNC_NEXT;
}

int KeyConfigTaskInf::showKeysDraw()
{
    static const char *padNames[] = {"Shot","Spellcard","Slow","Pause","Default","Quit"};
    static const char *buttonNames[] = {"Shot","Spellcard","Slow","Pause","Up","Down","Left","Right","Quit"};
    static const char *padHelp[] = {
        "ショットボタン、決定ボタン","スペルカード、キャンセルボタン","低速移動ボタン","ポーズボタン",
        "初期設定に戻します","キーコンフィグから戻ります"
    };
    static const char *buttonHelp[] = {
        "ショットボタン、決定ボタン","スペルカード、キャンセルボタン","低速移動ボタン","ポーズボタン",
        "上方向ボタン","下方向ボタン","左方向ボタン","右方向ボタン","キーコンフィグから戻ります"
    };

    g_Ascii->setStyle(7);
    FVector pos = position, saved;
    g_Ascii->setAnchor(0,1);
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setBackColor(0xff000000);
    pos.x += 168;
    g_Ascii->Printf(pos,"Key Config");
    pos.y += 28;
    g_Ascii->setColor(0xff808080);
    g_Ascii->setBackColor(0xff000000);
    short *keys;
    if (g_Input->getSelected(player)->isDirectInput()) {
        keys = pad;
        g_Ascii->Printf(pos,"DirectInput");
    } else if (g_Input->getSelected(player)->isXInput()) {
        keys = xinput;
        g_Ascii->Printf(pos,"XInput");
    } else {
        keys = keyboard;
        g_Ascii->Printf(pos,"KeyBoard");
    }
    g_Ascii->setColor(0xffffffff);
    pos.x -= 140;
    pos.y += 28;
    pos.y += 22;
    g_Ascii->setAnchor(1,1);
    int count = g_Input->getSelected(player)->isKeyboard() ? 9 : 6;
    for (int i = 0; i < count; ++i) {
        saved = pos;
        ApplyMenuColor(pos,i,select,0,shake.Get());
        g_Ascii->Printf(pos,g_Input->getSelected(player)->isKeyboard() ? buttonNames[i] : padNames[i]);
        if (i < (g_Input->getSelected(player)->isKeyboard() ? count-1 : count-2)) {
            pos.x += 260;
            g_Ascii->setAnchor(0,1);
            g_Ascii->Printf(pos,getKeyName(g_Input->getSelected(player)->isKeyboard() ? PAD_KEYBOARD :
                g_Input->getSelected(player)->isDirectInput() ? PAD_DINPUT : PAD_XINPUT,keys[i]));
            g_Ascii->setAnchor(1,1);
        }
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
    if (g_Input->getSelected(player)->isDirectInput() || g_Input->getSelected(player)->isXInput())
        g_Ascii->JPrintf(FVector(position.x+168,position.y+320,0),padHelp[select.Get()]);
    else {
        g_Ascii->JPrintf(FVector(position.x+168,position.y+360,0),"設定するボタンを順番に押します");
        g_Ascii->JPrintf(FVector(position.x+168,position.y+380,0),buttonHelp[select.Get()]);
    }
    g_Ascii->setColor(0xffffffff);
    g_Ascii->setScale(1,1);
    g_Ascii->setAnchor(1,1);
    return FUNC_NEXT;
}
