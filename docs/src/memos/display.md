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
