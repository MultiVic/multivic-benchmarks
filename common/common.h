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
