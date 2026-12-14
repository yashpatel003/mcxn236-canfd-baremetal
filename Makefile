# FRDM-MCXN236 bare-metal build
#   make        -> build/app.{elf,bin,hex}
#   make clean

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
TARGET    := $(BUILD_DIR)/app
LDSCRIPT  := linker/mcxn236_flash.ld

C_SRCS   := src/startup.c src/main.c src/board.c src/can1_fd.c
OBJS     := $(addprefix $(OBJ_DIR)/,$(notdir $(C_SRCS:.c=.o)))

ARCH     := -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb
# Only our own headers. No NXP SDK or CMSIS files are used to build the firmware.
INCS     := -Iinc

CFLAGS   := $(ARCH) $(INCS) -std=gnu11 -O2 -g3 \
            -Wall -Wextra -Wshadow -Wdouble-promotion \
            -ffunction-sections -fdata-sections -ffreestanding -fno-common \
            -MMD -MP
# -nostdlib: no newlib, no crt0. libgcc only for compiler helper routines.
LDFLAGS  := $(ARCH) -T$(LDSCRIPT) -nostdlib \
            -Wl,--gc-sections -Wl,--print-memory-usage \
            -Wl,-Map=$(TARGET).map

vpath %.c src

.PHONY: all clean check-no-sdk-drivers

all: check-no-sdk-drivers $(TARGET).elf $(TARGET).bin $(TARGET).hex
	@$(SIZE) $(TARGET).elf

$(TARGET).elf: $(OBJS) $(LDSCRIPT) | $(BUILD_DIR)
	$(CC) $(LDFLAGS) $(OBJS) -lgcc -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(OBJ_DIR)/%.o: %.c Makefile | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR) $(OBJ_DIR):
	@mkdir -p $@

# Guard: firmware sources must not include any NXP SDK or CMSIS header.
check-no-sdk-drivers:
	@if grep -nE '#[[:space:]]*include[[:space:]]*[<"](fsl_|MCXN236|PERI_|core_cm|cmsis_)' \
	     src/*.c inc/*.h; then \
	   echo "ERROR: NXP SDK / CMSIS header included (see above)"; exit 1; fi

clean:
	rm -rf $(BUILD_DIR)/*

-include $(OBJS:.o=.d)