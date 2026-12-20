/*
 * Action implementations for the menu in stage2/menu.json.
 * Each function's signature comes from menu_gen.h, which the generator writes from the JSON.
 * Add a function here, then reference it from menu.json with "action".
 */

#include <bdk.h>
#include "menu_gen.h"
#include "menu.h"
#include "menu_actions.h"

#define STATUS_MAX 96

static bool input_view = false;
static bool upper = false;
static char status_buf[STATUS_MAX];

static char _case(char c)
{
	if (upper && c >= 'a' && c <= 'z')
		return c - 'a' + 'A';
	return c;
}

// Copy text into the status buffer and show it.
static void _status_copy(const char *text, u32 times)
{
	u32 n = 0;

	for (u32 t = 0; t < times; t++)
	{
		if (t && n < STATUS_MAX - 1)
			status_buf[n++] = ' ';
		for (u32 i = 0; text[i] && n < STATUS_MAX - 1; i++)
			status_buf[n++] = _case(text[i]);
	}
	status_buf[n] = 0;

	menu_set_status(status_buf);
}

bool menu_actions_input_view(void)
{
	return input_view;
}

void status_set(const char *arg0)
{
	_status_copy(arg0, 1);
}

void status_repeat(const char *arg0, int arg1)
{
	if (arg1 < 1)
		arg1 = 1;
	if (arg1 > 8)
		arg1 = 8;
	_status_copy(arg0, (u32)arg1);
}

void status_upper(bool arg0)
{
	upper = arg0;
}

void status_clear(void)
{
	status_buf[0] = 0;
	menu_set_status(NULL);
}

void input_view_toggle(void)
{
	input_view = !input_view;
}

void reboot(void)
{
	power_set_state(POWER_OFF_REBOOT);
}

void power_off(void)
{
	power_set_state(POWER_OFF);
}
