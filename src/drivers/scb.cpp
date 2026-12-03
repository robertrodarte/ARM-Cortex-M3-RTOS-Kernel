#include "drivers/scb.h"

ScbRegs *Scb::regs()
{
    return reinterpret_cast<ScbRegs *>(SCB_BASE_ADDRESS);
}

void Scb::pend_pendsv()
{
    // Set the INTCTRL pend bit
    // (Note: Writing "=" instead of "|=" is okay here since writing 0s
    // to the other BITs do nothing as referenced in the datasheet)
    regs()->INTCTRL = INTCTRL_PEND_PENDSV_BIT;
}

uint8_t Scb::set_pendsv_priority(uint8_t priority)
{
    // Catch out of range priority
    if (MAX_PENDSV_PRIORITY < priority)
    {
        return 1;
    }

    // Clear the current priority
    regs()->SYSPRI3 &= ~(SYSPRI3_PENDSV_MASK);

    // Set the priority BITs
    regs()->SYSPRI3 |= (priority << SYSPRI3_PENDSV_PRIORITY_BIT_SHIFT);

    // Return success
    return 0;
}

uint8_t Scb::set_systick_priority(uint8_t priority)
{
    // Catch out of range priority
    if (MAX_SYSTICK_PRIORITY < priority)
    {
        return 1;
    }

    // Clear the current priority
    regs()->SYSPRI3 &= ~(SYSPRI3_SYSTICK_MASK);

    // Set the priority BITs
    regs()->SYSPRI3 |= (priority << SYSPRI3_SYSTICK_PRIORITY_BIT_SHIFT);

    // Return success
    return 0;
}

void Scb::enable_memory_management_fault()
{
    // Set the memory management fault bit
    regs()->SYSHNDCTRL |= SYSHNDCTRL_MEM_MGMT_FAULT_EN;
}

/**
 * @brief Return value of FAULTSTAT register
 * @return Value of FAULTSTAT register
 */
uint32_t Scb::get_cfsr(void)
{
    return regs()->FAULTSTAT;
}

/**
 * @brief Return value of MMADDR register
 * @return Value of MMADDR register
 */
uint32_t Scb::get_mmfar(void)
{
    return regs()->MMADDR;
}