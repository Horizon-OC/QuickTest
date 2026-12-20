ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

################################################################################

PREFIX  := $(DEVKITARM)/bin/arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy

BUILDDIR := build
BDKDIR   := bdk
GFX_INC   := '"../gfx/gfx.h"'
FFCFG_INC := '"../fatfs/ffconf.h"'

VPATH := common stage1 stage2 gfx fatfs $(dir $(wildcard $(BDKDIR)/)) $(dir $(wildcard $(BDKDIR)/*/)) $(dir $(wildcard $(BDKDIR)/*/*/))

################################################################################

# Shared by both stages. Only what the stages use is listed. The linker drops the rest.
COMMON_OBJS := start gfx diskio
# bdk top level and SoC/hardware.
COMMON_OBJS += exception_handlers
COMMON_OBJS += bpmp clock timer irq uart i2c pinmux gpio pmc fuse kfuse \
               sdram minerva mc smmu di se tsec sdmmc sdmmc_driver emmc sd \
               bq24193 max17050 max7762x max77620-rtc hw_init \
               btn dirlist ianos ini util heap
# Compression and FAT.
COMMON_OBJS += lz lz4 blz ff ffunicode ffsystem
# Joy-Con / Lite pad input (used by stage2 menu).
COMMON_OBJS += joycon regulator_5v
# ELF loader (used by ianos) and Mariko memory training (used by stage2).
COMMON_OBJS += elfload elfreloc_arm mariko_mtc mariko_mtc_oc mtc_uncompress

STAGE1_OBJS := main
STAGE2_OBJS := main hid menu menu_actions menu_gen

COMMON_OBJS := $(addprefix $(BUILDDIR)/common/, $(addsuffix .o, $(COMMON_OBJS)))
STAGE1_OBJS := $(addprefix $(BUILDDIR)/stage1/, $(addsuffix .o, $(STAGE1_OBJS)))
STAGE2_OBJS := $(addprefix $(BUILDDIR)/stage2/, $(addsuffix .o, $(STAGE2_OBJS)))

# The payload entry (start.o) comes from common/ and goes first.
START_OBJ := $(BUILDDIR)/common/start.o

# Menu tree generated from stage2/menu.json by tools/gen_menu.py.
PYTHON    ?= python3
GEN_DIR   := $(BUILDDIR)/gen
MENU_JSON := stage2/menu.json
MENU_GEN  := tools/gen_menu.py

ARCH := -march=armv4t -mtune=arm7tdmi -mthumb -mthumb-interwork
WARNINGS := -Wall -Wsign-compare -Wtype-limits -Wno-array-bounds -Wno-stringop-overread -Wno-stringop-overflow
CUSTOMDEFINES := -DBDK_MALLOC_NO_DEFRAG -DGFX_INC=$(GFX_INC) -DFFCFG_INC=$(FFCFG_INC)
CFLAGS  := $(ARCH) $(WARNINGS) -O2 -g -gdwarf-4 -nostdlib -ffunction-sections -fdata-sections \
           -fomit-frame-pointer -fno-inline -std=gnu23 $(CUSTOMDEFINES) -I. -I./$(BDKDIR) -I./stage2 -I$(GEN_DIR)
LDFLAGS := $(ARCH) -nostartfiles -lgcc -Wl,--nmagic,--gc-sections

################################################################################

.PHONY: all clean

all: $(BUILDDIR)/quicktest_stage1.bin $(BUILDDIR)/quicktest_stage2.bin
	@echo "--------------------------------------"
	@echo "stage1: $$(wc -c < $(BUILDDIR)/quicktest_stage1.bin) bytes (limit 65536)"
	@echo "stage2: $$(wc -c < $(BUILDDIR)/quicktest_stage2.bin) bytes (loaded to DRAM 0xC0000000, max 256 MiB)"
	@echo "--------------------------------------"

$(BUILDDIR)/quicktest_stage1.bin: $(BUILDDIR)/stage1.elf
	@$(OBJCOPY) -S -O binary $< $@

$(BUILDDIR)/quicktest_stage2.bin: $(BUILDDIR)/stage2.elf
	@$(OBJCOPY) -S -O binary $< $@

$(BUILDDIR)/stage1.elf: $(START_OBJ) $(COMMON_OBJS) $(STAGE1_OBJS) stage1/link.ld
	@mkdir -p $(BUILDDIR)
	$(CC) $(LDFLAGS) -T stage1/link.ld $(START_OBJ) $(filter-out $(START_OBJ),$(COMMON_OBJS)) $(STAGE1_OBJS) -o $@

$(BUILDDIR)/stage2.elf: $(START_OBJ) $(COMMON_OBJS) $(STAGE2_OBJS) stage2/link.ld
	@mkdir -p $(BUILDDIR)
	$(CC) $(LDFLAGS) -T stage2/link.ld $(START_OBJ) $(filter-out $(START_OBJ),$(COMMON_OBJS)) $(STAGE2_OBJS) -o $@

$(BUILDDIR)/common/%.o: %.c | $(BUILDDIR)/common
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILDDIR)/common/%.o: %.S | $(BUILDDIR)/common
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILDDIR)/stage1/%.o: stage1/%.c | $(BUILDDIR)/stage1
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILDDIR)/stage2/%.o: stage2/%.c | $(BUILDDIR)/stage2
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Generated menu tree. One generator run writes both files.
$(GEN_DIR)/menu_gen.c $(GEN_DIR)/menu_gen.h: $(MENU_JSON) $(MENU_GEN) | $(GEN_DIR)
	$(PYTHON) $(MENU_GEN) $(MENU_JSON) $(GEN_DIR)

$(BUILDDIR)/stage2/menu_gen.o: $(GEN_DIR)/menu_gen.c | $(BUILDDIR)/stage2
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# These include the generated header, so it must exist before they compile.
$(BUILDDIR)/stage2/main.o $(BUILDDIR)/stage2/menu_actions.o: $(GEN_DIR)/menu_gen.h

$(BUILDDIR)/common $(BUILDDIR)/stage1 $(BUILDDIR)/stage2 $(GEN_DIR):
	@mkdir -p $@

clean:
	@rm -rf $(BUILDDIR)

-include $(wildcard $(BUILDDIR)/*/*.d)
