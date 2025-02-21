#include <riscv_vector.h>
#include <stdint.h>
#include "../../common/common.h"


volatile struct Status* const test = (void*) (0x100000 + STATUS0_OFFSET);

void testfn() {
}

void test2fn() {
    testfn();
}
EntryFunction entry() {
    test->vector_status=2;
    testfn();
    test2fn();
    return 0;
}


