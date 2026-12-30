#pragma once

constexpr int CARD_COUNT = 113;
constexpr int MAX_CARD_GROUPS = 13;
constexpr int CARD_GROUP_SIZE = 5;

extern int g_CardDifficulty[CARD_COUNT];
extern int g_PracticeCards[8][MAX_CARD_GROUPS][CARD_GROUP_SIZE];
extern unsigned char g_CardStage[CARD_COUNT];
int getCardCount(int difficulty);
