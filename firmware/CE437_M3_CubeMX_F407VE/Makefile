PROJECT := CE437_M3_CubeMX_F407VE
CONFIG ?= Debug
CROSS_COMPILE ?= arm-none-eabi-
ARCH := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
DEFS := -DSTM32F407xx -DCAN_LOOPBACK=0 -DM3_LOCAL_ORIGIN=0 -DM3_GPS_MASK_MS=0u -DM3_GPS_MASK_DELAY_MS=5000u -DCE437_TFT_PROFILE_F4VE_V2_J1=1 -DCE437_TFT_SELFTEST=0
INC := -ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy -IDrivers/CMSIS/Device/ST/STM32F4xx/Include -IDrivers/CMSIS/Include
FLAGS := -std=c11 -Os -g -Wall -Wextra -Werror -ffreestanding -ffunction-sections -fdata-sections $(INC) $(DEFS)
LDS := STM32F407VETX_FLASH.ld
OBJ := $(CONFIG)/obj
ELF := $(CONFIG)/$(PROJECT).elf
BIN := $(CONFIG)/$(PROJECT).bin
MAP := $(CONFIG)/$(PROJECT).map
OBJECTS := $(addprefix $(OBJ)/,$(addsuffix .o,startup bench bxcan dr2d hw main tft_f4ve tft_hud can_protocol wheel_rx))
.PHONY: all clean
all: $(BIN)
	"$(CROSS_COMPILE)size" $(ELF)
ifeq ($(OS),Windows_NT)
wp = $(subst /,\,$1)
$(OBJ):
	cmd.exe /D /C "if not exist $(call wp,$@) mkdir $(call wp,$@)"
clean:
	cmd.exe /D /C "if exist $(call wp,$(OBJ)) rmdir /S /Q $(call wp,$(OBJ))"
	cmd.exe /D /C "if exist $(call wp,$(ELF)) del /Q $(call wp,$(ELF))"
	cmd.exe /D /C "if exist $(call wp,$(BIN)) del /Q $(call wp,$(BIN))"
	cmd.exe /D /C "if exist $(call wp,$(MAP)) del /Q $(call wp,$(MAP))"
else
$(OBJ):
	mkdir -p "$@"
clean:
	$(RM) $(ELF) $(BIN) $(MAP) $(OBJECTS) $(OBJECTS:.o=.d)
endif
$(OBJ)/startup.o: Core/Startup/startup.S Makefile | $(OBJ)
	"$(CROSS_COMPILE)gcc" $(ARCH) -g -MMD -MP -c $< -o $@
$(OBJ)/%.o: Core/Src/%.c Makefile | $(OBJ)
	"$(CROSS_COMPILE)gcc" $(ARCH) $(FLAGS) -MMD -MP -c $< -o $@
$(ELF): $(OBJECTS) $(LDS) Makefile
	"$(CROSS_COMPILE)gcc" $(ARCH) -nostdlib -T $(LDS) -Wl,--gc-sections,-z,noexecstack -Wl,-Map=$(MAP) $(OBJECTS) -Wl,--start-group -lm -lc_nano -lgcc -Wl,--end-group -o $@
$(BIN): $(ELF)
	"$(CROSS_COMPILE)objcopy" -O binary $< $@
-include $(OBJECTS:.o=.d)
