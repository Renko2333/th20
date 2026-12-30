#pragma once
#include "IFile.h"

namespace Pbg {

class File : public IFile {
    HANDLE handle;
    DWORD access;
public:
    File() noexcept;
    ~File() override;
    bool open(const char *name, const char *mode) override;
    void close() override;
    DWORD read(void *dest, DWORD size) override;
    bool write(const void *data, DWORD size) override;
    DWORD getPosition() override;
    DWORD getSize() override;
    bool seek(LONG distance, DWORD from) override;
    const void *map(DWORD limit);
    static void unmap(const void *data);
    virtual void *getContents(DWORD limit);
};

}
