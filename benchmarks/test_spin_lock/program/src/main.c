// Copyright (c) 2025 Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include <riscv_vector.h>
#include <stdint.h>
#include <common.h>


volatile struct VicunaStatus* const test = (void*) (0x100000 + STATUS0_OFFSET);

EntryFunction entry() {
    return 0;
}
