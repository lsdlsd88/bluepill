# STM32 Blue Pill - Barebone LED Blink

## Project Overview
Barebone STM32F103C8T6 (Blue Pill) project that blinks the onboard LED on PC13 using ARM GCC toolchain.

## Hardware
- MCU: STM32F103C8T6
- Target: PC13 (onboard LED - active LOW)
- Clock: 72 MHz from 8 MHz external crystal using PLL x9

## Build Instructions

### Prerequisites
Install ARM GCC toolchain and st-flash:
```bash
sudo apt install gcc-arm-none-eabi stlink
```

### Build
```bash
make
```

### Flash
```bash
make flash
```

### Clean
```bash
make clean
```

## Pin Configuration
- PC13: LED output (active LOW)
- PC13 configured as general purpose push-pull output, 2 MHz

## Build Output
- Binary: build/blink.bin
- ELF: build/blink.elf
- Map: build/blink.map

## Notes
- No STM32Cube, HAL, CMSIS, or vendor startup files are used.
- `src/main.c` configures HSE + PLL for 72 MHz and uses SysTick for a 1 ms timebase.
- `startup/startup_stm32f103.s` provides the vector table and initializes `.data` and `.bss`.
- `stm32f103c8.ld` targets 64 KB flash and 20 KB RAM, matching a common STM32F103C8T6 Blue Pill.
