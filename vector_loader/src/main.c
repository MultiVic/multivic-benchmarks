#include <riscv_vector.h>
#include <stdint.h>
#include "../../common/common.h"

volatile struct VicunaStatus* const test = (void*) (0x100000 + STATUS0_OFFSET);
int main(void) {
  while (1) {
        if(test->vector_status==2){
            while(1){}
        }
        if(test->management_status!=0){
            test->vector_status=1;
            test->entry_function();
        }
  }

  return 0;
}
