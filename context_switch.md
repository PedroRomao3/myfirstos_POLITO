```C
/*
 * Cooperative context switch (no interrupts).
 * -------------------------------------------
 * This routine performs a manual context switch between two tasks.
 * It saves the callee-saved registers (r4–r11 and LR) of the current task
 * and restores the same registers for the next task.
 *
 * Prototype:
 *     void os_switch(struct tcb **current, struct tcb *next);
 *
 * Arguments:
 *   r0 = &current   → pointer to the global "current" task pointer
 *   r1 = next       → pointer to the next task’s TCB (task control block)
 */

    .syntax unified           /* Use unified assembler syntax (ARM + Thumb) */
    .cpu cortex-m4            /* Target the Cortex-M4 processor */
    .thumb                    /* Generate Thumb instructions (required on Cortex-M) */

    .text                     /* Start of code section */
    .thumb_func               /* Marks the following label as a Thumb function, dá set ao bit que o processador lê para confirmar thumb mode */
    .globl os_switch          /* Make os_switch visible to the linker */

os_switch:
    /*-------------------------------------------------------------*/
    /* Load current TCB pointer into r2: r2 = *(&current)          */
    /*-------------------------------------------------------------*/
    ldr r2, [r0]              /* Dereference &current to get the current TCB pointer, r0 vai ter o primeiro argumento da função */ 

    /*-------------------------------------------------------------*/
    /* If current == NULL, skip saving (first switch case).        */
    /* Otherwise, save registers and stack pointer into TCB.       */
    /*-------------------------------------------------------------*/
    cbz r2, 1f                /* If r2 == 0 (NULL), jump to label 1 (skip save) */

    /* Push r4–r11 and LR (callee-saved + return address) onto the current stack 
     * Save registers r4–r11 and LR onto the current stack.
     * "stmdb sp!, {...}" means Store Multiple, Decrement Before:
     *  - SP is first decremented (stack grows downward).
     *  - Each listed register is then stored to memory starting from the new SP.
     *  - The "!" updates SP to the new value after storing.
     * Used here to push the task's context before switching to another task.
    */
    stmdb sp!, {r4-r11, lr}   //link register é colocado na stack para para a cpu saber onde resumir 
                              //r4-r11 long term registers, variaveis necessárias são colocadas nestes registos, se houver mais que 8 já estão na stack (responsabilidade do compilador) 

    mov  r3, sp               /* r3 = current value of SP (stack pointer) */
    str  r3, [r2]             /* Save it into current->sp field */

1:  /* Label 1: restore the next task’s context */
    /*-------------------------------------------------------------*/
    /* Load next->sp and make it the new active stack pointer.     */
    /*-------------------------------------------------------------*/
    ldr r3, [r1]              /* r3 = next->sp (load saved SP of next task) */
    mov sp, r3                /* Set SP = next->sp (switch to next task’s stack) */

    /*-------------------------------------------------------------*/
    /* Update *current = next (make next task the running one).    */
    /*-------------------------------------------------------------*/
    str r1, [r0]              /* *(&current) = next */

    /*-------------------------------------------------------------*/
    /* Restore next task’s registers and return to where it yielded*/
    /*-------------------------------------------------------------*/
    ldmia sp!, {r4-r11, lr}   /* Pop r4–r11 and LR from the new stack , ldmia significa load multiple increment after*/
    bx lr                     /* Branch to the address in LR (resume next task) */


```