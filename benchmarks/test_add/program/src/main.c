#include <riscv_vector.h>
#include <stdint.h>
#include <common.h>


volatile struct VicunaStatus* const test = (void*) (0x100000 + STATUS0_OFFSET);

EntryFunction entry() {
    test->vector_status=1;
    return 0;
}


