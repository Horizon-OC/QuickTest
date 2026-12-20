/*
 * QuickTest input: Joy-Con, Joy-Con Lite / Switch Lite pad and hardware buttons.
 * Ported from TegraExplorer's source/hid/hid.h.
 */
#pragma once

#include <utils/types.h>
#include <input/joycon.h>

// Bit positions match the Input_t bitfields below.
#define JoyY       BIT(0)
#define JoyX       BIT(1)
#define JoyB       BIT(2)
#define JoyA       BIT(3)
#define JoyPlus    BIT(9)
#define JoyMinus   BIT(8)
#define JoyHome    BIT(12)
#define JoyLDown   BIT(16)
#define JoyLUp     BIT(17)
#define JoyLRight  BIT(18)
#define JoyLLeft   BIT(19)
#define BtnPow     BIT(24)
#define BtnVolP    BIT(25)
#define BtnVolM    BIT(26)
#define JoyRDown   BIT(27)
#define JoyRUp     BIT(28)
#define JoyRRight  BIT(29)
#define JoyRLeft   BIT(30)

typedef struct _inputs {
	union {
		struct {
			// Joy-Con (R).
			u32 y:1;
			u32 x:1;
			u32 b:1;
			u32 a:1;
			u32 sr_r:1;
			u32 sl_r:1;
			u32 r:1;
			u32 zr:1;

			// Shared.
			u32 minus:1;
			u32 plus:1;
			u32 r3:1;
			u32 l3:1;
			u32 home:1;
			u32 cap:1;
			u32 pad:1;
			u32 wired:1;

			// Joy-Con (L).
			u32 down:1;
			u32 up:1;
			u32 right:1;
			u32 left:1;
			u32 sr_l:1;
			u32 sl_l:1;
			u32 l:1;
			u32 zl:1;

			u32 power:1;
			u32 volp:1;
			u32 volm:1;

			u32 rDown:1;
			u32 rUp:1;
			u32 rRight:1;
			u32 rLeft:1;
		};
		u32 buttons;
	};
} Input_t;

void hidInit(void);
// Polls the pads once and returns the current state. Stick directions are folded into up/down/left/right.
Input_t *hidRead(void);
// Last report from joycon_poll, or NULL if the pad driver is not initialised.
const jc_gamepad_rpt_t *hidPad(void);
