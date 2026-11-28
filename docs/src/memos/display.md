# ディスプレイを使えるようにする

## google ai提供のコードを使う

- u-bootが設定した環境をそのまま使う
- TCON1 (HDMI用), MIXER1 (低解像度用), UIチャネル1が使われていた

```bash
[0]debug_dump_de_v2#117: DE_TOP: SCLK=0x00000002, HCLK=0x00000002, RST=0x00000002, MUX=0x00000000
[0]debug_dump_de_v2#121: TCON1_GCTL: 0x80000000, TCON1_CTL: 0x800001e0
[0]debug_dump_de_v2#132: MIXER0 GLB_CTL : 0x00000000, SIZE: 0x00000000
[0]debug_dump_de_v2#134: MIXER1 GLB_CTL : 0x00000001, SIZE: 0x0437077f
[0]debug_dump_de_v2#141: M1_CH0: ATTR=0x00000000, PITCH=0x00000000, ADDR=0x00000000
[0]debug_dump_de_v2#141: M1_CH1: ATTR=0x00000401, PITCH=0x00001e00, ADDR=0x7e000000
[0]debug_dump_de_v2#141: M1_CH2: ATTR=0x00000000, PITCH=0x00000000, ADDR=0x00000000
[0]debug_dump_de_v2#141: M1_CH3: ATTR=0x00000000, PITCH=0x00000000, ADDR=0x00000000

[0]draw_on_uboot_fb#145: Inherited FB: 1920x1080, pitch=7680, addr=0x7e000000
```

## フレームバッファの設定

- 物理メモリの0x7E00_0000から0x8000_0000 までをフレームバッファ専用とした
    - buddy配下から外し、キャッシュなしのノーマルデータ領域とした
    - フレームバッファにデータを設定する際はP2V(fb)を使い、M1_UI0_TOP_LADDには
      物理アドレスを指定する。

- フレームバッファを2つ用意してダブルバッファとして使用するテストを行った

## PineA64+でHDMIを有効化する手順（Google AIによる提案）

PineA64+（Allwinner A64）でHDMIを有効化するには、① CCU（クロック・リセット）→ ② A64独自
HDMI PHY → ③ DesignWare HDMIコントローラ → ④ TCON1 → ⑤ DE 2.0（Mixer1） の5段階を
順番に制御します。

最大の鬼門である ② A64独自HDMI PHY（0x01EF0000） と ③ DesignWare HDMI（0x01EE0000） の
レジスタ仕様を含め、実装にそのまま使える形でまとめました（U-Boot sunxi_dw_hdmi.c / Mainline Linux sun8i_hdmi_phy.c 準拠）。

### 1. ハードウェアメモリマップ一覧

先の案内でHDMIのベースアドレスを 0x01EE0000 としましたが、A64では 0x01EE0000 がDesignWare
HDMIコントローラ本体、0x01EF0000 がAllwinner独自のHDMI PHY に分かれています。

| モジュール | ベースアドレス | 役割 |
|:---------|:-------------|:----|
| CCU | 0x01C20000 | PLL_VIDEO0、PLL_DE、各モジュールのクロック・リセット |
| DE 2.0 (TOP) | 0x01000000 | DE内部クロックゲート、Mixer1→TCON1ルーティング |
| DE 2.0 (MIXER1) | 0x01200000 | フレームバッファ読み込み、レイヤー合成 |
| TCON1 | 0x01C0D000 | HDMI用の同期信号（HSYNC, VSYNC, DE）生成 |
| DW-HDMI CTRL | 0x01EE0000 | DesignWare製HDMIコントローラ（音声/映像パケット化） |
| A64 HDMI PHY | 0x01EF0000 | Allwinner独自のアナログPHY（TMDS差動信号の物理出力） |

(**注意**：DesignWare HDMIコントローラ 0x01EE0000 のレジスタは、通常の32bit幅ではなく
8bit（1バイト）アクセス mmio_read8 / mmio_write8 が基本です。)

### 2. フル初期化シーケンス（1920x1080@60Hz / ピクセルクロック 148.5MHzの例）

#### ステップ①：CCU（クロックとリセットの解除）

1080p@60Hz（148.5MHz）を駆動するため、PLL_VIDEO0 を 297MHz（148.5MHz × 2）に設定します。

**訳注** ここでは、次の解像度を実装するための変更点を考える

- 720p@60Hz (74.25Mhz)
- 480p@60Hz (25.2Mhz)

```c
// CCU レジスタ (0x01C20000)
#define CCU_PLL_VIDEO0_CTRL     0x01C20010UL
#define CCU_PLL_DE_CTRL         0x01C20048UL
#define CCU_BUS_CLK_GATING1     0x01C20064UL
#define CCU_TCON1_CLK           0x01C2011CUL
#define CCU_HDMI_CLK            0x01C20150UL
#define CCU_HDMI_SLOW_CLK       0x01C20154UL
#define CCU_DE_CLK              0x01C20104UL
#define CCU_BUS_SOFT_RST1       0x01C202C4UL

void hdmi_init_ccu(void) {
    // 1. PLL_VIDEO0 を 297MHz に設定 (24MHz * N / M -> N=99, M=8 -> 297MHz)
    // Bit31: Enable, Bit24=1(Integer), Bit14:8=98(N-1), Bit3:0=7(M-1) : デフォルト値
    mmio_write32(CCU_PLL_VIDEO0_CTRL, (1U << 31) | (1U << 24) | (98 << 8) | 7);
    while (!(mmio_read32(CCU_PLL_VIDEO0_CTRL) & (1U << 28))); // LOCK待機

    // 2. PLL_DE を 432MHz に設定 (24MHz * 18)
    mmio_write32(CCU_PLL_DE_CTRL, (1U << 31) | (1U << 24) | (17 << 8) | 0);
    while (!(mmio_read32(CCU_PLL_DE_CTRL) & (1U << 28))); // LOCK待機

    // 3. バスリセット解除 (Bit12: DE, Bit11: HDMI1, Bit4: TCON1)
    uint32_t rst = mmio_read32(CCU_BUS_SOFT_RST1);
    mmio_write32(CCU_BUS_SOFT_RST1, rst | (1 << 12) | (1 << 11) | (1 << 4));

    // 4. バスクロックゲート有効化(Bit12: DE, Bit11: HDMI, Bit4: TCON1)
    uint32_t gate = mmio_read32(CCU_BUS_CLK_GATING1);
    mmio_write32(CCU_BUS_CLK_GATING1, gate | (1 << 12) | (1 << 11) | (1 << 4));

    // 5. 各モジュールクロックの有効化
    // TCON1: PLL_VIDEO0(297MHz) / 2 = 148.5MHz (Bit31: Enable, Bit26:24=000(PLL_VIDEO0), Bit3:0=1(Div2))
    mmio_write32(CCU_TCON1_CLK, (1U << 31) | (0 << 24) | 1);
    // HDMI: PLL_VIDEO0 / 2 = 148.5MHz
    mmio_write32(CCU_HDMI_CLK, (1U << 31) | (0 << 24) | 1);
    // HDMI Slow Clock (DDC/EDID用 24MHz): オン
    mmio_write32(CCU_HDMI_SLOW_CLK, (1U << 31));
    // DE Clock: PLL_DE(432MHz) / 1 = 432MHz
    mmio_write32(CCU_DE_CLK, (1U << 31) | (1 << 24) | 0);
}
```

#### ステップ②：A64独自 HDMI PHY（0x01EF0000）の初期化（最重要）

Allwinner A64のHDMI PHYは、まずアナログ回路の電源投入とキャリブレーションを行い、
その後にクロック周波数帯域（148.5MHzなど）に応じた駆動電流・プリエンファシス値を書き込みます。

```c
// A64 HDMI PHY レジスタ (0x01EF0000) - 32bitアクセス
#define HDMI_PHY_POL        0x01EF0000UL
#define HDMI_PHY_READ_EN    0x01EF0010UL
#define HDMI_PHY_UNSCRAMBLE 0x01EF0014UL
#define HDMI_PHY_CFG1       0x01EF0020UL
#define HDMI_PHY_CFG2       0x01EF0024UL
#define HDMI_PHY_CFG3       0x01EF0028UL
#define HDMI_PHY_PLL1       0x01EF002CUL
#define HDMI_PHY_PLL2       0x01EF0030UL
#define HDMI_PHY_PLL3       0x01EF0034UL
#define HDMI_PHY_STATUS     0x01EF0038UL

void hdmi_init_phy_a64(void) {
    // 1. PHYレジスタの読み書きロック解除（Allwinner特有のマジックナンバー）
    mmio_write32(HDMI_PHY_READ_EN, 0x54524545); // "TREE"
    mmio_write32(HDMI_PHY_UNSCRAMBLE, 0x42494E47); // "BING"

    // 2. PHYアナログ電源投入シーケンス
    mmio_write32(HDMI_PHY_CFG1, 0);
    mmio_write32(HDMI_PHY_CFG1, (1 << 0)); // ENP2S
    udelay(5);
    mmio_write32(HDMI_PHY_CFG1, mmio_read32(HDMI_PHY_CFG1) | (1 << 16)); // ENBG
    udelay(100);
    mmio_write32(HDMI_PHY_CFG1, mmio_read32(HDMI_PHY_CFG1) | (1 << 1)); // ENLDO
    udelay(5);

    // 3. 148.5MHz (1080p@60Hz) 向けのPHY・PLLチューニング値 (sunxi_dw_hdmi準拠)
    mmio_write32(HDMI_PHY_CFG1, 0x39dc5040);    // 0x01FFFF7Fの間違い
    mmio_write32(HDMI_PHY_CFG2, 0x80084343);    // 0x8063a800の間違い, 780p,460p: 0x8063b000
    mmio_write32(HDMI_PHY_CFG3, 0x00000001);    // 0x0F81C485の間違い, 780p,460p: 0x0F81C405
    mmio_write32(HDMI_PHY_PLL1, 0x39dc5040);
    mmio_write32(HDMI_PHY_PLL2, 0x80084381);    // 780p: 0x80084343, 480p: 0x8008430a
    mmio_write32(HDMI_PHY_PLL3, 0x00000001);

    // 4. TMDS出力ドライバ有効化
    mmio_write32(HDMI_PHY_CFG1, mmio_read32(HDMI_PHY_CFG1) | 0x0F000000);
    mmio_write32(HDMI_PHY_POL,  0x00000000); // 極性ノーマル
}
```

(※解像度を720p@60Hz（74.25MHz）等に変える場合は、HDMI_PHY_CFG2 と HDMI_PHY_PLL2 の値のみ
周波数帯域に合わせて変更します。)

#### ステップ③：DesignWare HDMI コントローラ（0x01EE0000）の初期化

DesignWare IP（Synopsys製）は業界標準のコントローラですが、A64ではアドレス配線がスクランブル
（ビット入れ替え）されている点に注意が必要です。

* アドレス変換の罠：DesignWare HDMIの論理オフセット reg に対し、A64の物理アドレスは以下の
ように変換してアクセスします（U-Boot sunxi_dw_hdmi.c の sunxi_dw_hdmi_read/write 参照）。

```c
// DesignWare HDMI 論理レジスタオフセット -> A64物理アドレス変換
static inline uintptr_t dw_hdmi_addr(uint32_t reg) {
    // A64では bit0 と bit1 が入れ替わる等のマッピングがある
    uint32_t offset = ((reg & 0x01) << 1) | ((reg & 0x02) >> 1) | (reg & ~0x03);
    return 0x01EE0000UL + offset;
}
```

* 設定する主なレジスタ（論理オフセット）:　(レジスタの詳細は include/dw_hdmi.h を参照)
    - **0x1000** (HDMI_INVIDCONF): 入力映像フォーマット（RGB, 8bit）とHSYNC/VSYNC極性（1080pは両方High=1）。 (dw_hdmi.c#hdmi_av_composer()で設定)
    - **0x1001〜0x100D** (HDMI_INHACTIV0〜HDMI_INVBLANK): 解像度（1920x1080）とブランキング幅（HBlank=280, VBlank=45）。(dw_hdmi.c#hdmi_av_composer()で設定)
    - **0x4001** (HDMI_MC_CLKDIS): ピクセルクロック、TMDSクロックのゲートを有効化（0x00 にして全クロック供給）。(dw_hdmi.c#hdmi_enable_video_path()で設定)
    - **0x4002** (HDMI_MC_SWRSTZ): ビデオ・TMDSドメインのソフトウェアリセット解除（0xFF 書き込み）。

**訳注**: これらの値はedidから設定している。

#### ステップ④：TCON1（0x01C0D000）の1080p@60Hzタイミング設定

TCON1を1920x1080@60Hz（148.5MHz, HActive=1920, HFP=88, HSync=44, HBP=148 / VActive=1080,
VFP=4, VSync=5, VBP=36 : HV共に正極性）で駆動します。

| 解像度 | Clock | HActive | HFP | HSync | HBP | VTotal | VActive | VFP | VSync | VBP | VTotal | Porarity |
|:------|:---|:---|:---|:---|:---|:---|:---|:---|:---|:---|:---|:---|
| 1080p60Hz (1920x1080) | 148.5MHz | 1920 | 88 | 44, | 148 | 2200 | 1080 | 4 | 5 | 36 | 1125 | 正極性 |
| 720p60Hz (1280x720) | 74.25MHz | 1280 | 110 | 40 | 220 | 1650 | 720 | 5 | 5 | 20 | 750 | 正極性 |
| 480p60Hz (640x480) | 25.2MHz | 640 | 16 | 96 | 48 | 800 | 480 | 10, | 2 | 33 | 525| 負極性 |
| 480p60Hz (720x480) | 27.027Hz | 720 | 16 | 62 | 60 | 858 | 480 | 9 | 6 | 30 | 525 | 負極性 |

```c
#define TCON1_BASE          0x01C0D000UL
#define TCON_GCTL_REG       (TCON1_BASE + 0x000)
#define TCON1_CTL_REG       (TCON1_BASE + 0x090)
#define TCON1_BASIC0_REG    (TCON1_BASE + 0x094)
#define TCON1_BASIC1_REG    (TCON1_BASE + 0x098)
#define TCON1_BASIC2_REG    (TCON1_BASE + 0x09C)
#define TCON1_BASIC3_REG    (TCON1_BASE + 0x0A0)
#define TCON1_BASIC4_REG    (TCON1_BASE + 0x0A4)
#define TCON1_BASIC5_REG    (TCON1_BASE + 0x0A8)

void hdmi_init_tcon1_1080p(void) {
    // 1. TCON1 全体リセット
    mmio_write32(TCON_GCTL_REG, 0);

    // 2. TCON1 有効化 + スタートディレイ設定 (先ほどの実機ダンプ値 0x800001e0 に相当)
    // Start Delay = (VTotal - VActive - 1) 付近のクランプ値 (30 = 0x1E -> bit8:4 = 0x1e0)
    // TODO: start delay値を変える必要があるか?
    mmio_write32(TCON1_CTL_REG, (1U << 31) | (30 << 4));

    // 3. 解像度設定 (Active - 1)
    uint32_t size_val = ((1920 - 1) << 16) | (1080 - 1);
    mmio_write32(TCON1_BASIC0_REG, size_val);
    mmio_write32(TCON1_BASIC1_REG, size_val);
    mmio_write32(TCON1_BASIC2_REG, size_val);

    // 4. 水平タイミング: HTotal = 1920 + 88 + 44 + 148 = 2200, HBP + HSync = 148 + 44 = 192
    mmio_write32(TCON1_BASIC3_REG, ((2200 - 1) << 16) | (192 - 1));

    // 5. 垂直タイミング: VTotal = 1080 + 4 + 5 + 36 = 1125 (×2で設定), VBP + VSync = 36 + 5 = 41
    mmio_write32(TCON1_BASIC4_REG, ((1125 * 2) << 16) | (41 - 1));

    // 6. 同期パルス幅: HSync = 44, VSync = 5
    mmio_write32(TCON1_BASIC5_REG, ((44 - 1) << 16) | (5 - 1));

    // 7. TCON1 全体有効化 (実機ダンプ値 0x80000000)
    mmio_write32(TCON_GCTL_REG, (1U << 31));
}
```

#### ステップ⑤：DE 2.0（0x01000000 & MIXER1: 0x01200000）の初期化

DE_TOP と MIXER1 をゼロからセットアップするコードです。

```c
void hdmi_init_de_mixer1(uintptr_t fb_phys, uint32_t width, uint32_t height) {
    // 1. DE_TOP: MIXER1 (Bit1) のクロック・リセット解除、MUX=0 (Mixer1 -> TCON1)
    mmio_write32(0x01000000, 0x00000002); // SCLK_GATE
    mmio_write32(0x01000004, 0x00000002); // HCLK_GATE
    mmio_write32(0x01000008, 0x00000002); // AHB_RESET
    mmio_write32(0x01000010, 0x00000000); // DE2TCON_MUX

    // 2. MIXER1 全体設定
    uint32_t size_reg = ((height - 1) << 16) | (width - 1);
    mmio_write32(0x01200000, 1);        // GLB_CTL: Enable
    mmio_write32(0x0120000C, size_reg); // GLB_SIZE

    // 3. Blender (0x01201000) の設定: Pipe0 に CH1(UI0) を割り当てて有効化
    mmio_write32(0x01201000, 0x00000101); // BLD_FILL_COLOR_CTL: Pipe0 Enable + Fill Enable
    mmio_write32(0x01201004, 0xFF000000); // 背景色 (黒)
    mmio_write32(0x01201008, size_reg);   // BLD_CH_ISIZE0
    mmio_write32(0x0120100C, 0);          // BLD_CH_OFFSET0
    mmio_write32(0x01201080, 0x00000001); // BLD_CH_RTCTL: Pipe0 <- Channel 1 (UI0)
    mmio_write32(0x0120108C, size_reg);   // BLD_SIZE

    // 4. UI0 チャネル (CH1: 0x01203000) の設定
    mmio_write32(0x01203000, (0x04 << 8) | 1); // ARGB8888 (0x04) + Layer Enable
    mmio_write32(0x01203004, size_reg);        // MSIZE
    mmio_write32(0x01203008, 0);               // COOR (0,0)
    mmio_write32(0x0120300C, width * 4);       // PITCH
    mmio_write32(0x01203010, (uint32_t)fb_phys); // TOP_LADD (物理アドレス)
    mmio_write32(0x01203080, size_reg);        // OVL_SIZE

    // 5. 設定反映
    mmio_write32(0x01200008, 1); // GLB_DBUFFER
}
```

### 3. 将来の移植に向けた実装のコツ

自前OSに組み込む際は、いきなりU-BootのHDMI初期化を無効化して試すのではなく、段階的に機能を置き換えるとデバッグが圧倒的に楽になります。

1. フェーズ1: U-Bootが初期化済みの状態で、ステップ⑤（hdmi_init_de_mixer1）だけを自前コードで
   実行し、自前メモリ上のフレームバッファへ切り替えられることを確認する。
2. フェーズ2: ステップ④（hdmi_init_tcon1_1080p）を自前コードで上書きし、同期信号が途切れず
   モニターが映り続けることを確認する。
3. フェーズ3: 最後にステップ①〜③（CCU・PHY・DW-HDMI）を組み込み、U-BootでHDMIを有効化して
   いない状態（シリアル出力のみのU-Bootや、HDMIケーブルを後から挿した場合）でも単体で映像が出力
   できることを確認する。

## PLLの計算

- u-bootのsunxi_dw_hdmi.c#sunxi_dw_hdmi_pll_set()で計算

```bash
//                           n     m   divider
dotclock: 148500kHz (24MHz * 99) / 8 / 2
dotclock:  74250kHz (24MHz * 99) / 8 / 4
dotclock:  27027kHz (24MHz * 9)  / 1 / 8
dotclock:  25200kHz (24MHz * 42) / 5 / 8

```

- 他の候補

```bash
27.0270MHz = 24 *  90 /  8 / 10     : 480p (720 x 480)
25.2MHz    = 24 * 105 / 10 / 10     : 480p (640 x 480)
```

## 上記のコードを実装

- u-bootの設定のままテストした後、720pで初期化してテストを実行
    - 最初のテストは実行されたが、初期化後、ディスプレイは信号なしとなった
    - shの実行には影響を与えない

```c
draw_on_fb_test(r1080p);
hdmi_init(r720p);
draw_on_fb_test(r720p);
```

## 解像度を1080pでステップ2を除くコードの実行を確認

- ステップ2のコードを追加すると薄橙色の画面となる。
- ステップ2のコードを実行しないと問題なく実行される。
- ステップ1終了後のA64 PHYの該当レジスタの内容は以下の通り

```bash
[0]hdmi_a64_phy_check#51: A64_HDMI_PHY_CFG1: 0x01ffff7f
[0]hdmi_a64_phy_check#52: A64_HDMI_PHY_CFG2: 0x8063a800
[0]hdmi_a64_phy_check#53: A64_HDMI_PHY_CFG3: 0x0f81c485
[0]hdmi_a64_phy_check#54: A64_HDMI_PHY_PLL1: 0xfbdc5057
[0]hdmi_a64_phy_check#55: A64_HDMI_PHY_PLL2: 0x80084381
[0]hdmi_a64_phy_check#56: A64_HDMI_PHY_PLL3: 0x00000001
[0]hdmi_a64_phy_check#57: A64_HDMI_PHY_POL: 0x00000000
[0]hdmi_a64_phy_config#145: tmp: 0x17
```

- 720p

```bash
[0]hdmi_a64_phy_config#145: tmp: 0x6
```

## 修正コードを実行したが信号なし

- さらに dw_hdmi.cから設定を追加したところ hdmi_init()で以下の例外が発生

```bash
[0]trap#81: unknown ec: 37, dfs: 33
[0]trap_error#103: irq of type 4 unimplemented.
```

- hdmi_mod()にバグがあった
- 修正で1080pのテストに成功

## hdmi_de_init(), hdmi_tcon1_initをu-bootに合わせて修正

- memsetで例外発生 (dfs=33: Alignment fault)
- このメモリ領域は非キャッシュと定義している。この領域にはlibcのmemsetが使えない.
  使用している`dc zva`を非キャッシュメモリに適用するとエラーになるため
  [参考](https://qiita.com/ikwzm/items/3216f907ff8fc41866c4)

```bash
[0]trap#81: unknown ec: 37, dfs: 33, elr: 0xffff00004200cb44, far: 0xffff000001202040
```

- レジスタ毎に0セットに書き換え。
- 信号なしに

## TCON1_BASIC4_REGのv_totalをx2するのをやめたせいであった。

- 他の設定ではインターレースなしとしていたが、ここはインターレースありのx2が必要だった
- この修正により、すべての解像度で正しそうな画像が表示された。
- 480pの2つの(n, m)値はどちらも動いた。

## ディスプレイ機能が完成

- 別に計算してstruct video_timingにセットしていた分周計算用の係数 n, m, divを
  プログラム内で計算するようにした
- r480p_720はテレビ用ということで削除し、r480p_854を追加した。
- テスト用画像（現在は削除）が大きかったため、ヒープ領域を16MB削減した。
