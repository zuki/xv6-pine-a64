# [PINE A64+](https://wiki.pine64.org/wiki/PINE_A64)用のOS

## 参考（コードを利用させていただいている）OSとライブラリ

- [xv6](https://github.com/mit-pdos/xv6-public), [xv6-riscv](https://github.com/mit-pdos/xv6-riscv)
- [OS-2020Fall-FDU](https://github.com/FDUCSLG/OS-2020Fall-FDU)
- [rpi_os](https://github.com/Hongqin-Li/rpi-os)
- [uva-os](https://github.com/fxlin/uva-os-main)
- [Das U-Boot](https://u-boot-project.org/)
- [Circle](https://github.com/rsta2/circle)
- [musl](https://musl.libc.org/)
- [cyanurus](https://github.com/redcap97/cyanurus)

...

## 実装済み機能

- コンソール出力
- タイマー割り込み (GIC2.0対応)
- マルチコアの実行
- SDカードの読み書き
- カーネルとユーザの仮想空間アドレスを分離
- HDMIによるディスプレイ表示 (1080p, 720p, 480p_854, 480p_640の4つの解像度に対応)
