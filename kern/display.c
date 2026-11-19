#include <types.h>
#include <display.h>
#include <arm.h>
#include <cache.h>
#include <console.h>

// U-Bootが設定したDEレジスタからフレームバッファ情報を取得
int fb_inherit_from_uboot(fb_info_t *info) {
    // Mixer0が有効になっているか確認
    uint32_t glb_ctl = get32(MIXER0_GLB_CTL);
    debug("MIXER0_GLB_CTL: 0x%x", glb_ctl);
#if 0
    if ((glb_ctl & 0x1) == 0) {
        return -1; // U-Boot側でHDMIが初期化されていない
    }
#endif

    uint32_t glb_size = get32(MIXER0_GLB_SIZE);
    debug("MIXER0_GLB_SIZE: 0x%x", glb_size);
    info->width  = (glb_size & 0xFFFF) + 1;
    info->height = ((glb_size >> 16) & 0xFFFF) + 1;

    uint32_t pitch_bytes = get32(UI0_PITCH);
    debug("UI0_PITCH: 0x%x", pitch_bytes);
    info->pitch_pixels = pitch_bytes / 4;

    uintptr_t fb_phys = (uintptr_t)get32(UI0_TOP_LADD);
    debug("UI0_TOP_LADD: 0x%lx", fb_phys);

    if ((glb_ctl & 0x1) == 0) {
        return -1; // U-Boot側でHDMIが初期化されていない
    }

    if (fb_phys == 0) {
        return -2;
    }

    // ※MMUでアイデンティティマッピング（仮想==物理）をしている前提
    info->fb = (uint32_t *)fb_phys;
    return 0;
}

// 画面描画テスト
void fb_draw_test(const fb_info_t *info) {
    for (uint32_t y = 0; y < info->height; y++) {
        uint32_t *row = info->fb + (y * info->pitch_pixels);
        for (uint32_t x = 0; x < info->width; x++) {
            // ARGB8888 (0xAARRGGBB) でグラデーションを描画
            uint8_t r = (x * 255) / info->width;
            uint8_t g = (y * 255) / info->height;
            uint8_t b = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }

    // 中央に白い枠を描画
    for (uint32_t y = 100; y < info->height - 100; y++) {
        uint32_t *row = info->fb + (y * info->pitch_pixels);
        for (uint32_t x = 100; x < info->width - 100; x++) {
            if (x < 105 || x >= info->width - 105 || y < 105 || y >= info->height - 105) {
                row[x] = 0xFFFFFFFF;
            }
        }
    }

    // キャッシュをDRAMへフラッシュしてDE(DMA)に最新データを認識させる
    uintptr_t start = (uintptr_t)info->fb;
    uintptr_t end   = start + (info->height * info->pitch_pixels * 4);
    __asm_flush_dcache_range((void *)start, (void *)end);
}

void debug_dump_de(void) {
    // 1. まずCCUのクロックゲート状態を確認 (0x01C20064)
    uint32_t ccu_gate1 = get32(MMIO_BASE + 0x01C20064);
    debug("CCU BUS_CLK_GATING_REG1: 0x%08x (DE bit12 = %d)",
                ccu_gate1, (ccu_gate1 >> 12) & 1);

    // もしBit12が0なら、U-Bootがbooti時にクロックを止めている
    if (((ccu_gate1 >> 12) & 1) == 0) {
        put32(MMIO_BASE + 0x01C20064, ccu_gate1 | (1 << 12));
        put32(MMIO_BASE + 0x01000000, get32(MMIO_BASE + 0x01000000) | 1);
        put32(MMIO_BASE + 0x01000004, get32(MMIO_BASE + 0x01000004) | 1);
    }

    // 2. Mixer0 GLB (0x01100000) の確認
    debug("MIXER0 GLB_CTL : 0x%08x", get32(MIXER0_GLB_CTL));
    debug("MIXER0 GLB_SIZE: 0x%08x", get32(MIXER0_GLB_SIZE));

#if 0
    // 2. Mixer1 GLB (0x01200000) の確認
    debug("MIXER1 GLB_CTL : 0x%08x", get32(MIXER1_GLB_CTL));
    debug("MIXER1 GLB_SIZE: 0x%08x", get32(MIXER1_GLB_SIZE));
#endif

    // 3. Mixer0 CH0〜CH3 (0x01102000 〜 0x01105000) のフレームバッファアドレスを全スキャン
    // 3. Mixer1 CH0〜CH3 (0x01202000 〜 0x01205000) のフレームバッファアドレスを全スキャン
    for (int ch = 0; ch < 4; ch++) {
        uintptr_t base = MMIO_BASE + 0x01102000 + (ch * 0x1000);
        //uintptr_t base = MMIO_BASE + 0x01202000 + (ch * 0x1000);
        uint32_t attr  = get32(base + 0x00);
        uint32_t pitch = get32(base + 0x0C);
        uint32_t addr  = get32(base + 0x10);
        // CH0(VI)はアドレスのオフセットが0x10ではなく0x14の場合がある
        uint32_t addr_vi = get32(base + 0x14);
        debug("CH%d (0x%08x): ATTR=0x%08x, PITCH=0x%08x, ADDR=0x%08x (VI_ADDR=0x%08x)",
                    ch, (uint32_t)base, attr, pitch, addr, addr_vi);
    }
}

void debug_dump_de_v2(void) {
    // 1. DEトップ制御レジスタ (0x01000000) の現状を確認
    uint32_t sclk_gate = get32(MMIO_BASE + 0x01000000);
    uint32_t hclk_gate = get32(MMIO_BASE + 0x01000004);
    uint32_t ahb_reset = get32(MMIO_BASE + 0x01000008);
    uint32_t de2tcon   = get32(MMIO_BASE + 0x01000010);

    debug("DE_TOP: SCLK=0x%08x, HCLK=0x%08x, RST=0x%08x, MUX=0x%08x",
                sclk_gate, hclk_gate, ahb_reset, de2tcon);

    // 2. TCON1 (0x01C0D000) が生きているかも確認
    debug("TCON1_GCTL: 0x%08x, TCON1_CTL: 0x%08x",
                get32(MMIO_BASE + 0x01C0D000), get32(MMIO_BASE + 0x01C0D090));

    // 3. もしDE_TOPのゲート(Bit0: Mixer0, Bit1: Mixer1)が閉じていたら開ける
    if ((hclk_gate & 0x1) == 0) {
        put32(MMIO_BASE + 0x01000000, sclk_gate | 0x1);
        put32(MMIO_BASE + 0x01000004, hclk_gate | 0x1);
        put32(MMIO_BASE + 0x01000008, ahb_reset | 0x1);
    }

    // 4. 再度 Mixer0 (0x01100000) と Mixer1 (0x01200000) を確認
    debug("MIXER0 GLB_CTL : 0x%08x, SIZE: 0x%08x",
                get32(MMIO_BASE + 0x01100000), get32(MMIO_BASE + 0x0110000C));
    debug("MIXER1 GLB_CTL : 0x%08x, SIZE: 0x%08x",
                get32(MMIO_BASE + 0x01200000), get32(MMIO_BASE + 0x0120000C));

    // 5. Mixer0 の CH0〜CH3 のレジスタを確認
    for (int ch = 0; ch < 4; ch++) {
        //uintptr_t base = MMIO_BASE + 0x01102000 + (ch * 0x1000);
        uintptr_t base = MMIO_BASE + 0x01202000 + (ch * 0x1000);
        debug("M1_CH%d: ATTR=0x%08x, PITCH=0x%08x, ADDR=0x%08x",
                    ch, get32(base + 0x00), get32(base + 0x0C), get32(base + 0x10));
    }
}

void draw_on_uboot_fb(void) {
    // 1. MIXER1 と UI0 の設定を読み出す
    uint32_t glb_size = get32(MIXER1_GLB_SIZE);             // 0x0437077f
    uint32_t width    = (glb_size & 0xFFFF) + 1;            // 1920 (0x77f + 1)
    uint32_t height   = ((glb_size >> 16) & 0xFFFF) + 1;    // 1080 (0x437 + 1)
    uint32_t pitch    = get32(M1_UI0_PITCH);                // 7680 (0x1e00) = 1920 * 4)
    uintptr_t fb_phys = (uintptr_t)get32(M1_UI0_TOP_LADD);

    debug("Inherited FB: %dx%d, pitch=%d, addr=0x%08x",
                width, height, pitch, (uint32_t)fb_phys);

    if (fb_phys == 0 || pitch == 0) {
        debug("Invalid FB parameters!");
        return;
    }

    // 2. ピクセル描画 (ARGB8888)
    uint32_t *fb = (uint32_t *)fb_phys;
    uint32_t pitch_pixels = pitch / 4;

    for (uint32_t y = 0; y < height; y++) {
        uint32_t *row = fb + (y * pitch_pixels);
        for (uint32_t x = 0; x < width; x++) {
            uint8_t r = (x * 255) / width;
            uint8_t g = (y * 255) / height;
            uint8_t b = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }

    // 3. キャッシュをフラッシュして画面に反映
    //__asm_flush_dcache_range((void *)fb_phys, (void *)fb_phys + (height * pitch));
}

static void draw_on_fb1(void) {
    // 2. ピクセル描画 (ARGB8888)
    uint32_t *fb = (uint32_t *)0xFFFF00007E000000;

    for (uint32_t y = 0; y < 1080; y++) {
        uint32_t *row = fb + (y * 1920);
        for (uint32_t x = 0; x < 1920; x++) {
            uint8_t r = (x * 255) / 1920;
            uint8_t g = (y * 255) / 1080;
            uint8_t b = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }

    // 3. キャッシュをフラッシュして画面に反映
    //__asm_flush_dcache_range((void *)fb_phys, (void *)fb_phys + (height * pitch));
}

static void draw_on_fb2(void) {
    // 2. ピクセル描画 (ARGB8888)
    uint32_t *fb = (uint32_t *)0xFFFF00007F000000;

    for (uint32_t y = 0; y < 1080; y++) {
        uint32_t *row = fb + (y * 1920);
        for (uint32_t x = 0; x < 1920; x++) {
            uint8_t g = (x * 255) / 1920;
            uint8_t b = (y * 255) / 1080;
            uint8_t r = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }

    // 3. キャッシュをフラッシュして画面に反映
    //__asm_flush_dcache_range((void *)fb_phys, (void *)fb_phys + (height * pitch));
}


// バックバッファの物理アドレスをセットし、次のVSYNCで画面を切り替える
static void de_flip_framebuffer(uintptr_t next_fb_phys, uint32_t pitch_bytes) {
    // 1. 新しいフレームバッファの物理アドレスとストライドをセット
    put32(M1_UI0_PITCH, pitch_bytes);
    put32(M1_UI0_TOP_LADD, (uint32_t)next_fb_phys);

    // 2. ダブルバッファ更新フラグを立てる（VSYNCでハードウェアにロードされる）
    put32(MIXER1_GLB_DBUFFER, 1);
}

// 切り替え完了（VSYNC）を待機する場合
static void de_wait_for_flip(void) {
    // GLB_DBUFFER の Bit0 は、ハードウェアへの反映が完了すると自動的に 0 に戻る
    while (get32(MIXER1_GLB_DBUFFER) & 0x1) {
        asm volatile("nop");
    }
}

void draw_on_fb(void)
{
    draw_on_fb1();
    draw_on_fb2();

    for (int i=0; i < 3; i++) {
        de_flip_framebuffer(0x7E000000, 7680);
        de_wait_for_flip();
        delayus(1000000);
        de_flip_framebuffer(0x7F000000, 7680);
        de_wait_for_flip();
        delayus(1000000);
    }
}

void kernel_main(void) {
    fb_info_t fb;
    if (fb_inherit_from_uboot(&fb) == 0) {
        fb_draw_test(&fb);
    }

    while (1) {
        asm volatile("wfe");
    }
}
