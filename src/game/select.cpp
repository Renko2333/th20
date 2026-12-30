#include "core/stdafx.h"
#include "select.h"
#include "ascii.h"

void CursorInf::Draw(const FVector &pos, int index)
{
    if (current == index)
        g_Ascii->PrintfFast(pos,">");
}
