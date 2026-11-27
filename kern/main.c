#include <types.h>
#include <arm.h>
#include <string.h>
#include <console.h>
#include <mm.h>
#include <irq.h>
#include <timer.h>
#include <arm_timer.h>
#include <buf.h>
#include <file.h>
#include <clock.h>
#include <trap.h>
#include <param.h>
#include <memlayout.h>
#include <mmu.h>
#include <rtc.h>
#include <proc.h>
#include <peripherals/uart.h>
#include <cache.h>
#include <sd.h>
#include <cachepage.h>
#include <display.h>

int core_flags[NCPU] = { 0 };

#define PSCI_0_2_FN64_CPU_ON  0xC4000003

extern uint64_t _bss_start;
extern uint64_t _bss_end;

// PSCIを呼び出すアセンブリラッパー
static int psci_cpu_on(unsigned long cpuid, unsigned long entry_point, unsigned long context) {
    register unsigned long r0 asm("x0") = PSCI_0_2_FN64_CPU_ON;
    register unsigned long r1 asm("x1") = cpuid;
    register unsigned long r2 asm("x2") = entry_point;
    register unsigned long r3 asm("x3") = context;

    asm volatile(
        "smc #0\n"
        : "+r"(r0)
        : "r"(r1), "r"(r2), "r"(r3)
        : "memory"
    );
    return r0; // 0が返ってくれば成功
}


static void start_secondary_cores(void)
{
    int ng = 0;
    for (int i = 1; i < NCPU; i++) {
        core_flags[i] = 0;
        __asm_flush_dcache_line(&core_flags[i]);

        // ATF(PSCI)に対して、「コアi を 物理アドレス _start から起動せよ」と命令する
        // ※ entry_point にはAPが最初に実行すべき物理アドレス（_start）を指定します
        extern void _start(void);
        int ret = psci_cpu_on(i, V2P(&_start), 0);

        if (ret != 0) {
            error("PSCI CPU_ON failed for core %d, ret=%d", i, ret);
            ng++;
            continue;
        }

        int timeout = 100;
        while (1) {
            __asm_invalidate_dcache_line(&core_flags[i]);

            if (core_flags[i] == 1) break;

            if (timeout-- <= 0) {
                error("failed to start core %d", i);
                ng++;
                break;
            }
            delayus(1000);
        }
    }
    if (ng) {
        info("start cores ng");
    } else {
        info("start cores ok");
    }
}

void main(void)
{
#if 0
    // 1文字デバッグ出力
    *(volatile uint32_t *)V2P(0xffff000001c28000) = 'M';
    // メモリバリア（C言語のインラインアセンブラ）
    asm volatile("dsb sy" : : : "memory");
    asm volatile("isb" : : : "memory");
#endif

    // bssの初期化
    uint64_t *bss = &_bss_start;
    while (bss < &_bss_end) {
        *bss++ = 0;
    }

    // カーネルページアドレスをkpgrに再セット
    set_kpgdir();
    irq_init_gicd();
    irq_init_gicc(0);
    console_init();
    //unsigned char locked = g_channel.lock.locked;
    //int intena = intr_get();
    trace("lock: %s, intena: %d, lock: %x", g_channel.lock.name, intena, locked);
    mm_init();
    cachepage_init();
    rtc_init();
    clock_init();
    binit();
    iinit();
    fileinit();
    proc_init();
    sd_init();
    user_init();

    timer_init(0);
    trap_init();
    enable_irq();

    //locked = g_channel.lock.locked;
    //intena = intr_get();
    trace("lock: %s, intena: %d, lock: %x", g_channel.lock.name, intena, locked);

    //put32(GICD_ISPENDRn+4, 0x1);
    //debug("GICD_IGROUPR[1]: 0x%x", get32(GICD_IGROUPRn + 4));
    //debug("GICD_ISENABLERn[1]: 0x%x", get32(GICD_ISENABLERn + 4));
    //debug("GICC_CTLR: 0x%x", get32(GICC_CTLR));

    //debug_dump_de();
    //debug_dump_de_v2();
    //draw_on_uboot_fb();
    //draw_on_fb_test(r1080p);
    hdmi_init(r480p_720);
    draw_on_fb_test(r480p_720);

#if 0
    fb_info_t fb;
    if (fb_inherit_from_uboot(&fb) == 0) {
        fb_draw_test(&fb);
    }
#endif

    start_secondary_cores();

    scheduler();

    while (1) ;
}

void secondary_main(int core)
{
    core_flags[core] = 1;
    __asm_flush_dcache_line(&core_flags[core]);

    info("Hello core %d", core);

    // カーネルページアドレスをkpgrに再セット
    set_kpgdir();

    irq_init_gicc(core);
    timer_init(core);
    trap_init();
    enable_irq();
    trace("GICC_CTLR: 0x%x", get32(GICC_CTLR));
    scheduler();
    while (1)
        ;

}
