
// what does status need to do?
// Communicate
typedef enum {
    STATUS_SET_READY,
    STATUS_GET, // TODO: do we need this?
    STATUS_ASSERT,
    WAIT,
    WAIT_TILL_DONE,
    MEM,
    RESET_TIMER,
    START_TIMER,
    STOP_TIMER,
    PRINT_TIMER,
    PRINT,
    RANDOM_DATA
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
// --- End Command Struct Declarations ---

typedef struct {
    char *message;
} PrintCommand;
typedef struct {
    unsigned start: 32;
    unsigned size: 32;
} RandomDataCommand;

typedef union {
    StatusReadyCommand status_ready;
    MemCommand *mem;
    WaitCommand wait;
    WaitTillDoneCommand wait_till_done;
    PrintCommand* print;
    RandomDataCommand* random;
} CommandUnion;

typedef struct {
    CommandType type;
    CommandUnion command;
} Command;

// erster Befehl MEM um von einem zu anderen Position
// - Startadresse
// - Zieladresse
// - Größe
// - Source_bus
// - Target_bus
