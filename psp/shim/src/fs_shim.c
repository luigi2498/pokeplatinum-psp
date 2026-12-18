/* fs_shim.c - NitroSDK file-system API on top of the NitroFS reader in psp/platform/nitrofs.c.
   A "file" is just three ROM offsets (top, bottom, pos) inside the SDK's FSFile structure, which
   is exactly what the SDK's inline helpers (FS_GetLength, FS_GetPosition, ...) read. */
#include <string.h>

extern int psp_rom_init(void);
extern int psp_rom_ready(void);
extern int psp_rom_resolve(const char *path, unsigned *fileId);
extern int psp_rom_file_range(unsigned id, unsigned *start, unsigned *end);
extern int psp_rom_read(unsigned offset, void *dst, unsigned len);
extern void psp_fatal(const char *msg) __attribute__((noreturn));

static u32 sDefaultDma = 3;

void FS_Init(u32 default_dma_no)
{
    sDefaultDma = default_dma_no;
    if (!psp_rom_init()) {
        psp_fatal("ROM not found. Copy pokeplatinum.us.nds to the root of the memory stick (ms0:/).");
    }
}

BOOL FS_IsAvailable(void) { return psp_rom_ready() ? TRUE : FALSE; }

u32 FS_SetDefaultDMA(u32 dma_no)
{
    u32 old = sDefaultDma;
    sDefaultDma = dma_no;
    return old;
}

/* The SDK can preload the directory tables into RAM; we read them at startup instead, so nothing to load. */
u32 FS_TryLoadTable(void *p_mem, u32 size) { return 0; }

FSArchive *FS_FindArchive(const char *name, int name_len)
{
    static unsigned char sDummyArchive[256] __attribute__((aligned(8)));
    return (FSArchive *)sDummyArchive;
}

void FS_InitFile(FSFile *p_file) { memset(p_file, 0, sizeof(FSFile)); }

static BOOL OpenById(FSFile *p_file, u32 id)
{
    unsigned start, end;
    if (!psp_rom_file_range(id, &start, &end)) {
        return FALSE;
    }
    p_file->prop.file.own_id = id;
    p_file->prop.file.top = start;
    p_file->prop.file.bottom = end;
    p_file->prop.file.pos = start;
    return TRUE;
}

BOOL FS_OpenFile(FSFile *p_file, const char *path)
{
    unsigned id;
    if (!psp_rom_resolve(path, &id)) {
        return FALSE;
    }
    return OpenById(p_file, id);
}

BOOL FS_ConvertPathToFileID(FSFileID *p_file_id, const char *path)
{
    unsigned id;
    if (!psp_rom_resolve(path, &id)) {
        return FALSE;
    }
    p_file_id->arc = FS_FindArchive("rom", 3);
    p_file_id->file_id = id;
    return TRUE;
}

BOOL FS_OpenFileFast(FSFile *p_file, FSFileID file_id) { return OpenById(p_file, file_id.file_id); }

s32 FS_ReadFile(FSFile *p_file, void *dst, s32 len)
{
    u32 pos = p_file->prop.file.pos;
    u32 bottom = p_file->prop.file.bottom;
    if (len < 0) {
        return -1;
    }
    u32 avail = bottom > pos ? bottom - pos : 0;
    u32 n = (u32)len < avail ? (u32)len : avail;
    int got = psp_rom_read(pos, dst, n);
    if (got < 0) {
        return -1;
    }
    p_file->prop.file.pos = pos + (u32)got;
    return got;
}

BOOL FS_SeekFile(FSFile *p_file, s32 offset, FSSeekFileMode origin)
{
    s64 base;
    switch (origin) {
    case FS_SEEK_SET:
        base = p_file->prop.file.top;
        break;
    case FS_SEEK_CUR:
        base = p_file->prop.file.pos;
        break;
    default:
        base = p_file->prop.file.bottom;
        break;
    }
    s64 target = base + offset;
    if (target < (s64)p_file->prop.file.top) {
        target = p_file->prop.file.top;
    }
    if (target > (s64)p_file->prop.file.bottom) {
        target = p_file->prop.file.bottom;
    }
    p_file->prop.file.pos = (u32)target;
    return TRUE;
}

BOOL FS_CloseFile(FSFile *p_file) { return TRUE; }

/* ---- Overlays: everything is linked into one image, so "loading" always succeeds. ---- */
BOOL FS_LoadOverlayInfo(FSOverlayInfo *p_ovi, MIProcessor target, FSOverlayID id)
{
    memset(p_ovi, 0, sizeof(*p_ovi));
    p_ovi->header.id = id;
    p_ovi->target = target;
    return TRUE;
}
BOOL FS_LoadOverlay(MIProcessor target, FSOverlayID id) { return TRUE; }
BOOL FS_UnloadOverlay(MIProcessor target, FSOverlayID id) { return TRUE; }
void FS_StartOverlay(FSOverlayInfo *p_ovi) {}
void FS_EndOverlay(FSOverlayInfo *p_ovi) {}

/* ---- Card library pieces the startup code calls (no card hardware here). ---- */
void CARD_SetCacheFlushThreshold(u32 icache_st, u32 dcache_st) {}
