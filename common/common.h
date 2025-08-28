// Copyright (c) 2025 Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>

#define STATUS0_OFFSET 0x100

typedef uint32_t (*EntryFunction)();

struct VicunaStatus {
  EntryFunction entry_function;
  unsigned management_status : 1;
  unsigned vector_status : 1;
};

#endif // COMMON_H
