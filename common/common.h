#include <stdint.h>

//uint32_t STATUS_OFFSET = 0x100;

#define STATUS0_OFFSET 0x100
typedef uint32_t (*EntryFunction)();

struct Status{
    EntryFunction entry_function;
    unsigned management_status: 2; 
    unsigned vector_status: 2;

};
