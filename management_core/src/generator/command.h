#ifndef COMMAND_H
#define COMMAND_H

#include "command_declarations.h"
#include "../lib/dma.h"

/**
 * Contains information about how to execute commands.
 */
typedef struct {
  unsigned debug_over_uart : 1;
      void* dma_adress;

} ExecutionSettings;

/**
 * Executes any command with given settings.
 * Acts as a wrapper around all specific execute commands.
 *
 * @param command The command to be executed.
 * @param settings The settings used to execute the command.
 */
void execute_command(Command *command, ExecutionSettings *settings);
void execute_mem_command(MemCommand *command, ExecutionSettings *settings);

#endif // COMMAND_H
