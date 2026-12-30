#include "core/stdafx.h"
#include "File.h"

namespace Pbg {

File::File() noexcept
{
    handle = INVALID_HANDLE_VALUE;
    access = 0;
}

int IFile::archiveCount;

const char *IFile::ReadMode = "r";
const char *IFile::WriteMode = "w";
const char *IFile::AppendMode = "a";

const DWORD IFile::Begin = FILE_BEGIN;
const DWORD IFile::Current = FILE_CURRENT;
const DWORD IFile::End = FILE_END;

}
