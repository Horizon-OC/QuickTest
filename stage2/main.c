/*
 * QuickTest stage2 (BPMP payload).
 *
 * Loaded by stage1 to IRAM 0x40020000 and run on the BPMP.
 * For now it only prints "Hello world" to the gfx console.
 */

#include <bdk.h>
#include <mem/mariko_mtc.h>

#include "gfx/gfx.h"

#define MARIKO (hw_get_chip_id() == GP_HIDREV_MAJOR_T210B01)
#define ERISTA (hw_get_chip_id() == GP_HIDREV_MAJOR_T210)
#define PERIODIC_TRAIN_INTERVAL_MS 100

/* globals */
minerva_str_t minerva;

__attribute__((noreturn)) void _shutdown_console(void) {
	hw_deinit(false);
	power_set_state(POWER_OFF);

	// spin loop, unreachable past this
	while(true)
		;
	
}

void payload_main(void) {
	if(MARIKO) {
		bool trained;
		MarikoTrainMemory(&trained);
	} else {
		minerva_init(&minerva);
		// train to 1600mhz. NO OC on Erista
		minerva_change_freq(FREQ_1600);
	}
	display_init();
	u32 *fb = display_init_window_a_pitch();
	gfx_init_ctxt(fb, 720, 1280, 720);
	gfx_con_init();
	display_backlight_pwm_init();
	display_backlight_brightness(100, 1000);

	gfx_clear_grey(0x1B);
	gfx_con_setpos(0, 0);

	gfx_printf("%QuickTest%k\n\n", TXT_CLR_GREENISH, TXT_CLR_DEFAULT);
	u32 last_time = get_tmr_ms();
	// main loop
	for(;;) {
		// periodic training must be a priority here
		u32 time = get_tmr_ms();
		if(time >= (last_time + PERIODIC_TRAIN_INTERVAL_MS)) {
			if(MARIKO) {
				MarikoPeriodicTraining();
			} else {
				minerva_periodic_training();
			}
		}

		// ok now we are out of the mandatory stuff
	}

}
