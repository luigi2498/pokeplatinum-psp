/* Wrapper around the NitroSDK header of the same name (found via #include_next).
   Redirects the DS hardware regions (I/O registers, palettes, VRAM windows, OAM, main RAM)
   into ordinary arrays so the SDK and game code can read and write them on the PSP. */
#ifndef PSP_SHIM_MMAP_GLOBAL_H
#define PSP_SHIM_MMAP_GLOBAL_H

#include_next <nitro/hw/ARM9/mmap_global.h>

extern unsigned char psp_hw_ioreg[], psp_hw_pltt[], psp_hw_oam[], psp_main_arena[];
extern unsigned char psp_hw_bg_vram[], psp_hw_db_bg_vram[], psp_hw_obj_vram[], psp_hw_db_obj_vram[], psp_hw_lcdc_vram[];

/* The LCDC window has two possible sizes depending on SDK build options: keep whichever is active. */
enum { PSP_LCDC_VRAM_SIZE_ = HW_LCDC_VRAM_END - HW_LCDC_VRAM };

#undef HW_MAIN_MEM
#define HW_MAIN_MEM        ((u32)psp_main_arena)

#undef HW_IOREG
#define HW_IOREG           ((u32)psp_hw_ioreg)
#undef HW_IOREG_END
#define HW_IOREG_END       (HW_IOREG + 0x110000)

#undef HW_BG_PLTT
#define HW_BG_PLTT         ((u32)psp_hw_pltt)
#undef HW_BG_PLTT_END
#define HW_BG_PLTT_END     (HW_BG_PLTT + 0x200)
#undef HW_OBJ_PLTT
#define HW_OBJ_PLTT        (HW_BG_PLTT + 0x200)
#undef HW_OBJ_PLTT_END
#define HW_OBJ_PLTT_END    (HW_BG_PLTT + 0x400)
#undef HW_DB_BG_PLTT
#define HW_DB_BG_PLTT      (HW_BG_PLTT + 0x400)
#undef HW_DB_BG_PLTT_END
#define HW_DB_BG_PLTT_END  (HW_BG_PLTT + 0x600)
#undef HW_DB_OBJ_PLTT
#define HW_DB_OBJ_PLTT     (HW_BG_PLTT + 0x600)
#undef HW_DB_OBJ_PLTT_END
#define HW_DB_OBJ_PLTT_END (HW_BG_PLTT + 0x800)

#undef HW_BG_VRAM
#define HW_BG_VRAM         ((u32)psp_hw_bg_vram)
#undef HW_BG_VRAM_END
#define HW_BG_VRAM_END     (HW_BG_VRAM + 0x80000)
#undef HW_DB_BG_VRAM
#define HW_DB_BG_VRAM      ((u32)psp_hw_db_bg_vram)
#undef HW_DB_BG_VRAM_END
#define HW_DB_BG_VRAM_END  (HW_DB_BG_VRAM + 0x20000)
#undef HW_OBJ_VRAM
#define HW_OBJ_VRAM        ((u32)psp_hw_obj_vram)
#undef HW_OBJ_VRAM_END
#define HW_OBJ_VRAM_END    (HW_OBJ_VRAM + 0x40000)
#undef HW_DB_OBJ_VRAM
#define HW_DB_OBJ_VRAM     ((u32)psp_hw_db_obj_vram)
#undef HW_DB_OBJ_VRAM_END
#define HW_DB_OBJ_VRAM_END (HW_DB_OBJ_VRAM + 0x20000)
#undef HW_LCDC_VRAM
#define HW_LCDC_VRAM       ((u32)psp_hw_lcdc_vram)
#undef HW_LCDC_VRAM_END
#define HW_LCDC_VRAM_END   (HW_LCDC_VRAM + PSP_LCDC_VRAM_SIZE_)

#undef HW_OAM
#define HW_OAM             ((u32)psp_hw_oam)
#undef HW_OAM_END
#define HW_OAM_END         (HW_OAM + 0x400)
#undef HW_DB_OAM
#define HW_DB_OAM          (HW_OAM + 0x400)
#undef HW_DB_OAM_END
#define HW_DB_OAM_END      (HW_OAM + 0x800)

#endif
