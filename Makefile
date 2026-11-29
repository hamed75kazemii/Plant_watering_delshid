# Standalone alternative to the existing STM32CubeIDE managed build.
# Override CROSS_COMPILE with the full toolchain prefix if it is not on PATH.
CROSS_COMPILE ?= arm-none-eabi-
BUILD_DIR ?= build/debug
OPT ?= -Og
DEBUG_FLAGS ?= -g3

CC := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
SIZE := $(CROSS_COMPILE)size
TARGET := $(BUILD_DIR)/Plant_watering_delshid
LINKER_SCRIPT := STM32F103C8TX_FLASH.ld
C_SOURCES := $(wildcard Src/*.c)
ASM_SOURCES := $(wildcard Startup/*.s)
OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES)) \
           $(patsubst %.s,$(BUILD_DIR)/%.o,$(ASM_SOURCES))
CPU_FLAGS := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
CPPFLAGS := -IInc -IDrivers/CMSIS/Include \
            -IDrivers/CMSIS/Device/ST/STM32F1xx/Include \
            -DSTM32 -DSTM32F1 -DSTM32F103xB -DUSER_VECT_TAB_ADDRESS
CFLAGS := $(CPU_FLAGS) -std=c11 $(OPT) $(DEBUG_FLAGS) -Wall -Wextra \
          -ffunction-sections -fdata-sections -fno-common -MMD -MP
ASFLAGS := $(CPU_FLAGS) $(DEBUG_FLAGS) -x assembler-with-cpp -MMD -MP
LDFLAGS := $(CPU_FLAGS) --specs=nano.specs --specs=nosys.specs \
           -T$(LINKER_SCRIPT) -Wl,--gc-sections,-Map=$(TARGET).map \
           -Wl,--print-memory-usage
LDLIBS := -Wl,--start-group -lc -lm -Wl,--end-group

.PHONY: all release test clean
all: $(TARGET).elf $(TARGET).hex $(TARGET).bin

$(TARGET).elf: $(OBJECTS) $(LINKER_SCRIPT)
	"$(CC)" $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o "$@"
	"$(SIZE)" "$@"

$(BUILD_DIR)/%.o: %.c
	@mkdir -p "$(@D)"
	"$(CC)" $(CPPFLAGS) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/%.o: %.s
	@mkdir -p "$(@D)"
	"$(CC)" $(CPPFLAGS) $(ASFLAGS) -c "$<" -o "$@"

$(TARGET).hex: $(TARGET).elf
	"$(OBJCOPY)" -O ihex "$<" "$@"

$(TARGET).bin: $(TARGET).elf
	"$(OBJCOPY)" -O binary "$<" "$@"

release:
	$(MAKE) BUILD_DIR=build/release OPT=-Os DEBUG_FLAGS= all

test:
	sh Tests/run_tests.sh

clean:
	rm -rf build

-include $(OBJECTS:.o=.d)
