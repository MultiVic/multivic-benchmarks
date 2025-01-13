// Copyright lowRISC contributors.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0

#ifndef TIMER_H__
#define TIMER_H__

#include "stdint.h"

#define TIMER_BASE 0x80002000
#define TIMER_IRQ (1 << 7)

#define TIMER_MTIME_REG 0x0
#define TIMER_MTIMEH_REG 0x4
#define TIMER_MTIMECMP_REG 0x8
#define TIMER_MTIMECMPH_REG 0xC

void timer_init_default();
void timer_init_handler(void (*interrupt_handler)(void));
uint64_t timer_read();
void timer_enable(uint64_t time_base);
void timer_disable();

#endif  // TIMER_H__
