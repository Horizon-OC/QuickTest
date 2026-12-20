/*
 * stage1 link script. Linked to run from BPMP IRAM at 0x40010000, which is where
 * the hekate payload launcher copies and jumps to a payload on the BPMP.
 *
 * IRAM map while stage1 runs:
 *   0x40010000 - 0x40020000  stage1 (this image, must stay below 64 KiB)
 *   0x4003FF00               SYS stack top
 * Stage2 is not in IRAM. Stage1 streams it into DRAM at 0xC0000000.
 */

ENTRY(_start)

SECTIONS
{
	. = 0x40010000;

	.text : {
		KEEP(*(.text._start));
		*(.text*);
	}

	.rodata : {
		*(.rodata*);
	}

	.data : {
		*(.data*);
	}

	. = ALIGN(4);
	__bss_start = .;
	.bss : {
		*(COMMON);
		*(.bss*);
	}
	. = ALIGN(4);
	__bss_end = .;

	/DISCARD/ : {
		*(.ARM.exidx*);
		*(.ARM.extab*);
		*(.comment);
		*(.note*);
	}

}

ASSERT(__bss_end <= 0x40020000, "stage1 does not fit in 0x40010000-0x40020000");
