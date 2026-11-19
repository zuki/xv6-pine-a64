#ifndef INC_DISPLAY_H
#define INC_DISPLAY_H

#include <peripherals/base.h>

// DE 2.0 (Mixer0 & UI0) レジスタ定義
#define DE_MIXER0_BASE      (MMIO_BASE + 0x01100000)
#define MIXER0_GLB_CTL      (DE_MIXER0_BASE + 0x000)
#define MIXER0_GLB_DBUFFER  (DE_MIXER0_BASE + 0x008)
#define MIXER0_GLB_SIZE     (DE_MIXER0_BASE + 0x00C)

#define DE_UI0_BASE         (MMIO_BASE + 0x01103000)
#define UI0_ATTR_CTL        (DE_UI0_BASE + 0x000)
#define UI0_PITCH           (DE_UI0_BASE + 0x00C)
#define UI0_TOP_LADD        (DE_UI0_BASE + 0x010)

// DE 2.0 (Mixer1 & UI0) レジスタ定義
#define DE_MIXER1_BASE      (MMIO_BASE + 0x01200000)
#define MIXER1_GLB_CTL      (DE_MIXER1_BASE + 0x000)
#define MIXER1_GLB_DBUFFER  (DE_MIXER1_BASE + 0x008)
#define MIXER1_GLB_SIZE     (DE_MIXER1_BASE + 0x00C)

// MIXER1 内の UI0 チャネル (CH0: 0x01203000)
#define MIXER1_UI0_BASE     (DE_MIXER1_BASE + 0x3000)
#define M1_UI0_ATTR_CTL     (MIXER1_UI0_BASE + 0x000)
#define M1_UI0_PITCH        (MIXER1_UI0_BASE + 0x00C)
#define M1_UI0_TOP_LADD     (MIXER1_UI0_BASE + 0x010)

// MIXER1 内の UI チャネル (CH 0-2)
#define MIXER1_UI_BASE(ch)  (DE_MIXER1_BASE  + 0x3000 + (ch) * 1000)
#define M1_UI_ATTR_CTL(ch)  (MIXER1_UI_BASE(ch) + 0x000)
#define M1_UI_PITCH(ch)     (MIXER1_UI_BASE(ch) + 0x00C)
#define M1_UI_TOP_LADD(ch)  (MIXER1_UI_BASE(ch) + 0x010)

typedef struct fb_info {
    uint32_t *fb;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} fb_info_t;

int fb_inherit_from_uboot(fb_info_t *info);
void fb_draw_test(const fb_info_t *info);
void debug_dump_de(void);
void debug_dump_de_v2(void);
void draw_on_uboot_fb(void);
void draw_on_fb(void);

#endif
