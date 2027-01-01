#include "core/stdafx.h"
#include "bullet.h"
#include "field.h"
#include "item.h"
#include "player.h"
#include "enemy.h"
#include "laser.h"
#include "game.h"
#include "weaponstone.h"
#include "../core/log.h"
#include "../core/range.h"
#include "../core/geometry.h"
#include "../core/random.h"
#include "../core/sound.h"

static int clearScripts[] = {6,10,14,18,22,26,30,36};

static int bulletColors[] = {
    0x808080,0xff0000,0xff8080,0xff00ff,0xff80ff,0x0000ff,0x8080ff,0x0080ff,
    0x80d0ff,0x00ff00,0x80ff80,0xd0ffd0,0xffff00,0xffff80,0xffd080,0xffffff
};

#define FIXED_BULLET(clear,c) { \
    {-1,-1,0,clear,bulletColors[c]}, {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, \
    {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, \
    {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, \
    {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1}, {-1,-1,-1} }
#define LARGE_BULLET { {612,0,0,284,2}, {613,0,0,287,6}, {614,0,0,290,10}, {615,0,0,293,13} }

BulletTypeInf g_BulletTypes[50] = {
    {37, {
        {  0, 323, 336, 164, bulletColors[ 0]},
        {  1, 324, 337, 167, bulletColors[ 1]},
        {  2, 324, 338, 170, bulletColors[ 2]},
        {  3, 325, 339, 173, bulletColors[ 3]},
        {  4, 325, 340, 176, bulletColors[ 4]},
        {  5, 326, 341, 179, bulletColors[ 5]},
        {  6, 326, 342, 182, bulletColors[ 6]},
        {  7, 327, 343, 185, bulletColors[ 7]},
        {  8, 327, 344, 188, bulletColors[ 8]},
        {  9, 328, 345, 191, bulletColors[ 9]},
        { 10, 328, 346, 194, bulletColors[10]},
        { 11, 328, 347, 197, bulletColors[11]},
        { 12, 329, 348, 200, bulletColors[12]},
        { 13, 329, 349, 203, bulletColors[13]},
        { 14, 329, 350, 206, bulletColors[14]},
        { 15, 330, 351, 209, bulletColors[15]}
    }, 2.4f, 5, 6, 6, 114},
    {38, {
        {  0, 323, 336, 164, bulletColors[ 0]},
        {  1, 324, 337, 167, bulletColors[ 1]},
        {  2, 324, 338, 170, bulletColors[ 2]},
        {  3, 325, 339, 173, bulletColors[ 3]},
        {  4, 325, 340, 176, bulletColors[ 4]},
        {  5, 326, 341, 179, bulletColors[ 5]},
        {  6, 326, 342, 182, bulletColors[ 6]},
        {  7, 327, 343, 185, bulletColors[ 7]},
        {  8, 327, 344, 188, bulletColors[ 8]},
        {  9, 328, 345, 191, bulletColors[ 9]},
        { 10, 328, 346, 194, bulletColors[10]},
        { 11, 328, 347, 197, bulletColors[11]},
        { 12, 329, 348, 200, bulletColors[12]},
        { 13, 329, 349, 203, bulletColors[13]},
        { 14, 329, 350, 206, bulletColors[14]},
        { 15, 330, 351, 209, bulletColors[15]}
    }, 2.4f, 5, 6, 6, 114},
    {39, {
        { 16, 323, 336, 212, bulletColors[ 0]},
        { 17, 324, 337, 215, bulletColors[ 1]},
        { 18, 324, 338, 218, bulletColors[ 2]},
        { 19, 325, 339, 221, bulletColors[ 3]},
        { 20, 325, 340, 224, bulletColors[ 4]},
        { 21, 326, 341, 227, bulletColors[ 5]},
        { 22, 326, 342, 230, bulletColors[ 6]},
        { 23, 327, 343, 233, bulletColors[ 7]},
        { 24, 327, 344, 236, bulletColors[ 8]},
        { 25, 328, 345, 239, bulletColors[ 9]},
        { 26, 328, 346, 242, bulletColors[10]},
        { 27, 328, 347, 245, bulletColors[11]},
        { 28, 329, 348, 248, bulletColors[12]},
        { 29, 329, 349, 251, bulletColors[13]},
        { 30, 329, 350, 254, bulletColors[14]},
        { 31, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 5, 6, 6, 114},
    {40, {
        { 48, 323, 336, 212, bulletColors[ 0]},
        { 49, 324, 337, 215, bulletColors[ 1]},
        { 50, 324, 338, 218, bulletColors[ 2]},
        { 51, 325, 339, 221, bulletColors[ 3]},
        { 52, 325, 340, 224, bulletColors[ 4]},
        { 53, 326, 341, 227, bulletColors[ 5]},
        { 54, 326, 342, 230, bulletColors[ 6]},
        { 55, 327, 343, 233, bulletColors[ 7]},
        { 56, 327, 344, 236, bulletColors[ 8]},
        { 57, 328, 345, 239, bulletColors[ 9]},
        { 58, 328, 346, 242, bulletColors[10]},
        { 59, 328, 347, 245, bulletColors[11]},
        { 60, 329, 348, 248, bulletColors[12]},
        { 61, 329, 349, 251, bulletColors[13]},
        { 62, 329, 350, 254, bulletColors[14]},
        { 63, 330, 351, 257, bulletColors[15]}
    }, 2.0f, 5, 6, 6, 114},
    {41, {
        { 64, 323, 336, 212, bulletColors[ 0]},
        { 65, 324, 337, 215, bulletColors[ 1]},
        { 66, 324, 338, 218, bulletColors[ 2]},
        { 67, 325, 339, 221, bulletColors[ 3]},
        { 68, 325, 340, 224, bulletColors[ 4]},
        { 69, 326, 341, 227, bulletColors[ 5]},
        { 70, 326, 342, 230, bulletColors[ 6]},
        { 71, 327, 343, 233, bulletColors[ 7]},
        { 72, 327, 344, 236, bulletColors[ 8]},
        { 73, 328, 345, 239, bulletColors[ 9]},
        { 74, 328, 346, 242, bulletColors[10]},
        { 75, 328, 347, 245, bulletColors[11]},
        { 76, 329, 348, 248, bulletColors[12]},
        { 77, 329, 349, 251, bulletColors[13]},
        { 78, 329, 350, 254, bulletColors[14]},
        { 79, 330, 351, 257, bulletColors[15]}
    }, 4.0f, 3, 6, 6, 0},
    {42, {
        { 80, 323, 336, 212, bulletColors[ 0]},
        { 81, 324, 337, 215, bulletColors[ 1]},
        { 82, 324, 338, 218, bulletColors[ 2]},
        { 83, 325, 339, 221, bulletColors[ 3]},
        { 84, 325, 340, 224, bulletColors[ 4]},
        { 85, 326, 341, 227, bulletColors[ 5]},
        { 86, 326, 342, 230, bulletColors[ 6]},
        { 87, 327, 343, 233, bulletColors[ 7]},
        { 88, 327, 344, 236, bulletColors[ 8]},
        { 89, 328, 345, 239, bulletColors[ 9]},
        { 90, 328, 346, 242, bulletColors[10]},
        { 91, 328, 347, 245, bulletColors[11]},
        { 92, 329, 348, 248, bulletColors[12]},
        { 93, 329, 349, 251, bulletColors[13]},
        { 94, 329, 350, 254, bulletColors[14]},
        { 95, 330, 351, 257, bulletColors[15]}
    }, 4.0f, 3, 6, 6, 0},
    {43, {
        { 96, 323, 336, 212, bulletColors[ 0]},
        { 97, 324, 337, 215, bulletColors[ 1]},
        { 98, 324, 338, 218, bulletColors[ 2]},
        { 99, 325, 339, 221, bulletColors[ 3]},
        {100, 325, 340, 224, bulletColors[ 4]},
        {101, 326, 341, 227, bulletColors[ 5]},
        {102, 326, 342, 230, bulletColors[ 6]},
        {103, 327, 343, 233, bulletColors[ 7]},
        {104, 327, 344, 236, bulletColors[ 8]},
        {105, 328, 345, 239, bulletColors[ 9]},
        {106, 328, 346, 242, bulletColors[10]},
        {107, 328, 347, 245, bulletColors[11]},
        {108, 329, 348, 248, bulletColors[12]},
        {109, 329, 349, 251, bulletColors[13]},
        {110, 329, 350, 254, bulletColors[14]},
        {111, 330, 351, 257, bulletColors[15]}
    }, 4.0f, 3, 6, 6, 0},
    {44, {
        {112, 323, 336, 212, bulletColors[ 0]},
        {113, 324, 337, 215, bulletColors[ 1]},
        {114, 324, 338, 218, bulletColors[ 2]},
        {115, 325, 339, 221, bulletColors[ 3]},
        {116, 325, 340, 224, bulletColors[ 4]},
        {117, 326, 341, 227, bulletColors[ 5]},
        {118, 326, 342, 230, bulletColors[ 6]},
        {119, 327, 343, 233, bulletColors[ 7]},
        {120, 327, 344, 236, bulletColors[ 8]},
        {121, 328, 345, 239, bulletColors[ 9]},
        {122, 328, 346, 242, bulletColors[10]},
        {123, 328, 347, 245, bulletColors[11]},
        {124, 329, 348, 248, bulletColors[12]},
        {125, 329, 349, 251, bulletColors[13]},
        {126, 329, 350, 254, bulletColors[14]},
        {127, 330, 351, 257, bulletColors[15]}
    }, 4.0f, 3, 6, 6, 0},
    {45, {
        {128, 323, 336, 212, bulletColors[ 0]},
        {129, 324, 337, 215, bulletColors[ 1]},
        {130, 324, 338, 218, bulletColors[ 2]},
        {131, 325, 339, 221, bulletColors[ 3]},
        {132, 325, 340, 224, bulletColors[ 4]},
        {133, 326, 341, 227, bulletColors[ 5]},
        {134, 326, 342, 230, bulletColors[ 6]},
        {135, 327, 343, 233, bulletColors[ 7]},
        {136, 327, 344, 236, bulletColors[ 8]},
        {137, 328, 345, 239, bulletColors[ 9]},
        {138, 328, 346, 242, bulletColors[10]},
        {139, 328, 347, 245, bulletColors[11]},
        {140, 329, 348, 248, bulletColors[12]},
        {141, 329, 349, 251, bulletColors[13]},
        {142, 329, 350, 254, bulletColors[14]},
        {143, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {46, {
        {160, 323, 336, 212, bulletColors[ 0]},
        {161, 324, 337, 215, bulletColors[ 1]},
        {162, 324, 338, 218, bulletColors[ 2]},
        {163, 325, 339, 221, bulletColors[ 3]},
        {164, 325, 340, 224, bulletColors[ 4]},
        {165, 326, 341, 227, bulletColors[ 5]},
        {166, 326, 342, 230, bulletColors[ 6]},
        {167, 327, 343, 233, bulletColors[ 7]},
        {168, 327, 344, 236, bulletColors[ 8]},
        {169, 328, 345, 239, bulletColors[ 9]},
        {170, 328, 346, 242, bulletColors[10]},
        {171, 328, 347, 245, bulletColors[11]},
        {172, 329, 348, 248, bulletColors[12]},
        {173, 329, 349, 251, bulletColors[13]},
        {174, 329, 350, 254, bulletColors[14]},
        {175, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {47, {
        {176, 323, 336, 212, bulletColors[ 0]},
        {177, 324, 337, 215, bulletColors[ 1]},
        {178, 324, 338, 218, bulletColors[ 2]},
        {179, 325, 339, 221, bulletColors[ 3]},
        {180, 325, 340, 224, bulletColors[ 4]},
        {181, 326, 341, 227, bulletColors[ 5]},
        {182, 326, 342, 230, bulletColors[ 6]},
        {183, 327, 343, 233, bulletColors[ 7]},
        {184, 327, 344, 236, bulletColors[ 8]},
        {185, 328, 345, 239, bulletColors[ 9]},
        {186, 328, 346, 242, bulletColors[10]},
        {187, 328, 347, 245, bulletColors[11]},
        {188, 329, 348, 248, bulletColors[12]},
        {189, 329, 349, 251, bulletColors[13]},
        {190, 329, 350, 254, bulletColors[14]},
        {191, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {48, {
        {208, 323, 336, 212, bulletColors[ 0]},
        {209, 324, 337, 215, bulletColors[ 1]},
        {210, 324, 338, 218, bulletColors[ 2]},
        {211, 325, 339, 221, bulletColors[ 3]},
        {212, 325, 340, 224, bulletColors[ 4]},
        {213, 326, 341, 227, bulletColors[ 5]},
        {214, 326, 342, 230, bulletColors[ 6]},
        {215, 327, 343, 233, bulletColors[ 7]},
        {216, 327, 344, 236, bulletColors[ 8]},
        {217, 328, 345, 239, bulletColors[ 9]},
        {218, 328, 346, 242, bulletColors[10]},
        {219, 328, 347, 245, bulletColors[11]},
        {220, 329, 348, 248, bulletColors[12]},
        {221, 329, 349, 251, bulletColors[13]},
        {222, 329, 350, 254, bulletColors[14]},
        {223, 330, 351, 257, bulletColors[15]}
    }, 2.8f, 3, 6, 6, 0},
    {49, {
        {224, 323, 336, 212, bulletColors[ 0]},
        {225, 324, 337, 215, bulletColors[ 1]},
        {226, 324, 338, 218, bulletColors[ 2]},
        {227, 325, 339, 221, bulletColors[ 3]},
        {228, 325, 340, 224, bulletColors[ 4]},
        {229, 326, 341, 227, bulletColors[ 5]},
        {230, 326, 342, 230, bulletColors[ 6]},
        {231, 327, 343, 233, bulletColors[ 7]},
        {232, 327, 344, 236, bulletColors[ 8]},
        {233, 328, 345, 239, bulletColors[ 9]},
        {234, 328, 346, 242, bulletColors[10]},
        {235, 328, 347, 245, bulletColors[11]},
        {236, 329, 348, 248, bulletColors[12]},
        {237, 329, 349, 251, bulletColors[13]},
        {238, 329, 350, 254, bulletColors[14]},
        {239, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {50, {
        {240, 323, 336, 212, bulletColors[ 0]},
        {241, 324, 337, 215, bulletColors[ 1]},
        {242, 324, 338, 218, bulletColors[ 2]},
        {243, 325, 339, 221, bulletColors[ 3]},
        {244, 325, 340, 224, bulletColors[ 4]},
        {245, 326, 341, 227, bulletColors[ 5]},
        {246, 326, 342, 230, bulletColors[ 6]},
        {247, 327, 343, 233, bulletColors[ 7]},
        {248, 327, 344, 236, bulletColors[ 8]},
        {249, 328, 345, 239, bulletColors[ 9]},
        {250, 328, 346, 242, bulletColors[10]},
        {251, 328, 347, 245, bulletColors[11]},
        {252, 329, 348, 248, bulletColors[12]},
        {253, 329, 349, 251, bulletColors[13]},
        {254, 329, 350, 254, bulletColors[14]},
        {255, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {51, {
        {256, 323, 336, 212, bulletColors[ 0]},
        {257, 324, 337, 215, bulletColors[ 1]},
        {258, 324, 338, 218, bulletColors[ 2]},
        {259, 325, 339, 221, bulletColors[ 3]},
        {260, 325, 340, 224, bulletColors[ 4]},
        {261, 326, 341, 227, bulletColors[ 5]},
        {262, 326, 342, 230, bulletColors[ 6]},
        {263, 327, 343, 233, bulletColors[ 7]},
        {264, 327, 344, 236, bulletColors[ 8]},
        {265, 328, 345, 239, bulletColors[ 9]},
        {266, 328, 346, 242, bulletColors[10]},
        {267, 328, 347, 245, bulletColors[11]},
        {268, 329, 348, 248, bulletColors[12]},
        {269, 329, 349, 251, bulletColors[13]},
        {270, 329, 350, 254, bulletColors[14]},
        {271, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {52, {
        {272, 323, 336, 212, bulletColors[ 0]},
        {273, 324, 337, 215, bulletColors[ 1]},
        {274, 324, 338, 218, bulletColors[ 2]},
        {275, 325, 339, 221, bulletColors[ 3]},
        {276, 325, 340, 224, bulletColors[ 4]},
        {277, 326, 341, 227, bulletColors[ 5]},
        {278, 326, 342, 230, bulletColors[ 6]},
        {279, 327, 343, 233, bulletColors[ 7]},
        {280, 327, 344, 236, bulletColors[ 8]},
        {281, 328, 345, 239, bulletColors[ 9]},
        {282, 328, 346, 242, bulletColors[10]},
        {283, 328, 347, 245, bulletColors[11]},
        {284, 329, 348, 248, bulletColors[12]},
        {285, 329, 349, 251, bulletColors[13]},
        {286, 329, 350, 254, bulletColors[14]},
        {287, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 4, 6, 6, 0},
    {53, {
        {288, 323, 336, 212, bulletColors[ 0]},
        {289, 324, 337, 215, bulletColors[ 1]},
        {290, 324, 338, 218, bulletColors[ 2]},
        {291, 325, 339, 221, bulletColors[ 3]},
        {292, 325, 340, 224, bulletColors[ 4]},
        {293, 326, 341, 227, bulletColors[ 5]},
        {294, 326, 342, 230, bulletColors[ 6]},
        {295, 327, 343, 233, bulletColors[ 7]},
        {296, 327, 344, 236, bulletColors[ 8]},
        {297, 328, 345, 239, bulletColors[ 9]},
        {298, 328, 346, 242, bulletColors[10]},
        {299, 328, 347, 245, bulletColors[11]},
        {300, 329, 348, 248, bulletColors[12]},
        {301, 329, 349, 251, bulletColors[13]},
        {302, 329, 350, 254, bulletColors[14]},
        {303, 330, 351, 257, bulletColors[15]}
    }, 4.0f, 3, 6, 6, 0},
    {54, {
        {320, 329, 340, 224, bulletColors[ 4]},
        {321, 330, 336, 212, bulletColors[ 0]},
        {322, 324, 337, 215, bulletColors[ 1]}
    }, 4, 3, 0, 6, 0},
    {74, {
        {368, 323,   0, 260, bulletColors[ 0]},
        {369, 324,   0, 263, bulletColors[ 2]},
        {370, 325,   0, 266, bulletColors[ 4]},
        {371, 326,   0, 269, bulletColors[ 6]},
        {372, 327,   0, 272, bulletColors[ 8]},
        {373, 328,   0, 275, bulletColors[10]},
        {374, 329,   0, 278, bulletColors[13]},
        {375, 330,   0, 281, bulletColors[15]}
    }, 8.5f, 1, 6, 12, 0},
    {75, {
        {376, 323,   0, 260, bulletColors[ 0]},
        {377, 324,   0, 263, bulletColors[ 2]},
        {378, 325,   0, 266, bulletColors[ 4]},
        {379, 326,   0, 269, bulletColors[ 6]},
        {380, 327,   0, 272, bulletColors[ 8]},
        {381, 328,   0, 275, bulletColors[10]},
        {382, 329,   0, 278, bulletColors[13]},
        {383, 330,   0, 281, bulletColors[15]}
    }, 8.5f, 1, 6, 12, 0},
    {76, {
        {392, 323,   0, 260, bulletColors[ 0]},
        {393, 324,   0, 263, bulletColors[ 2]},
        {394, 325,   0, 266, bulletColors[ 4]},
        {395, 326,   0, 269, bulletColors[ 6]},
        {396, 327,   0, 272, bulletColors[ 8]},
        {397, 328,   0, 275, bulletColors[10]},
        {398, 329,   0, 278, bulletColors[13]},
        {399, 330,   0, 281, bulletColors[15]}
    }, 6, 2, 6, 12, 0},
    {77, {
        {400, 323,   0, 260, bulletColors[ 0]},
        {401, 324,   0, 263, bulletColors[ 2]},
        {402, 325,   0, 266, bulletColors[ 4]},
        {403, 326,   0, 269, bulletColors[ 6]},
        {404, 327,   0, 272, bulletColors[ 8]},
        {405, 328,   0, 275, bulletColors[10]},
        {406, 329,   0, 278, bulletColors[13]},
        {407, 330,   0, 281, bulletColors[15]}
    }, 6, 2, 6, 12, 0},
    {78, {
        {408, 323,   0, 260, bulletColors[ 0]},
        {409, 324,   0, 263, bulletColors[ 2]},
        {410, 325,   0, 266, bulletColors[ 4]},
        {411, 326,   0, 269, bulletColors[ 6]},
        {412, 327,   0, 272, bulletColors[ 8]},
        {413, 328,   0, 275, bulletColors[10]},
        {414, 329,   0, 278, bulletColors[13]},
        {415, 330,   0, 281, bulletColors[15]}
    }, 7, 2, 6, 12, 0},
    {79, {
        {416, 323,   0, 260, bulletColors[ 0]},
        {417, 324,   0, 263, bulletColors[ 2]},
        {418, 325,   0, 266, bulletColors[ 4]},
        {419, 326,   0, 269, bulletColors[ 6]},
        {420, 327,   0, 272, bulletColors[ 8]},
        {421, 328,   0, 275, bulletColors[10]},
        {422, 329,   0, 278, bulletColors[13]},
        {423, 330,   0, 281, bulletColors[15]}
    }, 7, 1, 6, 12, 0},
    {80, {
        {424, 323,   0, 260, bulletColors[ 0]},
        {425, 324,   0, 263, bulletColors[ 2]},
        {426, 325,   0, 266, bulletColors[ 4]},
        {427, 326,   0, 269, bulletColors[ 6]},
        {428, 327,   0, 272, bulletColors[ 8]},
        {429, 328,   0, 275, bulletColors[10]},
        {430, 329,   0, 278, bulletColors[13]},
        {431, 330,   0, 281, bulletColors[15]}
    }, 7, 1, 6, 12, 0},
    {110,FIXED_BULLET(266,4),    6,2,7,12,0},
    {111,FIXED_BULLET(263,2),    6,2,8,12,0},
    {112,FIXED_BULLET(269,6),    4,2,9,12,0},
    {113,FIXED_BULLET(278,13),   4,2,10,12,0},
    {83, {
        {444, 323,   0, 260, bulletColors[ 0]},
        {445, 324,   0, 263, bulletColors[ 2]},
        {446, 325,   0, 266, bulletColors[ 4]},
        {447, 326,   0, 269, bulletColors[ 6]},
        {448, 327,   0, 272, bulletColors[ 8]},
        {449, 328,   0, 275, bulletColors[10]},
        {450, 329,   0, 278, bulletColors[13]},
        {451, 330,   0, 281, bulletColors[15]}
    }, 10, 1, 6, 12, 0},
    {81, {
        {384, 323,   0, 260, bulletColors[ 0]},
        {385, 324,   0, 263, bulletColors[ 2]},
        {386, 325,   0, 266, bulletColors[ 4]},
        {387, 326,   0, 269, bulletColors[ 6]},
        {388, 327,   0, 272, bulletColors[ 8]},
        {389, 328,   0, 275, bulletColors[10]},
        {390, 329,   0, 278, bulletColors[13]},
        {391, 330,   0, 281, bulletColors[15]}
    }, 7, 1, 6, 12, 0},
    {84, {
        {452, 323,   0, 260, bulletColors[ 0]},
        {453, 324,   0, 263, bulletColors[ 2]},
        {454, 325,   0, 266, bulletColors[ 4]},
        {455, 326,   0, 269, bulletColors[ 6]},
        {456, 327,   0, 272, bulletColors[ 8]},
        {457, 328,   0, 275, bulletColors[10]},
        {458, 329,   0, 278, bulletColors[13]},
        {459, 330,   0, 281, bulletColors[15]}
    }, 4, 3, 6, 12, 0},
    {82, {
        {432,   0,   0, 284, bulletColors[ 2]},
        {433,   0,   0, 287, bulletColors[ 6]},
        {434,   0,   0, 290, bulletColors[10]},
        {435,   0,   0, 293, bulletColors[13]}
    }, 14, 0, 6, 60, 0},
    {318, {
        {548,   0,   0, 260, bulletColors[ 0]},
        {549,   0,   0, 263, bulletColors[ 2]},
        {550,   0,   0, 266, bulletColors[ 4]},
        {551,   0,   0, 269, bulletColors[ 6]},
        {552,   0,   0, 272, bulletColors[ 8]},
        {553,   0,   0, 275, bulletColors[10]},
        {554,   0,   0, 278, bulletColors[13]},
        {555,   0,   0, 281, bulletColors[15]}
    }, 12, 2, 6, 60, 0},
    {109, {
        {468, 323, 336, 212, bulletColors[ 0]},
        {469, 324, 337, 215, bulletColors[ 1]},
        {470, 324, 338, 218, bulletColors[ 2]},
        {471, 325, 339, 221, bulletColors[ 3]},
        {472, 325, 340, 224, bulletColors[ 4]},
        {473, 326, 341, 227, bulletColors[ 5]},
        {474, 326, 342, 230, bulletColors[ 6]},
        {475, 327, 343, 233, bulletColors[ 7]},
        {476, 327, 344, 236, bulletColors[ 8]},
        {477, 328, 345, 239, bulletColors[ 9]},
        {478, 328, 346, 242, bulletColors[10]},
        {479, 328, 347, 245, bulletColors[11]},
        {480, 329, 348, 248, bulletColors[12]},
        {481, 329, 349, 251, bulletColors[13]},
        {482, 329, 350, 254, bulletColors[14]},
        {483, 330, 351, 257, bulletColors[15]}
    }, 2.4f, 5, 6, 8, 0},
    {55, {
        {144, 323, 336, 212, bulletColors[ 0]},
        {145, 324, 337, 215, bulletColors[ 1]},
        {146, 324, 338, 218, bulletColors[ 2]},
        {147, 325, 339, 221, bulletColors[ 3]},
        {148, 325, 340, 224, bulletColors[ 4]},
        {149, 326, 341, 227, bulletColors[ 5]},
        {150, 326, 342, 230, bulletColors[ 6]},
        {151, 327, 343, 233, bulletColors[ 7]},
        {152, 327, 344, 236, bulletColors[ 8]},
        {153, 328, 345, 239, bulletColors[ 9]},
        {154, 328, 346, 242, bulletColors[10]},
        {155, 328, 347, 245, bulletColors[11]},
        {156, 329, 348, 248, bulletColors[12]},
        {157, 329, 349, 251, bulletColors[13]},
        {158, 329, 350, 254, bulletColors[14]},
        {159, 330, 351, 257, bulletColors[15]}
    }, 3.2f, 4, 6, 8, 0},
    {56, {
        {192, 323, 336, 212, bulletColors[ 0]},
        {193, 324, 337, 215, bulletColors[ 1]},
        {194, 324, 338, 218, bulletColors[ 2]},
        {195, 325, 339, 221, bulletColors[ 3]},
        {196, 325, 340, 224, bulletColors[ 4]},
        {197, 326, 341, 227, bulletColors[ 5]},
        {198, 326, 342, 230, bulletColors[ 6]},
        {199, 327, 343, 233, bulletColors[ 7]},
        {200, 327, 344, 236, bulletColors[ 8]},
        {201, 328, 345, 239, bulletColors[ 9]},
        {202, 328, 346, 242, bulletColors[10]},
        {203, 328, 347, 245, bulletColors[11]},
        {204, 329, 348, 248, bulletColors[12]},
        {205, 329, 349, 251, bulletColors[13]},
        {206, 329, 350, 254, bulletColors[14]},
        {207, 330, 351, 257, bulletColors[15]}
    }, 3.2f, 4, 6, 8, 0},
    {57, {
        {304, 323, 336, 212, bulletColors[ 0]},
        {305, 324, 337, 215, bulletColors[ 1]},
        {306, 324, 338, 218, bulletColors[ 2]},
        {307, 325, 339, 221, bulletColors[ 3]},
        {308, 325, 340, 224, bulletColors[ 4]},
        {309, 326, 341, 227, bulletColors[ 5]},
        {310, 326, 342, 230, bulletColors[ 6]},
        {311, 327, 343, 233, bulletColors[ 7]},
        {312, 327, 344, 236, bulletColors[ 8]},
        {313, 328, 345, 239, bulletColors[ 9]},
        {314, 328, 346, 242, bulletColors[10]},
        {315, 328, 347, 245, bulletColors[11]},
        {316, 329, 348, 248, bulletColors[12]},
        {317, 329, 349, 251, bulletColors[13]},
        {318, 329, 350, 254, bulletColors[14]},
        {319, 330, 351, 257, bulletColors[15]}
    }, 4, 3, 6, 8, 0},
    {161, {
        {352, -1, 336, 212,  0}, {353, -1, 337, 215,  1},
        {354, -1, 338, 218,  2}, {355, -1, 339, 221,  3},
        {356, -1, 340, 224,  4}, {357, -1, 341, 227,  5},
        {358, -1, 342, 230,  6}, {359, -1, 343, 233,  7},
        {360, -1, 344, 236,  8}, {361, -1, 345, 239,  9},
        {362, -1, 346, 242, 10}, {363, -1, 347, 245, 11},
        {364, -1, 348, 248, 12}, {365, -1, 349, 251, 13},
        {366, -1, 350, 254, 14}, {367, -1, 351, 257, 15}
    }, 4, 2, 6, 30, 0},
    {320,FIXED_BULLET(263,2),    4,3,6,12,0},
    {321,FIXED_BULLET(269,6),    4,3,6,12,0},
    {322,FIXED_BULLET(278,13),   4,3,6,12,0},
    {323,FIXED_BULLET(266,4),    4,3,6,12,0},
    {324, {
        {568, 323,   0, 260, bulletColors[ 0]},
        {569, 324,   0, 263, bulletColors[ 2]},
        {570, 325,   0, 266, bulletColors[ 4]},
        {571, 326,   0, 269, bulletColors[ 6]},
        {572, 327,   0, 272, bulletColors[ 8]},
        {573, 328,   0, 275, bulletColors[10]},
        {574, 329,   0, 278, bulletColors[13]},
        {575, 330,   0, 281, bulletColors[15]}
    }, 5, 2, 6, 12, 0},
    {329, {
        {596, 323,   0, 260, bulletColors[ 0]},
        {597, 324,   0, 263, bulletColors[ 2]},
        {598, 325,   0, 266, bulletColors[ 4]},
        {599, 326,   0, 269, bulletColors[ 6]},
        {600, 327,   0, 272, bulletColors[ 8]},
        {601, 328,   0, 275, bulletColors[10]},
        {602, 329,   0, 278, bulletColors[13]},
        {603, 330,   0, 281, bulletColors[15]}
    }, 10, 1, 6, 12, 0},
    {330, {
        {604, 323,   0, 260, bulletColors[ 0]},
        {605, 324,   0, 263, bulletColors[ 2]},
        {606, 325,   0, 266, bulletColors[ 4]},
        {607, 326,   0, 269, bulletColors[ 6]},
        {608, 327,   0, 272, bulletColors[ 8]},
        {609, 328,   0, 275, bulletColors[10]},
        {610, 329,   0, 278, bulletColors[13]},
        {611, 330,   0, 281, bulletColors[15]}
    }, 10, 1, 6, 12, 0},
    {331,LARGE_BULLET,           28,0,6,60,0},
    {332,LARGE_BULLET,           28,0,6,60,0},
    {325, {
        {576, 323,   0, 260, bulletColors[ 0]},
        {577, 324,   0, 263, bulletColors[ 2]},
        {578, 325,   0, 266, bulletColors[ 4]},
        {579, 326,   0, 269, bulletColors[ 6]},
        {580, 327,   0, 272, bulletColors[ 8]},
        {581, 328,   0, 275, bulletColors[10]},
        {582, 329,   0, 278, bulletColors[13]},
        {583, 330,   0, 281, bulletColors[15]}
    }, 7, 2, 6, 12, 0},
    {326, {
        {584, 323,   0, 260, bulletColors[ 0]},
        {585, 324,   0, 263, bulletColors[ 2]},
        {586, 325,   0, 266, bulletColors[ 4]},
        {587, 326,   0, 269, bulletColors[ 6]},
        {588, 327,   0, 272, bulletColors[ 8]},
        {589, 328,   0, 275, bulletColors[10]},
        {590, 329,   0, 278, bulletColors[13]},
        {591, 330,   0, 281, bulletColors[15]}
    }, 7, 2, 6, 12, 0}
};

#undef FIXED_BULLET
#undef LARGE_BULLET

static int BulletSpriteValue(SprtInf *spr, int index)
{
    auto bullet = (EtamaInf *)spr->userData;
    if (g_BulletTypes[bullet->getBaseType()].values[0][0] >= 0)
        return g_BulletTypes[bullet->getBaseType()].values[bullet->getEtamaSubType()][index];
    else
        return index;
}

BulletInf::BulletInf() noexcept
{
    DebugPrint("initialize BulletInf\n");
}

void BulletInf::Stop()
{
    if (calc)
        calc->resetFuncActive();
    if (draw)
        draw->resetFuncActive();
    for (auto &bullet : pool)
        bullet.pattern.reset();
}

int BulletInf::Init(int index)
{
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_BULLET,"bullet.anm"))) {
        g_Log.addLog("敵弾データが見つかりません。データが壊れています\r\n");
        return -1;
    }
    g_GameData.GetSlot(index)->SetBullet(this);
    setSlot(index);
    g_Sprt->setFieldIndex(player);
    first = pool.data();
    pool[Capacity].state = EtamaInf::End;
    calc = createCalcFuncStop(38,calcFunc,this);
    draw = createDrawFuncStop(41,drawFunc,this);
    free.Init(nullptr);
    live.Init(nullptr);
    int i = 0;

    for (auto &bullet : TAKE_RANGE(pool, Capacity)) {
        bullet.index = i++;
        free.InsertFirst(&bullet.link);
    }
    return 0;
}

BulletInf::~BulletInf()
{
    for (auto &bullet : pool)
        bullet.pattern.reset();
    g_GameData.GetSlot(player)->SetBullet(nullptr);
    DebugPrint("shutdown BulletInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Sprt->setEraseGroup(SPRT_GROUP_BULLET,false);
}

BulletInf *startBullet(int index)
{
    auto bullets = NEW_OBJECT(BulletInf);
    if (!bullets)
        return nullptr;
    if (bullets->Init(index))
        goto error;
    return bullets;
error:
    if (bullets) {
        DELETE_OBJECT(bullets);
    }
    return nullptr;
}

void endBullet(int index)
{
    g_GameData.GetSlot(index)->deleteBullet();
}

BulletTypeInf *getEtamaData(int type)
{
    return &g_BulletTypes[type];
}

int BulletInf::calcFunc(void *p)
{
    if (g_Game && g_Game->isPaused())
        return 1;
    ++static_cast<BulletInf *>(p)->frameCount;
    return static_cast<BulletInf *>(p)->Calc();
}

int BulletInf::drawFunc(void *p)
{
    if (g_Game && g_Game->isLoading())
        return 1;
    return static_cast<BulletInf *>(p)->Draw();
}

int BulletInf::Calc()
{
    g_Sprt->setFieldIndex(player);
    activeCount = 0;
    heads[0] = heads[1] = heads[2] = heads[3] = heads[4] = heads[5] = nullptr;
    tails[0] = tails[1] = tails[2] = tails[3] = tails[4] = tails[5] = nullptr;
    for (auto node : live) {
        if (g_Game && g_Game->state.bit11)
            goto drawBullet;
        if ((**node)->flags.grazeOnly) {
            if (((**node)->state == EtamaInf::Appearing && (**node)->timer >= 8) || (**node)->state == EtamaInf::Flying) {
                (**node)->calcPlayerHit(1);
                goto drawBullet;
            }
        }
        if ((**node)->Calc())
            continue;
    drawBullet:
        if (!(**node)->flags.hidden) {
            if (heads[(**node)->layer]) {
                if (tails[(**node)->layer])
                    tails[(**node)->layer]->drawNext = node->getData();
            } else {
                heads[(**node)->layer] = **node;
            }
            tails[(**node)->layer] = **node;
            (**node)->drawNext = nullptr;
        }
        ++activeCount;
        (**node)->timer++;
    }
    return 1;
}

int EtamaInf::Calc()
{
    if (!flags.updated && move())
        return -1;
    if (effect != 0)
        effect.setOrigin(position);
    switch (state) {
    case Appearing:
        if (timer >= 8) {
            if (calcPlayerHit(0) == PLAYER_HIT)
                break;
        }
    case Flying:
        if (!flags.hidden && calcPlayerHit(0) == PLAYER_HIT)
            break;
        break;
    }
    flags.updated = 0;
    return 0;
}

int BulletInf::Draw(int i)
{
    auto p = heads[i];
    while (p) {
        p->sprite->world = p->position;
        if (p->sprite->flags.autoRotate)
            p->sprite->setRotateZ(normalizeAngleAdd(p->angle,PI/2));
        if (p->flags.scaled)
            p->sprite->setScale2(p->scale,p->scale);
        g_Sprt->drawSprt(p->sprite);
        p = p->drawNext;
    }
    return 1;
}

int BulletInf::Draw()
{
    g_Sprt->setCamera(LAYER_INGAME_ENTITY_START,player);
    for (int i = 0; i < LayerCount; ++i)
        Draw(i);
    return 1;
}

PlayerHitResult EtamaInf::calcPlayerHit(int grazeOnly)
{
    PlayerHitResult result = PLAYER_NO_HIT;
    int grazed = 0;
    sprite->setColorMode(0);
    sprite->setPosition(zeroVector);
    if (flags.moving && size.x > 0) {
        timeScale = 1.f;
        if (!flags.scaled) {
            if (!flags.circle)
                result = slot->getPlayer()->HitBox(position,size,grazeOnly);
            else
                result = slot->getPlayer()->HitCircle(position,size.x,grazeOnly);
        } else {
            if (!flags.circle) {
                Vector2 scaled = size*scale;
                result = slot->getPlayer()->HitBox(position,scaled,grazeOnly);
            } else
                result = slot->getPlayer()->HitCircle(position,size.x*scale,grazeOnly);
        }
        if (grazed && !result)
            result = PLAYER_GRAZE;
        if (!result) {
            outOfRangeTime++;
            if (outOfRangeTime >= 60 && !grazesLeft) {
                grazesLeft = 3;
                grazeTimer = 0;
            }
        }
        if (result == PLAYER_HIT && !protectedTime) {
        remove:
            state = Hit;
            sprite->sendInterrupt(1);
            if (effect.hasSprt())
                effect.sendInterrupt(1);
            if (clearScript >= 0) {
                auto spr = slot->getBullet()->getSprtGroup()->sprtNew(nullptr,clearScript,position).getSprt();
                if (flags.clearMode == 1)
                    spr->sendInterrupt3();
                FVector offset = velocity*g_GameSpeed.Get()*10;
                spr->setInterpPosition(30,6,zeroVector,offset);
                if (flags.clearMode == 2) {
                    EffectParam param;
                    param.position = position;
                    param.color = color;
                    slot->getEffect()->New(4,&param);
                }
            }
        } else if (result == PLAYER_GRAZE) {
            if (grazesLeft && grazeTimer.IsMultiple(grazeInterval)) {
                slot->getPlayer()->Graze(position,color.Get());
                grazeTimer = 0;
                --grazesLeft;
                if (getCharaData(0)->isGrazeAttackEnabled()) {
                    getCharaData(0)->addGrazeCounter(1);
                    if (getCharaData(0)->getGrazeCounter() > 22 && !protectedTime) {
                        getWeaponStone(0)->getStoneAttack()->setStoneAttack(true);
                        if (getCharaData(0)->isAttackEnabled())
                            getCharaData(0)->setGrazeCounter(g_GameRandom.Rand()%10+7);
                        else
                            getCharaData(0)->setGrazeCounter(g_GameRandom.Rand()%10);
                        goto remove;
                    }
                }
            }
            grazeTimer++;
            grazeDuration++;
            outOfRangeTime = 0;
            if (!mask.noGrazeEffect) {
                if (grazeDuration <= 1)
                    effect.sendInterrupt2();
                int green = 208-grazeDuration*2;
                if (green > 255)
                    green = 255;
                if (green < 96)
                    green = 96;
                sprite->setColorMode(1);
                sprite->setRGBA2(255,BYTE(green),128,255);
                FVector shake(g_EffectRandom.GetRandSigned(1),g_EffectRandom.GetRandSigned(1),0);
                sprite->setPosition(shake);
            }
        } else {
            if (grazeDuration != 0)
                effect.sendInterrupt3();
            grazeDuration = 0;
        }
    }
    return result;
}

int EtamaInf::move()
{
    flags.updated = 1;
    timer2++;
    if (flags.pendingDelete) {
        Delete();
        return -1;
    }
    float originalSpeed = g_GameSpeed.Get();
    if (state != Appearing && state != Hit && state != Clearing && !flags.hidden)
        g_GameSpeed = timeScale.GetFloat()*timeScale2.GetFloat();
    if (mask.resize) {
        scale = resize.Update();
        if (!resize.length()) {
            mask.resize = 0;
            if (scale == 1)
                flags.scaled = 0;
        }
    }
    switch (state) {
    case Appearing:
        position += velocity/2;
    appear:
        timeScale = 1.f;
        timeScale2 = 1.f;
        g_GameSpeed = 1;
        if (!sprite->getParams().i0)
            break;
        state = Flying;
    case Flying: {
    again:
        if (!mask.hide) {
            Exec();
            if (state == Appearing)
                goto appear;
        }
        int finished = 0;
        if (mask.initialSpeed)
            finished += RunInitialSpeed();
        if (mask.accelerate)
            finished += RunAccel();
        if (mask.accelerateTo)
            finished += RunAccel2();
        if (mask.turn)
            finished += ResetAngleStep();
        if (mask.change)
            finished += ResetAngle();
        if (mask.bounce)
            finished += Rebound();
        if (mask.guide)
            finished += Guide();
        if (mask.move)
            finished += MoveTo();
        if (mask.addVelocity)
            finished += AddVelocity();
        if (mask.delay)
            finished += Keep();
        if (mask.wait) {
            if (actions[ACT_WAIT].time <= 0) {
                mask.wait = 0;
                ++finished;
            } else
                actions[ACT_WAIT].time--;
        }
        if (mask.hide) {
            if (actions[ACT_HIDE].time <= 0) {
                mask.hide = 0;
                flags.hidden = 0;
                ++finished;
                goto again;
            } else {
                flags.hidden = 1;
                actions[ACT_HIDE].time--;
            }
        }
        if (finished)
            goto again;
        if (!flags.hidden)
            position += velocity*g_GameSpeed.Get();
        break;
    }
    case Hit:
        timeScale = 1.f;
        timeScale2 = 1.f;
        g_GameSpeed = 1;
        position += velocity*g_GameSpeed.Get()/2;
        break;
    case Clearing:
        timeScale = 1.f;
        timeScale2 = 1.f;
        g_GameSpeed = 1;
    }
    if (sprite->getTileData()) {
        if (mask.wrap)
            Repeat();
        if (!mask.delay && offscreenDelay < 1 &&
            frameOutTop(position,sprite->getTileData()->width*scale,sprite->getTileData()->height*scale)) {
            Delete();
            g_GameSpeed = originalSpeed;
            return -1;
        }
    }
    if (protectedTime)
        --protectedTime;
    if (offscreenDelay > 0)
        --offscreenDelay;
    if (!flags.hidden && sprite->anim()) {
        Delete();
        g_GameSpeed = originalSpeed;
        return -1;
    }
    g_GameSpeed = originalSpeed;
    return 0;
}

int EtamaInf::RunInitialSpeed()
{
    if (actions[ACT_INITIAL_SPEED].time <= 16) {
        float v = 5.f - actions[ACT_INITIAL_SPEED].time.GetFloat()*5.f/16;
        setSpeedXY(velocity,angle,v+speed);
    } else {
        mask.initialSpeed = 0;
        return 1;
    }
    actions[ACT_INITIAL_SPEED].time++;
    return 0;
}

int EtamaInf::RunAccel()
{
    if (actions[ACT_ACCEL].time >= actions[ACT_ACCEL].motion.duration) {
        mask.accelerate = 0;
        return 1;
    } else {
        speed += actions[ACT_ACCEL].speed*g_GameSpeed.Get();
        velocity += actions[ACT_ACCEL].velocity*g_GameSpeed.Get();
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f) {
            angle = atan2f(velocity.y,velocity.x);
            speed = getLengthXY(velocity);
        }
    }
    actions[ACT_ACCEL].time++;
    return 0;
}

int EtamaInf::RunAccel2()
{
    if (actions[ACT_ACCEL_TO].time >= actions[ACT_ACCEL_TO].motion.duration) {
        mask.accelerateTo = 0;
        return 1;
    } else {
        speed += actions[ACT_ACCEL_TO].speed*g_GameSpeed.Get();
        velocity += actions[ACT_ACCEL_TO].velocity*g_GameSpeed.Get();
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f) {
            angle = atan2f(velocity.y,velocity.x);
            speed = getLengthXY(velocity);
        }
    }
    actions[ACT_ACCEL_TO].time++;
    return 0;
}

int EtamaInf::ResetAngleStep()
{
    if (actions[ACT_TURN].time >= actions[ACT_TURN].motion.duration) {
        mask.turn = 0;
        return 1;
    } else {
        angle = normalizeAngleAdd(angle,actions[ACT_TURN].angle*g_GameSpeed.Get());
        speed += actions[ACT_TURN].speed*g_GameSpeed.Get();
        setSpeedXY(velocity,angle,speed);
    }
    actions[ACT_TURN].time++;
    return 0;
}

int EtamaInf::Guide()
{
    if (actions[ACT_GUIDE].time >= actions[ACT_GUIDE].motion.duration) {
        mask.guide = 0;
        return 1;
    } else {
        float aim = normalizeAngleAdd(actions[ACT_GUIDE].angle,slot->getPlayer()->getAim(position));
        FVector target;
        setSpeedXY(target,aim,actions[ACT_GUIDE].speed);
        velocity += (target-velocity)*actions[ACT_GUIDE].velocity.x;
        velocity.z = 0;
        speed = getLengthXY(velocity);
        angle = getPolarAngle(velocity);
    }
    actions[ACT_GUIDE].time++;
    return 0;
}

int EtamaInf::AddVelocity()
{
    if (actions[ACT_ADD_VELOCITY].time >= actions[ACT_ADD_VELOCITY].motion.duration) {
        mask.addVelocity = 0;
        return 1;
    } else
        position += actions[ACT_ADD_VELOCITY].velocity*g_GameSpeed.Get();
    actions[ACT_ADD_VELOCITY].time = 0;
    return 0;
}

int EtamaInf::MoveTo()
{
    if (actions[ACT_MOVE].time >= actions[ACT_MOVE].motion.duration) {
        mask.move = 0;
        position = actions[ACT_MOVE].velocity;
        speed = actions[ACT_MOVE].speed;
        setSpeedXY(velocity,angle,speed);
        velocity.z = 0;
        return 1;
    } else {
        if (actions[ACT_MOVE].time == 0)
            motion.setStart(position);
        FVector previous = position;
        velocity = motion.Update()-previous;
        if (fabsf(velocity.x) > .0001f || fabsf(velocity.y) > .0001f)
            angle = atan2f(velocity.y,velocity.x);
        velocity.z = 0;
    }
    actions[ACT_MOVE].time++;
    return 0;
}

int EtamaInf::Rebound()
{
    if ((slot->getBullet()->getReboundSize().x <= 0 &&
         frameOut(position,0,0,actions[ACT_BOUNCE].pos.x,actions[ACT_BOUNCE].pos.y)) ||
        (slot->getBullet()->getReboundSize().x > 0 &&
         frameOut(position,0,0,slot->getBullet()->getReboundSize().x,
                           slot->getBullet()->getReboundSize().y))) {
        int bounced = 0;
        if ((actions[ACT_BOUNCE].border.bounceSides & 1) && ReboundTop())
            bounced = 1;
        if ((actions[ACT_BOUNCE].border.bounceSides & 2) && ReboundBottom())
            bounced = 1;
        if ((actions[ACT_BOUNCE].border.bounceSides & 8) && ReboundRight())
            bounced = 1;
        if ((actions[ACT_BOUNCE].border.bounceSides & 4) && ReboundLeft())
            bounced = 1;
        if (bounced) {
            if (actions[ACT_BOUNCE].speed > -990.f)
                speed = actions[ACT_BOUNCE].speed;
            setSpeedXY(velocity,angle,speed);
            ++actions[ACT_BOUNCE].border.count;
            if (sound >= 0)
                g_Sound.Play(sound,0);
        }
        if (actions[ACT_BOUNCE].border.count >= actions[ACT_BOUNCE].border.limit) {
            mask.bounce = 0;
            return 1;
        }
    }
    return 0;
}

int EtamaInf::ReboundTop()
{
    float h = slot->getBullet()->getReboundSize().y <= 0
                ? actions[ACT_BOUNCE].pos.y
                : slot->getBullet()->getReboundSize().y;
    if (position.y < FIELD_HEIGHT/2-h/2) {
        if (!(actions[ACT_BOUNCE].border.bounceSides & 16)) {
            angle = -angle;
            position.y = FIELD_HEIGHT-h-position.y;
        }
        return 1;
    }
    return 0;
}

int EtamaInf::ReboundBottom()
{
    float h = slot->getBullet()->getReboundSize().y <= 0
                ? actions[ACT_BOUNCE].pos.y
                : slot->getBullet()->getReboundSize().y;
    if (position.y >= FIELD_HEIGHT/2+h/2) {
        if (!(actions[ACT_BOUNCE].border.bounceSides & 16)) {
            angle = -angle;
            position.y = FIELD_HEIGHT+h-position.y;
        }
        return 1;
    }
    return 0;
}

int EtamaInf::ReboundLeft()
{
    float w = slot->getBullet()->getReboundSize().x <= 0
                ? actions[ACT_BOUNCE].pos.x
                : slot->getBullet()->getReboundSize().x;
    if (position.x < -w/2) {
        if (!(actions[ACT_BOUNCE].border.bounceSides & 16)) {
            angle = -angle-PI;
            angle = normalizeAngleAdd(angle,0);
            position.x = -w-position.x;
        }
        return 1;
    }
    return 0;
}

int EtamaInf::ReboundRight()
{
    float w = slot->getBullet()->getReboundSize().x <= 0
                ? actions[ACT_BOUNCE].pos.x
                : slot->getBullet()->getReboundSize().x;
    if (position.x >= w/2) {
        if (!(actions[ACT_BOUNCE].border.bounceSides & 16)) {
            angle = -angle-PI;
            angle = normalizeAngleAdd(angle,0);
            position.x = w-position.x;
        }
        return 1;
    }
    return 0;
}

int EtamaInf::Repeat()
{
    int wrapped = 0;
    if (frameOutSprite(position,sprite->getTileData()->width,sprite->getTileData()->height)) {
        if ((actions[ACT_WRAP].border.sides & 1) && position.y < 0.0) {
            position.y += FIELD_HEIGHT+sprite->getTileData()->height;
            wrapped = 1;
            goto wrappedEdge;
        }
        if ((actions[ACT_WRAP].border.sides & 2) && position.y > FIELD_HEIGHT) {
            position.y -= FIELD_HEIGHT+sprite->getTileData()->height;
            wrapped = 1;
            goto wrappedEdge;
        }
        if ((actions[ACT_WRAP].border.sides & 4) && position.x < -FIELD_WIDTH/2) {
            position.x += FIELD_WIDTH+sprite->getTileData()->width;
            wrapped = 1;
            goto wrappedEdge;
        }
        if ((actions[ACT_WRAP].border.sides & 8) && position.x > FIELD_WIDTH/2) {
            position.x -= FIELD_WIDTH+sprite->getTileData()->width;
            wrapped = 1;
            goto wrappedEdge;
        }
        if (wrapped) {
        wrappedEdge:
            ++actions[ACT_WRAP].border.count;
            if (sound >= 0)
                g_Sound.Play(sound,0);
            if (actions[ACT_WRAP].border.count >= actions[ACT_WRAP].border.limit) {
                mask.wrap = 0;
                return 1;
            }
        }
    }
    return 0;
}

int EtamaInf::ResetAngle()
{
    float v;
    if (actions[ACT_CHANGE].time >= actions[ACT_CHANGE].change.interval) {
        if (sound >= 0)
            g_Sound.Play(sound,0);
        ++actions[ACT_CHANGE].change.count;
        switch (actions[ACT_CHANGE].change.mode) {
        case 0: case 5:
            angle += actions[ACT_CHANGE].angle;
            break;
        case 1: case 6:
            angle = slot->getPlayer()->getAim(position)+actions[ACT_CHANGE].angle;
            break;
        case 2:
            angle = actions[ACT_CHANGE].angle;
            break;
        case 3:
            angle = actions[ACT_CHANGE].angle;
            break;
        case 4:
            angle = actions[ACT_CHANGE].angle;
        }
        speed = actions[ACT_CHANGE].speed;
        v = speed;
        actions[ACT_CHANGE].time = 0;
        if (actions[ACT_CHANGE].change.count >= actions[ACT_CHANGE].change.limit) {
            setSpeedXY(velocity,angle,v);
            mask.change = 0;
            return 1;
        }
    } else
        v = speed - speed*actions[ACT_CHANGE].time.GetFloat()/actions[ACT_CHANGE].change.interval;
    setSpeedXY(velocity,angle,v);
    actions[ACT_CHANGE].time++;
    return 0;
}

static float GetCross(const Vector2 &a, const Vector2 &b)
{
    float value = a.x*b.y-a.y*b.x;
    return value;
}

static float GetDot(const Vector2 &a, const Vector2 &b)
{
    float value = a.x*b.x+a.y*b.y;
    return value;
}

int EtamaInf::Keep()
{
    actions[ACT_KEEP].time--;
    if (actions[ACT_KEEP].checkReturn &&
        frameOutSprite(position,sprite->getTileData()->width,sprite->getTileData()->height)) {
        Vector2 corner, direction;
        float cross[4] = {};
        float dot[4] = {};
        setSpeedXY(direction,angle,1);
        const float w = FIELD_WIDTH;
        const float h = FIELD_HEIGHT;
        corner.x = (-w-sprite->getTileData()->width)/2-position.x;
        corner.y = h/2+(-h-sprite->getTileData()->height)/2-position.y;
        GetNormal(&corner,&corner);
        cross[0] = GetCross(direction,corner);
        dot[0] = GetDot(direction,corner);
        corner.x = (w+sprite->getTileData()->width)/2-position.x;
        corner.y = h/2+(-h-sprite->getTileData()->height)/2-position.y;
        GetNormal(&corner,&corner);
        cross[1] = GetCross(direction,corner);
        dot[1] = GetDot(direction,corner);
        corner.x = (-w-sprite->getTileData()->width)/2-position.x;
        corner.y = h/2+(h+sprite->getTileData()->height)/2-position.y;
        GetNormal(&corner,&corner);
        cross[2] = GetCross(direction,corner);
        dot[2] = GetDot(direction,corner);
        corner.x = (w+sprite->getTileData()->width)/2-position.x;
        corner.y = h/2+(h+sprite->getTileData()->height)/2-position.y;
        GetNormal(&corner,&corner);
        cross[3] = GetCross(direction,corner);
        dot[3] = GetDot(direction,corner);
        float a = -999;
        for (int i = 0; i < 4; ++i) {
            if (cross[i] <= 0 && dot[i] > a && dot[i] >= 0)
                a = dot[i];
        }
        float b = -999;
        for (int i = 0; i < 4; ++i) {
            if (cross[i] >= 0 && dot[i] > b && dot[i] >= 0)
                b = dot[i];
        }
        if (a < -998 || b < -998) {
            mask.delay = 0;
            return 1;
        }
    }
    if (actions[ACT_KEEP].time <= 0) {
        mask.delay = 0;
        return 1;
    }
    return 0;
}

int BulletInf::Make(EtamaFireInf *shot, std::shared_ptr<EtamaArgInf> pattern)
{
    float aim = slot->getPlayer()->getAim(shot->position);
    for (int layer = 0; layer < shot->layers; ++layer) {
        for (int i = 0; i < shot->count; ++i) {
            int result = MakeOne(shot,pattern,i,layer,aim);
            if (result != 0) {
                if (result == 1)
                    goto done;
                else if (result == -1)
                    continue;
            }
        }
    }
done:
    if (pattern.get()->sound >= 0)
        g_Sound.Play(pattern.get()->sound,shot->position.x);
    return 0;
}

int EtamaInf::Break(int drop)
{
    int listIndex = player;
    g_Sprt->setFieldIndex(player);
    sprite->sendAnimInterrupt(1);
    effect.sendInterrupt1();
    if (!flags.hidden) {
        if (clearScript >= 0) {
            slot->getBullet()->setBulletEffect(this->index,
                slot->getBullet()->getSprtGroup()->sprtNew("bullet",clearScript,position));
            if (flags.clearMode == 1)
                slot->getBullet()->getEffect(this->index).sendInterrupt3();
            if (flags.clearMode == 2) {
                EffectParam param;
                param.position = position;
                param.position.z = 0;
                param.color = color;
                slot->getEffect()->New(4,&param);
            }
        }
        g_Sound.Play(71,position.x);
        BreakItem(position,drop);
    }
    position += velocity * g_GameSpeed.Get() / 2;
    state = Clearing;
    timeScale = 1.f;
    timeScale2 = 1.f;
    timer = 0;
    g_Sprt->setFieldIndex(listIndex);
    return 0;
}

int BulletInf::BreakAll(int drop)
{
    int count = 0;
    for (auto node : getList()) {
        auto bullet = node->getData();
        if (bullet->state == EtamaInf::Inactive || bullet->state == EtamaInf::Hit)
            continue;
        bullet->Break(drop);
        ++count;
    }
    return count;
}

int BulletInf::BreakArea(const FVector &pos, const FVector &size, float angle, int drop, int mode)
{
    FVector min, max;
    int count = 0;
    max = size / 2;
    min = pos - max;
    max = pos + max;
    for (auto node : getList()) {
        auto bullet = node->getData();
        if (bullet->state != EtamaInf::Appearing && bullet->state != EtamaInf::Flying)
            continue;
        if (bullet->protectedTime)
            continue;
        if (!isHitRectCircle(pos.x,pos.y,size.x,size.y,angle,bullet->position.x,bullet->position.y,
                        bullet->size.x*bullet->scale) ||
            !isHitRectCircle(0,FIELD_HEIGHT/2,FIELD_WIDTH,FIELD_HEIGHT,0,bullet->position.x,
                        bullet->position.y,bullet->size.x*bullet->scale))
            continue;
        ++count;
        ++cancelled;
        bullet->flags.clearMode = mode;
        bullet->Break(drop);
    }
    return count;
}

static int isInCircle(const FVector &a, const FVector &b, float radius)
{
    FVector v;
    v = a-b;
    return getDistanceSqPos(v) <= radius*radius;
}

int BulletInf::BreakArea(const FVector &pos, float radius, int drop, int limit, int mode)
{
    int count = 0;
    for (auto node : getList()) {
        auto bullet = node->getData();
        if (bullet->state != EtamaInf::Appearing && bullet->state != EtamaInf::Flying)
            continue;
        if (bullet->protectedTime)
            continue;
        if (isInCircle(bullet->position,pos,radius + bullet->size.x/2)) {
            bullet->flags.clearMode = mode;
            bullet->Break(drop);
            --limit;
            ++cancelled;
            ++count;
            if (limit <= 0)
                return count;
        }
    }
    return count;
}

int BulletInf::BreakCircle(const FVector &pos, float radius, int drop)
{
    int count = 0;
    for (auto node : live) {
        auto bullet = node->getData();
        if (bullet->state != EtamaInf::Appearing && bullet->state != EtamaInf::Flying)
            continue;
        if (isInCircle(bullet->position,pos,radius + bullet->size.x/2)) {
            bullet->Break(drop);
            ++cancelled;
            ++count;
        }
    }
    return count;
}

void BulletInf::ResetPool()
{
    g_Sprt->setEraseGroup(SPRT_GROUP_BULLET,false);
    std::memset(pool.data(),0,sizeof(pool));
    first = pool.data();
    pool[Capacity].state = EtamaInf::End;
    effects.fill(SprtID(0));
    free.Init(nullptr);
    int i = 0;

    for (auto &bullet : TAKE_RANGE(pool, Capacity)) {
        bullet.link.InitData(&bullet);
        bullet.index = i++;
        free.InsertFirst(&bullet.link);
    }
    live.Init(nullptr);
    setPosition(0,0);
    drops = 0;
    state286d90 = 0;
    state286d94 = 0;
    state286d98 = 0;
}

int BulletInf::BreakCircle(const FVector &pos, float radius, std::function<int(FVector &)> check)
{
    int count = 0;
    for (auto node : getList()) {
        auto bullet = node->getData();
        if (bullet->state != EtamaInf::Appearing && bullet->state != EtamaInf::Flying)
            continue;
        if (bullet->protectedTime)
            continue;
        if (isInCircle(bullet->position,pos,radius + bullet->size.x/2) && check(bullet->position)) {
            bullet->flags.clearMode = 0;
            bullet->Break(0);
            ++cancelled;
            ++count;
        }
    }
    return count;
}

void EtamaInf::BreakItem(const FVector &pos, int drop)
{
    if (drop && !frameOut(pos,32,32)) {
        ++slot->getBullet()->drops;
        if (drop == 1)
            slot->getItem()->NewWithSpread(pos,1,ITEM_RANDOM_STONE);
        else if (drop == 4) {
            if (slot->getBullet()->drops % 5 == 0 ||
                (slot->getBullet()->drops % 5 == 2 && g_GameRandom.Rand() % 2 == 0) ||
                (slot->getBullet()->drops % 5 == 4 && g_GameRandom.Rand() % 3 == 0)) {
                slot->getItem()->New(ITEM_POINT, pos);
            } else {
                slot->getItem()->NewWithSpread(pos,1,ITEM_RANDOM_STONE);
            }
        }
    }
}

int BulletInf::MakeOne(EtamaFireInf *shot, std::shared_ptr<EtamaArgInf> pattern, int index, int layer, float aim)
{
    auto item = free.getTop();
    if (!item)
        return 1;
    auto bullet = item->getData();
    bullet->link.Cut();
    live.InsertFirst(&bullet->link);
    auto arg = pattern.get();
    bullet->pattern = std::move(pattern);
    bullet->setSlot(player);
    float angle = 0;
    bullet->timeScale = 1.f;
    bullet->timeScale2 = 1.f;
    float speed = shot->layers > 1 ? shot->speed-(shot->speed-shot->speed2)*layer/(shot->layers-1.f) : shot->speed;
    bullet->initialSpeed = speed;
    switch (arg->mode) {
    case FIRE_AIMED_FAN:
    case FIRE_FAN:
        angle += shot->count & 1 ? ((index+1)/2)*shot->step : (index/2)*shot->step+shot->step*.5f;
        if (index & 1)
            angle *= -1;
        if (arg->mode == FIRE_AIMED_FAN)
            angle += aim;
        angle += shot->angle;
        break;
    case FIRE_AIMED_RING:
        angle += aim;
        [[fallthrough]];
    case FIRE_RING:
        angle += index*(PI*2)/shot->count;
        angle += layer*shot->step+shot->angle;
        break;
    case FIRE_AIMED_OFFSET_RING:
        angle += aim;
        [[fallthrough]];
    case FIRE_OFFSET_RING:
        angle += PI/shot->count;
        angle += index*(PI*2)/shot->count;
        angle += layer*shot->step+shot->angle;
        break;
    case FIRE_RANDOM_ANGLE:
        angle = shot->angle+g_GameRandom.GetRandSigned(shot->step);
        break;
    case FIRE_RANDOM_SPEED_RING:
        speed = shot->speed+g_GameRandom.GetRandFloat(shot->speed2);
        angle += index*(PI*2)/shot->count;
        angle += layer*shot->step+shot->angle;
        break;
    case FIRE_RANDOM:
        angle = shot->angle+g_GameRandom.GetRandSigned(shot->step);
        speed = shot->speed+g_GameRandom.GetRandFloat(shot->speed2);
        break;
    case FIRE_AIMED_PAIRED_RING:
    case FIRE_PAIRED_RING:
        angle = index*(PI*2)/shot->count;
        if (shot->layers & 1) {
            angle += ((layer+1)/2)*shot->step;
            if (shot->layers > 1)
                speed = ((layer+1)&0xfffe)*(shot->speed2-shot->speed)/(shot->layers-1)+shot->speed;
        } else {
            angle += (layer/2)*shot->step+shot->step*.5f;
            if (shot->layers > 1)
                speed = (layer&0xfffe)*(shot->speed2-shot->speed)/(shot->layers-1)+shot->speed;
        }
        if (layer & 1)
            angle *= -1;
        if (arg->mode == FIRE_AIMED_PAIRED_RING)
            angle += aim;
        angle += shot->angle;
        break;
    case FIRE_ELLIPSE: {
        float phase = index*(PI*2)/shot->count;
        angle = phase;
        float x = shot->speed*cosf(angle);
        float y = shot->speed2*sinf(angle);
        speed = getDistance(x,y);
        angle = atan2f(y,x)+shot->angle;
        break;
    }
    case FIRE_SINE_RING: {
        float a = index*(PI*2)/shot->count+PI/shot->count;
        angle += a+shot->angle;
        speed = (1-fabsf(sinf(a))*shot->speed2)*speed;
        break;
    }
    }
    bullet->speed = speed;
    bullet->angle = normalizeAngleAdd(angle,0);
    bullet->position = shot->position;
    if (arg->radius != 0) {
        FVector delta;
        setSpeedXY(delta,bullet->angle,arg->radius);
        bullet->position.x += delta.x;
        bullet->position.y += delta.y;
    }
    bullet->position.z = .1f;
    bullet->state = EtamaInf::Flying;
    bullet->flags.active = 1;
    bullet->timer = 0;
    bullet->timer2 = 0;
    bullet->protectedTime = 0;
    bullet->scale = 1;
    bullet->resize.Init();
    setSpeedXY(bullet->velocity,angle,speed);
    bullet->variant = short(shot->color);
    bullet->type = short(shot->type);
    bullet->state54 = 0;
    bullet->flags.pendingDelete = 0;
    bullet->flags.bit2 = 0;
    bullet->flags.moving = 1;
    bullet->grazeInterval = 60;
    bullet->grazeTimer = 0;
    bullet->grazeDuration = 0;
    bullet->outOfRangeTime = 0;
    bullet->grazesLeft = 3;
    bullet->sprite = g_Sprt->getNewSprt();
    bullet->sprite->Reset();
    bullet->sprite->userData = bullet;
    bullet->sprite->setArgFunc(BulletSpriteValue);
    group->initSpriteScript(bullet->sprite,getEtamaAnim(shot->type));
    bullet->flags.circle = 1;
    bullet->sprite->flags.origin = 1;
    if (g_BulletTypes[shot->type].effect)
        bullet->effect = slot->getBullet()->group->sprtNew(nullptr,g_BulletTypes[shot->type].effect,bullet->position);
    bullet->info = &g_BulletTypes[shot->type];
    bullet->color = 0xffd08080;
    switch (g_BulletTypes[shot->type].clearType) {
    case 0:
        bullet->clearScript = shot->color*2+6;
        break;
    case 1:
        bullet->clearScript = clearScripts[shot->color];
        break;
    case 2:
        bullet->clearScript = -1;
        bullet->flags.circle = 1;
        break;
    case 3:
        bullet->clearScript = 18;
        break;
    case 4:
        bullet->clearScript = 8;
        break;
    case 6:
        bullet->clearScript = g_BulletTypes[bullet->type].values[shot->color][3];
        bullet->color = g_BulletTypes[bullet->type].values[shot->color][4];
        bullet->flags.circle = 1;
        break;
    case 7:
        bullet->clearScript = 263;
        bullet->flags.circle = 1;
        break;
    case 8:
        bullet->clearScript = 266;
        bullet->flags.circle = 1;
        break;
    case 9:
        bullet->clearScript = 269;
        bullet->flags.circle = 1;
        break;
    case 10:
        bullet->clearScript = 278;
        bullet->flags.circle = 1;
        break;
    }
    bullet->flags.clearMode = 0;
    bullet->layer = g_BulletTypes[shot->type].layer;
    bullet->sound = arg->sound2;
    bullet->offscreenDelay = 5;
    bullet->size.x = bullet->size.y = getEtamaRadius(shot->type);
    bullet->mask.value = 0;
    bullet->loopCount = 0;
    bullet->step = arg->firstStep;
    if (unsigned(bullet->step) < arg->steps.size() && arg->steps[bullet->step].type == ET_APPEAR) {
        if (short(arg->steps[bullet->step].i0) != 1)
            bullet->sprite->sendInterrupt(short(arg->steps[bullet->step].i0)+7);
        bullet->state = EtamaInf::Appearing;
        bullet->position -= bullet->velocity*4;
        ++bullet->step;
    } else {
        bullet->sprite->sendInterrupt(2);
    }
    bullet->Exec();
    bullet->sprite->anim();
    if (noBulletRangeSq > 0 && noBulletRangeSq > getDistanceSqPos(bullet->position,slot->getPlayer()->getPosition())) {
        bullet->Delete();
        return -1;
    }
    return 0;
}

void EtamaInf::Delete()
{
    if (!state)
        return;
    link.Cut();
    slot->getBullet()->getFree().InsertFirst(&link);
    state = Inactive;
    timer = 0;
    timer2 = 0;
    grazeTimer = 0;
    grazeDuration = 0;
    outOfRangeTime = 0;
    state54 = 0;
    id = 0;
    flags.active = 0;
    flags.grazeOnly = 0;
    flags.hidden = 0;
    flags.scaled = 0;
    effect.setErase();
    g_Sprt->deleteSprt(sprite);
    pattern.reset();
}

float getFireAngle(int player, float angle, const FVector &pos, float value, float offset)
{
    if (offset <= -999990.f)
        offset = PI;
    return value <= -999990.f ? angle :
           value >= 999990.f && value < 1999990.f ? getPlayer(player)->getAim(pos)+offset :
           value >= 2999990.f && value < 3999990.f ? getPlayer(player)->getAim(pos)+g_GameRandom.GetRandSigned()*offset :
           value >= 3999990.f && value < 4999990.f ? g_GameRandom.GetRandSigned()*offset+angle :
           value >= 4999990.f ? getRelativeAngle(pos,getEnemy(player)->getBoss(0)->getPosition()) : value;
}

void EtamaInf::Exec()
{
    for (;;) {
        if (step >= 24)
            return;
        if (unsigned(step) >= pattern.get()->steps.size())
            return;
        auto op = &pattern.get()->steps[step];
        auto kind = op->type;
        if (kind == ET_END)
            return;
        if (!op->flags &&
            (mask.value & ~((1ull << op->type) | (1ull << ET_KEEP) | (1ull << ET_NO_GRAZE_EFFECT))))
            return;
        switch (kind) {
        case ET_APPEAR:
            sprite->sendInterrupt(short(op->i0)+7);
            state = Appearing;
            position -= velocity*4;
            ++step;
            continue;
        case ET_END:
            mask.initialSpeed = 1;
            actions[ACT_INITIAL_SPEED].time = 0;
            actions[ACT_INITIAL_SPEED].velocity.z = 0;
            break;
        case ET_ACCEL:
            mask.accelerate = 1;
            actions[ACT_ACCEL].speed = op->f0;
            actions[ACT_ACCEL].angle = getFireAngle(player,angle,position,op->f1,op->f2);
            actions[ACT_ACCEL].time = 0;
            actions[ACT_ACCEL].motion.duration = op->i0;
            setSpeedXY(actions[ACT_ACCEL].velocity,actions[ACT_ACCEL].angle,actions[ACT_ACCEL].speed);
            if (step && sound >= 0)
                g_Sound.Play(sound,0);
            break;
        case ET_ACCEL_RATIO:
            mask.accelerate = 1;
            actions[ACT_ACCEL].speed = (op->f0*speed-speed)/op->i0;
            actions[ACT_ACCEL].angle = getFireAngle(player,angle,position,op->f1,op->f2);
            actions[ACT_ACCEL].time = 0;
            actions[ACT_ACCEL].motion.duration = op->i0;
            setSpeedXY(actions[ACT_ACCEL].velocity,actions[ACT_ACCEL].angle,actions[ACT_ACCEL].speed);
            if (step && sound >= 0)
                g_Sound.Play(sound,0);
            break;
        case ET_ACCEL_TO:
            mask.accelerateTo = 1;
            actions[ACT_ACCEL_TO].speed = (op->f0-speed)/op->i0;
            actions[ACT_ACCEL_TO].angle = getFireAngle(player,angle,position,op->f1,op->f2);
            actions[ACT_ACCEL_TO].time = 0;
            actions[ACT_ACCEL_TO].motion.duration = op->i0;
            setSpeedXY(actions[ACT_ACCEL_TO].velocity,actions[ACT_ACCEL_TO].angle,actions[ACT_ACCEL_TO].speed);
            if (step && sound >= 0)
                g_Sound.Play(sound,0);
            break;
        case ET_TURN:
            mask.turn = 1;
            actions[ACT_TURN].speed = op->f0;
            actions[ACT_TURN].angle = op->f1;
            actions[ACT_TURN].time = 0;
            actions[ACT_TURN].motion.duration = op->i0;
            if (step && sound >= 0)
                g_Sound.Play(sound,0);
            break;
        case ET_CHANGE: {
            mask.change = 1;
            actions[ACT_CHANGE].speed = op->f1 > -999990.f ? op->f1 : speed;
            float a = getFireAngle(player,angle,position,op->f0,op->f2);
            switch (op->i2) {
            case 0:
                actions[ACT_CHANGE].angle = a;
                break;
            case 2:
                actions[ACT_CHANGE].angle = normalizeAngle(slot->getPlayer()->getAim(actions[ACT_SAVE].pos)+a);
                break;
            case 3:
                actions[ACT_CHANGE].angle = normalizeAngle(a+actions[ACT_SAVE].angle);
                break;
            case 1: case 4:
                actions[ACT_CHANGE].angle = a;
                break;
            case 6:
                actions[ACT_CHANGE].angle = g_GameRandom.GetRandSigned()*op->f0;
                break;
            case 5:
                actions[ACT_CHANGE].angle = g_GameRandom.GetRandSigned()*op->f0;
                break;
            case 7:
                actions[ACT_CHANGE].angle = op->f0 <= -999990.f ? float(angle) :
                    op->f0 >= 990.f ? slot->getPlayer()->getAim(position) : op->f0;
                actions[ACT_CHANGE].speed = g_GameRandom.GetRandSigned()*op->f1+speed;
                break;
            }
            actions[ACT_CHANGE].time = 0;
            actions[ACT_CHANGE].change.interval = op->i0;
            actions[ACT_CHANGE].change.limit = op->i1;
            actions[ACT_CHANGE].change.count = 0;
            actions[ACT_CHANGE].change.mode = op->i2;
            break;
        }
        case ET_BOUNCE:
            mask.bounce = 1;
            actions[ACT_BOUNCE].speed = op->f0;
            if (op->i1 & 0x20) {
                actions[ACT_BOUNCE].pos.x = op->f1;
                actions[ACT_BOUNCE].pos.y = op->f2;
            } else {
                actions[ACT_BOUNCE].pos.x = FIELD_WIDTH;
                actions[ACT_BOUNCE].pos.y = FIELD_HEIGHT;
            }
            actions[ACT_BOUNCE].border.limit = op->i0;
            actions[ACT_BOUNCE].border.count = 0;
            actions[ACT_BOUNCE].border.bounceSides = op->i1;
            break;
        case ET_WRAP:
            mask.wrap = 1;
            actions[ACT_WRAP].border.limit = op->i0;
            actions[ACT_WRAP].border.count = 0;
            actions[ACT_WRAP].border.sides = op->i1;
            break;
        case ET_WAIT:
            if (op->i0 > 0) {
                mask.wait = 1;
                actions[ACT_WAIT].time = op->i0;
            } else {
                ++step;
                continue;
            }
            break;
        case ET_HIDE:
            if (op->i0 > 0) {
                mask.hide = 1;
                actions[ACT_HIDE].time = op->i0;
            } else {
                ++step;
                continue;
            }
            break;
        case ET_KEEP:
            mask.delay = 1;
            actions[ACT_KEEP].time = op->i0;
            actions[ACT_KEEP].checkReturn = op->i1;
            ++step;
            continue;
        case ET_SPRITE:
            if (op->i0 & 0x8000) {
                sprite->Reset();
                slot->getEnemy()->getSprtGroup(op->i0 & 0x7fff)->initSpriteScript(sprite,op->i1 & 0x7fff);
                sprite->flags.origin = 1;
            } else {
                type = short(op->i0);
                variant = short(op->i1)&0x7fff;
                size.x = size.y = getEtamaRadius(op->i0);
                layer = g_BulletTypes[type].layer;
                sprite->Reset();
                sprite->setArgFunc(BulletSpriteValue);
                sprite->userData = this;
                slot->getBullet()->group->initSpriteScript(sprite,getEtamaAnim(op->i0));
                flags.circle = 1;
                sprite->flags.origin = 1;
                effect.setErase();
                if (g_BulletTypes[op->i0].effect)
                    effect = slot->getBullet()->group->sprtNew(nullptr,g_BulletTypes[op->i0].effect,position);
                switch (g_BulletTypes[type].clearType) {
                case 0: clearScript = variant*2+6; break;
                case 1: clearScript = variant < 8 ? clearScripts[variant] : 0; break;
                case 2: clearScript = -1; flags.circle = 1; break;
                case 3: clearScript = 18; break;
                case 4: clearScript = 8; break;
                case 5: clearScript = 14; break;
                case 6:
                    clearScript = variant < 16 ? g_BulletTypes[type].values[variant][3] : 0;
                    flags.circle = 1;
                    break;
                case 7: clearScript = 263; flags.circle = 1; break;
                case 8: clearScript = 266; flags.circle = 1; break;
                case 9: clearScript = 269; flags.circle = 1; break;
                case 10: clearScript = 278; flags.circle = 1; break;
                }
                if (op->i1 & 0x8000)
                    sprite->sendInterrupt2();
            }
            ++step;
            continue;
        case ET_BREAK:
            if (op->i0 == 1)
                clearScript = -1;
            Break(0);
            break;
        case ET_SOUND:
            g_Sound.Play(op->i0,position.x);
            ++step;
            continue;
        case ET_FIRE: {
            DebugAllocator<EtamaArgInf> allocator;
            auto next = std::allocate_shared<EtamaArgInf>(allocator);
            auto arg = next.get();
            EtamaFireInf shot;
            shot.position = position;
            arg->mode = EtamaFireMode(op->i0);
            arg->firstStep = op->i1;
            shot.count = short(op->i2);
            shot.layers = short(op->i3);
            shot.angle = getFireAngle(player,angle,position,op->f0,op[1].f3);
            shot.step = op->f1;
            shot.speed = op->f2 <= -999990.f ? speed : op->f2;
            shot.speed2 = op->f3;
            ++op;
            ++step;
            shot.type = op->i0;
            shot.color = op->i1;
            int cancel = op->i2;
            arg->steps = pattern.get()->steps;
            slot->getBullet()->Make(&shot,std::move(next));
            ++step;
            if (cancel) {
                Break(0);
                continue;
            }
        }
            continue;
        case ET_LASER:
            switch (op->i0) {
            case LASER_LINE: {
                LaserLineParam arg;
                arg.steps = pattern.get()->steps;
                arg.position = position;
                arg.type = op->i1;
                arg.color = op->i2;
                int cancel = op->i3;
                arg.angle = getFireAngle(player,angle,position,op->f0,op[1].f3);
                arg.speed = op->f1 <= -999990.f ? speed : op->f1;
                arg.initialLength = op->f2;
                arg.length = op->f3;
                ++op;
                ++step;
                arg.state.active = 1;
                arg.sound = op->i0;
                arg.sound2 = op->i1;
                arg.maxDistance = op->f0;
                arg.width = op->f1;
                arg.radius = op->f2;
                arg.firstStep = op->i2;
                slot->getLaser()->New(LASER_LINE,&arg);
                ++step;
                if (cancel) {
                    Break(0);
                    continue;
                }
            }
                break;
            case LASER_INFINITE: {
                LaserInfiniteParam arg;
                arg.steps = pattern.get()->steps;
                arg.flags = op->i3&0xff;
                arg.state.active = 1;
                arg.position = position;
                arg.type = op->i1;
                arg.color = op->i2;
                int cancel = (op->i3&0x10000)>>16;
                arg.firstStep = (op->i3&0xff00)>>8;
                arg.angle = op->f0 <= -999990.f ? float(angle) :
                    op->f0 >= 999990.f && op->f0 < 1999990.f ? slot->getPlayer()->getAim(position) : op->f0;
                arg.speed = op->f1 <= -999990.f ? speed : op->f1;
                arg.initialLength = op->f2;
                arg.length = op->f3;
                ++op;
                ++step;
                arg.sound = 18;
                arg.sound2 = -1;
                arg.delay = op->i0;
                arg.expandTime = op->i1;
                arg.activeTime = op->i2;
                arg.shrinkTime = op->i3;
                arg.width = op->f0;
                arg.radius = op->f1;
                slot->getLaser()->New(LASER_INFINITE,&arg);
                ++step;
                if (cancel) {
                    Break(0);
                    continue;
                }
            }
            }
            continue;
        case ET_ID:
            id = op->i0;
            ++step;
            continue;
        case ET_JUMP:
            if (op->i1 <= 0) {
                step = op->i0;
            } else if (loopCount == 0) {
                loopCount = op->i1;
                step = op->i0;
            } else if (loopCount == 1) {
                loopCount = 0;
                break;
            } else {
                --loopCount;
                step = op->i0;
            }
            continue;
        case ET_PROTECT:
            protectedTime = op->i0;
            break;
        case ET_GUIDE:
            mask.guide = 1;
            actions[ACT_GUIDE].speed = op->f0;
            actions[ACT_GUIDE].angle = op->f1;
            actions[ACT_GUIDE].velocity.x = op->f2;
            actions[ACT_GUIDE].time = 0;
            actions[ACT_GUIDE].motion.duration = op->i0;
            break;
        case ET_MOVE:
            mask.move = 1;
            actions[ACT_MOVE].velocity.x = op->f0;
            actions[ACT_MOVE].velocity.y = op->f1;
            if (op->i1 & 0x100)
                actions[ACT_MOVE].velocity += position;
            actions[ACT_MOVE].speed = speed;
            actions[ACT_MOVE].velocity.z = 0;
            actions[ACT_MOVE].motion.duration = op->i0;
            actions[ACT_MOVE].motion.mode = op->i1&0xff;
            actions[ACT_MOVE].time = 0;
            motion.setStart(position);
            motion.setDest(actions[ACT_MOVE].velocity);
            motion.setStartSpeed(zeroVector);
            motion.setDestSpeed(zeroVector);
            motion.setLength(op->i0);
            motion.setType(op->i1&0xff);
            motion.start();
            break;
        case ET_VELOCITY:
            if (op->f0 >= 990.f)
                angle = normalizeAngleAdd(slot->getPlayer()->getAim(position),op->f0-999.f);
            else if (op->f0 >= -990.f)
                angle = op->f0;
            if (op->f1 >= -990.f)
                speed = op->f1;
            setSpeedXY(velocity,angle,speed);
            ++step;
            continue;
        case ET_ADD_VELOCITY:
            mask.addVelocity = 0;
            setSpeedXY(actions[ACT_ADD_VELOCITY].velocity,op->f0,op->f1);
            actions[ACT_ADD_VELOCITY].velocity.z = 0;
            actions[ACT_ADD_VELOCITY].angle = op->f0;
            actions[ACT_ADD_VELOCITY].speed = op->f1;
            actions[ACT_ADD_VELOCITY].motion.duration = op->i0;
            actions[ACT_ADD_VELOCITY].time = 0;
            break;
        case ET_BLEND:
            if (op->i0 == 2)
                sprite->setSubBlend();
            else if (op->i0 == 1)
                sprite->setBlendAdd();
            else
                sprite->setBlend();
            ++step;
            continue;
        case ET_RESIZE:
            mask.resize = 0;
            resize.setStart(op->f0);
            resize.setDest(op->f1);
            resize.setStartSpeed(0);
            resize.setDestSpeed(0);
            resize.setLength(op->i0);
            resize.setType(op->i1);
            resize.start();
            flags.scaled = 1;
            ++step;
            continue;
            break;
        case ET_SAVE:
            actions[ACT_SAVE].pos = position;
            actions[ACT_SAVE].angle = angle;
            actions[ACT_SAVE].speed = speed;
            ++step;
            continue;
        case ET_ENEMY: {
            EnemySpawnInf spawn;
            spawn.position = position;
            spawn.life = 10000;
            spawn.value = 0;
            spawn.item = ITEM_NONE;
            spawn.params.i0 = op->i0;
            spawn.params.i1 = op->i1;
            spawn.params.i2 = op->i2;
            spawn.params.i3 = op->i3;
            spawn.params.f0 = op->f0;
            spawn.params.f1 = op->f1;
            spawn.params.f2 = op->f2;
            spawn.params.f3 = op->f3;
            slot->getEnemy()->Spawn(op->script,spawn,nullptr);
            break;
        }
        case ET_LAYER:
            layer = op->i0;
            ++step;
            continue;
        case ET_RADIUS:
            if (op->f0 < 0)
                size.x = size.y = getEtamaRadius(type);
            else
                size.x = size.y = op->f0;
            break;
        case ET_NO_GRAZE_EFFECT:
            mask.noGrazeEffect = op->i0;
            break;
        }
        ++step;
    }
}
