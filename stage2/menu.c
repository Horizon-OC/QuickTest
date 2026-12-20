/*
 * QuickTest menu runtime: navigation, submenu stack and drawing.
 */

#include <bdk.h>
#include "gfx/gfx.h"

#include "menu.h"

#define ROW_H         16
#define TITLE_ROW      0
#define MENU_MAX_DEPTH 8

typedef struct {
	const menu_t *m;
	u32 sel;
} menu_frame_t;

static menu_frame_t stack[MENU_MAX_DEPTH];
static u32 depth = 0;
static bool dirty = false;
static bool primed = false;
static u32 prev_buttons = 0;
static const char *status = NULL;

static void _draw(void)
{
	const menu_frame_t *f = &stack[depth - 1];

	gfx_clear_grey(0x1B);

	gfx_con_setpos(0, TITLE_ROW * ROW_H);
	gfx_printf("%k%s%k\n\n", TXT_CLR_GREENISH, f->m->title, TXT_CLR_DEFAULT);

	for (u32 i = 0; i < f->m->count; i++)
	{
		const char *label = f->m->items[i].label;
		if (i == f->sel)
			gfx_printf("%k> %s%k\n", TXT_CLR_GREENISH, label, TXT_CLR_DEFAULT);
		else
			gfx_printf("  %s\n", label);
	}

	gfx_con_setpos(0, MENU_HINT_ROW * ROW_H);
	gfx_printf("%kUp/Down move   A select   B back%k", TXT_CLR_GREY, TXT_CLR_DEFAULT);

	gfx_con_setpos(0, MENU_STATUS_ROW * ROW_H);
	if (status)
		gfx_printf("%s", status);
}

void menu_open(const menu_t *root)
{
	depth = 1;
	stack[0].m = root;
	stack[0].sel = 0;
	dirty = true;
	primed = false;
}

void menu_set_status(const char *text)
{
	status = text;
	dirty = true;
}

void menu_update(const Input_t *in)
{
	if (!depth)
		return;

	// Ignore buttons that are already held when the menu opens.
	if (!primed)
	{
		prev_buttons = in->buttons;
		primed = true;
	}

	u32 pressed = in->buttons & ~prev_buttons;
	prev_buttons = in->buttons;

	menu_frame_t *f = &stack[depth - 1];
	const menu_t *m = f->m;

	if (pressed & (JoyLUp | JoyRUp))
	{
		f->sel = (f->sel + m->count - 1) % m->count;
		dirty = true;
	}
	if (pressed & (JoyLDown | JoyRDown))
	{
		f->sel = (f->sel + 1) % m->count;
		dirty = true;
	}
	if (pressed & JoyB)
	{
		if (depth > 1)
		{
			depth--;
			dirty = true;
		}
	}
	if (pressed & JoyA)
	{
		const menu_item_t *item = &m->items[f->sel];

		if (item->submenu)
		{
			if (depth < MENU_MAX_DEPTH)
			{
				stack[depth].m = item->submenu;
				stack[depth].sel = 0;
				depth++;
			}
		}
		else if (item->fn)
		{
			item->fn();
		}
		dirty = true;
	}

	if (dirty)
	{
		_draw();
		dirty = false;
	}
}
