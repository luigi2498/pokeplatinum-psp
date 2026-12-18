/* gx_load3d_shim.c - 3D texture / texture-palette / clear-image uploads.
   The DS maps VRAM banks into texture slots. Here the slots are plain arrays that the 3D
   renderer reads directly: 4 texture slots of 128 KB, 6 palette slots of 16 KB. */
#include <string.h>

unsigned char psp_tex_image[0x80000]      __attribute__((aligned(64)));
unsigned char psp_tex_pltt[0x18000]       __attribute__((aligned(64)));
unsigned char psp_clear_color_img[0x20000] __attribute__((aligned(64)));
unsigned char psp_clear_depth_img[0x20000] __attribute__((aligned(64)));

static void CopyChecked(unsigned char *base, u32 capacity, const void *src, u32 offset, u32 size)
{
    if (offset >= capacity) {
        return;
    }
    if (size > capacity - offset) {
        size = capacity - offset;
    }
    memcpy(base + offset, src, size);
}

void GX_BeginLoadTex(void) {}
void GX_EndLoadTex(void) {}
void GX_BeginLoadTexPltt(void) {}
void GX_EndLoadTexPltt(void) {}
void GX_BeginLoadClearImage(void) {}
void GX_EndLoadClearImage(void) {}

void GX_LoadTex(const void *pSrc, u32 destSlotAddr, u32 szByte)
{
    CopyChecked(psp_tex_image, sizeof(psp_tex_image), pSrc, destSlotAddr, szByte);
}

void GX_LoadTexEx(GXVRamTex tex, const void *pSrc, u32 destSlotAddr, u32 szByte)
{
    (void)tex;
    GX_LoadTex(pSrc, destSlotAddr, szByte);
}

void GX_LoadTexPltt(const void *pSrc, u32 destSlotAddr, u32 szByte)
{
    CopyChecked(psp_tex_pltt, sizeof(psp_tex_pltt), pSrc, destSlotAddr, szByte);
}

void GX_LoadTexPlttEx(GXVRamTexPltt texPltt, const void *pSrc, u32 destSlotAddr, u32 szByte)
{
    (void)texPltt;
    GX_LoadTexPltt(pSrc, destSlotAddr, szByte);
}

void GX_LoadClearImageColor(const void *pSrc, u32 szByte)
{
    CopyChecked(psp_clear_color_img, sizeof(psp_clear_color_img), pSrc, 0, szByte);
}

void GX_LoadClearImageDepth(const void *pSrc, u32 szByte)
{
    CopyChecked(psp_clear_depth_img, sizeof(psp_clear_depth_img), pSrc, 0, szByte);
}
