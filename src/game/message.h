#pragma once
#include <cstdint>
#include <windows.h>

struct MessageTable {
    int count;
    struct Entry { int offset, state; } entries[1];
};

// Payload size depends on the opcode. length excludes the four-byte header.
struct MsgCommand {
    unsigned short time;
    BYTE command, length;
    union {
        int i[3];
        float f[3];
        char text[12];
    };
};

int SjisLeadByte(unsigned char c);
const char *dialogText(const char *text);

inline MsgCommand *MessageAt(int offset, MessageTable *file)
{
    return (MsgCommand *)(offset+std::uintptr_t(file));
}
