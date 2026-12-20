/*
 * stage2 link script. Stage1 streams this image into DRAM at 0xC0000000 and
 * jumps to it. It runs on the BPMP from DRAM, which the BPMP MMU maps as executable.
 * Size is capped at 256 MiB by stage1.
 */

ENTRY(_start)

SECTIONS
{
	. = 0xC0000000;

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

ASSERT(__bss_end <= 0xD0000000, "stage2 does not fit in DRAM 0xC0000000-0xD0000000");
