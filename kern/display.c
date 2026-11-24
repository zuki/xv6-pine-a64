#include <types.h>
#include <display.h>
#include <ccu.h>
#include <arm.h>
#include <console.h>

static const uintptr_t fb1 = 0xFFFF00007E000000;
static const uintptr_t fb2 = 0xFFFF00007F000000;

static const video_timinig_t v_tim[res_type_max] = {
    { 148500, 1920,  88, 44, 148, 2200, 1080,  4, 5, 36, 1125, 99, 8, 2, true  },
    {  74250, 1280, 110, 40, 220, 1650,  720,  5, 5, 20,  750,  9, 8, 4, true  },
    {  27027,  720,  16, 52,  60,  800,  480,  9, 6, 30,  525, 42, 5, 8, false },
    {  25200,  640,  16, 96,  48,  800,  480, 10, 2, 33,  525,  9, 1, 8, false },
};

static void hdmi_ccu_init(res_type_t rt) {
    // 1. PLL_VIDEO0 を 設定 (24MHz * N / M)
    // Bit31: Enable, Bit25:24=01(Integer), Bit14: N-1, Bit3: M-1
    uint32_t pll_value = (1U << 31) | (1U << 24) |
        ((v_tim[rt].m - 1) << 8) | (v_tim[rt].m - 1);

    put32(PLL_VIDEO0_CTRL_REG, pll_value);
    while (!(get32(PLL_VIDEO0_CTRL_REG) & (1U << 28))); // LOCK待機

    // 2. PLL_DE を 432MHz に設定 (24MHz * 18)
    put32(PLL_DE_CTRL_REG, (1U << 31) | (1U << 24) | (17 << 8) | 0);
    while (!(get32(PLL_DE_CTRL_REG) & (1U << 28))); // LOCK待機

    // 3. バスリセット解除 (Bit12: DE, Bit11: HDMI, Bit4: TCON1)
    uint32_t rst = get32(BUS_SOFT_RST_REG1);
    put32(BUS_SOFT_RST_REG1, rst | (1 << 12) | (1 << 11) | (1 << 4));

    // 4. バスクロックゲート有効化
    uint32_t gate = get32(BUS_CLK_GATING_REG1);
    put32(BUS_CLK_GATING_REG1, gate | (1 << 12) | (1 << 11) | (1 << 4));

    // 5. 各モジュールクロックの有効化
    // TCON1: PLL_VIDEO0 (Bit31: Enable, Bit[26:24]=000(PLL_VIDEO0), Bit[3:0]: (divider - 1)))
    put32(TCON1_CLK_REG, (1U << 31) | (0 << 24) | (v_tim[rt].divider - 1));
    // HDMI: PLL_VIDEO0 / v_tim[rt].divider
    put32(HDMI_CLK_REG, (1U << 31) | (0 << 24) | (v_tim[rt].divider - 1));
    // HDMI Slow Clock (DDC/EDID用 24MHz)
    put32(HDMI_SLOW_CLK_REG, (1U << 31));
    // DE Clock: PLL_DE(432MHz) / 1 = 432MHz
    put32(DE_CLK_REG, (1U << 31) | (1 << 24) | 0);
}

static void hdmi_a64_phy_init(res_type_t rt) {
    // 1. PHYレジスタの読み書きロック解除（Allwinner特有のマジックナンバー）
    put32(A64_HDMI_PHY_READ_EN, 0x54524545);    // "TREE"
    put32(A64_HDMI_PHY_UNSCRAMBLE, 0x42494E47); // "BING"

    // 2. PHYアナログ電源投入シーケンス
    put32(A64_HDMI_PHY_CFG1, 0);
    put32(A64_HDMI_PHY_CFG1, (1 << 0)); // ENP2S
    delayus(5);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1 << 16)); // ENBG
    delayus(100);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1 << 1)); // ENLDO
    delayus(5);

    // 3. PHY・PLLチューニング値 (sunxi_dw_hdmi.cの
    //      sunxi_dw_hdmi_phy_init() + sunxi_dw_hdmi_phy_set()
    // 各レジスタの初期値: sun8i_h3_hdmi_phy_config()による
    //  A64_HDMI_PHY_CFG1: 0x01FBFF7F
    //  A64_HDMI_PHY_CFG2: 0x80622000
    //  A64_HDMI_PHY_CFG3: 0x0F800005
    //  A64_HDMI_PHY_PLL1: 0x31DC5FC0
    //  A64_HDMI_PHY_PLL2: 0x80080200
    put32(A64_HDMI_PHY_CFG1, 0x01FFFF7F);       // sunxi_hdmi_phy->ctrl
    if (rt == r1080p) {
        put32(A64_HDMI_PHY_CFG2, 0x8063A800);   // sunxi_hdmi_phy->unk1
        put32(A64_HDMI_PHY_CFG3, 0x0F81C485);   // sunxi_hdmi_phy->unk2
        put32(A64_HDMI_PHY_PLL1, 0x39DC5040);   // sunxi_hdmi_phy->pll
        put32(A64_HDMI_PHY_PLL2, 0x80084381);   // sunxi_hdmi_phy->clk
    } else if (rt == r720p) {
        put32(A64_HDMI_PHY_CFG2, 0x8063B000);
        put32(A64_HDMI_PHY_CFG3, 0x0F81C405);
        put32(A64_HDMI_PHY_PLL1, 0x39DC5040);
        put32(A64_HDMI_PHY_PLL2, 0x80084343);
    } else {
        put32(A64_HDMI_PHY_CFG2, 0x8063B000);
        put32(A64_HDMI_PHY_CFG3, 0x0F81C405);
        put32(A64_HDMI_PHY_PLL1, 0x39DC5040);
        put32(A64_HDMI_PHY_PLL2, 0x80084307);
    }
    put32(A64_HDMI_PHY_PLL3, 0x00000001);       // sunxi_hdmi_phy->unk3

    // 4. TMDS出力ドライバ有効化
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | 0x0F000000);
    if (v_tim[rt].pority)
        put32(A64_HDMI_PHY_POL,  0x00000000);   // 正極性
    else
        put32(A64_HDMI_PHY_POL,  0x00000300);   // 負極性
}

static void hdmi_dw_init(res_type_t rt)
{
    uint32_t inv_val, hbl, vbl;

    // hbl: 水平ブランキング期間, vbl: 垂直ブランキング期間
    hbl = v_tim[rt].h_bp + v_tim[rt].h_fp + v_tim[rt].h_sync;
    vbl = v_tim[rt].v_bp + v_tim[rt].v_fp + v_tim[rt].v_sync;

    /* hdmi_fc_invidconfの設定 : HDMI_FC_INVIDCONF : オフセット 0x1000*/
    inv_val = HDMI_FC_INVIDCONF_HDCP_KEEPOUT_INACTIVE;
    // 垂直同期の極性
    inv_val |= (v_tim[rt].pority) ? HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_HIGH
                                  : HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_LOW;
    // 水平同期の極性
    inv_val |= (v_tim[rt].pority) ? HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_ACTIVE_HIGH
                                  : HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_ACTIVE_LOW;
    // データイネーブル極性（true固定）
    inv_val |= HDMI_FC_INVIDCONF_DE_IN_POLARITY_ACTIVE_HIGH;
    // HDMIかDVIか
    inv_val |= HDMI_FC_INVIDCONF_DVI_MODEZ_HDMI_MODE;
    inv_val |= HDMI_FC_INVIDCONF_R_V_BLANK_IN_OSC_ACTIVE_LOW;
    inv_val |= HDMI_FC_INVIDCONF_IN_I_P_PROGRESSIVE;

    put8(HDMI_FC_INVIDCONF, inv_val);

    /* 水平アクティブピクセル幅をセット */
    put8(HDMI_FC_INHACTV1, v_tim[rt].h_active >> 8);
    put8(HDMI_FC_INHACTV0, v_tim[rt].h_active & 0xff);

    /* 垂直アクティブピクセル幅をセット */
    put8(HDMI_FC_INVACTV1, v_tim[rt].v_active >> 8);
    put8(HDMI_FC_INVACTV0, v_tim[rt].v_active & 0xff);

    /* 水平ブランキングピクセル領域幅をセット */
    put8(HDMI_FC_INHBLANK1, hbl >> 8);
    put8(HDMI_FC_INHBLANK0, hbl & 0xff);

    /* 垂直ブランキングピクセル領域幅をセット */
    put8(HDMI_FC_INVBLANK, vbl & 0xff);

    /* 水平同期アクティブエッジ遅延幅（ピクセルクロック単位） */
    put8(HDMI_FC_HSYNCINDELAY1, v_tim[rt].h_fp >> 8);
    put8(HDMI_FC_HSYNCINDELAY0, v_tim[rt].h_fp & 0xff);

    /* 垂直同期アクティブエッジ遅延幅（ピクセルクロック単位） */
    put8(HDMI_FC_VSYNCINDELAY, v_tim[rt].v_fp & 0xff);

    /* 水平同期アクティブパルス幅（ピクセルクロック単位） */
    put8(HDMI_FC_HSYNCINWIDTH1, v_tim[rt].h_sync >> 8);
    put8(HDMI_FC_HSYNCINWIDTH0, v_tim[rt].h_sync & 0xff);

    /* 水平同期アクティブパルス幅（ピクセルクロック単位） */
    put8(HDMI_FC_VSYNCINWIDTH, v_tim[rt].v_sync & 0xff);

    /* ピクセルクロックとTMDSデータパスを有効にする */
    put8(HDMI_MC_CLKDIS, 0x0);
    put8(HDMI_MC_SWRSTZ, 0xff);

    // phyレジスタの再ロック
    put32(A64_HDMI_PHY_READ_EN, 0x0);
    put32(A64_HDMI_PHY_UNSCRAMBLE, 0x0);
}

static void hdmi_tcon1_init(res_type_t rt)
{
    // 1. TCON1 全体リセット
    put32(TCON_GCTL_REG, 0);

    // 2. TCON1 有効化 + スタートディレイ設定
    // Start Delay = Min(VTotal - VActive - 1, 30)
    uint32_t start_dly = MIN((v_tim[rt].v_total - v_tim[rt].v_active - 1), 30);
    put32(TCON1_CTL_REG, (1U << 31) | (start_dly << 4));

    // 3. 解像度設定 (Active - 1)
    uint32_t size_val = ((v_tim[rt].h_active - 1) << 16) | (v_tim[rt].v_active - 1);
    put32(TCON1_BASIC0_REG, size_val);
    put32(TCON1_BASIC1_REG, size_val);
    put32(TCON1_BASIC2_REG, size_val);

    // 4. 水平タイミング: HTotal = 1920 + 88 + 44 + 148 = 2200, HBP + HSync = 148 + 44 = 192
    put32(TCON1_BASIC3_REG, ((v_tim[rt].h_total - 1) << 16)
        | (v_tim[rt].h_bp + v_tim[rt].h_sync - 1));

    // 5. 垂直タイミング: VTotal = 1080 + 4 + 5 + 36 = 1125 (×2で設定), VBP + VSync = 36 + 5 = 41
    put32(TCON1_BASIC4_REG, ((v_tim[rt].v_total * 2) << 16)
        | (v_tim[rt].v_bp + v_tim[rt].v_sync - 1));

    // 6. 同期パルス幅: HSync = 44, VSync = 5
    put32(TCON1_BASIC5_REG, ((v_tim[rt].h_sync - 1) << 16)
        | (v_tim[rt].v_sync - 1 - 1));

    // 7. TCON 全体の有効化 (実機ダンプ値 0x80000000)
    put32(TCON_GCTL_REG, (1U << 31));
}

static void hdmi_de_init(res_type_t rt, uintptr_t fb /* va */)
{
    // 1. DE_TOP: MIXER1 (Bit1) のクロック・リセット解除、MUX=0 (Mixer1 -> TCON1)
    put32(DE_SCLK_GATE, 0x00000002);
    put32(DE_HCLK_GATE, 0x00000002);
    put32(DE_AHB_RESET, 0x00000002);
    put32(DE_TCON_MUX,  0x00000000);

    // 2. MIXER1 全体設定
    uint32_t size_reg = ((v_tim[rt].h_active - 1) << 16) | (v_tim[rt].v_active - 1);
    put32(MIXER1_GLB_CTL,  1);        // GLB_CTL: Enable
    put32(MIXER1_GLB_SIZE, size_reg); // GLB_SIZE

    // 3. Blender (0x01201000) の設定: Pipe0 に CH1(UI0) を割り当てて有効化
    put32(MIXER1_BLD_FILL_COLOR_CTL, 0x00000101);   // Pipe0 Enable + Fill Enable
    put32(MIXER1_BLD_BACK_COLOR, 0xFF000000);       // 黒
    put32(MIXER1_BLD_CH_ISIZE0, size_reg);
    put32(MIXER1_BLD_CH_OFFSET0, 0);
    put32(MIXER1_BLD_CH_RTCTL, 0x00000001);         // Pipe0 <- Channel 1 (UI0)
    put32(MIXER1_BLD_SIZE, size_reg);   // BLD_SIZE

    // 4. UI0 チャネル (CH1: 0x01203000) の設定
    put32(M1_UI0_ATTR_CTL, (0x04 << 8) | 1);    // ARGB8888 (0x04) + Layer Enable
    put32(M1_UI0_MSIZE, size_reg);
    put32(M1_UI0_COOR, 0);                      // (0,0)
    put32(M1_UI0_PITCH, v_tim[rt].h_active * 4);
    put32(M1_UI0_TOP_LADD, (uint32_t)V2P(fb));            // 物理アドレス
    put32(M1_UI0_OVL_SIZE, size_reg);        // OVL_SIZE

    // 5. 設定反映
    put32(MIXER1_GLB_DBUFFER, 1);
}

void hdmi_init(res_type_t rt)
{
    hdmi_ccu_init(rt);
    hdmi_a64_phy_init(rt);
    hdmi_dw_init(rt);
    hdmi_tcon1_init(rt);
    hdmi_de_init(rt, fb1);

    info("hdmi init ok");
}

#if 0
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
#endif

static void draw_on_fb(res_type_t rt, uint64_t fb /* va */) {
    for (uint32_t y = 0; y < v_tim[rt].v_active; y++) {
        uint32_t *row = (uint32_t *)V2P(fb) + (y * v_tim[rt].h_active);
        for (uint32_t x = 0; x < v_tim[rt].h_active; x++) {
            uint8_t r = (x * 255) / v_tim[rt].h_active;
            uint8_t g = (y * 255) / v_tim[rt].v_active;
            uint8_t b = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }
}

// バックバッファの物理アドレスをセットし、次のVSYNCで画面を切り替える
static void de_flip_framebuffer(uintptr_t next_fb_phys, res_type_t rt) {
    // 1. 新しいフレームバッファの物理アドレスとストライドをセット
    put32(M1_UI0_PITCH, v_tim[rt].h_active * 4);
    put32(M1_UI0_TOP_LADD, (uint32_t)V2P(next_fb_phys));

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

void draw_on_fb_test(res_type_t rt)
{
    draw_on_fb(rt, fb1);
    draw_on_fb(rt, fb2);

    for (int i=0; i < 3; i++) {
        de_flip_framebuffer(fb1, rt);
        de_wait_for_flip();
        delayus(1000000);
        de_flip_framebuffer(fb2, rt);
        de_wait_for_flip();
        delayus(1000000);
    }
}

