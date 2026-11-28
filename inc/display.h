#ifndef INC_DISPLAY_H
#define INC_DISPLAY_H

#include <peripherals/base.h>

// DE 2.0
#define DE_BASE             (MMIO_BASE + 0x01000000)    // de_clk
#define DE_SCLK_GATE        (DE_BASE + 0x00)            // .gate_cfg
#define DE_HCLK_GATE        (DE_BASE + 0x04)            // .bus_cfg
#define DE_AHB_RESET        (DE_BASE + 0x08)            // .rst_cfg
                                                        // .div_cfg  (DE_BASE + 0x0C)
#define DE_TCON_MUX         (DE_BASE + 0x10)            // .sel_cft

// DE 2.0 (Mixer0 & UI0) レジスタ定義
#define DE_MIXER0_BASE      (DE_BASE + 0x00100000)
#define MIXER0_GLB_CTL      (DE_MIXER0_BASE + 0x00)
#define MIXER0_GLB_DBUFFER  (DE_MIXER0_BASE + 0x08)
#define MIXER0_GLB_SIZE     (DE_MIXER0_BASE + 0x0C)

#define DE_UI0_BASE         (DE_MIXER0_BASE + 0x3000)
#define UI0_ATTR_CTL        (DE_UI0_BASE + 0x00)
#define UI0_PITCH           (DE_UI0_BASE + 0x0C)
#define UI0_TOP_LADD        (DE_UI0_BASE + 0x10)

// DE 2.0 (Mixer1 & UI0) レジスタ定義
#define DE_MIXER1_BASE      (DE_BASE + 0x00200000)

#define MIXER1_GLB_BASE     (DE_MIXER1_BASE + 0x0000)   // de_glb
#define MIXER1_GLB_CTL      (MIXER1_GLB_BASE + 0x00)    // .ctl
#define MIXER1_GLB_STATUS   (MIXER1_GLB_BASE + 0x04)    // .status
#define MIXER1_GLB_DBUFFER  (MIXER1_GLB_BASE + 0x08)    // .dbuff
#define MIXER1_GLB_SIZE     (MIXER1_GLB_BASE + 0x0C)    // .size

#define MIXER1_BLD_BASE     (DE_MIXER1_BASE + 0x1000)           // de_bld
#define MIXER1_BLD_FILL_COLOR_CTL   (MIXER1_BLD_BASE + 0x00)    // .fcolor_ctr
#define MIXER1_BLD_CH_FCOLOR0       (MIXER1_BLD_BASE + 0x04)    // attr.fcolor
#define MIXER1_BLD_CH_ISIZE0        (MIXER1_BLD_BASE + 0x08)    // attr.insize
#define MIXER1_BLD_CH_OFFSET0       (MIXER1_BLD_BASE + 0x0C)    // attr.offset
#define MIXER1_BLD_CH_RTCTL         (MIXER1_BLD_BASE + 0x80)    // route
#define MIXER1_BLK_PREMULTIPLY      (MIXER1_BLD_BASE + 0x84)    // premultiply
#define MIXER1_BLD_BACK_COLOR       (MIXER1_BLD_BASE + 0x88)    // bkcolor
#define MIXER1_BLD_OUTPUT_SIZE      (MIXER1_BLD_BASE + 0x8C)    // output_size
#define MIXER1_BLD_MODE0            (MIXER1_BLD_BASE + 0x90)    // bld_mode[4]: 0x90-9C
#define MIXER1_BLD_CK_CTL           (MIXER1_BLD_BASE + 0xB0)    // ck_ctl
#define MIXER1_BLD_CK_CFG           (MIXER1_BLD_BASE + 0xB4)    // ck_cfg
#define MIXER1_BLD_CK_MAX0          (MIXER1_BLD_BASE + 0xC0)    // ck_max[4]: 0xC0-CC
#define MIXER1_BLD_CK_MIN0          (MIXER1_BLD_BASE + 0xE0)    // ck_min[4]: 0xE0-EC
#define MIXER1_BLD_OUT_CTL          (MIXER1_BLD_BASE + 0xFC)    // out_ctl

// MIXER1 内のチャネル(vi, ui0 - ui2)
#define MIXER1_CHAN_BASE    (DE_MIXER1_BASE + 0x2000)
    #define DE2_MIXER1_CHAN_SZ      0x1000

// MIXER1 内の UI0 チャネル (CH0: 0x01203000)
#define MIXER1_UI0_BASE     (DE_MIXER1_BASE + 0x3000)       // de_ui
#define M1_UI0_CFG_ATTR0    (MIXER1_UI0_BASE + 0x000)       // cfg[0].attr
#define M1_UI0_CFG_SIZE0    (MIXER1_UI0_BASE + 0x004)       // cfg[0].size
#define M1_UI0_CFG_COOR0    (MIXER1_UI0_BASE + 0x008)       // cfg[0].coord
#define M1_UI0_CFG_PITCH0   (MIXER1_UI0_BASE + 0x00C)       // cfg[0].pitch
#define M1_UI0_CFG_TOP_LADDR0   (MIXER1_UI0_BASE + 0x010)   // cfg[0].top_laddr
#define M1_UI0_CfG_BOT_LADDR0   (MIXER1_UI0_BASE + 0x014)   // cfg[0].bot_laddr
#define M1_UI0_CFG_FCOLOR0  (MIXER1_UI0_BASE + 0x018)       // cfg[0].fcolor
#define M1_UI0_TOP_HADDR    (MIXER1_UI0_BASE + 0x080)       // top_haddr
#define M1_UI0_BOT_HADDR    (MIXER1_UI0_BASE + 0x084)       // bot_hadr
#define M1_UI0_OVL_SIZE     (MIXER1_UI0_BASE + 0x088)       // ovl_size

// MIXER1 内の UI チャネル (CH 0-2)
#define MIXER1_UI_BASE(ch)  (DE_MIXER1_BASE  + 0x3000 + (ch) * 0x1000)
#define M1_UI_ATTR_CTL(ch)  (MIXER1_UI_BASE(ch) + 0x000)
#define M1_UI_PITCH(ch)     (MIXER1_UI_BASE(ch) + 0x00C)
#define M1_UI_TOP_LADD(ch)  (MIXER1_UI_BASE(ch) + 0x010)

#define DE2_MUX_VSU_BASE    (DE_MIXER1_BASE + 0x20000)
#define DE2_MUX_GSU1_BASE   (DE_MIXER1_BASE + 0x30000)
#define DE2_MUX_GSU2_BASE   (DE_MIXER1_BASE + 0x40000)
#define DE2_MUX_GSU3_BASE   (DE_MIXER1_BASE + 0x50000)
#define DE2_MUX_FCE_BASE    (DE_MIXER1_BASE + 0xA0000)
#define DE2_MUX_BWS_BASE    (DE_MIXER1_BASE + 0xA2000)
#define DE2_MUX_LTI_BASE    (DE_MIXER1_BASE + 0xA4000)
#define DE2_MUX_PEAK_BASE   (DE_MIXER1_BASE + 0xA6000)
#define DE2_MUX_ASE_BASE    (DE_MIXER1_BASE + 0xA8000)
#define DE2_MUX_FCC_BASE    (DE_MIXER1_BASE + 0xAA000)

#define DE2_MUX_DCSC_BASE   (DE_MIXER1_BASE + 0xB0000)
#define DE2_MUX_DCSC_CSC_CTL    (DE2_MUX_DCSC_BASE + 0x000)

#define SUNXI_DE2_FORMAT_XRGB_8888      4
#define SUNXI_DE2_FORMAT_RGB_565        10

#define SUNXI_DE2_MUX_GLB_CTL_EN        (1 << 0)
#define SUNXI_DE2_UI_CFG_ATTR_EN        (1 << 0)
#define SUNXI_DE2_UI_CFG_ATTR_FMT(f)    ((f & 0xf) << 8)


// A64 HDMI PHYレジスタ
#define A64_HDMI_PHY_BASE   (MMIO_BASE + 0x01EF0000)

#define A64_HDMI_PHY_POL        (A64_HDMI_PHY_BASE + 0x0000)
#define A64_HDMI_PHY_READ_EN    (A64_HDMI_PHY_BASE + 0x0010)
#define A64_HDMI_PHY_UNSCRAMBLE (A64_HDMI_PHY_BASE + 0x0014)
#define A64_HDMI_PHY_CFG1       (A64_HDMI_PHY_BASE + 0x0020)
#define A64_HDMI_PHY_CFG2       (A64_HDMI_PHY_BASE + 0x0024)
#define A64_HDMI_PHY_CFG3       (A64_HDMI_PHY_BASE + 0x0028)
#define A64_HDMI_PHY_PLL1       (A64_HDMI_PHY_BASE + 0x002C)
#define A64_HDMI_PHY_PLL2       (A64_HDMI_PHY_BASE + 0x0030)
#define A64_HDMI_PHY_PLL3       (A64_HDMI_PHY_BASE + 0x0034)
#define A64_HDMI_PHY_STATUS     (A64_HDMI_PHY_BASE + 0x0038)

// DW HDMI
#define DW_HDMI_BASE            (MMIO_BASE + 0x1EE0000)

/* Video Sample Registers */
#define HDMI_TX_INVID0          (DW_HDMI_BASE + 0x0200)
#define HDMI_TX_INSTUFFING      (DW_HDMI_BASE + 0x0201)
#define HDMI_TX_GYDATA0         (DW_HDMI_BASE + 0x0202)
#define HDMI_TX_GYDATA1         (DW_HDMI_BASE + 0x0203)
#define HDMI_TX_RCRDATA0        (DW_HDMI_BASE + 0x0204)
#define HDMI_TX_RCRDATA1        (DW_HDMI_BASE + 0x0205)
#define HDMI_TX_BCBDATA0        (DW_HDMI_BASE + 0x0206)
#define HDMI_TX_BCBDATA1        (DW_HDMI_BASE + 0x0207)

/* Video Packetizer Registers */
#define HDMI_VP_STATUS          (DW_HDMI_BASE + 0x0800)
#define HDMI_VP_PR_CD           (DW_HDMI_BASE + 0x0801)
#define HDMI_VP_STUFF           (DW_HDMI_BASE + 0x0802)
#define HDMI_VP_REMAP           (DW_HDMI_BASE + 0x0803)
#define HDMI_VP_CONF            (DW_HDMI_BASE + 0x0804)
#define HDMI_VP_STAT            (DW_HDMI_BASE + 0x0805)
#define HDMI_VP_INT             (DW_HDMI_BASE + 0x0806)
#define HDMI_VP_MASK            (DW_HDMI_BASE + 0x0807)
#define HDMI_VP_POL             (DW_HDMI_BASE + 0x0808)

/* Frame Composer Registers */
#define HDMI_FC_INVIDCONF       (DW_HDMI_BASE + 0x1000)
#define HDMI_FC_INHACTV0        (DW_HDMI_BASE + 0x1001)
#define HDMI_FC_INHACTV1        (DW_HDMI_BASE + 0x1002)
#define HDMI_FC_INHBLANK0       (DW_HDMI_BASE + 0x1003)
#define HDMI_FC_INHBLANK1       (DW_HDMI_BASE + 0x1004)
#define HDMI_FC_INVACTV0        (DW_HDMI_BASE + 0x1005)
#define HDMI_FC_INVACTV1        (DW_HDMI_BASE + 0x1006)
#define HDMI_FC_INVBLANK        (DW_HDMI_BASE + 0x1007)
#define HDMI_FC_HSYNCINDELAY0   (DW_HDMI_BASE + 0x1008)
#define HDMI_FC_HSYNCINDELAY1   (DW_HDMI_BASE + 0x1009)
#define HDMI_FC_HSYNCINWIDTH0   (DW_HDMI_BASE + 0x100A)
#define HDMI_FC_HSYNCINWIDTH1   (DW_HDMI_BASE + 0x100B)
#define HDMI_FC_VSYNCINDELAY    (DW_HDMI_BASE + 0x100C)
#define HDMI_FC_VSYNCINWIDTH    (DW_HDMI_BASE + 0x100D)
#define HDMI_FC_INFREQ0         (DW_HDMI_BASE + 0x100E)
#define HDMI_FC_INFREQ1         (DW_HDMI_BASE + 0x100F)
#define HDMI_FC_INFREQ2         (DW_HDMI_BASE + 0x1010)
#define HDMI_FC_CTRLDUR         (DW_HDMI_BASE + 0x1011)
#define HDMI_FC_EXCTRLDUR       (DW_HDMI_BASE + 0x1012)
#define HDMI_FC_EXCTRLSPAC      (DW_HDMI_BASE + 0x1013)
#define HDMI_FC_CH0PREAM        (DW_HDMI_BASE + 0x1014)
#define HDMI_FC_CH1PREAM        (DW_HDMI_BASE + 0x1015)
#define HDMI_FC_CH2PREAM        (DW_HDMI_BASE + 0x1016)
#define HDMI_FC_AVICONF3        (DW_HDMI_BASE + 0x1017)
#define HDMI_FC_GCP             (DW_HDMI_BASE + 0x1018)
#define HDMI_FC_AVICONF0        (DW_HDMI_BASE + 0x1019)
#define HDMI_FC_AVICONF1        (DW_HDMI_BASE + 0x101A)
#define HDMI_FC_AVICONF2        (DW_HDMI_BASE + 0x101B)
#define HDMI_FC_AVIVID          (DW_HDMI_BASE + 0x101C)
#define HDMI_FC_AVIETB0         (DW_HDMI_BASE + 0x101D)
#define HDMI_FC_AVIETB1         (DW_HDMI_BASE + 0x101E)
#define HDMI_FC_AVISBB0         (DW_HDMI_BASE + 0x101F)
#define HDMI_FC_AVISBB1         (DW_HDMI_BASE + 0x1020)
#define HDMI_FC_AVIELB0         (DW_HDMI_BASE + 0x1021)
#define HDMI_FC_AVIELB1         (DW_HDMI_BASE + 0x1022)
#define HDMI_FC_AVISRB0         (DW_HDMI_BASE + 0x1023)
#define HDMI_FC_AVISRB1         (DW_HDMI_BASE + 0x1024)
#define HDMI_FC_AUDICONF0       (DW_HDMI_BASE + 0x1025)
#define HDMI_FC_AUDICONF1       (DW_HDMI_BASE + 0x1026)
#define HDMI_FC_AUDICONF2       (DW_HDMI_BASE + 0x1027)
#define HDMI_FC_AUDICONF3       (DW_HDMI_BASE + 0x1028)
#define HDMI_FC_VSDIEEEID0      (DW_HDMI_BASE + 0x1029)
#define HDMI_FC_VSDSIZE         (DW_HDMI_BASE + 0x102A)


/* Main Controller Registers */
#define HDMI_MC_SFRDIV          (DW_HDMI_BASE + 0x4000)
#define HDMI_MC_CLKDIS          (DW_HDMI_BASE + 0x4001)
#define HDMI_MC_SWRSTZ          (DW_HDMI_BASE + 0x4002)
#define HDMI_MC_OPCTRL          (DW_HDMI_BASE + 0x4003)
#define HDMI_MC_FLOWCTRL        (DW_HDMI_BASE + 0x4004)
#define HDMI_MC_PHYRSTZ         (DW_HDMI_BASE + 0x4005)
#define HDMI_MC_LOCKONCLOCK     (DW_HDMI_BASE + 0x4006)
#define HDMI_MC_HEACPHY_RST     (DW_HDMI_BASE + 0x4007)


enum {
    /* fc_invidconf field values */
    HDMI_FC_INVIDCONF_HDCP_KEEPOUT_MASK = 0x80,
    HDMI_FC_INVIDCONF_HDCP_KEEPOUT_ACTIVE = 0x80,
    HDMI_FC_INVIDCONF_HDCP_KEEPOUT_INACTIVE = 0x00,
    HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_MASK = 0x40,
    HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_HIGH = 0x40,
    HDMI_FC_INVIDCONF_VSYNC_IN_POLARITY_ACTIVE_LOW = 0x00,
    HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_MASK = 0x20,
    HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_ACTIVE_HIGH = 0x20,
    HDMI_FC_INVIDCONF_HSYNC_IN_POLARITY_ACTIVE_LOW = 0x00,
    HDMI_FC_INVIDCONF_DE_IN_POLARITY_MASK = 0x10,
    HDMI_FC_INVIDCONF_DE_IN_POLARITY_ACTIVE_HIGH = 0x10,
    HDMI_FC_INVIDCONF_DE_IN_POLARITY_ACTIVE_LOW = 0x00,
    HDMI_FC_INVIDCONF_DVI_MODEZ_MASK = 0x8,
    HDMI_FC_INVIDCONF_DVI_MODEZ_HDMI_MODE = 0x8,
    HDMI_FC_INVIDCONF_DVI_MODEZ_DVI_MODE = 0x0,
    HDMI_FC_INVIDCONF_R_V_BLANK_IN_OSC_MASK = 0x2,
    HDMI_FC_INVIDCONF_R_V_BLANK_IN_OSC_ACTIVE_HIGH = 0x2,
    HDMI_FC_INVIDCONF_R_V_BLANK_IN_OSC_ACTIVE_LOW = 0x0,
    HDMI_FC_INVIDCONF_IN_I_P_MASK = 0x1,
    HDMI_FC_INVIDCONF_IN_I_P_INTERLACED = 0x1,
    HDMI_FC_INVIDCONF_IN_I_P_PROGRESSIVE = 0x0,

    /* vp_pr_cd field values */
    HDMI_VP_PR_CD_COLOR_DEPTH_MASK = 0xf0,
    HDMI_VP_PR_CD_COLOR_DEPTH_OFFSET = 4,
    HDMI_VP_PR_CD_DESIRED_PR_FACTOR_MASK = 0x0f,
    HDMI_VP_PR_CD_DESIRED_PR_FACTOR_OFFSET = 0,

    /* vp_stuff field values */
    HDMI_VP_STUFF_IDEFAULT_PHASE_MASK = 0x20,
    HDMI_VP_STUFF_IDEFAULT_PHASE_OFFSET = 5,
    HDMI_VP_STUFF_YCC422_STUFFING_MASK = 0x4,
    HDMI_VP_STUFF_YCC422_STUFFING_STUFFING_MODE = 0x4,
    HDMI_VP_STUFF_PP_STUFFING_MASK = 0x2,
    HDMI_VP_STUFF_PP_STUFFING_STUFFING_MODE = 0x2,
    HDMI_VP_STUFF_PR_STUFFING_MASK = 0x1,
    HDMI_VP_STUFF_PR_STUFFING_STUFFING_MODE = 0x1,

    /* vp_conf field values */
    HDMI_VP_CONF_BYPASS_EN_MASK = 0x40,
    HDMI_VP_CONF_BYPASS_EN_ENABLE = 0x40,
    HDMI_VP_CONF_PP_EN_ENMASK = 0x20,
    HDMI_VP_CONF_PP_EN_DISABLE = 0x00,
    HDMI_VP_CONF_PR_EN_MASK = 0x10,
    HDMI_VP_CONF_PR_EN_DISABLE = 0x00,
    HDMI_VP_CONF_YCC422_EN_MASK = 0x8,
    HDMI_VP_CONF_YCC422_EN_DISABLE = 0x0,
    HDMI_VP_CONF_BYPASS_SELECT_MASK = 0x4,
    HDMI_VP_CONF_BYPASS_SELECT_VID_PACKETIZER = 0x4,
    HDMI_VP_CONF_OUTPUT_SELECTOR_MASK = 0x3,
    HDMI_VP_CONF_OUTPUT_SELECTOR_BYPASS = 0x3,

    /* mc_clkdis field values */
    HDMI_MC_CLKDIS_HDCPCLK_DISABLE = 0x40,
    HDMI_MC_CLKDIS_CECCLK_DISABLE = 0x20,
    HDMI_MC_CLKDIS_CSCCLK_DISABLE = 0x10,
    HDMI_MC_CLKDIS_AUDCLK_DISABLE = 0x8,
    HDMI_MC_CLKDIS_PREPCLK_DISABLE = 0x4,
    HDMI_MC_CLKDIS_TMDSCLK_DISABLE = 0x2,
    HDMI_MC_CLKDIS_PIXELCLK_DISABLE = 0x1,

    /* mc_swrstz field values */
    HDMI_MC_SWRSTZ_II2SSWRST_REQ = 0x08,
    HDMI_MC_SWRSTZ_TMDSSWRST_REQ = 0x02,

    /* mc_flowctrl field values */
    HDMI_MC_FLOWCTRL_FEED_THROUGH_OFF_CSC_IN_PATH = 0x1,
    HDMI_MC_FLOWCTRL_FEED_THROUGH_OFF_CSC_BYPASS = 0x0,

};

// TCON1 : arch/arm/include/arch-sunxi/lcdc.h を参照
#define TCON1_BASE              (MMIO_BASE + 0x01C0D000)

#define TCON_GCTL_REG           (TCON1_BASE + 0x0000)   // .ctrl
#define TCON_INT0_REG           (TCON1_BASE + 0x0004)   // .int0
#define TCON1_CTL_REG           (TCON1_BASE + 0x0090)   // .tcon1_ctrl
#define TCON1_BASIC0_REG        (TCON1_BASE + 0x0094)   // .tcon1_timing_source
#define TCON1_BASIC1_REG        (TCON1_BASE + 0x0098)   // .tcon1_tiing_scale
#define TCON1_BASIC2_REG        (TCON1_BASE + 0x009C)   // .tcon1_timing_out
#define TCON1_BASIC3_REG        (TCON1_BASE + 0x00A0)   // .tcon1_timing_h
#define TCON1_BASIC4_REG        (TCON1_BASE + 0x00A4)   // .tcon1_timing_v
#define TCON1_BASIC5_REG        (TCON1_BASE + 0x00A8)   // .tcon1_tiing_sync
#define TCON1_IO_TRISTATE_REG   (TCON1_BASE + 0x00F4)   // .tcon1_io_tristate

typedef enum resolution_type {
    r1080p = 0,
    r720p,
    r480p_640,
    r480p_854,
    res_type_max
} res_type_t;

typedef struct pll_div_param {
    uint32_t n;
    uint32_t m;
    uint32_t div;
} pll_div_param_t;

typedef struct video_timing {
    uint32_t pixel_clock;       // KHz
    uint32_t h_active;
    uint32_t h_fp;
    uint32_t h_sync;
    uint32_t h_bp;
    uint32_t h_total;
    uint32_t v_active;
    uint32_t v_fp;
    uint32_t v_sync;
    uint32_t v_bp;
    uint32_t v_total;
    bool     h_pol;
    bool     v_pol;
} video_timinig_t;

typedef struct fb_info {
    uint32_t *fb;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} fb_info_t;

void hdmi_init(res_type_t res_type);
void draw_on_fb_test(res_type_t res_type);

#if 0
int fb_inherit_from_uboot(fb_info_t *info);
void fb_draw_test(const fb_info_t *info);
void debug_dump_de(void);
void debug_dump_de_v2(void);
void draw_on_uboot_fb(void);
#endif

#endif
