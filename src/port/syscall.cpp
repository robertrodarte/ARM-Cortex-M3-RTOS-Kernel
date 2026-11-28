#include "port/exception_frame.h"
#include "drivers/systick.h"
#include "kernel/kernel.h"
#include "drivers/scb.h"
#include "kernel/config.h"

extern "C" TCB *volatile current;

extern "C" void svc_dispatcher(ExceptionFrame *frame, uint32_t n)
{
    switch (n)
    {
    case REJECT:
        // Write an error to the frame
        frame->r0 = 1;
        break;
    case GET_TICK:
        frame->r0 = SysTick::get_tick_counter_val();
        break;
    case GET_TASK_ID:
        frame->r0 = current->id;
        break;
    case ENTER_CRITICAL:
        uint32_t val;
        // Read BASEPRI register
        asm volatile("mrs %0, basepri" : "=r"(val)::"memory");
        // Set BASEPRI
        asm volatile("msr basepri, %0" ::"r"(PRIORITY_BLOCK_VAL) : "memory");
        // Give the key to the task
        frame->r0 = val;
        break;
    case EXIT_CRITICAL:
        // Write BASEPRI
        asm volatile("msr basepri, %0" ::"r"(frame->r0) : "memory");
        break;
    default:
        break;
    }
}