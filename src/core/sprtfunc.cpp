#include "core/stdafx.h"
#include "sprtlib.h"

SprtFuncBaseInf::SprtFuncBaseInf(SprtInf *sprt)
{
    sprite = sprt;
    sprt->SetFunc(this);
}
