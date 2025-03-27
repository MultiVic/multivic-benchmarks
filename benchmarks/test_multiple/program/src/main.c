#include <riscv_vector.h>
#include <stdint.h>
#include <common.h>


volatile struct VicunaStatus* const test = (void*) (0x100000 + STATUS0_OFFSET);
volatile int CALCULATION_RESULT;
void testfn() {
    CALCULATION_RESULT+=ADDITION_VALUE;
}

EntryFunction entry() {
    testfn();


    test->vector_status=1;
    return 0;
}


