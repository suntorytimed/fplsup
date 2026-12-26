#pragma once
#include <stdint.h>
#include <stddef.h>

/* PFS1 only. Bit 31 identifies the _SDI prefix in the USB report.
 * Never changes the filename passed to the camera writer. */
static inline uint32_t score_filename(const char *filename)
{
    size_t length = 0;
    while (length < 256u && filename[length])
        ++length;
    if (length < 12u || length == 256u)
        return UINT32_MAX;
    const char *name = filename + length - 12u;
    uint32_t tag;
    if (name[0]=='S' && name[1]=='D' && name[2]=='I' && name[3]=='M')
        tag = 0;
    else if (name[0]=='_' && name[1]=='S' && name[2]=='D' && name[3]=='I')
        tag = 0x80000000u;
    else
        return UINT32_MAX;
    uint32_t number = 0;
    for (unsigned i=4; i<8; ++i) {
        if (name[i]<'0' || name[i]>'9') return UINT32_MAX;
        number = 10u*number + (uint32_t)(name[i]-'0');
    }
    return tag | number;
}
