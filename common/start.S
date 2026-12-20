/*
 * QuickTest BPMP entry point (ARM7TDMI, ARMv4T).
 *
 * Shared by stage1 and stage2. The launcher jumps to the first byte of the
 * image, so this must be the first code in the linked binary (see link.ld).
 */

.section .text._start
.arm

.extern _irq_setup
.type _irq_setup, %function

.extern payload_main
.type payload_main, %function

.globl _start
.type _start, %function
_start:
	/* SYS stack top, same as the hekate IPL uses. */
	LDR   SP, =0x4003FF00

	/* Zero .bss. Linker symbols are provided by each stage's link.ld. */
	LDR   R0, =__bss_start
	LDR   R1, =__bss_end
	MOV   R2, #0
1:
	CMP   R0, R1
	STRLO R2, [R0], #4
	BLO   1b

	/*
	 * Interrupt/exception vectors and stacks from bdk. _irq_setup ends by
	 * branching to ipl_main, which below tail-calls payload_main.
	 */
	BL    _irq_setup

	/* Not reached. Spin if it ever is. */
2:
	B     2b

/* bdk's _irq_setup expects an ipl_main symbol. For QuickTest it is payload_main. */
.globl ipl_main
.type ipl_main, %function
ipl_main:
	B     payload_main

.ltorg
