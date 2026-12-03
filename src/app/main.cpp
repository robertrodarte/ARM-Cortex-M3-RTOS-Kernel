#include "kernel/kernel.h"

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

// Initialize MPU fault
#ifdef DEMO_BUILD
TCB tcb4;
alignas(TCB_ALIGN_SIZE_BYTES) uint32_t tcb4_stack[TCB_STACK_SIZE_WORDS];
static void tcb4_entry_fn();
#endif

// Prototypes
static void tcb1_entry_fn();
static void tcb2_entry_fn();
static void tcb3_entry_fn();

#ifndef DEMO_BUILD
static void log_event();
#endif

#ifdef DEMO_BUILD
static void wait_ticks(uint32_t n);
#endif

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

#ifdef DEMO_BUILD
    // Initialize MPU Fault
    kernel::create_task(tcb4_stack, tcb4_entry_fn, &tcb4);
    // Log an entry message
    kernel::log_str_message("Hello World!\r\n");
#else
    // Log an entry message
    kernel::log_str_message("Hello from UART\r\n");
#endif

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
#ifdef DEMO_BUILD
    while (1)
    {
        // Print alive message every 1 sec
        wait_ticks(1000);
        uint32_t key = kernel::enter_critical();
        kernel::log_str_message("[TICK COUNT: ");
        kernel::log_hex_message(kernel::get_tick_count());
        kernel::log_str_message("] ");
        kernel::log_str_message("Hello from Task 1... I am alive!\r\n");
        kernel::exit_critical(key);
    }
#else
    // Define local variables
    uint32_t now = 0;
    uint32_t last = 0;
    bool dumped = false;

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
#endif
}

/**
 * @brief Entry function for TCB2
 */
static void tcb2_entry_fn()
{
#ifdef DEMO_BUILD
    while (1)
    {
        // Print alive message every 1 sec
        wait_ticks(1000);
        uint32_t key = kernel::enter_critical();
        kernel::log_str_message("[TICK COUNT: ");
        kernel::log_hex_message(kernel::get_tick_count());
        kernel::log_str_message("] ");
        kernel::log_str_message("Hello from Task 2... I am alive!\r\n");
        kernel::exit_critical(key);
    }
#else
    // Define local variables
    uint32_t now = 0;
    uint32_t last = 0;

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
#endif
}

/**
 * @brief Entry function for TCB3
 */
static void tcb3_entry_fn()
{
#ifdef DEMO_BUILD
    while (1)
    {
        // Print alive message every 1 sec
        wait_ticks(1000);
        uint32_t key = kernel::enter_critical();
        kernel::log_str_message("[TICK COUNT: ");
        kernel::log_hex_message(kernel::get_tick_count());
        kernel::log_str_message("] ");
        kernel::log_str_message("Hello from Task 3... I am alive!\r\n");
        kernel::exit_critical(key);
    }
#else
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
#endif
}

#ifdef DEMO_BUILD
static void tcb4_entry_fn()
{
    // Define the message
    char msg[] = "Attacking in Ns\n";
    for (int i = 5; i > 0; i--)
    {
        // Set the second
        msg[13] = ('0' + i);
        // Print the message
        kernel::log_str_message(msg);
        wait_ticks(1000);
    }

    // Attack task 1's stack
    kernel::log_str_message("Attacking!\r\n\r\n");
    *tcb1_stack = 0xDEADBEEF;
}
#endif

#ifndef DEMO_BUILD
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
#endif

#ifdef DEMO_BUILD
/**
 * @brief Wait `n` amount of ticks
 * @param uint32_t n: Amount of ticks to wait (1000 ticks = 1s)
 */
static void wait_ticks(uint32_t n)
{
    uint32_t start = kernel::get_tick_count();
    while (kernel::get_tick_count() - start < n)
    {
        // Wait here
    }
}
#endif
