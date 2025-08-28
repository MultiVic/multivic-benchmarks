// Copyright (c) 2025 Maximilian Kirschner
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#include <riscv_vector.h>
#include <stdint.h>
#include <stdbool.h>
#include <common.h>

#define MATRIX_SIZE 1024
#define BLOCK_WIDTH 256

#define row_a1 0x100200
#define row_a2 (row_a1 + MATRIX_SIZE)

#define block_b (row_a2 + MATRIX_SIZE)

#define row_c1 (block_b + BLOCK_WIDTH * MATRIX_SIZE)
#define row_c2 (row_c1 + BLOCK_WIDTH)


void matmult(int8_t row_a[], int8_t bl_b[], int8_t row_c[]) {
    for (int j = 0; j < BLOCK_WIDTH; j++) { // Column of block B
        // Check if row of C is stored, if so start loading the next row of A

        vint8m1_t sum_vec = __riscv_vmv_v_x_i8m1(0, 1);          
        size_t vl_max = __riscv_vsetvlmax_e8m1();
        for (int k = 0; k < MATRIX_SIZE; k += vl_max) {
            // Set vector length
            size_t vl = __riscv_vsetvl_e8m1(MATRIX_SIZE-k);
            
            // Load vectors
            vint8m1_t av = __riscv_vle8_v_i8m1(&row_a[k], vl);
            
            // Load column elements with stride
            vint8m1_t bv = __riscv_vlse8_v_i8m1(&bl_b[k*BLOCK_WIDTH + j], BLOCK_WIDTH, vl);

            // Multiply vectors
            vint8m1_t prod = __riscv_vmul_vv_i8m1(av, bv, vl);
            
            // Sum the products
            // Using reduction
            sum_vec = __riscv_vredsum_vs_i8m1_i8m1(prod, sum_vec, vl);
        }

        // Store the result
        row_c[j] = __riscv_vmv_x_s_i8m1_i8(sum_vec);
    }
}

EntryFunction entry_working_on_1() {
    matmult((int8_t*)row_a1, (int8_t*)block_b, (int8_t*)row_c1);
    return 0;
}

EntryFunction entry_working_on_2() {
    matmult((int8_t*)row_a2, (int8_t*)block_b, (int8_t*)row_c2);
    return 0;
}