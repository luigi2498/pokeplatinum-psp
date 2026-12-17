/* mi_shim.c - plain-C versions of NitroSDK memory routines that were ARM assembly.
   Nintendo-type context (uses the game's headers). */
#include <string.h>

void MI_CpuFill8(void *dest, u8 data, u32 size) { memset(dest, data, size); }
void MI_CpuCopy8(const void *src, void *dest, u32 size) { memmove(dest, src, size); }

void MIi_CpuClear16(u16 data, void *destp, u32 size)
{
    if (((u32)destp & 1) == 0) {
        u16 *d = (u16 *)destp;
        for (u32 i = 0; i < size / 2; i++) d[i] = data;
    } else {
        u8 *d = (u8 *)destp;
        for (u32 i = 0; i < size; i++) d[i] = (u8)(data >> ((i & 1) * 8));
    }
}

void MIi_CpuClear32(u32 data, void *destp, u32 size)
{
    if (((u32)destp & 3) == 0) {
        u32 *d = (u32 *)destp;
        for (u32 i = 0; i < size / 4; i++) d[i] = data;
    } else {
        u8 *d = (u8 *)destp;
        for (u32 i = 0; i < size; i++) d[i] = (u8)(data >> ((i & 3) * 8));
    }
}

void MIi_CpuClearFast(u32 data, void *destp, u32 size) { MIi_CpuClear32(data, destp, size); }
void MIi_CpuCopy16(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size); }
void MIi_CpuCopy32(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size); }
void MIi_CpuCopyFast(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size); }
