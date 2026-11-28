#ifndef INC_CCU_H
#define INC_CCU_H

#include <peripherals/base.h>

/* arch/arm/include/asm/arch-sunxi/clock_sun6i.h */
#define CCU_BASE                (MMIO_BASE + 0x01c20000)
#define PLL_VIDEO0_CTRL_REG     (CCU_BASE + 0x0010)
#define PLL_PERIPH0_CTRL_REG    (CCU_BASE + 0x0028)
#define PLL_DE_CTRL_REG         (CCU_BASE + 0x0048)
#define AHB1_APB1_CFG_REG       (CCU_BASE + 0x0054)
#define BUS_CLK_GATING_REG0     (CCU_BASE + 0x0060)
#define BUS_CLK_GATING_REG1     (CCU_BASE + 0x0064)
#define BUS_CLK_GATING_REG3     (CCU_BASE + 0x006C)
#define DE_CLK_REG              (CCU_BASE + 0x0104)
#define TCON0_CLK_REG           (CCU_BASE + 0x0118)
#define TCON1_CLK_REG           (CCU_BASE + 0x011C)
#define HDMI_CLK_REG            (CCU_BASE + 0x0150)
#define HDMI_SLOW_CLK_REG       (CCU_BASE + 0x0154)
#define BUS_SOFT_RST_REG0       (CCU_BASE + 0x02c0)
#define BUS_SOFT_RST_REG1       (CCU_BASE + 0x02C4)
#define BUS_SOFT_RST_REG4       (CCU_BASE + 0x02d8)

// PLL_VIDEO0_CTRL_REG
#define     PLL_PERIPH0_CTRL_ENABLE     (1 << 31)
#define     PLL_PERIPH0_CTRL_LOCK       (1 << 28)
#define     PLL_PERIPH0_CTRL_24M_OUT_EN (1 << 18)
#define     PLL_PERIPH0_CTRL_FACTOR_N   (0x18 << 8)
#define     PLL_PERIPH0_CTRL_FACTOR_K   (1 << 4)
#define     PLL_PERIPH0_CTRL_FACTOR_M   (1 << 0)

// AHB1_APB1_CFG_REG
#define     AHB1_CFG_AHB1_CLK_SRC_SEL   (3 << 12)
#define     AHB1_CFG_APB1_CLK_RATIO     (1 << 8)
#define     AHB1_CFG_AHB1_PRE_DIV       (2 << 6)
#define     AHB1_CFG_AHB1_CLK_DIV_RATIO (1 << 4)

// BUS_CLK_GATING_REG0
#define     BUS_CLK_GATING_REG0_HSTMR_GATING    (1 << 19)

// BUS_SOFT_RST_REG0
#define     BUS_SOFT_RST0_HSTMR_RST     (1 << 19)

// BUS_CLK_GATING_REG3
#define     BUS_CLK_GATING_REG0_UART0_GATING    (1 << 16)

// BUS_SOFT_RST_REG4
#define     BUS_SOFT_RST0_UART0_RST     (1 << 16)

#endif
