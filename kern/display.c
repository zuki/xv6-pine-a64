#include <types.h>
#include <display.h>
#include <ccu.h>
#include <arm.h>
#include <console.h>
//#include <test_images.h>
#include <string.h>

static const uintptr_t fb1 = 0xFFFF00007E000000;
static const uintptr_t fb2 = 0xFFFF00007F000000;

static pll_div_param_t pll;

static const video_timinig_t v_tim[res_type_max] = {
    { 148500, 1920,  88, 44, 148, 2200, 1080,  4,  5, 36, 1125, true,  true  },
    {  74250, 1280, 110, 40, 220, 1650,  720,  5,  5, 20,  750, true,  true  },
    {  25200,  640,  16, 96,  48,  800,  480, 10,  2, 33,  525, false, false },
    {  30055,  854,  48, 32,  80, 1014,  480,  3, 10,  1,  494, false, false }
};

static void hdmi_a64_phy_check(void)
{
    debug("A64_HDMI_PHY_CFG1: 0x%08x", get32(A64_HDMI_PHY_CFG1));
    debug("A64_HDMI_PHY_CFG2: 0x%08x", get32(A64_HDMI_PHY_CFG2));
    debug("A64_HDMI_PHY_CFG3: 0x%08x", get32(A64_HDMI_PHY_CFG3));
    debug("A64_HDMI_PHY_PLL1: 0x%08x", get32(A64_HDMI_PHY_PLL1));
    debug("A64_HDMI_PHY_PLL2: 0x%08x", get32(A64_HDMI_PHY_PLL2));
    debug("A64_HDMI_PHY_PLL3: 0x%08x", get32(A64_HDMI_PHY_PLL3));
    debug("A64_HDMI_PHY_POL: 0x%08x", get32(A64_HDMI_PHY_POL));
}

static void hdmi_de_check(void)
{
    debug("DE_SCLK_GATE: 0x%08x", get32(DE_SCLK_GATE));
    debug("DE_HCLK_GATE: 0x%08x", get32(DE_HCLK_GATE));
    debug("DE_AHB_RESET: 0x%08x", get32(DE_AHB_RESET));
    debug("DE_TCON_MUX: 0x%08x", get32(DE_TCON_MUX));
    debug("MIXER1_GLB_CTL: 0x%08x", get32(MIXER1_GLB_CTL));
    debug("MIXER1_GLB_SIZE: 0x%08x", get32(MIXER1_GLB_SIZE));
    debug("MIXER1_BLD_FILL_COLOR_CTL: 0x%08x", get32(MIXER1_BLD_FILL_COLOR_CTL));
    debug("MIXER1_BLD_BACK_COLOR: 0x%08x", get32(MIXER1_BLD_BACK_COLOR));
    debug("MIXER1_BLD_CH_ISIZE0: 0x%08x", get32(MIXER1_BLD_CH_ISIZE0));
    debug("MIXER1_BLD_CH_OFFSET0: 0x%08x", get32(MIXER1_BLD_CH_OFFSET0));
    debug("MIXER1_BLD_CH_RTCTL: 0x%08x", get32(MIXER1_BLD_CH_RTCTL));
    debug("MIXER1_BLD_OUTPUT_SIZE: 0x%08x", get32(MIXER1_BLD_OUTPUT_SIZE));
    debug("M1_UI0_CFG_ATTR0: 0x%08x", get32(M1_UI0_CFG_ATTR0));
    debug("M1_UI0_CFG_SIZE0: 0x%08x", get32(M1_UI0_CFG_SIZE0));
    debug("M1_UI0_CFG_COOR0: 0x%08x", get32(M1_UI0_CFG_COOR0));
    debug("M1_UI0_CFG_PITCH0: 0x%08x", get32(M1_UI0_CFG_PITCH0));
    debug("M1_UI0_CFG_TOP_LADDR0: 0x%08x", get32(M1_UI0_CFG_TOP_LADDR0));
    debug("M1_UI0_OVL_SIZE: 0x%08x", get32(M1_UI0_OVL_SIZE));
}

// maskビットをクリアして、data & mask をセットする
static void hdmi_mod(uintptr_t reg, uint8_t mask, uint8_t data)
{
    uint8_t val = get8(reg) & ~mask;

    val |= data & mask;
    put8(reg, val);
}

// ピクセルクロックからPLL分周の各係数を計算する
static void hdmi_pll_set(unsigned int clk_khz)
{
    int value, n, m, div, diff;
    int best_n = 0, best_m = 0, best_div = 0, best_diff = 0x0FFFFFFF;

    /*
     * 一致するクロック周波数をもたらす最小の分周比を見つける。一致するものがない場合は、
     * それより低いクロック周波数のうち最も近いものを選ぶ。モニターはより高い周波数には
     * 同期しない傾向があるためである。
     */
    for (div = 1; div <= 16; div++) {
        int target = clk_khz * div;

        if (target < 192000)
            continue;
        if (target > 912000)
            continue;

        for (m = 1; m <= 16; m++) {
            n = (m * target) / 24000;

            if (n >= 1 && n <= 128) {
                value = (24000 * n) / m / div;
                diff = clk_khz - value;
                if (diff >= 0 && diff < best_diff) {
                    best_diff = diff;
                    best_m = m;
                    best_n = n;
                    best_div = div;
                }
            }
        }
    }

    pll.n = best_n;
    pll.m = best_m;
    pll.div = best_div;

    debug("dotclock: %dkHz (24MHz * %d) / %d / %d",
          clk_khz, pll.n, pll.m, pll.div);
}

// sunxi_de2_composer_init()に該当する処理
static void hdmi_ccu_init(res_type_t rt) {
    // 1. PLL_VIDEO0 を 設定 (24MHz * N / M)　
    // Bit31: Enable, Bit25:24=01(Integer), Bit14: N-1, Bit3: M-1
    uint32_t pll_value = (1U << 31) | (1U << 24) |
        ((pll.n - 1) << 8) | (pll.m - 1);

    put32(PLL_VIDEO0_CTRL_REG, pll_value);
    while (!(get32(PLL_VIDEO0_CTRL_REG) & (1U << 28))); // LOCK待機

    // 2. PLL_DE を 432MHz に設定 (24MHz * 18)
    put32(PLL_DE_CTRL_REG, (1U << 31) | (1U << 24) | (17 << 8) | 0);
    while (!(get32(PLL_DE_CTRL_REG) & (1U << 28))); // LOCK待機

    // 3. バスリセット解除 (Bit12: DE, Bit11: HDMI, Bit4: TCON1)
    uint32_t rst = get32(BUS_SOFT_RST_REG1);
    put32(BUS_SOFT_RST_REG1, rst | (1U << 12) | (1U << 11) | (1U << 4));

    // 4. バスクロックゲート有効化
    uint32_t gate = get32(BUS_CLK_GATING_REG1);
    put32(BUS_CLK_GATING_REG1, gate | (1U << 12) | (1U << 11) | (1U << 4));

    // 5. 各モジュールクロックの有効化
    // TCON1: PLL_VIDEO0 (Bit31: Enable, Bit[26:24]=000(PLL_VIDEO0), Bit[3:0]: (div - 1)))
    put32(TCON1_CLK_REG, (1U << 31) | (0 << 24) | (pll.div - 1));
    // HDMI: PLL_VIDEO0 / div
    put32(HDMI_CLK_REG, (1U << 31) | (0 << 24) | (pll.div - 1));
    // HDMI Slow Clock (DDC/EDID用 24MHz)
    put32(HDMI_SLOW_CLK_REG, (1U << 31));
    // DE Clock: PLL_DE(432MHz) / 1 = 432MHz
    put32(DE_CLK_REG, (1U << 31) | (1U << 24) | 0);
}

// PHYの電源投入とレジスタスクランブル解除（ステップ3の前に実行）
static void hdmi_a64_phy_power_on(void)
{
    put32(A64_HDMI_PHY_CFG1, 0);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 0));  // ENP2S
    delayus(5);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 16)); // ENBG
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 1));  // ENLDO
    delayus(10);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 2));
    delayus(5);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 3));
    delayus(40);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 19));
    delayus(100);
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 18));
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (7U << 4));

    // PHYステータス安定待ち (Bit7)
    for (int i = 0; i < 2000; i++) {
        if (get32(A64_HDMI_PHY_STATUS) & 0x80) break;
        delayus(1);
    }
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (0xFU << 8));
    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (1U << 7));

    // DW-HDMIレジスタの読み出し許可とアドレススクランブル解除
    put32(A64_HDMI_PHY_READ_EN,    0x54524545); // "TREE"
    put32(A64_HDMI_PHY_UNSCRAMBLE, 0x42494E47); // "BING"
}

// クロック周波数に合わせてPLLをキャリブレーションしTMDSを有効化
// clock_hz: 148500000 (1080p), 74250000 (720p), 27000000 / 25200000 (480p)
// phy_div : CCU_HDMI_CLK の分周数 (1080p=2, 720p=4, 480p=10または11)
static void hdmi_a64_phy_config(res_type_t rt) {
    uint32_t pll2_val, cfg2_val, cfg3_val, pol, tmp;

    // 1. 初期値を設定
    if (rt == r1080p) {
        pll2_val = 0x80084380 | (pll.div - 1);
        cfg2_val = 0x8063a800;
        cfg3_val = 0x0F81C485;
    } else if (rt == r720p) {
        pll2_val = 0x80084340 | (pll.div - 1);
        cfg2_val = 0x8063b000;
        cfg3_val = 0x0F81C405;
    } else {
        pll2_val = 0x80084300 | (pll.div - 1);
        cfg2_val = 0x8063b000;
        cfg3_val = 0x0F81C405;
    }

    // 2. PLL初期設定とキャリブレーション実行
    put32(A64_HDMI_PHY_PLL1, 0x39dc5040);
    put32(A64_HDMI_PHY_PLL2, pll2_val);
    delayus(10000);
    put32(A64_HDMI_PHY_PLL3, 0x00000001);
    // キャリブレーション開始
    put32(A64_HDMI_PHY_PLL1, get32(A64_HDMI_PHY_PLL1) | (1U << 25));
    delayus(100000); // 100ms

    // 3. キャリブレーション結果の読み出しと書き戻し
    tmp = (get32(A64_HDMI_PHY_STATUS) & 0x1F800) >> 11;
    trace("tmp: 0x%x", tmp); // 1080pで0x17
    put32(A64_HDMI_PHY_PLL1, get32(A64_HDMI_PHY_PLL1) | (1U << 31) | (1U << 30) | tmp);

    // 4. アナログドライバ設定
    put32(A64_HDMI_PHY_CFG1, 0x01FFFF7F);
    put32(A64_HDMI_PHY_CFG2, cfg2_val);
    put32(A64_HDMI_PHY_CFG3, cfg3_val);

    // 4. 同期極性とTMDS 4チャネル(Bit15:12)出力有効化
    pol = 0;
    if (!v_tim[rt].v_pol) pol |= 0x200; // 480p等の負極性
    if (!v_tim[rt].h_pol) pol |= 0x100; // 480p等の負極性
    put32(A64_HDMI_PHY_POL, pol);

    put32(A64_HDMI_PHY_CFG1, get32(A64_HDMI_PHY_CFG1) | (0xFU << 12));
}

static void hdmi_dw_init(res_type_t rt)
{
    uint32_t inv_val, hbl, vbl, val, vp_conf, clkdis;
    uint32_t output_select = HDMI_VP_CONF_OUTPUT_SELECTOR_BYPASS;
    uint32_t remap_select = HDMI_VP_CONF_OUTPUT_SELECTOR_BYPASS;

    // hbl: 水平ブランキング期間, vbl: 垂直ブランキング期間
    hbl = v_tim[rt].h_bp + v_tim[rt].h_fp + v_tim[rt].h_sync;
    vbl = v_tim[rt].v_bp + v_tim[rt].v_fp + v_tim[rt].v_sync;

    /* hdmi_fc_invidconfの設定 : HDMI_FC_INVIDCONF : オフセット 0x1000*/
    inv_val = HDMI_FC_INVIDCONF_HDCP_KEEPOUT_INACTIVE;
    // 垂直同期の極性
    inv_val |= (v_tim[rt].v_pol) ? HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_HIGH
                                  : HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_LOW;
    // 水平同期の極性
    inv_val |= (v_tim[rt].h_pol) ? HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_ACTIVE_HIGH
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

    /* AVI InfoFrame の設定 (解像度をモニターに通知: 1080p=16, 720p=4, 480p(720)=2, 480p(640)=1) */
    // ITU-R BT.709 (アスペクト比 16:9): 0x20, 480pの場合は 0x18: BT.601
    uint8_t vic = 0x16, bt = 0x20;
    if (rt == r1080p) {
        vic = 16;
        bt = 0x20;
    } else if (rt == r720p) {
        vic = 4;
        bt = 0x20;
    } else if (rt == r480p_640) {
        vic = 1;
        bt = 0x18;
    } else if (rt == r480p_854) {
        vic = 0;
        bt = 0x20;
    } else {
        panic("wrong rt %d", rt);
    }

    put8(HDMI_FC_AVICONF0, 0x00); // RGB出力, スキャン情報なし
    put8(HDMI_FC_AVICONF1, bt);
    put8(HDMI_FC_AVICONF2, 0x00);
    put8(HDMI_FC_AVIVID,   vic);

    /* Video Sampler 設定: RGB 8bit (0x01) を有効化 (Bit7=1: internal DE gen無効, [4:0]=0x01: RGB444 8bit) */
    // dw_hdmi.c#hdmi_video_sample()
    put8(HDMI_TX_INVID0, 0x01);
    put8(HDMI_TX_INSTUFFING, 0x07);
    put8(HDMI_TX_GYDATA0, 0x0);
    put8(HDMI_TX_GYDATA1, 0x0);
    put8(HDMI_TX_RCRDATA0, 0x0);
    put8(HDMI_TX_RCRDATA1, 0x0);
    put8(HDMI_TX_BCBDATA0, 0x0);
    put8(HDMI_TX_BCBDATA1, 0x0);

    /* Video Packetizer 設定: ピクセルリピートなし・24bitカラー (バイパスモード) */
    // dw_hdmi.c#hdmi_video_packetize()
    /* set the packetizer registers */
    val = ((0 << HDMI_VP_PR_CD_COLOR_DEPTH_OFFSET) &
        HDMI_VP_PR_CD_COLOR_DEPTH_MASK) |
        ((0 << HDMI_VP_PR_CD_DESIRED_PR_FACTOR_OFFSET) &
        HDMI_VP_PR_CD_DESIRED_PR_FACTOR_MASK);
    put8(HDMI_VP_PR_CD, val);

    /* data from pixel repeater block */
    vp_conf = HDMI_VP_CONF_PR_EN_DISABLE |
                HDMI_VP_CONF_BYPASS_SELECT_VID_PACKETIZER;
    hdmi_mod(HDMI_VP_CONF, HDMI_VP_CONF_PR_EN_MASK |
        HDMI_VP_CONF_BYPASS_SELECT_MASK, vp_conf);

    hdmi_mod(HDMI_VP_STUFF, HDMI_VP_STUFF_IDEFAULT_PHASE_MASK,
        1U << HDMI_VP_STUFF_IDEFAULT_PHASE_OFFSET);

    put8(HDMI_VP_REMAP, remap_select);

    // Bit6=0(bypass), Bit5=1(bypass_en), Bit1:0=2(output_selector: 8bit bypass)
    vp_conf = HDMI_VP_CONF_BYPASS_EN_ENABLE |
        HDMI_VP_CONF_PP_EN_DISABLE |
        HDMI_VP_CONF_YCC422_EN_DISABLE;
    hdmi_mod(HDMI_VP_CONF, HDMI_VP_CONF_BYPASS_EN_MASK |
        HDMI_VP_CONF_PP_EN_ENMASK | HDMI_VP_CONF_YCC422_EN_MASK,
        vp_conf);

    hdmi_mod(HDMI_VP_STUFF, HDMI_VP_STUFF_PP_STUFFING_MASK |
        HDMI_VP_STUFF_YCC422_STUFFING_MASK,
        HDMI_VP_STUFF_PP_STUFFING_STUFFING_MODE |
        HDMI_VP_STUFF_YCC422_STUFFING_STUFFING_MODE);

    hdmi_mod(HDMI_VP_CONF, HDMI_VP_CONF_OUTPUT_SELECTOR_MASK,
        output_select);

    // dw_hdmi.c#hdmi_enable_video_path()
    /* control period minimum duration */
    put8(HDMI_FC_CTRLDUR, 12);
    put8(HDMI_FC_EXCTRLDUR, 32);
    put8(HDMI_FC_EXCTRLSPAC, 1);

    /* set to fill tmds data channels */
    put8(HDMI_FC_CH0PREAM, 0x0b);
    put8(HDMI_FC_CH1PREAM, 0x16);
    put8(HDMI_FC_CH2PREAM, 0x21);

    /* enable pixel clock and tmds data path */
    clkdis = 0x7f;
    clkdis &= ~HDMI_MC_CLKDIS_PIXELCLK_DISABLE;
    put8(HDMI_MC_CLKDIS, clkdis);

    clkdis &= ~HDMI_MC_CLKDIS_TMDSCLK_DISABLE;
    put8(HDMI_MC_CLKDIS, clkdis);

    /* Enable csc path : nop */
    /* Enable color space conversion if needed */
    put8(HDMI_MC_FLOWCTRL, 0x00); // Feed through (CSCバイパス: RGB->RGBそのまま出力)

    // dw_hdmi.c#hdmi_clear_overflow()
    /* TMDSドメインのソフトウェアリセットパルス */
    put8(HDMI_MC_SWRSTZ, (uint8_t)~HDMI_MC_SWRSTZ_TMDSSWRST_REQ);

    val = get8(HDMI_FC_INVIDCONF);

    for (int count = 0; count < 4; count++)
        put8(HDMI_FC_INVIDCONF, val);

    // phyレジスタの再ロック
    get8(DW_HDMI_BASE);
    put32(A64_HDMI_PHY_UNSCRAMBLE, 0x0);
}

// lcdc_init(), lcdc_tcon1_mode_set(), lcdc_enable()
static void hdmi_tcon1_init(res_type_t rt)
{
    // 1. TCON 全体の設定
    put32(TCON_GCTL_REG, 0);                    // リセット
    put32(TCON_INT0_REG, 0);                    // 割り込みを無効
    put32(TCON1_IO_TRISTATE_REG, 0xFFFFFFFF);   // トライステート

    // 2. TCON1 有効化 + スタートディレイ設定
    uint32_t start_dly = MIN((v_tim[rt].v_fp + v_tim[rt].v_sync + v_tim[rt].v_bp - 2), 30);
    put32(TCON1_CTL_REG, (1U << 31) | ((start_dly & 0x1F) << 4));

    // 3. 解像度設定 (Active - 1)
    uint32_t size_val = ((v_tim[rt].h_active - 1) << 16) | (v_tim[rt].v_active - 1);
    put32(TCON1_BASIC0_REG, size_val);
    put32(TCON1_BASIC1_REG, size_val);
    put32(TCON1_BASIC2_REG, size_val);

    // 4. 水平タイミング: HTotal = 1920 + 88 + 44 + 148 = 2200,x
    //                  HBP + HSync = 148 + 44 = 192
    put32(TCON1_BASIC3_REG, ((v_tim[rt].h_total - 1) << 16)
        | (v_tim[rt].h_bp + v_tim[rt].h_sync - 1));

    // 5. 垂直タイミング: VTotal = 1080 + 4 + 5 + 36 = 1125, VBP + VSync = 36 + 5 = 41
    //    VTotal X 2 とする。でないと信号なしとなった
    put32(TCON1_BASIC4_REG, ((v_tim[rt].v_total * 2) << 16)
        | (v_tim[rt].v_bp + v_tim[rt].v_sync - 1));

    // 6. 同期パルス幅: HSync = 44, VSync = 5
    put32(TCON1_BASIC5_REG, ((v_tim[rt].h_sync - 1) << 16)
        | (v_tim[rt].v_sync - 1));

    // 7. TCON 全体の有効化 (実機ダンプ値 0x80000000)
    put32(TCON_GCTL_REG, (1U << 31));
}

// sunxi_de2_mode_set()相当
static void hdmi_de_init(res_type_t rt, uintptr_t fb /* va */)
{
    //hdmi_de_check();

    // 1. DE_TOP: MIXER1 (Bit1) のクロック・リセット解除、MUX=1 (Mixer1 -> TCON1)
    put32(DE_AHB_RESET, 0x00000002);
    put32(DE_SCLK_GATE, 0x00000002);
    put32(DE_HCLK_GATE, 0x00000002);
    put32(DE_TCON_MUX,  0x00000000);

    // 2. MIXER1 全体設定
    uint32_t size = ((v_tim[rt].v_active - 1) << 16) | (v_tim[rt].h_active - 1);
    put32(MIXER1_GLB_CTL,  1);        // GLB_CTL: Enable
    put32(MIXER1_GLB_STATUS, 0);
    put32(MIXER1_GLB_DBUFFER, 1);
    put32(MIXER1_GLB_SIZE, size); // GLB_SIZE

    // チャネルとBlenderレジスタの0クリア
    for (int chan = 0; chan < 4; chan++) {
        uintptr_t ch = MIXER1_CHAN_BASE + DE2_MIXER1_CHAN_SZ * chan;
        int range = (chan == 0) ? 256 : 140;    // sizeof(struct de_vi) : sizeof(struct de_ui)
        for (int i = 0; i < range; i += 4)
            put32(ch + i, 0);
        // memset(ch, 0, (chan == 0) ? 256 : 140);  // 非キャッシュ領域には使えない
    }
    for (int i = 0; i < 256; i += 4)            // sizeof(struct de_bld)
        put32(MIXER1_BLD_BASE + i, 0);
    //memset((void *), 0, 256);

    // 3. Blender (0x01201000) の設定: Pipe0 に CH1(UI0) を割り当てて有効化
    put32(MIXER1_BLD_FILL_COLOR_CTL, 0x00000101);   // Pipe0 Enable + Fill Enable
    put32(MIXER1_BLD_CH_RTCTL, 1);
    put32(MIXER1_BLK_PREMULTIPLY, 0);
    put32(MIXER1_BLD_BACK_COLOR, 0xFF000000);       // 黒
    put32(MIXER1_BLD_MODE0, 0x03010301);
    put32(MIXER1_BLD_OUTPUT_SIZE, size);
    put32(MIXER1_BLD_OUT_CTL, 0);
    put32(MIXER1_BLD_CK_CTL, 0);
    put32(MIXER1_BLD_CH_FCOLOR0, 0xFF000000);
    put32(MIXER1_BLD_CH_ISIZE0, size);
    /* Disable all other units */
    put32(DE2_MUX_VSU_BASE, 0);
    put32(DE2_MUX_GSU1_BASE, 0);
    put32(DE2_MUX_GSU2_BASE, 0);
    put32(DE2_MUX_GSU3_BASE, 0);
    put32(DE2_MUX_FCE_BASE, 0);
    put32(DE2_MUX_BWS_BASE, 0);
    put32(DE2_MUX_LTI_BASE, 0);
    put32(DE2_MUX_PEAK_BASE, 0);
    put32(DE2_MUX_ASE_BASE, 0);
    put32(DE2_MUX_FCC_BASE, 0);
    put32(DE2_MUX_DCSC_CSC_CTL, 0);

    uint32_t format = SUNXI_DE2_UI_CFG_ATTR_FMT(SUNXI_DE2_FORMAT_XRGB_8888);
    put32(M1_UI0_CFG_ATTR0, (0xFFU << 24) | SUNXI_DE2_UI_CFG_ATTR_EN | format); // 0xff: グローバルアルファ値
    put32(M1_UI0_CFG_SIZE0, size);
    put32(M1_UI0_CFG_COOR0, 0);
    put32(M1_UI0_CFG_PITCH0, 4 * v_tim[rt].h_active);
    put32(M1_UI0_CFG_TOP_LADDR0, (uint32_t)V2P(fb));
    put32(M1_UI0_OVL_SIZE, size);

    // 5. 設定反映
    put32(MIXER1_GLB_DBUFFER, 1);
}


void hdmi_init(res_type_t rt)
{
    hdmi_pll_set(v_tim[rt].pixel_clock);
    hdmi_ccu_init(rt);
    hdmi_a64_phy_power_on();
    hdmi_a64_phy_config(rt);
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
        put32(MMIO_BASE + 0x01C20064, ccu_gate1 | (1U << 12));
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

static void draw_current_res_test(uint32_t *fb, uint32_t fb_pitch_bytes,
                           uint32_t screen_w, uint32_t screen_h)
{
    const test_image_t *img = find_test_image(screen_w, screen_h);
    if (!img) return;

    uint32_t pitch_pixels = fb_pitch_bytes / sizeof(uint32_t);
    for (uint32_t y = 0; y < img->height; y++) {
        memcpy(&fb[y * pitch_pixels],
               &img->pixels[y * img->width],
               img->width * sizeof(uint32_t));
    }
}
#endif

static void draw_on_fb1(res_type_t rt) {
    for (uint32_t y = 0; y < v_tim[rt].v_active; y++) {
        uint32_t *row = (uint32_t *)V2P(fb1) + (y * v_tim[rt].h_active);
        for (uint32_t x = 0; x < v_tim[rt].h_active; x++) {
            uint8_t r = (x * 255) / v_tim[rt].h_active;
            uint8_t g = (y * 255) / v_tim[rt].v_active;
            uint8_t b = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }
}

static void draw_on_fb2(res_type_t rt) {
    for (uint32_t y = 0; y < v_tim[rt].v_active; y++) {
        uint32_t *row = (uint32_t *)V2P(fb2) + (y * v_tim[rt].h_active);
        for (uint32_t x = 0; x < v_tim[rt].h_active; x++) {
            uint8_t g = (x * 255) / v_tim[rt].h_active;
            uint8_t b = (y * 255) / v_tim[rt].v_active;
            uint8_t r = 128;
            row[x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
        }
    }
}

static void draw_white_box(res_type_t rt) {
    debug("addr: 0x%lx, width: %d, height: %d", V2P(fb2), v_tim[rt].h_active, v_tim[rt].v_active);
    for (uint32_t y = 0; y < v_tim[rt].v_active; y++) {
        uint32_t *row = (uint32_t *)V2P(fb1) + (y * v_tim[rt].h_active);
        for (uint32_t x = 0; x < v_tim[rt].h_active; x++) {
            row[x] = 0xFFFFFFFF;
        }
    }

    uint32_t h, w;
    switch(rt) {
        case r1080p:
            h = 100;
            w = 200;
            break;
        case r720p:
            h = 70;
            w = 140;
            break;
        case r480p_854:
            h = 40;
            w = 80;
            break;
        case r480p_640:
            h = 40;
            w = 40;
            break;
        default:
            panic("invalid resolution type: %d", rt);
            break;
    }

    for (uint32_t y = h; y < v_tim[rt].v_active - h; y++) {
        uint32_t *row = (uint32_t *)V2P(fb1) + (y * v_tim[rt].h_active);
        for (uint32_t x = w; x < v_tim[rt].h_active - w; x++) {
            if (x < w + 5 || x >= v_tim[rt].h_active - w - 5 || y < h + 5 || y >= v_tim[rt].v_active - h - 5) {
                row[x] = 0x00FF0000;
            }
        }
    }

}

// バックバッファの物理アドレスをセットし、次のVSYNCで画面を切り替える
static void de_flip_framebuffer(uintptr_t next_fb_phys, res_type_t rt) {
    // 1. 新しいフレームバッファの物理アドレスとストライドをセット
    put32(M1_UI0_CFG_PITCH0, v_tim[rt].h_active * 4);
    put32(M1_UI0_CFG_TOP_LADDR0, (uint32_t)V2P(next_fb_phys));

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
    draw_white_box(rt);
    de_flip_framebuffer(fb1, rt);

#if 0
    draw_current_res_test((uint32_t *)V2P(fb1), v_tim[rt].h_active * 4,
                           v_tim[rt].h_active, v_tim[rt].v_active);
    de_flip_framebuffer(fb1, rt);

    draw_on_fb1(rt);
    draw_on_fb2(rt);

    for (int i=0; i < 2; i++) {
        de_flip_framebuffer(fb1, rt);
        de_wait_for_flip();
        delayus(1000000);
        de_flip_framebuffer(fb2, rt);
        de_wait_for_flip();
        delayus(1000000);
    }
#endif
}

