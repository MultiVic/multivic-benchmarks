
// what does status need to do?
// Communicate
typedef enum {
  STATUS_SET_READY,
  STATUS_GET, // TODO: do we need this?
  STATUS_ASSERT,
  WAIT,
  MEM,
}CommandType ;

typedef struct {
  unsigned jump_addrs : 32;
}StatusReadyCommand;

typedef struct {
  unsigned source_address : 32;
  unsigned target_address : 32;
  unsigned size : 32;
    // source--
  unsigned source_bus : 1;
  unsigned target_bus : 1;
}MemCommand;

typedef struct {
  unsigned duration : 32;
} WaitCommand;

typedef union {
  StatusReadyCommand status_ready;
  MemCommand *mem;
  WaitCommand wait;
} CommandEnum;
typedef struct {
  CommandType type;
  CommandEnum command;
} Command;
// erster Befehl MEM um von einem zu anderen Position
// - Startadresse
// - Zieladresse
// - Größe
// - Source_bus
// - Target_bus
