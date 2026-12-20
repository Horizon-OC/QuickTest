/*
 * QuickTest menu runtime. The menu tree itself is generated from stage2/menu.json
 * (see tools/gen_menu.py) into menu_gen.h / menu_gen.c.
 */
#pragma once

#include <utils/types.h>
#include "hid.h"

// Console rows (16px each). Items start at row 2 and must fit above the status row.
#define MENU_ITEMS_ROW   2
#define MENU_STATUS_ROW 16
#define MENU_HINT_ROW   14

typedef void (*menu_fn_t)(void);
typedef struct menu menu_t;

typedef struct menu_item {
	const char *label;
	menu_fn_t fn;           // Action to run, or NULL.
	const menu_t *submenu;  // Submenu to open, or NULL.
} menu_item_t;

struct menu {
	const char *title;
	const menu_item_t *items;
	u32 count;
};

// Opens a menu tree at its root. Call once before menu_update().
void menu_open(const menu_t *root);
// Handles one input poll and redraws when something changed.
void menu_update(const Input_t *in);
// Shows a status line under the items. Pass NULL to clear it. Text must stay valid until replaced.
void menu_set_status(const char *text);
