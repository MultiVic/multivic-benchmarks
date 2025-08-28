// Copyright (c) 2025 Ben Krusekamp
// Licensed under the MIT license. See LICENSE file in the project root for details.
// SPDX-License-Identifier: MIT

#ifndef COMMAND_PROVIDER_H
#define COMMAND_PROVIDER_H

#include "command.h"
#include <stdint.h>

extern Command* getCommands(uint32_t* size,ExecutionSettings *settings);

#endif // COMMAND_PROVIDER_H
