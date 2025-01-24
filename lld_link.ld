/* Copyright lowRISC contributors.
   Licensed under the Apache License, Version 2.0, see LICENSE for details.
   SPDX-License-Identifier: Apache-2.0 */

OUTPUT_ARCH(riscv)

MEMORY
{
    /* 60 KiB should be enough for anybody... */
    rom         : ORIGIN = 0x00000000, LENGTH = 0x10000 /* 64 KiB  */
    ram         : ORIGIN = 0x00100000, LENGTH = 0xE000 /* 56 KiB */
    stack       : ORIGIN = 0x0010E000, LENGTH = 0x2000 /* 8 KiB */
}

/* Stack information variables */
_min_stack      = 0x1000;   /* 4K - minimum stack space to reserve */
_stack_len     = LENGTH(stack);
_stack_start   = ORIGIN(stack) + LENGTH(stack);

_entry_point = _vectors_start + 0x80;
ENTRY(_entry_point)
PROG_FUNC = 0x100;
STATUS_LOAD = 0x00100010;
VECTOR_PROGRAM_OFFSET = 0x1000;


SECTIONS
{

    .text_management : {
        . = ALIGN(4);

		_vectors_start = .;
        KEEP(*(.vectors))
		_vectors_end = .;

        *management_core.o(.text)
        *management_core.o(.text.*)
    }  > rom

    .text_vector  : { KEEP(*vector_program.o(.text)) } >ram
    load_start_text_vector = LOADADDR (.text_vector);
    load_size_text_vector = SIZEOF (.text_vector);

    .rodata : {
        . = ALIGN(4);
        *(.rodata);
    } > ram

    .data : {
        . = ALIGN(4);
        *(.data);
    } > ram

    .bss :
    {
        . = ALIGN(4);
        _bss_start = .;
        /* Small BSS before large BSS */
        *(.bss)
        *(COMMON)
        _bss_end = .;
        . = ALIGN(4);
    } > ram

    /* ensure there is enough room for stack */
    .stack (NOLOAD): {
        . = ALIGN(4);
        . = . + _min_stack ;
        . = ALIGN(4);
        stack = . ;
        _stack = . ;
    } > stack
}

