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
# ELF loader (used by ianos) and Mariko memory training (used by stage2).
COMMON_OBJS += elfload elfreloc_arm mariko_mtc mariko_mtc_oc mtc_uncompress

STAGE1_OBJS := main
STAGE2_OBJS := main

COMMON_OBJS := $(addprefix $(BUILDDIR)/common/, $(addsuffix .o, $(COMMON_OBJS)))
STAGE1_OBJS := $(addprefix $(BUILDDIR)/stage1/, $(addsuffix .o, $(STAGE1_OBJS)))
STAGE2_OBJS := $(addprefix $(BUILDDIR)/stage2/, $(addsuffix .o, $(STAGE2_OBJS)))

# The payload entry (start.o) comes from common/ and goes first.
START_OBJ := $(BUILDDIR)/common/start.o

ARCH := -march=armv4t -mtune=arm7tdmi -mthumb -mthumb-interwork
WARNINGS := -Wall -Wsign-compare -Wtype-limits -Wno-array-bounds -Wno-stringop-overread -Wno-stringop-overflow
CUSTOMDEFINES := -DBDK_MALLOC_NO_DEFRAG -DGFX_INC=$(GFX_INC) -DFFCFG_INC=$(FFCFG_INC)
CFLAGS  := $(ARCH) $(WARNINGS) -O2 -g -gdwarf-4 -nostdlib -ffunction-sections -fdata-sections \
           -fomit-frame-pointer -fno-inline -std=gnu23 $(CUSTOMDEFINES) -I. -I./$(BDKDIR)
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

$(BUILDDIR)/common $(BUILDDIR)/stage1 $(BUILDDIR)/stage2:
	@mkdir -p $@

clean:
	@rm -rf $(BUILDDIR)

-include $(wildcard $(BUILDDIR)/*/*.d)
