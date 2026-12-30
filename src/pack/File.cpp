#include "core/stdafx.h"
#include "File.h"
#include "../core/memory.h"
#include <cwchar>

namespace Pbg {


static void resolvePath(wchar_t *path, const char *name);

File::~File()
{
    close();
}

bool File::open(const char *name, const char *mode)
{
    wchar_t path[MAX_PATH];
    int append = 0;
    DWORD creation = 0;
    close();
    const char *p;
    for (p = mode; *p; ++p)
    {
        if (*p == 'r')
        {
            access = GENERIC_READ;
            creation = OPEN_EXISTING;
            break;
        }
        if (*p == 'a')
        {
            append = 1;
            access = GENERIC_WRITE;
            creation = OPEN_ALWAYS;
            break;
        }
    }
    if (!*p)
    {
        return false;
    }
    resolvePath(path, name);
    handle =
        CreateFile(path, access, FILE_SHARE_READ, nullptr, creation,
                   FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    if (append)
    {
        SetFilePointer(handle, 0, nullptr, FILE_END);
    }
    return true;
}

void File::close()
{
    if (handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(handle);
        handle = INVALID_HANDLE_VALUE;
        access = 0;
    }
}

DWORD File::read(void *dest, DWORD size)
{
    DWORD n = 0;
    if (access != GENERIC_READ)
    {
        return 0;
    }
    ReadFile(handle, dest, size, &n, nullptr);
    return n;
}

bool File::write(const void *data, DWORD size)
{
    DWORD n = 0;
    if (access != GENERIC_WRITE)
    {
        return false;
    }
    WriteFile(handle, data, size, &n, nullptr);
    return size == n ? true : false;
}

DWORD File::getPosition()
{
    if (handle == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    return SetFilePointer(handle, 0, nullptr, FILE_CURRENT);
}

DWORD File::getSize()
{
    if (handle == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    return GetFileSize(handle, nullptr);
}

bool File::seek(LONG distance, DWORD from)
{
    if (handle == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    SetFilePointer(handle, distance, nullptr, from);
    return true;
}

const void *File::map(DWORD limit)
{
    if (access != GENERIC_READ)
    {
        return nullptr;
    }

    DWORD size = getSize();
    if (!size || size == INVALID_FILE_SIZE || size > limit)
    {
        return nullptr;
    }

    HANDLE mapping =
        CreateFileMapping(handle, nullptr, PAGE_READONLY, 0, 0, nullptr);
    if (!mapping)
    {
        return nullptr;
    }

    const void *data = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, size);
    CloseHandle(mapping);
    return data;
}

void File::unmap(const void *data)
{
    if (data)
    {
        UnmapViewOfFile(data);
    }
}

void *File::getContents(DWORD limit)
{
    if (access != GENERIC_READ)
    {
        return nullptr;
    }
    DWORD size = getSize();
    if (size > limit)
    {
        return nullptr;
    }
    void *data = ALLOCATE(void, size);
    if (!data)
    {
        return nullptr;
    }
    DWORD position = getPosition();
    if (!seek(position, Begin))
    {
        return nullptr;
    }
    if (!read(data, size))
    {
        FREE_OBJECT(data);
        return nullptr;
    }
    seek(position, Begin);
    return data;
}

static void resolvePath(wchar_t *path, const char *name)
{
    wchar_t buffer[MAX_PATH] = {};
    MultiByteToWideChar(932, 0, name, -1, buffer, MAX_PATH);
    if (wcschr(buffer, L':'))
    {
        wcscpy_s(path, MAX_PATH, buffer);
    }
    else
    {
        GetModuleFileName(nullptr, path, MAX_PATH);
        auto slash = wcsrchr(path, L'\\');
        if (!slash)
        {
            wcscpy_s(path, MAX_PATH, L"");
        }
        else
        {
            slash[1] = 0;
        }
        wcscat_s(path, MAX_PATH, buffer);
    }
}

}
