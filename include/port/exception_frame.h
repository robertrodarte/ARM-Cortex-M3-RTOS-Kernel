#pragma once
#include <cstdint>
#include <cstddef>

// Define register offsets
constexpr uint32_t R0_OFFSET = 0;
constexpr uint32_t R1_OFFSET = 4;
constexpr uint32_t R2_OFFSET = 8;
constexpr uint32_t R3_OFFSET = 12;
constexpr uint32_t R12_OFFSET = 16;
constexpr uint32_t LR_OFFSET = 20;
constexpr uint32_t PC_OFFSET = 24;
constexpr uint32_t XPSR_OFFSET = 28;

// Used for the EXC_RETURN values
// Bit 2: 0 - Frame is on the MSP, 1 - Frame is on the PSP
constexpr uint32_t SP_BIT_MASK = (1u << 2);
// Bit 3: 0 - Return to handler mode, 1 - Return to thread mode
constexpr uint32_t MODE_BIT_MASK = (1u << 3);

/**
 * @brief Defines the exception frame
 */
struct ExceptionFrame
{
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t pc;
    uint32_t xpsr;
};

// Assert offsets
static_assert(offsetof(ExceptionFrame, r0) == R0_OFFSET);
static_assert(offsetof(ExceptionFrame, r1) == R1_OFFSET);
static_assert(offsetof(ExceptionFrame, r2) == R2_OFFSET);
static_assert(offsetof(ExceptionFrame, r3) == R3_OFFSET);
static_assert(offsetof(ExceptionFrame, r12) == R12_OFFSET);
static_assert(offsetof(ExceptionFrame, lr) == LR_OFFSET);
static_assert(offsetof(ExceptionFrame, pc) == PC_OFFSET);
static_assert(offsetof(ExceptionFrame, xpsr) == XPSR_OFFSET);

/**
 * @brief Handles SVC calls
 * @param frame - The exception frame of the caller
 * @param n - Which SVC case to run
 */
extern "C" void svc_dispatcher(ExceptionFrame *frame, uint32_t n);