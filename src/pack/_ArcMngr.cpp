#include "core/stdafx.h"
#include "_ArcMngr.h"
#include "LzssUtil.h"
#include "../core/filectrl.h"
#include "../core/number.h"
#include "../core/memory.h"
#include <cstring>

using Pbg::File;

extern ArcMngr archives[20];

ARCFILE_INFO::~ARCFILE_INFO()
{
    if (name)
    {
        FREE_OBJECT(name);
    }
}

ArcMngr::~ArcMngr()
{
    Close();
}

namespace Pbg
{

bool IFile::addArchive(const char *name)
{
    if (archiveCount >= _countof(archives))
    {
        return false;
    }

    if (!archives[archiveCount].Open(name))
    {
        return false;
    }

    ++archiveCount;

    return true;
}

void IFile::closeArchives()
{
    while (archiveCount > 0)
    {
        archives[--archiveCount].Close();
    }
}

}

unsigned ArcMngr::GetSize(const char *name)
{
    auto info = Find(name);
    if (info)
    {
        return info->size;
    }
    else
    {
        return 0;
    }
}

bool ArcMngr::Open(const char *name)
{
    Close();

    wchar_t directory[512];
    GetCurrentDirectory(512, directory);
    DebugPrint("info : CurrentDirectory %s \r\n", directory);
    DebugPrint("info : %s open arcfile\r\n", name);

    file = NEW_OBJECT(File);

    if (!file)
    {
        return false;
    }

    if (BuildIndex(name))
    {
        path = AllocName(name);

        if (path)
        {
            // Keep the stream open for subsequent entry reads.
            file->open(path, File::ReadMode);

            return true;
        }
    }

    DebugPrint("info : %s not found\r\n", name);

    Close();

    return false;
}

void ArcMngr::Close()
{
    if (path)
    {
        DebugPrint("info : %s close arcfile\r\n", path);
        FREE_OBJECT(path);
    }

    path = nullptr;

    DELETE_ARRAY(files);
    DELETE_OBJECT(file);

    count = 0;
}

// The directory stores names in the spelling used by the archive.
// The lookup itself is case insensitive.
ARCFILE_INFO *ArcMngr::Find(const char *name)
{
    if (!files)
    {
        return nullptr;
    }

    auto info = files;

    for (int i = count; i > 0; --i, ++info)
    {
        if (!_strcmpi(name, info->name))
        {
            return info;
        }
    }

    return nullptr;
}

// Read into the supplied buffer or allocate a result for the caller.
// With a target, the caller must reserve GetSize(name) bytes.
void *ArcMngr::GetContents(const char *name, void *target)
{
    BYTE *buffer = nullptr;
    BYTE index = 0;
    ARCFILE_INFO *info;
    DWORD storedSize;
    DWORD size;
    void *data;

    if (!file)
    {
        return nullptr;
    }

    info = Find(name);

    if (!info)
    {
        goto error;
    }

    // The following record, including the terminator, gives the end offset.
    storedSize = info[1].offset - info[0].offset;
    size = info->size;

    // A separate input buffer is necessary for compressed records.
    if (storedSize != size || !target)
    {
        buffer = ALLOCATE(BYTE, storedSize);

        if (!buffer)
        {
            goto error;
        }
    }
    else
    {
        buffer = static_cast<BYTE *>(target);
    }

    if (!file->seek(info[0].offset, File::Begin))
    {
        goto error;
    }

    if (!file->read(buffer, storedSize))
    {
        goto error;
    }

    index = BYTE(getSum(info[0].name, strlen(info[0].name))) % 8;
    decode(
        buffer,
        storedSize,
        g_FileBlocks[index].mask,
        g_FileBlocks[index].step,
        g_FileBlocks[index].blockSize,
        g_FileBlocks[index].limit);

    if (storedSize != size)
    {
        data = Pbg::Decode(
            buffer,
            storedSize,
            static_cast<BYTE *>(target),
            size);
    }
    else
    {
        data = buffer;
    }

    if (buffer != target && buffer)
    {
        FREE_OBJECT(buffer);
    }

    return data;
error:
    DebugPrint("info : %s error\r\n", path);

    if (buffer)
    {
        FREE_OBJECT(buffer);
    }

    return nullptr;
}

namespace Pbg
{

ArcMngr *IFile::findArchive(const char *name)
{
    for (int i = archiveCount - 1; i >= 0; --i)
    {
        if (archives[i].Find(name))
        {
            return &archives[i];
        }
    }

    return nullptr;
}

unsigned IFile::getArchiveSize(const char *name)
{
    ArcMngr *archive = findArchive(name);
    if (!archive)
    {
        return 0;
    }

    return archive->GetSize(name);
}

void *IFile::readArchive(const char *name, void *dest)
{
    ArcMngr *archive = findArchive(name);
    if (!archive)
    {
        return nullptr;
    }

    return archive->GetContents(name, dest);
}

}

struct DirectoryReader
{
    char *pos;

    char *NextName();
    DWORD NextInt();
};

char *DirectoryReader::NextName()
{
    // The name includes its terminator and is rounded up to a DWORD.
    int length = int(strlen(pos)) + 1;

    if (length % 4)
    {
        length += 4 - length % 4;
    }

    return pos += length;
}

DWORD DirectoryReader::NextInt()
{
    return *reinterpret_cast<DWORD *>(pos += 4);
}

bool ArcMngr::BuildIndex(const char *name)
{
    ARCFILE_HEADER header;
    void *buffer = nullptr;
    void *data = nullptr;
    DWORD size;
    DWORD offset;

    if (!file)
    {
        return false;
    }

    if (!file->open(name, File::ReadMode))
    {
        goto error;
    }

    if (!file->read(&header, sizeof(header)))
    {
        goto error;
    }

    decode(
        reinterpret_cast<BYTE *>(&header),
        sizeof(header),
        0x1b,
        0x37,
        0x10,
        sizeof(header));
    if (header.signature != ARCFILE_HEADER::Signature)
    {
        goto error;
    }

    header.directorySize -= 123456789;
    header.storedSize -= 987654321;
    count = header.entries - 135792468;

    size = file->getSize();
    offset = size - header.storedSize;
    file->seek(offset, File::Begin);

    size = header.storedSize;
    buffer = ALLOCATE(void, size);

    if (!buffer)
    {
        goto error;
    }

    if (!file->read(buffer, size))
    {
        goto error;
    }

    decode(static_cast<BYTE *>(buffer), size, 0x3e, 0x9b, 0x80, size);
    data = Pbg::Decode(static_cast<BYTE *>(buffer), size, nullptr, header.directorySize);
    if (!data)
    {
        goto error;
    }

    files = CreateIndex(data, count, offset);

    if (!files)
    {
        goto error;
    }

    FREE_OBJECT(buffer);
    FREE_OBJECT(data);

    return true;
error:
    FREE_OBJECT(buffer);
    FREE_OBJECT(data);
    DELETE_OBJECT(file);
    return false;
}

ARCFILE_INFO *ArcMngr::CreateIndex(void *data, int entries, DWORD end)
{
    ARCFILE_INFO *info = nullptr;
    DirectoryReader reader;
    info = NEW_ARRAY(ARCFILE_INFO, entries + 1);

    if (!info)
    {
        goto error;
    }

    reader.pos = static_cast<char *>(data);

    for (int i = 0; i < entries; ++i)
    {
        info[i].name = AllocName(reader.pos);
        reader.NextName();
        info[i].offset = *reinterpret_cast<DWORD *>(reader.pos);
        reader.NextInt();
        info[i].size = *reinterpret_cast<DWORD *>(reader.pos);
        reader.NextInt();
        info[i].value = *reinterpret_cast<DWORD *>(reader.pos);
        reader.NextInt();
    }

    info[entries].offset = end;
    info[entries].size = 0;

    return info;
error:
    if (info)
    {
        delete[] info;
        info = nullptr;
    }
    return nullptr;
}

char *ArcMngr::AllocName(const char *name)
{
    int len = int(strlen(name)) + 1;
    char *copy = ALLOCATE(char, len);

    if (copy)
    {
        strcpy_s(copy, strlen(name) + 1, name);
    }

    return copy;
}
