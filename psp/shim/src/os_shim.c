/* os_shim.c - minimal OS/cache layer. There are no interrupts or caches to manage here yet:
   everything runs on one thread, and the PSP handles cache coherency for us. */

OSIntrMode OS_DisableInterrupts(void) { return 0; }                    /* 0 = interrupts were enabled */
OSIntrMode OS_RestoreInterrupts(OSIntrMode state) { return state; }

void DC_FlushRange(const void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_InvalidateRange(void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_StoreRange(const void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_FlushAll(void) {}
void IC_InvalidateRange(void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
