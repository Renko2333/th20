#pragma once
#include <windows.h>

class ArcMngr;

namespace Pbg {

class IFile {
    static int archiveCount;
    static ArcMngr *findArchive(const char *name);

public:
    static const DWORD Begin, Current, End;
    static const char *ReadMode, *WriteMode, *AppendMode;
    static bool addArchive(const char *name);
    static void closeArchives();
    static unsigned getArchiveSize(const char *name);
    static void *readArchive(const char *name, void *dest);
    virtual bool open(const char *name, const char *mode) = 0;
    virtual void close() = 0;
    virtual DWORD read(void *dest, DWORD size) = 0;
    virtual bool write(const void *data, DWORD size) = 0;
    virtual DWORD getPosition() = 0;
    virtual DWORD getSize() = 0;
    virtual bool seek(LONG distance, DWORD from) = 0;
    virtual ~IFile() {}
};

}
