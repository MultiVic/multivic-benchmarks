/* Copyright lowRISC contributors.
   Licensed under the Apache License, Version 2.0, see LICENSE for details.
   SPDX-License-Identifier: Apache-2.0 */

OUTPUT_ARCH(riscv)

MEMORY
{
    /* 60 KiB should be enough for anybody... */
    rom         : ORIGIN = 0x00001000, LENGTH = 0x10000 /* 64 KiB  */
}

_entry_point = 0x1000;
ENTRY(_entry_point)

SECTIONS
{
    .text : {
        *(.text)
        *(.text.*)
        . = ALIGN(4);
    }  > rom
}

