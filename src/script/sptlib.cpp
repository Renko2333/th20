#include "core/stdafx.h"
#include "sptlib.h"
#include "../core/debug.h"
#include <algorithm>
#include <cstdint>
#include <cstring>

int SptResourceInf::Register(SptFileHeader *data)
{
    files[fileCount] = data;
    if (files[fileCount]->id != 'TPCS') {
        DebugPrint("error : Spt FileHeader ID error\n");
        files[fileCount] = nullptr;
        return -1;
    }
    if (files[fileCount]->version != 1) {
        DebugPrint("error : Spt FileHeader Version error\n");
        files[fileCount] = nullptr;
        return -1;
    }
    auto offsets = (int *)((char *)&files[fileCount][1]+files[fileCount]->includeSize);
    auto name = (char *)&offsets[files[fileCount]->count];
    subCount += files[fileCount]->count;
    for (int i = 0; i < files[fileCount]->count; ++i, ++offsets) {
        SptSubEntry entry;
        entry.name = name;
        entry.sub = (SptSubHeader *)(*offsets+std::uintptr_t(files[fileCount]));
        auto where = std::find_if(entries.begin(),entries.end(),[name](SptSubEntry e) {
            return std::strcmp(name,e.name) < 0;
        });
        entries.insert(where,entry);
        name += std::strlen(name)+1;
    }
    int index = fileCount;
    ++fileCount;
    if (files[index]->includeSize)
        EclIncludes((char *)&files[index][1]);
    return index;
}

int SptResourceInf::findSub(const char *name)
{
    int left = 0;
    int right = subCount - 1;
    while (left <= right) {
        int mid = left+(right-left)/2;
        int order = std::strcmp(name,entries[mid].name);
        if (order == 0)
            return mid;
        else if (order < 0)
            right = mid-1;
        else
            left = mid+1;
    }
    return -1;
}

int SptResourceInf::Start(SptInf *script, int sub)
{
    script->SetResource(this);
    script->setSub(sub);
    script->setSubOffset(0);
    script->setFrame(0);
    return 0;
}

int SptResourceInf::Start(SptInf *script, const char *name)
{
    script->SetResource(this);
    script->setSub(name);
    script->setSubOffset(0);
    script->setFrame(0);
    return 0;
}

int SptResourceInf::CheckAndStart(SptInf *script, const char *name)
{
    script->SetResource(this);
    script->setSub(name);
    script->setSubOffset(0);
    script->setFrame(0);
    return !script->getOp() ? 1 : 0;
}

int SptInf::Start(int sub)
{
    return resource->Start(this,sub);
}

int SptInf::Start(const char *name)
{
    return resource->Start(this,name);
}

void SptInf::setSub(int sub)
{
    current->pc.sub = sub;
}

void SptInf::setSub(const char *name)
{
    current->pc.sub = resource->findSub(name);
}

void SptInf::setSubOffset(int offset)
{
    current->pc.offset = offset;
}

void SptInf::setFrame(float time)
{
    current->time = time;
}

SptCommandInf *SptBaseInf::getOp()
{
    return pc.offset != -1 && pc.sub != -1 ? owner->resource->getCommand(pc.sub,pc.offset) : nullptr;
}

int SptStackInf::read(int offset, void *data, char type)
{
    if (type)
        offset += 4;
    std::memcpy(data,&values[(top+offset)/4],4);
    if (type) {
        switch (values[(top+offset-4)/4]) {
        case 'f':
            if (type == 'i')
                *(int *)data = int(*(float *)data);
            break;
        case 'i':
            if (type == 'f')
                *(float *)data = float(*(int *)data);
            break;
        }
    }
    return 0;
}

int SptStackInf::startFrame(int size)
{
    if (top+size >= 256) {
        DebugPrint("Script stack over\n");
        return -1;
    }
    int old = top;
    top += size;
    if (values.size() < unsigned((top+4)/4))
        values.resize((top+4)/4);
    push(4,&base);
    base = old;
    return 0;
}

int SptStackInf::endFrame()
{
    int old = base;
    pop(4,&base);
    top = old;
    return 0;
}
