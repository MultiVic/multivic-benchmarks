#include <stdint.h>

#define STATUS0_OFFSET 0x100
typedef uint32_t (*EntryFunction)();

struct Status{
    EntryFunction entry_function;
    unsigned management_status: 2; 
    unsigned vector_status: 2;

};
