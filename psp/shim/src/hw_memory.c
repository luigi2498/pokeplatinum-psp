/* hw_memory.c - backing storage for the DS hardware regions (see nitro/hw/ARM9/mmap_global.h). */
#define ALIGNED __attribute__((aligned(64)))
unsigned char psp_hw_ioreg[0x110000]     ALIGNED;   /* I/O registers, incl. FIFO ports at +0x100000 */
unsigned char psp_hw_pltt[0x800]         ALIGNED;   /* main+sub BG and OBJ palettes */
unsigned char psp_hw_oam[0x800]          ALIGNED;   /* main+sub sprite attributes */
unsigned char psp_hw_bg_vram[0x80000]    ALIGNED;
unsigned char psp_hw_db_bg_vram[0x20000] ALIGNED;
unsigned char psp_hw_obj_vram[0x40000]   ALIGNED;
unsigned char psp_hw_db_obj_vram[0x20000] ALIGNED;
unsigned char psp_hw_lcdc_vram[0xA4000]  ALIGNED;
unsigned char psp_main_arena[0x600000]   ALIGNED;   /* DS "main RAM": arena + shared system area */
unsigned char psp_dtcm_area[0x4000]      ALIGNED;   /* stand-in for the DS fast data memory */
