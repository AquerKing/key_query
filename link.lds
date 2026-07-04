ENTRY(_start)

SECTIONS
{
	. = 0x50000000;

	.text : {
		KEEP(*(.text.boot))
		*(.text*)
		*(.rodata*)
	}

	. = ALIGN(4);
	.data : {
		*(.data*)
	}

	. = ALIGN(4);
	__bss_start__ = .;
	.bss (NOLOAD) : {
		*(.bss*)
		*(COMMON)
	}
	__bss_end__ = .;

	. = ALIGN(8);
	__svc_stack_top = 0x51000000;
	__irq_stack_top = 0x51001000;
}
