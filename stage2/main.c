/*
 * QuickTest stage2 (BPMP payload).
 *
 * Loaded by stage1 into DRAM and run on the BPMP.
 * Draws a landscape console with a menu. The menu is generated from stage2/menu.json.
 * Navigate with the Joy-Con sticks, D-pad, or volume keys. A (or Power) selects, B backs out.
 * Home reboots.
 */

#include <bdk.h>
#include <mem/mariko_mtc.h>

#include "gfx/gfx.h"
#include "hid.h"
#include "menu.h"
#include "menu_actions.h"
#include "menu_gen.h"

#define MARIKO (hw_get_chip_id() == GP_HIDREV_MAJOR_T210B01)
#define ERISTA (hw_get_chip_id() == GP_HIDREV_MAJOR_T210)
#define PERIODIC_TRAIN_INTERVAL_MS 100

// Pause between input polls. Idle polling is much faster than the Sio can answer.
#define INPUT_POLL_MS 5

// Console rows are 16px tall (2x font). The input view sits below the menu status line.
#define ROW_H        16
#define INPUT_ROW    (MENU_STATUS_ROW + 2)

/* globals */
minerva_str_t minerva;

__attribute__((noreturn)) void _shutdown_console(void) {
	hw_deinit(false);
	power_set_state(POWER_OFF);

	// spin loop, unreachable past this
	while(true)
		;

}

// Fixed-width lines, so they overwrite themselves with no leftover characters.
static void _draw_input_view(const Input_t *in) {
	const jc_gamepad_rpt_t *pad = hidPad();

	gfx_con_setpos(0, INPUT_ROW * ROW_H);
	gfx_printf("buttons: 0x%08X                ", in->buttons);
	gfx_con_setpos(0, (INPUT_ROW + 1) * ROW_H);
	if (!pad)
		gfx_printf("pad: driver not initialised          ");
	else
		gfx_printf("pad: %s  L:%d  R:%d                  ",
			pad->sio_mode ? "Lite" : "JC  ", pad->conn_l, pad->conn_r);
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

	hidInit();
	menu_open(menu_root);

	u32 last_time = get_tmr_ms();
	// main loop
	for(;;) {
		// periodic training must be a priority here
		u32 time = get_tmr_ms();
		if(time >= (last_time + PERIODIC_TRAIN_INTERVAL_MS)) {
			last_time = time;
			if(MARIKO) {
				MarikoPeriodicTraining();
			} else {
				minerva_periodic_training();
			}
		}

		// ok now we are out of the mandatory stuff

		Input_t *in = hidRead();
		menu_update(in);

		if (menu_actions_input_view())
			_draw_input_view(in);

		msleep(INPUT_POLL_MS);
	}

}
