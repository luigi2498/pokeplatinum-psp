/* nitrofs.c - read-only access to the NitroFS inside a Nintendo DS ROM image.
   PSP-type context: plain C types only; the SDK-shaped wrappers live in psp/shim/src/fs_shim.c. */
#include <pspdebug.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *sRom;
static unsigned char *sFnt, *sFat;
static unsigned sFntSize, sFatSize;

static const char *kRomPaths[] = {
    "ms0:/pokeplatinum.us.nds",
    "pokeplatinum.us.nds",
    "ms0:/PSP/GAME/pokeplat/pokeplatinum.us.nds",
    NULL,
};

int psp_rom_init(void)
{
    if (sRom != NULL) {
        return 1;
    }
    for (int i = 0; kRomPaths[i] != NULL && sRom == NULL; i++) {
        sRom = fopen(kRomPaths[i], "rb");
        if (sRom != NULL) {
            pspDebugScreenPrintf("ROM: %s\n", kRomPaths[i]);
        }
    }
    if (sRom == NULL) {
        return 0;
    }
    setvbuf(sRom, NULL, _IOFBF, 32 * 1024);

    char title[13] = { 0 };
    char code[5] = { 0 };
    unsigned hdr[4];
    fseek(sRom, 0, SEEK_SET);
    fread(title, 1, 12, sRom);
    fseek(sRom, 0x0C, SEEK_SET);
    fread(code, 1, 4, sRom);
    fseek(sRom, 0x40, SEEK_SET);
    fread(hdr, 4, 4, sRom);     /* FNT offset/size, FAT offset/size (little-endian, same as PSP) */
    pspDebugScreenPrintf("ROM title '%s' code '%s'\n", title, code);

    sFntSize = hdr[1];
    sFatSize = hdr[3];
    sFnt = (unsigned char *)malloc(sFntSize + 8);
    sFat = (unsigned char *)malloc(sFatSize + 8);
    if (sFnt == NULL || sFat == NULL) {
        return 0;
    }
    fseek(sRom, hdr[0], SEEK_SET);
    fread(sFnt, 1, sFntSize, sRom);
    fseek(sRom, hdr[2], SEEK_SET);
    fread(sFat, 1, sFatSize, sRom);
    return 1;
}

int psp_rom_ready(void) { return sFnt != NULL && sFat != NULL; }

int psp_rom_file_range(unsigned id, unsigned *start, unsigned *end)
{
    if (!psp_rom_ready() || (id + 1) * 8 > sFatSize) {
        return 0;
    }
    const unsigned *e = (const unsigned *)(sFat + id * 8);
    *start = e[0];
    *end = e[1];
    return 1;
}

static int names_equal(const unsigned char *a, const char *b, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        unsigned char x = a[i], y = (unsigned char)b[i];
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return 0;
    }
    return 1;
}

/* Resolve "dir/dir/file" (optionally prefixed with "rom:" and/or '/') to a NitroFS file id. */
int psp_rom_resolve(const char *path, unsigned *outId)
{
    if (!psp_rom_ready()) {
        return 0;
    }
    if (strncmp(path, "rom:", 4) == 0) {
        path += 4;
    }
    while (*path == '/') {
        path++;
    }
    unsigned dir = 0xF000;
    for (;;) {
        const char *slash = strchr(path, '/');
        unsigned n = slash ? (unsigned)(slash - path) : (unsigned)strlen(path);
        unsigned idx = dir & 0xFFF;
        if (n == 0 || (idx + 1) * 8 > sFntSize) {
            return 0;
        }
        const unsigned char *ent = sFnt + idx * 8;
        unsigned subOff = *(const unsigned *)ent;
        unsigned fileId = *(const unsigned short *)(ent + 4);
        const unsigned char *p = sFnt + subOff;
        const unsigned char *limit = sFnt + sFntSize;
        int found = 0, isDir = 0;
        unsigned foundDir = 0;
        while (p < limit) {
            unsigned char b = *p++;
            if (b == 0) {
                break;
            }
            unsigned len = b & 0x7F;
            int entryIsDir = (b & 0x80) != 0;
            unsigned id = entryIsDir ? (unsigned)(p[len] | (p[len + 1] << 8)) : 0;
            if (len == n && names_equal(p, path, n)) {
                found = 1;
                isDir = entryIsDir;
                foundDir = id;
                break;
            }
            p += len + (entryIsDir ? 2 : 0);
            if (!entryIsDir) {
                fileId++;
            }
        }
        if (!found) {
            return 0;
        }
        if (slash == NULL) {
            if (isDir) {
                return 0;
            }
            *outId = fileId;
            return 1;
        }
        if (!isDir) {
            return 0;
        }
        dir = foundDir;
        path = slash + 1;
    }
}

int psp_rom_read(unsigned offset, void *dst, unsigned len)
{
    if (sRom == NULL) {
        return -1;
    }
    if (fseek(sRom, (long)offset, SEEK_SET) != 0) {
        return -1;
    }
    return (int)fread(dst, 1, len, sRom);
}
