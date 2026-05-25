# Barebone STM32 Blue Pill Makefile
TARGET = blink
MCU = cortex-m3
ARCH = -mcpu=$(MCU) -mthumb
CC = arm-none-eabi-gcc
LD = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size
DFU_UTIL = $(if $(wildcard tools/bin/dfu-util),tools/bin/dfu-util,dfu-util)
SRC_DIR = src
USB_DIR = lib/libusb_stm32/src
STARTUP_DIR = startup
BUILD_DIR = build
INCLUDES = -I$(STARTUP_DIR) -I$(SRC_DIR) -Ilib/libusb_stm32/inc
CFLAGS = $(ARCH) -g -O2 -std=gnu99 -Wall -Wextra -ffunction-sections -fdata-sections
CFLAGS += -DPLATFORMIO -DSTM32F1 -DSTM32F1xx -DSTM32F103x6 -DUSBD_SOF_DISABLED -DUSBD_DP_PORT=GPIOA -DUSBD_DP_PIN=12
CFLAGS += $(INCLUDES)
LDFLAGS = $(ARCH) -nostdlib -Tstm32f103c8.ld -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(TARGET).map
SOURCES = $(wildcard $(SRC_DIR)/*.c) $(wildcard $(USB_DIR)/*.c) $(wildcard $(STARTUP_DIR)/*.s)
OBJECTS = $(SOURCES:.c=.o)
OBJECTS := $(OBJECTS:.s=.o)
OBJECTS := $(OBJECTS:$(SRC_DIR)/%=$(BUILD_DIR)/%)
OBJECTS := $(OBJECTS:$(USB_DIR)/%=$(BUILD_DIR)/%)
OBJECTS := $(OBJECTS:$(STARTUP_DIR)/%=$(BUILD_DIR)/%)

all: dirs $(BUILD_DIR)/$(TARGET).bin

dirs:
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS)
	$(LD) $(LDFLAGS) $^ -o $@
	$(SIZE) $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | dirs
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(USB_DIR)/%.c | dirs
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(STARTUP_DIR)/%.s | dirs
	$(CC) $(ARCH) -x assembler-with-cpp -c $< -o $@

flash: $(BUILD_DIR)/$(TARGET).bin
	st-flash write $< 0x08000000

flash-dfu: $(BUILD_DIR)/$(TARGET).bin
	$(DFU_UTIL) -d 1eaf:0003 -a 0 -D $< -R

flash-dfu-alt0: $(BUILD_DIR)/$(TARGET).bin
	$(DFU_UTIL) -d 1eaf:0003 -a 0 -D $< -R

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all dirs flash flash-dfu flash-dfu-alt0 clean
