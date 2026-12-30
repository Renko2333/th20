#pragma once
#include <windows.h>
#include <cstdint>

void *fileLoad(const char *name, unsigned *size, int direct);
int fileSave(const char *name, const void *data, unsigned size);
bool fileExists(const char *name);
int fileLinkPath(const wchar_t *name, wchar_t *path, int length);

int fileInitWrite(const char *name);
int fileWrite(const void *data, unsigned size);
int fileSeek(int offset, DWORD from);
int fileClose();
int fileOpen(const char *name);
void *fileLoad(unsigned size);

template <class T, class Offset>
inline T *ResolvePointer(Offset offset, void *base)
{
    return (T *)(std::uintptr_t(offset) + std::uintptr_t(base));
}

struct FileBlockInfo {
    BYTE mask;
    BYTE step;
    BYTE value;
    int blockSize;
    int limit;
};

extern FileBlockInfo g_FileBlocks[8];

u_char *decode(u_char *data, int size, u_char mask, u_char step, int blockSize, int limit);
u_char *encode(u_char *data, int size, u_char mask, u_char step, int blockSize, int limit);
