// Copyright (c) 2025 Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include <riscv_vector.h>
#include <stdint.h>
#include "../../common/common.h"

volatile struct VicunaStatus* const status = (void*) (0x100000 + STATUS0_OFFSET);

int main(void) {
  while (1) {
        if(status->management_status!=0){
            status->management_status=0;
            status->entry_function();
            // make sure that entry function is called before status is set
            __sync_synchronize();
            status->vector_status=1;
        }
  }
}
