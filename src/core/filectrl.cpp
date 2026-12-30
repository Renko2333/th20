#include "core/stdafx.h"
#include "filectrl.h"
#include "memory.h"
#include "../pack/_ArcMngr.h"
#include <cstring>
#include <filesystem>

FileBlockInfo g_FileBlocks[8] = {
    {0x1b, 0x73, 0xaa,
     0x100, 0x3800},

    {0x12, 0x43, 0xff,
     0x200, 0x3e00},

    {0x35, 0x79, 0x11,
     0x400, 0x3c00},

    {0x03, 0x91, 0xdd,
     0x080, 0x6400},

    {0xab, 0xdc, 0xee,
     0x080, 0x7000},

    {0x51, 0x9e, 0xbb,
     0x100, 0x4000},

    {0xc1, 0x15, 0xcc,
     0x400, 0x2c00},

    {0x99, 0x7d, 0x77,
     0x080, 0x4400},
};

ArcMngr g_Archive;
HANDLE currentFile = INVALID_HANDLE_VALUE;

u_char *decode(
    u_char *data,
    int size,
    u_char mask,
    u_char step,
    int blockSize,
    int limit)
{
    int tail =
        size % blockSize < blockSize / 4 ? size % blockSize : 0;
    int length = limit > size ? size : limit;

    u_char *dest = data;
    u_char *src = NEW_ARRAY(u_char, length);
    u_char *buffer = src;
    tail += size & 1;
    size -= tail;

    memcpy(src, data, length);

    while (size > 0 && limit > 0)
    {
        if (size < blockSize)
        {
            blockSize = size;
        }

        u_char *start = dest;
        dest += blockSize - 1;
        int i;

        for (i = (blockSize + 1) / 2;
             i > 0;
             --i, ++src)
        {
            *dest = *src ^ mask;
            dest -= 2;
            mask = mask + step;
        }

        dest = start + blockSize - 2;

        for (i = blockSize / 2;
             i > 0;
             --i, ++src)
        {
            *dest = *src ^ mask;
            dest -= 2;
            mask = mask + step;
        }

        size -= blockSize;
        dest = start + blockSize;
        limit -= blockSize;
    }

    DELETE_ARRAY(buffer);

    return data;
}

bool fileExists(const char *name)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_FILE));
    std::filesystem::path path(name);

    return std::filesystem::exists(path);
}

int fileSeek(int offset, DWORD from)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_FILE));

    if (currentFile == INVALID_HANDLE_VALUE)
    {
        return -1;
    }

    return SetFilePointer(currentFile, offset, nullptr, from);
}

u_char *encode(
    u_char *data,
    int size,
    u_char mask,
    u_char step,
    int blockSize,
    int limit)
{
    int tail =
        size % blockSize < blockSize / 4 ? size % blockSize : 0;
    int length = limit > size ? size : limit;

    u_char *dest = data;
    u_char *src = NEW_ARRAY(u_char, length);
    u_char *buffer = src;
    tail += size & 1;
    size -= tail;

    memcpy(src, data, length);

    while (size > 0 && limit > 0)
    {
        if (size < blockSize)
        {
            blockSize = size;
        }

        u_char *start = src;
        src += blockSize - 1;
        int i;

        for (i = (blockSize + 1) / 2;
             i > 0;
             --i, ++dest)
        {
            *dest = *src ^ mask;
            src -= 2;
            mask = mask + step;
        }

        src = start + blockSize - 2;

        for (i = blockSize / 2;
             i > 0;
             --i, ++dest)
        {
            *dest = *src ^ mask;
            src -= 2;
            mask = mask + step;
        }

        size -= blockSize;
        src = start + blockSize;
        limit -= blockSize;
    }

    DELETE_ARRAY(buffer);

    return data;
}

void *fileLoad(
    const char *name,
    unsigned *size,
    int direct)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));

    DWORD length;
    void *data;
    HANDLE file;

    if (!direct)
    {
        const char *base = strrchr(name, '\\');

        if (!base)
        {
            base = name;
        }
        else
        {
            base++;
        }

        base = strrchr(base, '/');

        if (!base)
        {
            base = name;
        }
        else
        {
            base++;
        }

        length = g_Archive.GetSize(base);

        if (size)
        {
            *size = length;
        }

        if (length == 0)
        {
            goto error;
        }

        if (length)
        {
            DebugPrint(
                "%s Decode ... \r\n",
                base);
            data = g_Memory->debug_alloc(
                length,
                name);
            if (!data)
            {
                goto error;
            }

            g_Archive.GetContents(base, data);
            goto end;
        }
    }

    DebugPrint("%s Load ... \r\n", name);
    {
        std::filesystem::path path(name);
        file = CreateFile(
            path.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL |
                FILE_FLAG_SEQUENTIAL_SCAN,
            nullptr);
    }

    if (file == INVALID_HANDLE_VALUE)
    {
        DebugPrint(
            "error : %s is not found.\r\n",
            name);
        goto error;
    }

    length = GetFileSize(file, nullptr);
    data = g_Memory->debug_alloc(length, name);

    if (!data)
    {
        DebugPrint(
            "error : %s allocation error.\r\n",
            name);
        CloseHandle(file);
        goto error;
    }

    ReadFile(
        file,
        data,
        length,
        &length,
        nullptr);
    if (size)
    {
        *size = length;
    }

    CloseHandle(file);
end:
    return data;
error:
    return nullptr;
}

int fileSave(
    const char *name,
    const void *data,
    unsigned size)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    wchar_t path[MAX_PATH + 1] = {};
    MultiByteToWideChar(
        932,
        0,
        name,
        -1,
        path,
        MAX_PATH);
    HANDLE file = CreateFile(
        path,
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        wchar_t *message = nullptr;
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
                FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            GetLastError(),
            MAKELANGID(
                LANG_NEUTRAL,
                SUBLANG_DEFAULT),
            (wchar_t *)&message,
            0,
            nullptr);
        DebugPrint(
            "error : %s write error %s\r\n",
            name,
            message);
        LocalFree(message);

        return -1;
    }

    DWORD written;
    WriteFile(
        file,
        data,
        size,
        &written,
        nullptr);
    if (size != written)
    {
        CloseHandle(file);
        DebugPrint(
            "error : %s write error\r\n",
            name);
        return -2;
    }

    CloseHandle(file);
    DebugPrint("%s write ...\r\n", name);

    return 0;
}

int fileOpen(const char *name)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    wchar_t path[MAX_PATH + 1] = {};
    MultiByteToWideChar(
        932,
        0,
        name,
        -1,
        path,
        MAX_PATH);
    currentFile = CreateFile(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL |
            FILE_FLAG_SEQUENTIAL_SCAN,
        nullptr);
    if (currentFile == INVALID_HANDLE_VALUE)
    {
        wchar_t *message = nullptr;
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
                FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            GetLastError(),
            MAKELANGID(
                LANG_NEUTRAL,
                SUBLANG_DEFAULT),
            (wchar_t *)&message,
            0,
            nullptr);
        DebugPrint(
            "error : %s write error %s\r\n",
            name,
            message);
        LocalFree(message);

        return -1;
    }

    DebugPrint("%s open ...\r\n", name);

    return 0;
}

int fileInitWrite(const char *name)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    std::filesystem::path path(name);
    currentFile = CreateFile(
        path.c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (currentFile == INVALID_HANDLE_VALUE)
    {
        wchar_t *message = nullptr;
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
                FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            GetLastError(),
            MAKELANGID(
                LANG_NEUTRAL,
                SUBLANG_DEFAULT),
            (wchar_t *)&message,
            0,
            nullptr);
        DebugPrint(
            "error : %s write error %s\r\n",
            name,
            message);
        LocalFree(message);

        return -1;
    }

    DebugPrint("%s open ...\r\n", name);

    return 0;
}

int fileWrite(const void *data, unsigned size)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    if (currentFile == INVALID_HANDLE_VALUE)
    {
        return -1;
    }

    DWORD written;
    WriteFile(
        currentFile,
        data,
        size,
        &written,
        nullptr);
    if (size != written)
    {
        CloseHandle(currentFile);
        DebugPrint("error : write error\r\n");

        return -2;
    }

    DebugPrint("write ...\r\n");

    return 0;
}

void *fileLoad(unsigned size)
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    if (currentFile == INVALID_HANDLE_VALUE)
    {
        return nullptr;
    }

    void *data = ALLOCATE(void, size);

    if (!data)
    {
        CloseHandle(currentFile);

        return nullptr;
    }

    DWORD n;
    ReadFile(
        currentFile,
        data,
        size,
        &n,
        nullptr);
    DebugPrint("Read ...\r\n");

    return data;
}

int fileClose()
{
    std::lock_guard lock(
        g_Mutex.getMutex(LOCK_FILE));
    if (currentFile == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    CloseHandle(currentFile);
    DebugPrint("close ...\r\n");

    return 0;
}
