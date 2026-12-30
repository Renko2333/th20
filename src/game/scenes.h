#pragma once

class FVector;
class TitleInf;
class EndingInf;
class KeyConfigTaskInf;
class OptionTaskInf;
class ReplayInf;
class HelpInf;
class NoticeInf;
class StageClearInf;
class EffectInf;
class WeaponStoneInf;
class StoneMenuInf;

extern TitleInf *g_Title;
extern int g_TitleMode;
extern EndingInf *g_Ending;
extern KeyConfigTaskInf *g_KeyConfig;
extern OptionTaskInf *g_Option;
extern ReplayInf *g_Replay;
extern HelpInf *g_Help;
extern NoticeInf *g_Notice;
extern StageClearInf *g_StageClear;

KeyConfigTaskInf *startKeyConfig(const FVector &pos);
TitleInf *startTitle();
EndingInf *startEnding();
int ResourceHook();
void endEffect(int player);
void endWeaponStone(int player);
EffectInf *startEffect(int player);
WeaponStoneInf *startWeaponStone(int player);
StoneMenuInf *startStoneMenu(int player);
void eraseStoneMenu(int player);
void startScore();
void endScore();
int LoadAllFront();
int UnloadTextures();
int InitTrophy();
int ReleaseTrophy();
