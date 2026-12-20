/*
 * QuickTest input. Ported from TegraExplorer's source/hid/hid.c.
 */

#include <bdk.h>
#include <input/joycon.h>
#include <utils/btn.h>

#include "hid.h"

#define STICK_DEADZONE 500

static Input_t inputs = {0};
static const jc_gamepad_rpt_t *last_pad = NULL;
static u16 lbase_x = 0, lbase_y = 0, rbase_x = 0, rbase_y = 0;

void hidInit(void)
{
	jc_init_hw();
}

Input_t *hidRead(void)
{
	jc_gamepad_rpt_t *controller = joycon_poll();
	last_pad = controller;

	inputs.buttons = 0;
	u8 left_connected  = 0;
	u8 right_connected = 0;

	if (controller)
	{
		// Home reboots. Capture does nothing in stage2.
		if (controller->home)
			power_set_state(POWER_OFF_REBOOT);

		inputs.buttons = controller->buttons;
		left_connected  = controller->conn_l;
		right_connected = controller->conn_r;
	}

	u8 btn = btn_read();
	inputs.volp  = (btn & BTN_VOL_UP)   ? 1 : 0;
	inputs.volm  = (btn & BTN_VOL_DOWN) ? 1 : 0;
	inputs.power = (btn & BTN_POWER)    ? 1 : 0;

	if (left_connected)
	{
		// Re-center the stick on L3 or when the base is unset.
		if ((lbase_x == 0 || lbase_y == 0) || controller->l3)
		{
			lbase_x = controller->lstick_x;
			lbase_y = controller->lstick_y;
		}

		// The Switch Lite (Sio) left stick is upside down, so flip its vertical axis there only.
		bool stick_up   = controller->lstick_y > lbase_y + STICK_DEADZONE;
		bool stick_down = controller->lstick_y < lbase_y - STICK_DEADZONE;
		if (controller->sio_mode)
		{
			bool t = stick_up;
			stick_up   = stick_down;
			stick_down = t;
		}

		inputs.up   = (controller->up || inputs.volp || stick_up) ? 1 : 0;
		inputs.down = (controller->down || inputs.volm || stick_down) ? 1 : 0;
		inputs.left  = (controller->left || (controller->lstick_x < lbase_x - STICK_DEADZONE)) ? 1 : 0;
		inputs.right = (controller->right || (controller->lstick_x > lbase_x + STICK_DEADZONE)) ? 1 : 0;
	}
	else
	{
		inputs.up   = inputs.volp;
		inputs.down = inputs.volm;
	}

	if (right_connected)
	{
		if ((rbase_x == 0 || rbase_y == 0) || controller->r3)
		{
			rbase_x = controller->rstick_x;
			rbase_y = controller->rstick_y;
		}

		inputs.rUp    = (controller->rstick_y > rbase_y + STICK_DEADZONE) ? 1 : 0;
		inputs.rDown  = (controller->rstick_y < rbase_y - STICK_DEADZONE) ? 1 : 0;
		inputs.rLeft  = (controller->rstick_x < rbase_x - STICK_DEADZONE) ? 1 : 0;
		inputs.rRight = (controller->rstick_x > rbase_x + STICK_DEADZONE) ? 1 : 0;
	}

	// Power acts as A, same as TegraExplorer.
	inputs.a = inputs.a || inputs.power;

	return &inputs;
}

const jc_gamepad_rpt_t *hidPad(void)
{
	return last_pad;
}
