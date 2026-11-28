.syntax unified                             /* Use modern assembler syntax */
                                            /* Auto-generate IT instructions */
.thumb                                      /* Thumb/Thumb2 encoding */

/* Start of context switch handler*/
.text
.align 2

.global PendSV_Handler                      /* Define PendSv handler */
.thumb_func                                 /* Thumb mode function entry point */

PendSV_Handler:
  mrs r0, PSP                               /* Grab task's current stack pointer */
  stmdb r0!, {r4-r11}                       /* Write r4 - r11 into the task's current stack pointer */
  ldr r1, =current                          /* Grab the address of the "current" pointer */
  ldr r1, [r1]                              /* Load the old TCB */
  str r0, [r1]                              /* Store the current stack pointer into the tasks SP. Note: SP offset is 0 */
  push {r3, lr}                             /* Save LR */
  bl switch_tcb                             /* Calls switch_tcb to select the next TCB */
  pop {r3, lr}                              /* Restores LR */
  ldr r1, =current                          /* Grab the address of the "new" "current" pointer */
  ldr r1, [r1]                              /* Load the new TCB */
  ldr r1, [r1]                              /* Load the stack pointer value from where it left off. Note: SP offset is 0 */
  ldmia r1!, {r4-r11}                       /* Loads r4-r11 from lowest address upward. Replace r0 with highest address once done */
  msr PSP, r1                               /* Write SP with new task's stack */
  bx lr                                     /* Branch to where we left off */

.global SVC_Handler                         /* Define SVC handler */
.thumb_func                                 /* Thumb mode function entry point */

SVC_Handler:
  /* Determine where we came from */
  tst lr, #4                                /* Check bit 2 to determine which frame (PSP or MSP)*/
  bne bit_set                               /* If bit is set, frame is PSP */
  mrs r0, MSP                               /* If bit is clear, frame is MSP */
  b have_frame                              /* Skip PSP line */

bit_set:
  mrs r0, PSP                             /* Frame is on PSP */

/* Read N (svc #N) and decide what to do */
have_frame:
  ldr r2, [r0, #24]                       /* Load the PC value (address after svc instruction) */
  ldrb r1, [r2, #-2]                      /* Load N, which is low byte of svc instruction */
  cmp r1, #0                              /* If N is 0, handle the launch code */
  bne dispatch                            /* Otherwise, call dispatcher */
  tst lr, #4                              /* If N = 0, ensure we only relaunch if bit 2 is MSP */
  beq launch_first_task                   /* Launch first task */

/* Call dispatcher with N */
dispatch:                                 /* Dispatcher path (R0 = frame, R1 = N) */
  push {r3, lr}                           /* Save EXC_RETURN to return to later */
  bl svc_dispatcher                       /* Call C++ dispatcher */
  pop {r3, lr}                            /* Grab saved LR */
  bx lr                                   /* Exception return, hardware pops frames */

launch_first_task:
  ldr r1, =current                          /* Grab the address of the "current" pointer */
  ldr r1, [r1]                              /* Grab the current TCB */
  ldr r1, [r1]                              /* Grab the current TCB's SP. Note: SP offset is 0 */
  ldmia r1!, {r4-r11}                       /* Loads r4-r11 from lowest address upward. Replace r1 with highest address once done */
  msr PSP, r1                               /* Point PSP at hardware frame */
  ldr lr, =0xFFFFFFFD                       /* Return to Thread mode, using the PSP */
  mrs r0, CONTROL                           /* Load the control register contents */
  orr r0, r0, #1                            /* Set bit 0 to make thread mode unprivileged */
  msr CONTROL, r0                           /* Write the new value back to CONTROL register */
  isb                                       /* Fetch instructions again with new values */
  bx lr                                     /* Load hardware frame */
