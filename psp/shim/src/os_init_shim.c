/* os_init_shim.c - OS startup. */

void OS_Init(void)
{
    OS_InitArena();     /* sets up the main arena inside psp_main_arena */
}

s32 OS_GetLockID(void)
{
    static u16 next = 0x40;     /* DS hands out lock IDs 0x40-0x6f to software */
    if (next > 0x6f) {
        return OS_LOCK_ID_ERROR;
    }
    return next++;
}
