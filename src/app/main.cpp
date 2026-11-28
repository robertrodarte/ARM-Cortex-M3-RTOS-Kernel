#include "kernel/kernel.h"

// Testing variables
#define MPU_ISOLATION_TEST ;

// Defines
static constexpr uint32_t LOG_SIZE = 30;

// Structs
struct LogBuffer
{
    // Task ID
    uint32_t id;
    // Tick count
    uint32_t tick;
};

// Variables
TCB tcb1, tcb2, tcb3; // Create TCBs

// Define the log buffer struct
struct Logger
{
    LogBuffer log_entries[LOG_SIZE];
    volatile uint32_t index;
};
static_assert(sizeof(Logger) <= 256);
alignas(256) Logger logger;

// Define each TCB's task stack
alignas(TCB_ALIGN_SIZE_BYTES) uint32_t tcb1_stack[TCB_STACK_SIZE_WORDS];
alignas(TCB_ALIGN_SIZE_BYTES) uint32_t tcb2_stack[TCB_STACK_SIZE_WORDS];
alignas(TCB_ALIGN_SIZE_BYTES) uint32_t tcb3_stack[TCB_STACK_SIZE_WORDS];

// Prototypes
static void tcb1_entry_fn();
static void tcb2_entry_fn();
static void tcb3_entry_fn();
static void log_event();

/**
 * @brief Main function
 */
int main()
{
    // Initialize kernel
    kernel::init();

    // Create the tasks to schedule through
    kernel::create_task(tcb1_stack, tcb1_entry_fn, &tcb1);
    kernel::create_task(tcb2_stack, tcb2_entry_fn, &tcb2);
    kernel::create_task(tcb3_stack, tcb3_entry_fn, &tcb3);

    // Log an entry message
    kernel::log_str_message("Hello from UART\r\n");

    // Configure the shared region
    kernel::set_shared_region(&logger);

    // Start the kernel
    kernel::start();

    // Return
    return 0;
}

/**
 * @brief Entry function for TCB1
 */
static void tcb1_entry_fn()
{
    // Define local variables
    uint32_t now = 0;
    uint32_t last = 0;
    bool dumped = false;

#ifdef MPU_FAULT_TEST
    // Run a fault injection
    volatile uint32_t *pVolatileUint = reinterpret_cast<volatile uint32_t *>(0x00001000);
    *pVolatileUint = 0xDEADBEEF;
#endif

    // Task 1 logic goes here
    while (1)
    {
        // Check if we need to log an event
        now = kernel::get_tick_count();
        if (now - last > 1)
        {
            log_event();
        }
        last = now;

        // Dump the log_buf if full
        if ((LOG_SIZE == logger.index) && !dumped)
        {
            for (uint32_t i = 0; i < LOG_SIZE; i++)
            {
                // Print the task ID
                kernel::log_str_message("id: ");
                kernel::log_hex_message(logger.log_entries[i].id);
                kernel::log_str_message("\r\n");

                // Print the tick
                kernel::log_str_message("tick: ");
                kernel::log_hex_message(logger.log_entries[i].tick);
                kernel::log_str_message("\r\n");
            }
            dumped = true;
        }
    }
}

/**
 * @brief Entry function for TCB2
 */
static void tcb2_entry_fn()
{
    // Define local variables
    uint32_t now = 0;
    uint32_t last = 0;

#ifdef MPU_ISOLATION_TEST
    *tcb1_stack = 0xDEADBEEF;
#endif

    // Task 2 logic goes here
    while (1)
    {
        // Check if we need to log an event
        now = kernel::get_tick_count();
        if (now - last > 1)
        {
            log_event();
        }
        last = now;
    }
}

/**
 * @brief Entry function for TCB3
 */
static void tcb3_entry_fn()
{
    // Define local variables
    uint32_t now = 0;
    uint32_t last = 0;

    // Task 3 logic goes here
    while (1)
    {
        // Check if we need to log an event
        now = kernel::get_tick_count();
        if (now - last > 1)
        {
            log_event();
        }
        last = now;
    }
}

/**
 * @brief Record a log event for task ID and tick count
 */
static void log_event()
{
    uint32_t key = kernel::enter_critical();

    // Check if buffer is full
    if (LOG_SIZE > logger.index)
    {
        // Store current values and increment index
        logger.log_entries[logger.index++] = {kernel::get_current_task_id(), kernel::get_tick_count()};
    }

    kernel::exit_critical(key);
}
