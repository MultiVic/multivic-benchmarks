// Copyright lowRISC contributors (OpenTitan project).
// Portions Copyright (c) 2025 Maximilian Kirschner
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0

#ifndef DMA_H__
#define DMA_H__

#include <stddef.h>
#include "bitfield.h"

#define DMA_BASE 0x90001000

#define DMA_SRC_ADDR_LO_REG_OFFSET 0x10
#define DMA_SRC_ADDR_HI_REG_OFFSET 0x14
#define DMA_DST_ADDR_LO_REG_OFFSET 0x18
#define DMA_DST_ADDR_HI_REG_OFFSET 0x1C
#define DMA_ADDR_SPACE_ID_REG_OFFSET 0x20
#define DMA_ENABLED_MEMORY_RANGE_BASE_REG_OFFSET 0x24
#define DMA_ENABLED_MEMORY_RANGE_LIMIT_REG_OFFSET 0x28
#define DMA_RANGE_VALID_REG_OFFSET 0x2C
#define DMA_TOTAL_DATA_SIZE_REG_OFFSET 0x38
#define DMA_CHUNK_DATA_SIZE_REG_OFFSET 0x3C
#define DMA_TRANSFER_WIDTH_REG_OFFSET 0x40
#define DMA_CONTROL_REG_OFFSET 0x44
#define DMA_STATUS_REG_OFFSET 0x48
#define DMA_ERROR_CODE_REG_OFFSET 0x4C

typedef void* dma_t;

// Target Address space that the source address pointer refers to.
typedef enum address_space_id {
    kCrossbar = 0x07,
    kMainMemory = 0x0a,
    kSysPort = 0x09
} address_space_id_t;

/* Supported transaction widths by the DMA */
typedef enum dma_transaction_width {
    kDmaTransWidth1Byte = 0x00,
    kDmaTransWidth2Byte = 0x01,
    kDmaTransWidth4Byte = 0x02
} dma_transaction_width_t;

/* Supported transaction opcodes by the DMA */
typedef enum dma_transaction_opcode {
    /* Simple copy from source to destination */
    kDmaCopyOpcode = 0x00,
    /* Inline hashing with SHA2-256 */
    kDmaSha256Opcode = 0x01,
    /* Inline hashing with SHA2-384 */
    kDmaSha384Opcode = 0x02,
    /* Inline hashing with SHA2-512 */
    kDmaSha512Opcode = 0x03
} dma_transaction_opcode_t;

/**
 * Define the transaction address space.
 */
typedef struct dma_transaction_address {
    uint32_t address;
    address_space_id_t asid;
} dma_transaction_address_t;

/**
 * Addressing configuration.
 */
typedef struct dma_address_config {
    /* Address wraps after each chunk, so chunks overlap */
    bool wrap;

    /* Increment after each (partial-)word transfer */
    bool increment;
} dma_address_config_t;

/**
 * Parameters for a DMA Controller transaction.
 */
typedef struct dma_transaction {
    dma_transaction_address_t source;
    dma_transaction_address_t destination;

    dma_address_config_t src_config;
    dma_address_config_t dst_config;

    /* Chunk size (in bytes) of the data object to transferred.*/
    size_t chunk_size;
    /* Total size (in bytes) of the data object to transferred.*/
    size_t total_size;
    /* Iteration width.*/
    dma_transaction_width_t width;
} dma_transaction_t;

#define DMA_FROM_BASE_ADDR(addr) ((dma_t)addr)

/**
 * Configures DMA Controller for a transaction.
 *
 * This function should be called every time before `dma_start`.
 *
 * @param dma A DMA Controller handle.
 * @param transaction Transaction configuration parameters.
 */
void dma_configure(const dma_t dma, dma_transaction_t transaction);

/**
 * Starts a DMA Controller transaction.
 *
 * Before this function the DMA transaction shall be configured by calling the
 * function `dma_configure` and optionally `dma_handshake_enable` can be
 * called.
 *
 * @param dma A DMA Controller handle.
 * @param opcode Transaction opcode.
 */
void dma_start(const dma_t dma, dma_transaction_opcode_t opcode);

/**
 * Abort the DMA Controller transaction in execution.
 *
 * @param dma A DMA Controller handle.
*/
void dma_abort(const dma_t dma);

/**
 * Set the DMA enabled memory range within the main bus memory space.
 *
 * @param dma A DMA Controller handle.
 * @param address Base address.
 * @param size The range size.
 */
void dma_set_memory_range(const dma_t dma, uint32_t address, size_t size);

/**
 * Get the DMA enabled memory range within the main bus memory space.
 *
 * @param dma A DMA Controller handle.
 * @param[out] address Out-param for the base address
 * @param[out] size Out-param for the range size
 */
void dma_get_memory_range(const dma_t dma, uint32_t *address, size_t *size);


typedef uint32_t dma_status_t;

typedef enum dma_status_code {
    kDmaStatusBusy = 0x01 << 0,
    kDmaStatusDone = 0x01 << 1,
    kDmaStatusAborted = 0x01 << 2,
    kDmaStatusError = 0x01 << 3,
    kDmaStatusSha2DigestValid = 0x01 << 4
} dma_status_code_t;

/**
 * Read the DMA status.
 *
 * @param dma A DMA Controller handle.
 * @param[out] status Out-param for the status
 */
void dma_get_status(const dma_t dma, dma_status_t *status);

/**
 * Poll the DMA status until a specific flag is set.
 *
 * @param dma A DMA Controller handle.
 * @param flag The flag to poll for.
 */
void dma_poll_status(const dma_t dma, dma_status_code_t flag);

#endif
