#ifndef COMMAND_DECLARATIONS_H
#define COMMAND_DECLARATIONS_H
#include <stdint.h>

typedef enum {
    WAIT,
    WAIT_TILL_DONE,
    MEM,
    RESET_TIMER,
    START_TIMER,
    STOP_TIMER,
    PRINT_TIMER,
    PRINT,
    RANDOM_DATA,
    PRINT_ARRAY,
    RANDOM_DMA_FILL
} CommandType;

// --- Begin Command Struct Declarations ---
typedef struct {
    unsigned jump_addrs : 32;
} StatusReadyCommand;

typedef struct {
    unsigned source_address : 32;
    unsigned target_address : 32;
    unsigned size : 32;
    // source-- 0 => ram, 1 => crossbar
    unsigned source_bus : 1;
    unsigned target_bus : 1;
} MemCommand;

typedef struct {
    unsigned duration : 32;
} WaitCommand;

typedef struct {
    unsigned core : 16;
    unsigned target_status : 1;
} WaitTillDoneCommand;

typedef struct {
    char *message;
} PrintCommand;

typedef struct {
    unsigned start: 32;
    unsigned size: 32;
} RandomDataCommand;

typedef struct {
    int8_t* array_ptr;
    unsigned size: 32;
    unsigned width: 32;  // Width of the matrix (elements per row)
} PrintArrayCommand;

typedef struct {
    uint32_t target_address; // Start address in main memory
    uint32_t total_size;     // Total size to fill in bytes
} RandomDmaFillCommand;
// --- End Command Struct Declarations ---

typedef union {
    StatusReadyCommand status_ready;
    MemCommand *mem;
    WaitCommand wait;
    WaitTillDoneCommand wait_till_done;
    PrintCommand* print;
    RandomDataCommand* random;
    PrintArrayCommand* print_array;
    RandomDmaFillCommand* random_dma_fill;
} CommandUnion;

typedef struct {
    CommandType type;
    CommandUnion command;
} Command;

#endif // COMMAND_DECLARATIONS_H
