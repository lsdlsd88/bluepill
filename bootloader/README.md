# STM32duino USB DFU Bootloader

This folder vendors the STM32duino/Maple USB DFU bootloader source for STM32F103
Blue Pill boards.

Source:
https://github.com/rogerclarkmelbourne/STM32duino-bootloader

Built target:
`generic-pc13`, for generic STM32F103 boards with the onboard LED on PC13.

Build:

```sh
cd bootloader/STM32duino-bootloader
make generic-pc13
```

Generated binary:
`bootloader/STM32duino-bootloader/build/maple_boot.bin`

The upstream build also copies it to:
`bootloader/STM32duino-bootloader/bootloader_only_binaries/generic_boot20_pc13.bin`

Flash the bootloader itself at `0x08000000`, usually with ST-Link/SWD the first
time. Applications uploaded through this bootloader must be linked to start at
`0x08002000`, because the bootloader occupies the first 8 KiB of flash.

Local build compatibility:

- The upstream code is old and recommends GCC 4.8.
- This copy builds with `arm-none-eabi-gcc 15.2.0` by adding `-std=gnu89` and
  `-fcommon` to the vendored bootloader Makefile.

