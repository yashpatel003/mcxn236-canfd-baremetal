# FRDM-MCXN236 bare-metal CAN-FD (FlexCAN1) build
#   make ROLE=TX   -> build/can1_fd_tx.{elf,bin,hex}
#   make ROLE=RX   -> build/can1_fd_rx.{elf,bin,hex}
#   make both      -> both images
#   make clean

ROLE ?= TX
ifeq ($(filter $(ROLE),TX RX),)
  $(error ROLE must be TX or RX (got '$(ROLE)'))
endif
role_lc := $(if $(filter TX,$(ROLE)),tx,rx)

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj_$(role_lc)
TARGET    := $(BUILD_DIR)/can1_fd_$(role_lc)
LDSCRIPT  := linker/mcxn236_flash.ld

C_SRCS   := src/startup.c src/main.c src/can1_fd.c src/board.c
OBJS     := $(addprefix $(OBJ_DIR)/,$(notdir $(C_SRCS:.c=.o)))

ARCH     := -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb
DEFS     := -DROLE_$(ROLE)
# Only our own headers. No NXP SDK or CMSIS files are used to build the firmware.
INCS     := -Iinc

CFLAGS   := $(ARCH) $(DEFS) $(INCS) -std=gnu11 -O2 -g3 \
            -Wall -Wextra -Wshadow -Wdouble-promotion \
            -ffunction-sections -fdata-sections -ffreestanding -fno-common \
            -MMD -MP
# -nostdlib: no newlib, no crt0. libgcc only for compiler helper routines.
LDFLAGS  := $(ARCH) -T$(LDSCRIPT) -nostdlib \
            -Wl,--gc-sections -Wl,--print-memory-usage \
            -Wl,-Map=$(TARGET).map

vpath %.c src

.PHONY: all both clean check-no-sdk-drivers

all: check-no-sdk-drivers $(TARGET).elf $(TARGET).bin $(TARGET).hex
	@$(SIZE) $(TARGET).elf

both:
	$(MAKE) ROLE=TX
	$(MAKE) ROLE=RX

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