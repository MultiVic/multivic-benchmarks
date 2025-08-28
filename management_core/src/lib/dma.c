// Copyright lowRISC contributors (OpenTitan project).
// Portions Copyright (c) 2025 Maximilian Kirschner
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0

#include "dma.h"

#include "dev_access.h"
#include "bitfield.h"
#include "uart.h"

const bitfield_field32_t DMA_ADDR_SPACE_ID_SRC_ASID_FIELD = { .mask = 0xFF, .index = 0 };
const bitfield_field32_t DMA_ADDR_SPACE_ID_DST_ASID_FIELD = { .mask = 0xFF, .index = 4 };

const bitfield_field32_t DMA_CONTROL_OPCODE_FIELD = { .mask = 0xFF, .index = 0 };
const bitfield_bit32_index_t DMA_CONTROL_HANDSHAKE_ENABLE_BIT = 4;
const bitfield_bit32_index_t DMA_CONTROL_MEMORY_BUFFER_AUTO_INCREMENT_ENABLE_BIT = 5;
const bitfield_bit32_index_t DMA_CONTROL_FIFO_AUTO_INCREMENT_ENABLE_BIT = 6;
const bitfield_bit32_index_t DMA_CONTROL_DATA_DIRECTION_BIT = 7;
const bitfield_bit32_index_t DMA_CONTROL_INITIAL_TRANSFER_BIT = 8;
const bitfield_bit32_index_t DMA_CONTROL_ABORT_BIT = 27;
const bitfield_bit32_index_t DMA_CONTROL_GO_BIT = 31;


void dma_configure(const dma_t dma, dma_transaction_t transaction) {
    // Source address
    DEV_WRITE(dma + DMA_SRC_ADDR_LO_REG_OFFSET, transaction.source.address);
    DEV_WRITE(dma + DMA_SRC_ADDR_HI_REG_OFFSET, 0);

    // Destination address
    DEV_WRITE(dma + DMA_DST_ADDR_LO_REG_OFFSET, transaction.destination.address);
    DEV_WRITE(dma + DMA_DST_ADDR_HI_REG_OFFSET, 0);

    // Source configuration
    uint32_t reg = 0;
    // TODO wrap and increment
    // Destination configuration
    // TODO wrap and increment

    // Address Space IDs
    reg = bitfield_field32_write(reg, DMA_ADDR_SPACE_ID_SRC_ASID_FIELD, transaction.source.asid);
    reg = bitfield_field32_write(reg, DMA_ADDR_SPACE_ID_DST_ASID_FIELD, transaction.destination.asid);
    DEV_WRITE(dma + DMA_ADDR_SPACE_ID_REG_OFFSET, reg);

    // Transfer quantities
    DEV_WRITE(dma + DMA_CHUNK_DATA_SIZE_REG_OFFSET, transaction.chunk_size);
    DEV_WRITE(dma + DMA_TOTAL_DATA_SIZE_REG_OFFSET, transaction.total_size);
    DEV_WRITE(dma + DMA_TRANSFER_WIDTH_REG_OFFSET, transaction.width);
}

void dma_start(const dma_t dma, dma_transaction_opcode_t opcode) {
    uint32_t reg = DEV_READ(dma + DMA_CONTROL_REG_OFFSET);
    reg = bitfield_field32_write(reg, DMA_CONTROL_OPCODE_FIELD, opcode);
    reg = bitfield_bit32_write(reg, DMA_CONTROL_GO_BIT, 1);
    reg = bitfield_bit32_write(reg, DMA_CONTROL_INITIAL_TRANSFER_BIT, 1);
    DEV_WRITE(dma + DMA_CONTROL_REG_OFFSET, reg);
}

void dma_abort(const dma_t dma) {
    uint32_t reg = DEV_READ(dma + DMA_CONTROL_REG_OFFSET);
    reg = bitfield_bit32_write(reg, DMA_CONTROL_ABORT_BIT, 1);
    DEV_WRITE(dma + DMA_CONTROL_REG_OFFSET, reg);
}

void dma_set_memory_range(const dma_t dma, uint32_t address, size_t size) {
    DEV_WRITE(dma + DMA_ENABLED_MEMORY_RANGE_BASE_REG_OFFSET, address);

    // The limit address is inclusive so we subtract one.
    uint32_t end_address = address + size - 1;
    DEV_WRITE(dma + DMA_ENABLED_MEMORY_RANGE_LIMIT_REG_OFFSET, end_address);

    // Indicate the range is valid
    DEV_WRITE(dma + DMA_RANGE_VALID_REG_OFFSET, 1);
}

void dma_get_memory_range(const dma_t dma, uint32_t* address, size_t* size) {
    *address = DEV_READ(dma + DMA_ENABLED_MEMORY_RANGE_BASE_REG_OFFSET);
    *size = DEV_READ(dma + DMA_ENABLED_MEMORY_RANGE_LIMIT_REG_OFFSET) - *address + 1;
}

void dma_get_status(const dma_t dma, dma_status_t* status) {
    *status = DEV_READ(dma + DMA_STATUS_REG_OFFSET);
}

void dma_poll_status(const dma_t dma, dma_status_code_t flag) {
    while (1) {
        dma_status_t status;
        dma_get_status(dma, &status);
        if (status & kDmaStatusError) {
            uart_printf("DMA Error. Error Code %u\n", DEV_READ(dma + DMA_ERROR_CODE_REG_OFFSET));
            break;
        }
        if (status & flag) {
            break;
        }
    }
}