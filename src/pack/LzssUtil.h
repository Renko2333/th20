#pragma once
#include <windows.h>

namespace Pbg {

BYTE *Encode(const BYTE *src, int size, int *compressedSize);
BYTE *Decode(const BYTE *src, int size, BYTE *dest, int originalSize);

}
