/* SPDX-License-Identifier: Apache-2.0 */

OUTPUT_ARCH(riscv)
ENTRY(openlisa_vector_base)

MEMORY
{
	FLASH (rx)  : ORIGIN = @OPENLISA_FLASH_BASE@, LENGTH = @OPENLISA_FLASH_SIZE@
	RAM   (rwx) : ORIGIN = @OPENLISA_RAM_BASE@, LENGTH = @OPENLISA_RAM_SIZE@
}

SECTIONS
{
	. = ORIGIN(FLASH);

	.text : ALIGN(4)
	{
		KEEP(*(.openlisa_boot_header))
		KEEP(*(.init))
		*(.text*)
		*(.rodata*)
	} > FLASH

	.data : ALIGN(4)
	{
		__data_start = .;
		*(.sdata*)
		*(.data*)
		__data_end = .;
	} > RAM AT > FLASH
	__data_load_start = LOADADDR(.data);

	.bss (NOLOAD) : ALIGN(4)
	{
		__bss_start = .;
		*(.sbss*)
		*(.bss*)
		*(COMMON)
		__bss_end = .;
	} > RAM

	PROVIDE(__global_pointer$ = __data_start + 0x800);
	PROVIDE(__stack_top = ORIGIN(RAM) + LENGTH(RAM));
	PROVIDE(__stack_size = @OPENLISA_STACK_SIZE@);

	/DISCARD/ :
	{
		*(.comment)
		*(.riscv.attributes)
	}
}
