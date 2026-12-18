/* mi_dma_shim.c - DMA replaced by immediate CPU transfers (there is no DMA hardware here).
   Async variants finish immediately but defer their completion callback, as a DMA-done
   interrupt would. Pending callbacks run when the game polls DMA status, and from the
   frame loop via psp_run_dma_callbacks() once that exists. */
#include <string.h>

#define MAX_PENDING 64
static struct {
    MIDmaCallback cb;
    void *arg;
} sPending[MAX_PENDING];
static int sNumPending;

static void QueueCallback(MIDmaCallback cb, void *arg)
{
    if (cb == NULL) {
        return;
    }
    if (sNumPending < MAX_PENDING) {
        sPending[sNumPending].cb = cb;
        sPending[sNumPending].arg = arg;
        sNumPending++;
    } else {
        cb(arg);
    }
}

void psp_run_dma_callbacks(void)
{
    while (sNumPending > 0) {
        MIDmaCallback cb = sPending[0].cb;
        void *arg = sPending[0].arg;
        for (int i = 1; i < sNumPending; i++) {
            sPending[i - 1] = sPending[i];
        }
        sNumPending--;
        cb(arg);
    }
}

/* "Send" = fixed destination (a port such as a FIFO), incrementing source. */
static void Send32(const void *src, volatile void *dest, u32 size)
{
    const u32 *s = (const u32 *)src;
    volatile u32 *d = (volatile u32 *)dest;
    for (u32 i = 0; i < size / 4; i++) {
        *d = s[i];
    }
}

static void Send16(const void *src, volatile void *dest, u32 size)
{
    const u16 *s = (const u16 *)src;
    volatile u16 *d = (volatile u16 *)dest;
    for (u32 i = 0; i < size / 2; i++) {
        *d = s[i];
    }
}

void MI_DmaFill32(u32 dmaNo, void *dest, u32 data, u32 size) { MIi_CpuClear32(data, dest, size); }
void MI_DmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size) { memmove(dest, src, size); }
void MI_DmaSend32(u32 dmaNo, const void *src, volatile void *dest, u32 size) { Send32(src, dest, size); }
void MI_DmaFill16(u32 dmaNo, void *dest, u16 data, u32 size) { MIi_CpuClear16(data, dest, size); }
void MI_DmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size) { memmove(dest, src, size); }
void MI_DmaSend16(u32 dmaNo, const void *src, volatile void *dest, u32 size) { Send16(src, dest, size); }

void MI_DmaFill32Async(u32 dmaNo, void *dest, u32 data, u32 size, MIDmaCallback callback, void *arg)
{
    MIi_CpuClear32(data, dest, size);
    QueueCallback(callback, arg);
}
void MI_DmaCopy32Async(u32 dmaNo, const void *src, void *dest, u32 size, MIDmaCallback callback, void *arg)
{
    memmove(dest, src, size);
    QueueCallback(callback, arg);
}
void MI_DmaSend32Async(u32 dmaNo, const void *src, volatile void *dest, u32 size, MIDmaCallback callback, void *arg)
{
    Send32(src, dest, size);
    QueueCallback(callback, arg);
}
void MI_DmaFill16Async(u32 dmaNo, void *dest, u16 data, u32 size, MIDmaCallback callback, void *arg)
{
    MIi_CpuClear16(data, dest, size);
    QueueCallback(callback, arg);
}
void MI_DmaCopy16Async(u32 dmaNo, const void *src, void *dest, u32 size, MIDmaCallback callback, void *arg)
{
    memmove(dest, src, size);
    QueueCallback(callback, arg);
}
void MI_DmaSend16Async(u32 dmaNo, const void *src, volatile void *dest, u32 size, MIDmaCallback callback, void *arg)
{
    Send16(src, dest, size);
    QueueCallback(callback, arg);
}

BOOL MI_IsDmaBusy(u32 dmaNo)
{
    psp_run_dma_callbacks();
    return FALSE;
}

void MI_WaitDma(u32 dmaNo) { psp_run_dma_callbacks(); }
void MI_StopDma(u32 dmaNo) { (void)dmaNo; }
