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

enum TitleMode {
    TITLE_MODE_FIRST, TITLE_MODE_MAIN, TITLE_MODE_REPLAY, TITLE_MODE_RANKING,
    TITLE_MODE_PRACTICE, TITLE_MODE_SPELL_PRACTICE, TITLE_MODE_GALLERY
};

extern TitleInf *g_Title;
extern TitleMode g_TitleMode;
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
StageClearInf *startStageClear(int mode);
void endEffect(int player);
void endWeaponStone(int player);
