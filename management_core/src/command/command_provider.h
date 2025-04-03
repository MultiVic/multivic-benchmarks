#ifndef COMMAND_PROVIDER_H
#define COMMAND_PROVIDER_H

#include "command.h"
#include <stdint.h>

extern Command* getCommands(uint32_t* size,ExecutionSettings *settings);

#endif // COMMAND_PROVIDER_H
