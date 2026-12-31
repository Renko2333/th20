#pragma once

struct SprtHeader
{
    static constexpr int Version = 8;

    int version;
    unsigned short spriteCount, scriptCount;
    unsigned short state08;
    unsigned short width, height, format;
    int nameOffset;
    short x, y;
    int state18, textureOffset;
    unsigned char textureSource, state21, highResolution, state23;
    int nextOffset;
    unsigned short imageWidth, imageHeight;
    unsigned char extension[20];
    // Followed by one offset per sprite and two integers per script.
};

struct SprtFileData
{
    int id;
    float x, y, width, height;
    float pivotX, pivotY, factorX, factorY, angle;
};

struct SprtTextureHeader
{
    int signature, format;
    short width, height;
    int size;
};

struct SprtInstruction
{
    short code;
    unsigned short size;
    short frame;
    unsigned short mask;
    union {
        // Only the operands present in this variable-size record may be read.
        int i[16];
        float f[16];
        unsigned short w[32];
        unsigned char b[64];
        unsigned char first;
        int label;
    };
};
