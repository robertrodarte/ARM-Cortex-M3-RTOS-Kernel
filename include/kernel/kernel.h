#pragma once
#include "kernel/tcb.h"

namespace kernel
{
/**
 * @brief Initializes all drivers
 */
void init(void);

// Task APIs
/**
 * @brief Creates a task and adds it to the scheduler
 */
void create_task(uint32_t *stack_base, void (*entry_fn)(), TCB *tcb);

// Logging APIs
/**
 * @brief Logs a str message
 * @param const char *s String to log
 */
void log_str_message(const char *s);

/**
 * @brief Logs a hex value
 * @param uint32_t Hex value to log
 */
void log_hex_message(uint32_t hex);

/**
 * @brief Start the kernel
 */
void start(void);

/**
 * @brief Get systick count
 * @return Current tick count
 */
uint32_t get_tick_count(void);

/**
 * @brief Get current task's ID
 * @return Current task's ID
 */
uint32_t get_current_task_id(void);

/**
 * @brief Enters the critical section
 */
uint32_t enter_critical(void);

/**
 * @brief Exits the critical section
 */
void exit_critical(uint32_t key);

/**
 * @brief Set the shared region
 * @param base - Base address of the shared region
 */
void set_shared_region(void *base);
} // namespace kernel
