# Same tool flags and object link order as Premium tools/build_m3.py.
PROJECT := CE437_M3_F407VE
CONFIG ?= Debug
ifneq ($(CONFIG),Debug)
ifneq ($(CONFIG),Release)
$(error CONFIG must be Debug or Release)
endif
endif
CROSS_COMPILE ?= arm-none-eabi-
ARCH := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
DEFS := -DSTM32F407xx -DCAN_LOOPBACK=0 -DM3_LOCAL_ORIGIN=0 -DM3_GPS_MASK_MS=0u -DM3_GPS_MASK_DELAY_MS=5000u -DCE437_TFT_PROFILE_F4VE_V2_J1=1 -DCE437_TFT_SELFTEST=0
CFLAGS := -std=c11 -Os -g -Wall -Wextra -Werror -ffreestanding -ffunction-sections -fdata-sections -ICore/Inc $(DEFS)
LD_SCRIPT := STM32F407VETX_FLASH.ld
OUT := $(CONFIG)
OBJ := $(OUT)/obj
ELF := $(OUT)/$(PROJECT).elf
BIN := $(OUT)/$(PROJECT).bin
MAP := $(OUT)/$(PROJECT).map
NAMES := startup bench bxcan dr2d hw main tft_f4ve tft_hud can_protocol wheel_rx
OBJECTS := $(addprefix $(OBJ)/,$(addsuffix .o,$(NAMES)))

.PHONY: all clean size
all: $(BIN) size

ifeq ($(OS),Windows_NT)
# Works in the Windows toolchain without a Unix rm/mkdir.
winpath = $(subst /,\,$1)
$(OBJ):
	cmd.exe /D /C "if not exist $(call winpath,$@) mkdir $(call winpath,$@)"
clean:
	cmd.exe /D /C "if exist $(call winpath,$(OBJ)) rmdir /S /Q $(call winpath,$(OBJ))"
	cmd.exe /D /C "if exist $(call winpath,$(ELF)) del /Q $(call winpath,$(ELF))"
	cmd.exe /D /C "if exist $(call winpath,$(BIN)) del /Q $(call winpath,$(BIN))"
	cmd.exe /D /C "if exist $(call winpath,$(MAP)) del /Q $(call winpath,$(MAP))"
else
$(OBJ):
	mkdir -p "$@"
clean:
	$(RM) $(ELF) $(BIN) $(MAP) $(OBJECTS) $(OBJECTS:.o=.d)
endif

# Makefile changes also invalidate existing objects.
$(OBJ)/startup.o: Core/Startup/startup.S Makefile | $(OBJ)
	"$(CROSS_COMPILE)gcc" $(ARCH) -g -MMD -MP -c $< -o $@
$(OBJ)/%.o: Core/Src/%.c Makefile | $(OBJ)
	"$(CROSS_COMPILE)gcc" $(ARCH) $(CFLAGS) -MMD -MP -c $< -o $@
$(ELF): $(OBJECTS) $(LD_SCRIPT) Makefile
	"$(CROSS_COMPILE)gcc" $(ARCH) -nostdlib -T "$(LD_SCRIPT)" -Wl,--gc-sections,-z,noexecstack -Wl,-Map=$(MAP) $(OBJECTS) -Wl,--start-group -lm -lc_nano -lgcc -Wl,--end-group -o $@
$(BIN): $(ELF)
	"$(CROSS_COMPILE)objcopy" -O binary $< $@
size: $(ELF)
	"$(CROSS_COMPILE)size" $<
-include $(OBJECTS:.o=.d)
