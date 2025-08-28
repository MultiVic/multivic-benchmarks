// Copyright lowRISC contributors.
// Portions Copyright (c) 2025 Maximilian Kirschner
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0

#include "timer.h"
#include "dev_access.h"
#include "math.h"
#include "bitfield.h"
#include "uart.h"

/**
 * The factor to multiply by to find the registers for the Nth hart.
 *
 * Given the hart N (zero-indexed), its timer registers are found at
 * the memory address
 *   base_addr + ((N + 1) * kHartRegisterSpacing)
 *
 * The function `reg_for_hart()` can be used to compute the offset from
 * `base` for the Nth hart for a particular repeated hardware register.
 */
 static const uint32_t kHartRegisterSpacing = 0x100;

 /**
  * Returns the MMIO offset for the register `reg_offset`, for the zero-indexed
  * `hart`.
  */
 static uint32_t reg_for_hart(uint32_t hart, uint32_t reg_offset) {
   return kHartRegisterSpacing * hart + reg_offset;
 }

 const bitfield_field32_t TIMER_CFG0_PRESCALE_FIELD = { .mask = 0xFFF, .index = 0 };
 const bitfield_field32_t TIMER_CFG0_STEP_FIELD = { .mask = 0xFF, .index = 16 };

 const bitfield_bit32_index_t TIMER_CTRL_ENABLE_BIT = 0;
 
 /**
  * A naive implementation of the Euclidean algorithm by repeated remainder.
  */
 static uint64_t euclidean_gcd(uint64_t a, uint64_t b) {
   while (b != 0) {
     uint64_t old_b = b;
     udiv64_slow(a, b, &b);
     a = old_b;
   }
 
   return a;
 }

void timer_approximate_tick_params(uint64_t clock_freq,
                                   uint64_t counter_freq,
                                   timer_tick_params_t *out) {
  // We have the following relation:
  //   counter_freq = clock_freq * (step / (prescale + 1))
  // We can solve for the individual parts as
  //   prescale = clock_freq / gcd - 1
  //   step = counter_freq / gcd
  uint64_t gcd = euclidean_gcd(clock_freq, counter_freq);

  uint64_t prescale = udiv64_slow(clock_freq, gcd, NULL) - 1;
  uint64_t step = udiv64_slow(counter_freq, gcd, NULL);

  out->prescale = (uint16_t)prescale;
  out->increment = (uint8_t)step;
}

void timer_reset(const timer_t timer) {
    // Disable all counters
    uint32_t reg = DEV_READ(timer + TIMER_CTRL_REG_OFFSET);
    reg = bitfield_bit32_write(reg, TIMER_CTRL_ENABLE_BIT, false);
    DEV_WRITE(timer + TIMER_CTRL_REG_OFFSET, reg);

    for (uint32_t hart_id = 0; hart_id < TIMER_PARAM_N_HARTS; ++hart_id) {
        // Clear and disable all interrupts
        uint32_t irq_status = reg_for_hart(hart_id, TIMER_INTR_STATE0_REG_OFFSET);
        uint32_t irq_enable = reg_for_hart(hart_id, TIMER_INTR_ENABLE0_REG_OFFSET);
        DEV_WRITE(timer + irq_status, 0xFFFFFFFF);
        DEV_WRITE(timer + irq_enable, 0x0);

        // Reset all comparators to their default all-ones state
        for (uint32_t comp_id = 0; comp_id < TIMER_PARAM_N_TIMERS; ++comp_id) {
            timer_arm(timer, hart_id, comp_id, 0xFFFFFFFFFFFFFFFF);
        }

        // Reset the counter to zero
        DEV_WRITE(timer + reg_for_hart(hart_id, TIMER_TIMER_V_LOWER0_REG_OFFSET), 0x0);
        DEV_WRITE(timer + reg_for_hart(hart_id, TIMER_TIMER_V_UPPER0_REG_OFFSET), 0x0);
    }
}

void timer_set_tick_params(const timer_t timer,
                           uint32_t hart_id,
                           timer_tick_params_t params) {
    uint32_t reg = DEV_READ(timer + reg_for_hart(hart_id, TIMER_CFG0_REG_OFFSET));
    reg = bitfield_field32_write(reg, TIMER_CFG0_PRESCALE_FIELD, params.prescale);
    reg = bitfield_field32_write(reg, TIMER_CFG0_STEP_FIELD, params.increment);
    DEV_WRITE(timer + reg_for_hart(hart_id, TIMER_CFG0_REG_OFFSET), reg);
}

void timer_counter_set_enabled(const timer_t timer,
                               uint32_t hart_id,
                               bool state) {
    uint32_t reg = DEV_READ(timer + TIMER_CTRL_REG_OFFSET);
    reg = bitfield_bit32_write(reg, TIMER_CTRL_ENABLE_BIT, state);
    DEV_WRITE(timer + TIMER_CTRL_REG_OFFSET, reg);
}

void timer_counter_read(const timer_t timer,
                        uint32_t hart_id, uint64_t *out) {
    // We need to read a monotonically increasing, volatile uint64. To do so,
    // we first read the upper half, then the lower half. Then, we check if the
    // upper half reads the same value again. If it doesn't, it means that the
    // lower half overflowed and we need to re-take the measurement.
    while (true) {
        uint32_t upper = DEV_READ(timer + reg_for_hart(hart_id, TIMER_TIMER_V_UPPER0_REG_OFFSET));
        uint32_t lower = DEV_READ(timer + reg_for_hart(hart_id, TIMER_TIMER_V_LOWER0_REG_OFFSET));
    
        uint32_t overflow_check = DEV_READ(timer + reg_for_hart(hart_id, TIMER_TIMER_V_UPPER0_REG_OFFSET));
    
        if (upper == overflow_check) {
            *out = (((uint64_t)upper) << 32) | lower;
            return;
        }
    }
}

void timer_counter_write(const timer_t timer,
                         uint32_t hart_id, uint64_t count) {
    // Disable the counter
    bool timer_enabled = bitfield_bit32_read(DEV_READ(timer + TIMER_CTRL_REG_OFFSET), TIMER_CTRL_ENABLE_BIT);
    timer_counter_set_enabled(timer, hart_id, false);

    // Write the new value
    uint32_t lower = (uint32_t) count;
    uint32_t upper = (uint32_t) (count >> 32);
    DEV_WRITE(timer + reg_for_hart(hart_id, TIMER_TIMER_V_LOWER0_REG_OFFSET), lower);
    DEV_WRITE(timer + reg_for_hart(hart_id, TIMER_TIMER_V_UPPER0_REG_OFFSET), upper);

    // Re-enable the counter if it was enabled before
    timer_counter_set_enabled(timer, hart_id, timer_enabled);
}

void timer_arm(const timer_t timer,
               uint32_t hart_id,
               uint32_t comp_id,
               uint64_t threshold) {
    uint32_t lower_threshold = (uint32_t) threshold;
    uint32_t upper_threshold = (uint32_t) (threshold >> 32);
    uint32_t lower_reg = reg_for_hart(hart_id, TIMER_TIMER_COMPARE_LOWER0_0_REG_OFFSET) + sizeof(uint64_t) * comp_id;
    uint32_t upper_reg = reg_for_hart(hart_id, TIMER_TIMER_COMPARE_UPPER0_0_REG_OFFSET) + sizeof(uint64_t) * comp_id;

    // First, set the upper register to the largest value possible without setting
    // off the alarm; this way, we can set the lower register without setting
    // off the alarm.
    DEV_WRITE(timer + upper_reg, 0xFFFFFFFF);
    // This can't set off the alarm because of the value we set above.
    DEV_WRITE(timer + lower_reg, lower_threshold);
    // Finish writing the new value; this may set off an alarm immediately.
    DEV_WRITE(timer + upper_reg, upper_threshold);
}

