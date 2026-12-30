#include "core/stdafx.h"
#include "stagedata.h"

#define MESSAGE_PAIR(base, n) base #n ".msg", base #n ".msg"
#define MESSAGES(base) MESSAGE_PAIR(base, 0), MESSAGE_PAIR(base, 1), MESSAGE_PAIR(base, 2), MESSAGE_PAIR(base, 3)
#define EXTRA_MESSAGES(base) base "0.msg", base "1.msg", base "2.msg", base "3.msg", \
                               base "4.msg", base "5.msg", base "6.msg", base "7.msg"

StageDataInf *g_Stage;
StageDataInf g_Stages[8] = {
    {0, "st01.std", "st00.ecl", {"th20_02", "th20_02"},
     {"st01a.msg", "st01b.msg", "st01c.msg", "st01d.msg"}, "st01logo.anm", {1, 2}, 0,
     {
         {{{3, 13, 0}}, {3, 21}, {3, 17}, {3, 12}, 0},
     }},
    {1, "st01.std", "st01.ecl", {"th20_02", "th20_03"},
     {MESSAGES("st01r"), MESSAGES("st01m")}, "st01logo.anm", {1, 2}, 0,
     {
         {{{3, 13, 0}}, {3, 21}, {3, 17}, {3, 12}, 0},
         {{{3, 13, 0}}, {3, 21}, {-1, -1}, {-1, -1}, -1},
     }},
    {2, "st02.std", "st02.ecl", {"th20_04", "th20_05"},
     {MESSAGES("st02r"), MESSAGES("st02m")}, "st02logo.anm", {3, 4}, 0,
     {
         {{{3, 13, 0}}, {3, 21}, {3, 17}, {3, 12}, 1},
         {{{3, 13, 0}}, {3, 21}, {-1, -1}, {-1, -1}, -1},
     }},
    {3, "st03.std", "st03.ecl", {"th20_06", "th20_07"},
     {MESSAGES("st03r"), MESSAGES("st03m")}, "st03logo.anm", {5, 6}, 0,
     {
         {{{3, 10, 0}}, {3, 18}, {3, 14}, {3, 9}, 2},
         {{{3, 10, 0}}, {-1, -1}, {-1, -1}, {-1, -1}, -1},
     }},
    {4, "st04.std", "st04.ecl", {"th20_08", "th20_09"},
     {MESSAGES("st04r"), MESSAGES("st04m")}, "st04logo.anm", {7, 8}, 0,
     {
         {{{3, 10, 0}}, {3, 18}, {3, 14}, {3, 9}, 3},
         {{{3, 10, 0}}, {-1, -1}, {-1, -1}, {-1, -1}, -1},
     }},
    {5, "st05.std", "st05.ecl", {"th20_10", "th20_11"},
     {MESSAGES("st05r"), MESSAGES("st05m")}, "st05logo.anm", {9, 10}, 0,
     {
         {{{3, 10, 0}}, {3, 19}, {3, 15}, {3, 9}, 4},
         {{{-1, -1, 0}}, {-1, -1}, {4, 9}, {4, 8}, -1},
     }},
    {6, "st06.std", "st06.ecl", {"th20_13", "th20_12"},
     {MESSAGES("st06r"), MESSAGES("st06m")}, "st06logo.anm", {11, 12}, 0,
     {
         {{{3, 10, 0}, {3, 11, 0}}, {3, 24}, {3, 20}, {3, 9}, 5},
         {{{-1, -1, 0}}, {-1, -1}, {4, 9}, {4, 8}, -1},
         {{{-1, 0, 1}}, {3, 24}, {3, 20}, {3, 9}, -1},
     }},
    {7, "st07.std", "st07.ecl", {"th20_17", "th20_18"},
     {EXTRA_MESSAGES("st07r"), EXTRA_MESSAGES("st07m")}, "st07logo.anm", {13, 14}, 0,
     {
         {{{3, 18, 0}}, {3, 29}, {3, 25}, {3, 17}, 6},
         {{{4, 10, 1}}, {4, 18}, {4, 14}, {4, 9}, 3},
     }},
};

#undef EXTRA_MESSAGES
#undef MESSAGES
#undef MESSAGE_PAIR
