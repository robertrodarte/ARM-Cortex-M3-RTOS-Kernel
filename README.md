# ARM-Cortex-M3-RTOS-Kernel

## Prerequisites

### TODO: Add toolchain setup

## Compiling, linking, building, and cleaning

From the repo root build `build/kernel.elf` by running the following command:

```bash
make
```

To remove all build outputs, run the following command:

```bash
make clean
```

To preview the make commands, run the following command:

```bash
make -n
```

## Debugging

### Launch QEMU

Step 1: In a terminal launch QEMU, halted at reset

```bash
~/toolchains/qemu-src/build/qemu-system-arm -M lm3s6965evb -nographic -kernel build/kernel.elf -s -S
```

Step 2: In a second terminal, launch GDB, connect, and drive it

```bash
arm-none-eabi-gdb build/kernel.elf
```

## [Milestone 1: Testing .bss, .data, and initial SP](#tags)

After building the `linker.ld` and `startup.S` file, I needed to test that
it was actually doing what it needed to do. I did this by creating
the minimal main() function below:

`main.cpp`

```cpp
/* Used to test zeroed bss and copied data */
int uninitGlobal;     // Define an uninitialized global variable (.bss)
int initGlobal = 115; // Define a global variable (.data)

int main()
{
    // Infinite loop
    while (1)
    {
        // Logic goes here
    }

    return 0;
}
```

### Testing GDB Commands

---

```bash
# Connect to QEMU target
(gdb) target remote localhost:1234
```

### Test 1: SP Initialization

```bash
(gdb) info registers sp
(gdb) print/x &_estack
```

### Test 2: .data copy

```bash
(gdb) print initGlobal # Should print 0, not the initGlobal value yet

# Set break point to step past zero loop
(gdb) break zero_loop
(gdb) continue
(gdb) print initGlobal # Should print initGlobal value
```

### Test 3: .bss zeroing

```bash
# Corrupt address on purpose to see if .bss zeros it
(gdb) set {int}0x20000000 = 0xdeadbeef
(gdb) print uninitGlobal # Should print 0xdeadbeef

# Set breakpoint past the zero loop
(gdb) break init_loop
(gdb) continue
(gdb) print uninitGlobal # Should print 0
```

### Test 4: Reach main()

```bash
# Set breakpount at main()
(gdb) break main

# Run to breakpoint with expected result
(gdb) continue
Continuing.

Breakpoint 1, main () at src/main.cpp:8
```

## [Milestone 2: Testing TCB and Initial Stack Frame](#tags)

### Test 1: Validate frame

```bash
# Open debug session
(gdb) target remote localhost:1234

# Set breakpoint right before infinite loop
(gdb) break main.cpp:47

# Continue to breakpoint
(gdb) continue

# Print the contents of tcb1
(gdb) print tcb1
$5 = {sp = 0x20000400 <tcb1_stack+960>, next = 0x0, stack_base = 0x20000040 <tcb1_stack>, stack_size = 256, id = 1}

# Print the address of the top of the stack
(gdb) print &tcb1_stack[240]
$6 = (uint32_t *) 0x20000400 <tcb1_stack+960>

# Print the tcb1.sp frame
(gdb) x/16xw tcb1.sp
0x20000400 <tcb1_stack+960>:    0x00000000      0x00000000      0x00000000      0x00000000
0x20000410 <tcb1_stack+976>:    0x00000000      0x00000000      0x00000000      0x00000000
0x20000420 <tcb1_stack+992>:    0x00000000      0x00000000      0x00000000      0x00000000
0x20000430 <tcb1_stack+1008>:   0x00000000      0x00000379      0x000001ec      0x01000000

# Print the entry function address
(gdb) print tcb1_entry_fn
$7 = {void (void)} 0x1ec <tcb1_entry_fn()>

# Print the exit function address
(gdb) print exit_fn
$8 = {void (void)} 0x378 <exit_fn()>
```

### Visual of memory during debug

| Address     | Variable   | Comments                                  |
| ----------- | ---------- | ----------------------------------------- |
| 0x2000_0000 | tcb1       | 0x2000_0000 is where .bss starts          |
| 0x2000_0014 | tcb2       |                                           |
| 0x2000_0028 | tcb3       |                                           |
| 0x2000_003c | n/a        | Open due to alignas(8)                    |
| 0x2000_0040 | tcb1_stack | Stack base for tcb1                       |
| ...         |            |                                           |
| 0x2000_0400 | n/a        | Bottom of the 16 word initial frame       |
| 0x2000_0440 | tcb2_stack | End of tcb1_stack and start of tcb2_stack |
| ...         |            | Repeat for tcb2 and tcb3                  |

### Test 2: SysTick Interrupt Verification

```bash
# Open the debug session
(gdb) target remote localhost:1234

# Set a breakpoint on the SysTick_Handler interrupt function
(gdb) break SysTick_Handler
Breakpoint 1 at 0x44a: file src/systick.cpp, line 54.

# Continue to breakpoint
(gdb) continue
Continuing.
Breakpoint 1, SysTick_Handler () at src/systick.cpp:54
54          tick_counter++;

# Display info in lr register
(gdb) info registers lr
lr             0xfffffff9          -7

# Remove all breakpoints
(gdb) delete
Delete all breakpoints, watchpoints, tracepoints, and catchpoints? (y or n) y

# Let program run so SysTick_Handler increments and stop after a few seconds
(gdb) continue
Continuing.
^C
Program received signal SIGINT, Interrupt.
main () at src/main.cpp:53
53          while (1)

# Print the value of tick_counter
(gdb) print tick_counter
$1 = 5578
```

### Test 3: Round-Robin Scheduler Verification

```bash
# Open the debug session
(gdb) target remote localhost:1234

# Add a watchpoint on "current" variable to detect its value changing
(gdb) watch 'round_robin.cpp'::current

# Continue to the next value change for "current"
(gdb) continue
Continuing.
Hardware watchpoint 1: 'round_robin.cpp'::current
Old value = (TCB *) 0x0
New value = (TCB *) 0x20000000 <tcb1>
RoundRobinScheduler::add_task (tcb=0x20000000 <tcb1>) at src/round_robin.cpp:37
37              tcb->next = head;

# Continue to the next value change for "current"
(gdb) continue
Continuing.
Hardware watchpoint 1: 'round_robin.cpp'::current
Old value = (TCB *) 0x20000000 <tcb1>
New value = (TCB *) 0x20000014 <tcb2>
RoundRobinScheduler::run () at src/round_robin.cpp:69
69          return 0;

# Print the current TCB's ID
(gdb) print current->id
$1 = 2
# Print the tick_counter value
(gdb) print tick_counter
$2 = 10

# Continue to the next value change for "current"
(gdb) continue
Continuing.
Hardware watchpoint 1: 'round_robin.cpp'::current
Old value = (TCB *) 0x20000014 <tcb2>
New value = (TCB *) 0x20000028 <tcb3>
RoundRobinScheduler::run () at src/round_robin.cpp:69
69          return 0;

# Print the current TCB's ID
(gdb) print current->id
$3 = 3
# Print the tick_counter value
(gdb) print tick_counter
$4 = 20

# Continue to the next value change for "current"
(gdb) continue
Continuing.
Hardware watchpoint 1: 'round_robin.cpp'::current
Old value = (TCB *) 0x20000028 <tcb3>
New value = (TCB *) 0x20000000 <tcb1>
RoundRobinScheduler::run () at src/round_robin.cpp:69
69          return 0;

# Print the current TCB's ID
(gdb) print current->id
$5 = 1
# Print the tick_counter value
(gdb) print tick_counter
$6 = 30
```

## [Milestone 3: Need to update this...](#tags)

In progress

## [Milestone 4: Testing MPU](#tags)

### Test 1.0: Validate new features and validate same functionality remains

```bash
# Set a breakpoint on the scheduler init
(gdb) b RoundRobinScheduler::init
Breakpoint 1 at 0x6ae: file src/round_robin.cpp, line 14.

# Continue to breakpoint
(gdb) c
Continuing.

# Validate register value (Address = SYSHNDCTRL)
(gdb) x/1wx 0xE000ED24
0xe000ed24:     0x00010000 # <-- Bit 16 set (Memory Manager Handler)

# Validate register value (Address = MPUCTRL)
(gdb) x/1wx 0xE000ED94
0xe000ed94:     0x00000005 # <-- ENABLE and PRIVDEFENA set

# Select region 0 using MPUNUMBER
(gdb) set *(unsigned int*)0xE000ED98 = 0

# Show region 0's MPUBASE and MPUATTR
(gdb) x/2wx 0xE000ED9C
0xe000ed9c:     0x20000401      0x13060013

# Select region 1 using MPUNUMBER
(gdb) set *(unsigned int*)0xE000ED98 = 1

# Show region 1's MPUBASE and MPUATTR
(gdb) x/2wx 0xE000ED9C
0xe000ed9c:     0x20000401      0x13060013 # <-- QEMU ignored write

# Allow the code to execute and UART to print (See below)
(gdb) c
Continuing.
```

#### Test 1.1: Validate UART output matches Milestone 3

The output remains the same as Milestone 3, confirming that the regions did not alter the functionality of the kernel.

```bash
Hello from UART
id: 0x00000001
tick: 0x00000000
id: 0x00000002
tick: 0x0000000B
id: 0x00000003
tick: 0x00000015
...
id: 0x00000001
tick: 0x0000010F
id: 0x00000002
tick: 0x00000119
id: 0x00000003
tick: 0x00000123
```

#### Test 1.2: Validate region and attributes configured

```bash
# Configure a breakpoint on the configure_region method
(gdb) b Mpu::configure_region

# Continue to breakpoint
(gdb) c
Continuing.

# Run until current function returns
(gdb) finish

# Show the value of the MPUNUMBER register
(gdb) x/1wx 0xE000ED98
0xe000ed98:     0x00000000 # <-- Region 0 is selected

# Show the value of the MPUBASE and MPUATTR register
(gdb) x/2wx 0xE000ED9C
0xe000ed9c:     0x00000000      0x06020023 # <-- Region 0, Attribute Configuration
```

### Test 2: Test MPU functionality with fault injection code in main.cpp

```bash
# Set a breakpoint on the Memory Management Handler
(gdb) b MemManage_Handler

# Run to breakpoint
(gdb) c
Continuing.

# Backtrace (Show functions called that led to where programmed stopped)
(gdb) bt
#0  MemManage_Handler () at src/mpu.cpp:68
#1  <signal handler called>
#2  0x00000224 in main () at src/main.cpp:84 <-- Fault injection code in main

# Show value of CFSR (Configurable Fault Status Register)
(gdb) x/1wx 0xE000ED28
0xe000ed28:     0x00000082

# Show value of MMFAR (MemManage Fault Address Register)
(gdb) x/1wx 0xE000ED34
0xe000ed34:     0x00001000
```

## [Milestone 5: MPU Task Isolation](#tags)

### Test 1: Prove MPU enforces per-task isolation

```bash
# Set breakpoint on MemManage_Handler
(gdb) break MemManage_Handler

# Go to breakpoint
(gdb) continue
Continuing.

# Once handler is reached (from fault injection in task 2), print values
(gdb) printf "CFSR  = 0x%08x\n", *(unsigned int*)0xE000ED28
CFSR  = 0x00000082 # Expected - Data access violation

(gdb) printf "MMFAR = 0x%08x\n", *(unsigned int*)0xE000ED34
MMFAR = 0x20000400 # Expected - Task 1 stack address written by task 2

(gdb) printf "HFSR  = 0x%08x\n", *(unsigned int*)0xE000ED2C
HFSR  = 0x00000000 # No escalation to HardFault

(gdb) printf "PSP   = 0x%08x\n", $psp
PSP   = 0x20000bd0 # Inside task 2 stack, task 2 is the attacker

(gdb) printf "LR    = 0x%08x\n", $lr
LR    = 0xfffffffd # Fault came from a task on the PSP

(gdb) printf "PC    = 0x%08x\n", *(unsigned int*)($psp + 24)
PC    = 0x0000026e # Instruction that faulted

(gdb) info line *(*(unsigned int*)($psp + 24))
Line 124 of "src/app/main.cpp" # The attack line in task 2

(gdb) x/i *(unsigned int*)($psp + 24)
0x26e <tcb2_entry_fn()+18>:  str     r2, [r3, #0] # The blocked write

(gdb) p &tcb1_stack
$1 = (uint32_t (*)[256]) 0x20000400 <tcb1_stack> # Victim stack

(gdb) p &tcb2_stack
$2 = (uint32_t (*)[256]) 0x20000800 <tcb2_stack> # Attacker stack
```

## Demo: MPU task isolation (live)

The demo build adds a fourth, unprivileged "attacker" task. Tasks 1-3 print a live
"alive" message every second while task 4 counts down. After 5 seconds, task 4 writes into
task 1's stack. The MPU blocks the write, and the MemManage handler prints a fault report
over UART and halts the system.

There are two builds:

| Build                 | Command       | Output                                                                         |
| --------------------- | ------------- | ------------------------------------------------------------------------------ |
| Measurement (default) | `make`        | Buffered log of 30 context switches, printed once at the end (accurate timing) |
| Demo                  | `make DEMO=1` | Live output from every task + attacker countdown + fault report                |

Note: `make` doesn't track compiler flags, so always run `make clean` when switching
between the two builds.

Step 1: Build the demo

```bash
make clean && make DEMO=1
```

Step 2: Run it in QEMU

```bash
~/toolchains/qemu-src/build/qemu-system-arm -M lm3s6965evb -nographic -kernel build/kernel.elf
```

Quit QEMU with `Ctrl+A`, then `X` (the system halts after the fault, so it doesn't exit on its own).

### Expected output

```text
Hello World!
Attacking in 5s
[TICK COUNT: 1001] Hello from Task 1... I am alive!
[TICK COUNT: 1011] Hello from Task 2... I am alive!
[TICK COUNT: 1021] Hello from Task 3... I am alive!
Attacking in 4s
[TICK COUNT: 2001] Hello from Task 1... I am alive!
[TICK COUNT: 2011] Hello from Task 2... I am alive!
[TICK COUNT: 2021] Hello from Task 3... I am alive!
...
Attacking in 1s
[TICK COUNT: 5001] Hello from Task 1... I am alive!
[TICK COUNT: 5011] Hello from Task 2... I am alive!
[TICK COUNT: 5021] Hello from Task 3... I am alive!
Attacking!

*** MPU FAULT ***
Task ID: 0x00000004
Type: Data access violation
Address: 0x20000400
```

### Reading the output

- **Tick stamps 10 ticks apart** (1001, 1011, 1021): each task gets a 10 ms round-robin time
  slice (1 ms SysTick). An occasional +1 tick is QEMU timer jitter.
- **1000 ticks between rounds**: every task waits 1 second (`wait_ticks(1000)`) between
  messages. The waits overlap because the kernel is preemptive: while one task waits,
  SysTick keeps switching to the others.
- **Lines never mix**: each multi-part line is printed inside `kernel::enter_critical()` /
  `exit_critical()`, which raises BASEPRI so SysTick and PendSV can't switch tasks
  mid-line.
- **Task ID 4**: the attacker task caused the fault.
- **Data access violation**: CFSR bit 1 (DACCVIOL), a blocked data write.
- **Address 0x20000400**: MMFAR, the start of `tcb1_stack`. Task 4 tried to write task 1's
  stack, and the MPU stopped it before the write happened.

## Tags

Milestone 1: [v1.0.1](https://github.com/robertrodarte/ARM-Cortex-M3-RTOS-Kernel/releases/tag/v1.0.1)  
Milestone 2: [v2.0.0](https://github.com/robertrodarte/ARM-Cortex-M3-RTOS-Kernel/tree/v2.0.0)  
Milestone 3: [v3.0.0](https://github.com/robertrodarte/ARM-Cortex-M3-RTOS-Kernel/tree/v3.0.0)  
Milestone 4: [v4.0.0](https://github.com/robertrodarte/ARM-Cortex-M3-RTOS-Kernel/tree/v4.0.0)  
Milestone 5: [v5.0.0](https://github.com/robertrodarte/ARM-Cortex-M3-RTOS-Kernel/tree/v5.0.0)

## Referenced documentation

[1] Stellaris®LM3S6965 Microcontroller Datasheet  
[2] Arm®v7-M Architecture Reference Manual  
[3] <https://developer.arm.com/community/arm-community-blogs/b/architectures-and-processors-blog/posts/writing-your-own-startup-code-for-cortex-m>

## Project Details

Author: Robert Rodarte  
Date: 09/05/2026
