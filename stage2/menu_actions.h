/*
 * Helpers the main loop needs from the action implementations.
 * The action functions themselves are declared in the generated menu_gen.h.
 */
#pragma once

#include <utils/types.h>

// True while the "Show input state" view is enabled.
bool menu_actions_input_view(void);
