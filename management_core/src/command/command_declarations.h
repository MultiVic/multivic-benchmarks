// Copyright (c) 2025 Maximilian Kirschner, Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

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
    RANDOM_DMA_FILL,
    BLOCK_MEM, // New command type for block memory transfer
    MAT_MUL_MANAGEMENT // New command type for matrix multiplication management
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

typedef struct {
    uint32_t source_address; // Start address of the source block
    uint32_t target_address; // Start address of the target block
    uint32_t row_size_bytes; // Size of each row to transfer
    uint32_t num_rows;       // Number of rows to transfer
    uint32_t source_stride;  // Bytes between start of consecutive source rows
    uint32_t target_stride;  // Bytes between start of consecutive target rows
    uint8_t source_bus;      // 0 => ram, 1 => crossbar
    uint8_t target_bus;      // 0 => ram, 1 => crossbar
} BlockMemCommand;

typedef struct {
    uint32_t matrix_size;
    uint32_t block_width;
    uint32_t num_cores;
    uint32_t matrix_a_mm; // Base address of matrix A in main memory
    uint32_t matrix_b_mm; // Base address of matrix B in main memory
    uint32_t matrix_c_mm; // Base address of matrix C in main memory
    uint32_t row_a1_offset; // Offset for buffer row_a1 in core L1
    uint32_t row_a2_offset; // Offset for buffer row_a2 in core L1
    uint32_t block_b_offset; // Offset for buffer block_b in core L1
    uint32_t row_c1_offset; // Offset for buffer row_c1 in core L1
    uint32_t row_c2_offset; // Offset for buffer row_c2 in core L1
    uint32_t entry_function_offset; // Relative offset for the entry function
} MatMulManagementCommand;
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
    BlockMemCommand* block_mem; // Pointer for the new command
    MatMulManagementCommand* mat_mul; // Pointer for the matrix multiplication command
} CommandUnion;

typedef struct {
    CommandType type;
    CommandUnion command;
} Command;

#endif // COMMAND_DECLARATIONS_H
