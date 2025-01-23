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

SECTIONS
{

    .text_management 0x0 : {
        . = ALIGN(4);

		_vectors_start = .;
        KEEP(*(.vectors))
		_vectors_end = .;

        *management_core.o(.text)
        *management_core.o(.text.*)
    }  > rom

    .text_vector  : { KEEP(*vector_program.o(.text)) } >ram
    __load_start_text_vector = LOADADDR (.text_vector);

    /*.text 0x0: AT(0x0) {
        . = ALIGN(4);

		_vectors_start = .;
        KEEP(*(.vectors))
		_vectors_end = .;

        *management_core.o(.text)
        *management_core.o(.text.*)
    } > rom
    __load_start_text = LOADADDR (.text);
    __load_stop_text = LOADADDR (.text) + SIZEOF (.text);
    .text_vector  0x0 :  AT (0x10000000){ KEEP(*vector_program.o(.text)) } >ram
    __load_start_text_vector = LOADADDR (.text_vector);
    __load_stop_text_vector = LOADADDR (.text_vector);*/
    

    _vectors_start = .;

    /*OVERLAY 0x0 : AT (0x00200000)
    {
        .text0 { *vector_program.o(.text) } 
        .text1 {
        *(.vectors)
        *management_core.o(.text) }
    } > rom*/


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
    /* Rust dependency */
    _sbss = _bss_start;
    _ebss = _bss_end;

    /* ensure there is enough room for stack */
    .stack (NOLOAD): {
        . = ALIGN(4);
        . = . + _min_stack ;
        . = ALIGN(4);
        stack = . ;
        _stack = . ;
    } > stack
}

