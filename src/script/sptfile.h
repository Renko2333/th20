#pragma once

struct SptFileHeader {
    unsigned id;
    unsigned short version, includeSize;
    int state08, state0c;
    unsigned short count, state12;
    int state14[4];
};

struct SptSubHeader {
    unsigned id, offset, state08, state0c;
};

struct SptCommandInf {
    int time;
    short code;
    unsigned short length, variables;
    unsigned char mask, arguments, discard;

    // Commands advance by length in bytes. String arguments use the same storage.
    union {
        int i[16];
        float f[16];
        char text[64];
    };
};
