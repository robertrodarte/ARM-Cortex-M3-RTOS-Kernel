#include "kernel/tcb.h"
#include "kernel/round_robin.h"
#include "kernel/kernel.h"
#include "drivers/systick.h"
#include "drivers/scb.h"
#include "drivers/uart.h"
#include "drivers/mpu.h"
#include "kernel/config.h"

// Systick intervals
constexpr uint32_t TICK_RATE_TICKS_PER_SECOND = 1000; // 1 ms tick rate

// TCB id's
static uint32_t task_id;

// Keep track of current TCB
extern "C"
{
    TCB *volatile current;
}

// Prototypes
/**
 * @brief Private function to initialize systick
 */
static void _systick_init(void);

/**
 * @brief Private function to initialize mpu
 */
static void _mpu_init(void);

/**
 * @brief Private function to initialize scheduler
 */
static void _scheduler_init(void);

/**
 * @brief Private function to initialize uart
 */
static void _uart_init(void);

/**
 * @brief Private function to throw error
 */
static void error_fn();

/**
 * @brief Print MPU fault message
 * @param uint32_t status: Register val of CFSR
 */
static void print_mem_fault(uint32_t status);

/**
 * @brief Selects the next task to be run
 */
extern "C" void switch_tcb();

void kernel::init(void)
{
    // Initialize everything
    task_id = 1;
    _systick_init();
    _scheduler_init();
    _uart_init();

    // Set PendSV priority
    if (Scb::set_pendsv_priority(PENDSV_PRIORITY))
    {
        error_fn();
    }

    // Set SysTick priority
    if (Scb::set_systick_priority(SYSTICK_PRIORITY))
    {
        error_fn();
    }
}

void kernel::create_task(uint32_t *stack_base, void (*entry_fn)(), TCB *tcb)
{
    // Initialize the task
    if (tcb_init(stack_base, TCB_STACK_SIZE_WORDS, task_id++, entry_fn, tcb))
    {
        error_fn();
    }

    // Add new task to the scheduler
    if (RoundRobinScheduler::add_task(tcb))
    {
        error_fn();
    }
}

void kernel::log_str_message(const char *s)
{
    // String lives in R0
    register const char *str_reg asm("r0") = s;
    // Call the svc instruction
    asm volatile("svc %0" : : "i"(CONSOLE_STR), "r"(str_reg) : "memory");
}

void kernel::log_hex_message(uint32_t hex)
{
    // Hex lives in R0
    register uint32_t hex_reg asm("r0") = hex;
    // Call the svc instruction
    asm volatile("svc %0" : : "i"(CONSOLE_HEX), "r"(hex_reg) : "memory");
}

void kernel::start(void)
{
    // Assign the task when we start if there are any
    current = RoundRobinScheduler::pick_next(current);

    // Start MPU
    _mpu_init();

    // Start SysTick peripheral
    SysTick::start();

    // Launch the first task, switch to thread mode (PSP), and never return
    __asm volatile("svc 0");
}

uint32_t kernel::get_tick_count(void)
{
    // Result lives in R0
    register uint32_t result asm("r0");
    // Call the svc instruction
    asm volatile("svc %1" : "=r"(result) : "i"(GET_TICK) : "memory");
    // Return the count
    return result;
}

uint32_t kernel::get_current_task_id(void)
{
    // Result lives in R0
    register uint32_t result asm("r0");
    // Call the svc instruction
    asm volatile("svc %1" : "=r"(result) : "i"(GET_TASK_ID) : "memory");
    // Return the count
    return result;
}

uint32_t kernel::enter_critical(void)
{
    // Result lives in R0
    register uint32_t key asm("r0");
    // Call the svc instruction
    asm volatile("svc %1" : "=r"(key) : "i"(ENTER_CRITICAL) : "memory");
    // Return the count
    return key;
}

void kernel::exit_critical(uint32_t key)
{
    // Key lives in R0
    register uint32_t key_reg asm("r0") = key;
    // Call the svc instruction
    asm volatile("svc %0" ::"i"(EXIT_CRITICAL), "r"(key_reg) : "memory");
}

void kernel::set_shared_region(void *base)
{
    // Check for null pointer
    if ((nullptr == base) || (reinterpret_cast<uintptr_t>(base) % 256))
    {
        error_fn();
    }

    // Configure the shared region
    Mpu::set_shared_region(reinterpret_cast<uintptr_t>(base));
}

static void _systick_init(void)
{
    if (SysTick::init(SYSTICK_CLOCK_FREQ, TICK_RATE_TICKS_PER_SECOND))
    {
        error_fn();
    }
}

static void _mpu_init(void)
{
    // Initialize the MPU
    if (Mpu::init(reinterpret_cast<uintptr_t>(current->stack_base)))
    {
        error_fn();
    }
    // Enable memory management fault
    Scb::enable_memory_management_fault();
    // Enable the MPU to begin enforcing
    Mpu::enable();
}

static void _scheduler_init(void)
{
    RoundRobinScheduler::init(RR_INTERVAL_MS);
    // Initialize current
    current = nullptr;
}

static void _uart_init(void)
{
    if (Uart0::init(SYSTICK_CLOCK_FREQ, UART_BAUD_RATE))
    {
        error_fn();
    }
}

static void error_fn()
{
    while (1)
    {
    }
}

static void print_mem_fault(uint32_t status)
{
    // Print fault banner
    Uart0::put_str("*** MPU FAULT ***\r\n");
    Uart0::put_str("Task ID: ");
    Uart0::put_hex(current->id);
    Uart0::put_str("\r\n");

    // Print Fault message
    Uart0::put_str("Type: ");
    if (status & IACCVIOL_FLAG)
    {
        Uart0::put_str("Instruction access violation\r\n");
    }
    else if (status & DACCVIOL_FLAG)
    {
        Uart0::put_str("Data access violation\r\n");
    }
    else if (status & MUNSTKERR_FLAG)
    {
        Uart0::put_str("Fault on exception return (unstacking)\r\n");
    }
    else if (status & MSTKERR_FLAG)
    {
        Uart0::put_str("Fault on exception entry (stacking)\r\n");
    }
    else
    {
        // Return if no bits are set
        Uart0::put_str("Uknown\r\n");
    }

    // Print address if valid bit set
    if (status & MMARVALID_FLAG)
    {
        Uart0::put_str("Address: ");
        Uart0::put_hex(Scb::get_mmfar());
        Uart0::put_str("\r\n");
    }
    else
    {
        // Return if no bits are set
        Uart0::put_str("Uknown\r\n");
    }
}

/**
 * @brief Code to run a context switch
 */
extern "C" void switch_tcb(void)
{
    //  Get next TCB from scheduler and assign it to current
    current = RoundRobinScheduler::pick_next(current);
    // Set the new stack base for the MPU
    Mpu::set_base_stack(reinterpret_cast<uintptr_t>(current->stack_base));
}

/**
 * @brief Code that runs when there is a memory fault
 */
extern "C" void MemManage_Handler()
{
    // Grab FAULTSTATUS and print message
    uint32_t reg_val = Scb::get_cfsr();
    print_mem_fault(reg_val);
    while (1)
    {
        // halt
    }
}