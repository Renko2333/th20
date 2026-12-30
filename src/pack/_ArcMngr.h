#pragma once
#include "File.h"

struct ARCFILE_HEADER {
    static constexpr DWORD Signature = '1AHT';
    DWORD signature;
    DWORD directorySize;
    DWORD storedSize;
    DWORD entries;
};

struct ARCFILE_INFO {
    char *name = nullptr;
    DWORD offset = 0;
    DWORD size = 0;
    DWORD value = 0;
    ~ARCFILE_INFO();
};

class ArcMngr {
public:
    ARCFILE_INFO *files = nullptr;
    int count = 0;
    char *path = nullptr;
    Pbg::File *file = nullptr;

    ArcMngr() {}
    ~ArcMngr();
    bool Open(const char *name);
    void Close();
    unsigned GetSize(const char *name);
    void *GetContents(const char *name, void *target);

    ARCFILE_INFO *Find(const char *name);
    ARCFILE_INFO *CreateIndex(void *data, int entries, DWORD end);
    char *AllocName(const char *name);
    bool BuildIndex(const char *name);
};

extern ArcMngr g_Archive;
