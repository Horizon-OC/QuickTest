/*
 * QuickTest stage1 (BPMP payload).
 *
 * Runs on the BPMP from IRAM 0x40010000, launched from bootloader/payloads.
 * Streams stage2 from sdmc:/config/horizon-oc/quicktest.bin straight into DRAM
 * at STAGE2_LOAD_ADDR and jumps to it. Stage2 still runs on the BPMP.
 */

#include <string.h>

#include <bdk.h>
#include <libs/fatfs/ff.h>
#include "gfx/gfx.h"

#define STAGE2_PATH       "config/horizon-oc/quicktest.bin"

// Free DRAM that hekate reserves for payloads.
#define STAGE2_LOAD_ADDR  0xC0000000
#define STAGE2_MAX_SIZE   SZ_256M

// Read granularity when streaming stage2 into DRAM.
#define STAGE2_CHUNK_SZ   SZ_1M

// Show an error on screen for a few seconds, then reboot.
static void _fatal(const char *msg)
{
	display_init();
	u32 *fb = display_init_window_a_pitch();
	gfx_init_ctxt(fb, 720, 1280, 720);
	gfx_con_init();
	display_backlight_pwm_init();
	display_backlight_brightness(100, 1000);

	gfx_clear_grey(0x1B);
	gfx_con_setpos(0, 0);
	gfx_printf("%kQuickTest stage1: %s%k\n", TXT_CLR_ERROR, msg, TXT_CLR_DEFAULT);

	msleep(5000);
	power_set_state(POWER_OFF_REBOOT);
}

// Stream the whole stage2 file into DRAM. Returns its size in bytes.
static u32 _load_stage2(void)
{
	FIL fp;
	if (f_open(&fp, STAGE2_PATH, FA_READ) != FR_OK)
		_fatal("missing sdmc:/" STAGE2_PATH);

	u32 size = f_size(&fp);
	if (!size)
	{
		f_close(&fp);
		_fatal("stage2 file is empty.");
	}

	if (size > STAGE2_MAX_SIZE)
	{
		f_close(&fp);
		_fatal("stage2 is larger than 256 MiB.");
	}

	u8 *dst = (u8 *)STAGE2_LOAD_ADDR;
	u32 remaining = size;
	while (remaining)
	{
		UINT chunk = remaining > STAGE2_CHUNK_SZ ? STAGE2_CHUNK_SZ : remaining;
		UINT rd = 0;
		if (f_read(&fp, dst, chunk, &rd) != FR_OK || rd != chunk)
		{
			f_close(&fp);
			_fatal("stage2 read from SD failed.");
		}
		dst       += rd;
		remaining -= rd;
	}

	f_close(&fp);

	return size;
}

void payload_main(void)
{
	hw_deinit(false);
	hw_init();
	heap_init((void *)IPL_HEAP_START);

	if (sd_mount())
		_fatal("SD card mount failed.");

	_load_stage2();
	sd_end();

	// SD DMA writes bypass the BPMP cache. Invalidate it so instruction fetches see the new code.
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_INVALID_WAY, false);

	// Jump to stage2. Its first byte is ARM code, so bit 0 of the address stays clear.
	void (*stage2_entry)(void) = (void (*)(void))STAGE2_LOAD_ADDR;
	stage2_entry();

	// stage2 is not expected to return.
	while (1)
		;
}
