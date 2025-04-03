#include <riscv_vector.h>
#include <stdint.h>
#include <common.h>


volatile struct VicunaStatus* const status = (void*) (0x100000 + STATUS0_OFFSET);

#define LEN 256
const uintptr_t base_addr = 0x100000;
//uint8_t *data1 = (uint8_t*) (base_addr + STATUS0_OFFSET + sizeof(struct VicunaStatus));
//uint8_t *data2 = (uint8_t*) (base_addr + STATUS0_OFFSET + sizeof(struct VicunaStatus)+ LEN);

#define data1 0x100300
#define data2 0x100200
//uint32_t data1 = base_addr;
//uint32_t data2 = base_addr;

//uint32_t data1 = (base_addr + STATUS0_OFFSET + sizeof(struct VicunaStatus));
//uint32_t data2 = (base_addr + STATUS0_OFFSET + sizeof(struct VicunaStatus));
void addTogether(uint8_t arr1[], uint8_t arr2[], uint32_t len,uint8_t mul1, uint8_t mul2) {
    for(int i =0; i<len;i++) {
        arr1[i]= mul1 *(arr1[i]) + mul2*(arr2[i]);
    }
}

EntryFunction entry_final() {
    addTogether((uint8_t*)data1,(uint8_t*)data2,LEN,1,1);
    return 0;
}

EntryFunction entryV0_0() {
    addTogether((uint8_t*)data1,(uint8_t*)data2,LEN,1,2);
    return 0;
}

EntryFunction entryV0_1() {
    addTogether((uint8_t*)data1,(uint8_t*)data2,LEN,1,3);
    return 0;
}

EntryFunction entryV1_0() {
    addTogether((uint8_t*)data1,(uint8_t*)data2,LEN,4,5);
    return 0;
}

EntryFunction entryV1_1() {
    addTogether((uint8_t*)data1,(uint8_t*)data2,LEN,1,6);
    return 0;
}
