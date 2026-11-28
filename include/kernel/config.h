#pragma once
#include <cstdint>

// Define service numbers
constexpr uint32_t REJECT = 0;
constexpr uint32_t GET_TICK = 1;
constexpr uint32_t GET_TASK_ID = 2;
constexpr uint32_t ENTER_CRITICAL = 3;
constexpr uint32_t EXIT_CRITICAL = 4;
constexpr uint32_t CONSOLE_STR = 5;
constexpr uint32_t CONSOLE_HEX = 6;

// Priority value
constexpr uint8_t PENDSV_PRIORITY = 7;
constexpr uint8_t SYSTICK_PRIORITY = 6;
constexpr uint32_t PRIORITY_BLOCK_VAL = SYSTICK_PRIORITY << 5; // Blocks priority 6 and 7