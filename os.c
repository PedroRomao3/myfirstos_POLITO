#include "os.h"
#include <stdint.h>
#include <stddef.h>
#include "library.h"


/* Pointer to currently running task */
static tcb_t *current = 0;

/* Two task control blocks (exposed in header for clarity) */
tcb_t task1_tcb = {0, "task1"};
tcb_t task2_tcb = {0, "task2"};


/* External assembly switcher */
void os_switch(tcb_t **pcurrent, tcb_t *next);

/*
 * void os_init_task(
 *     tcb_t *tcb,
 *     uint32_t *stack_base,
 *     uint32_t stack_words,
 *     void (*entry)(void),
 *     const char *name
 * )
 *
 * Initializes a task's control block and its private stack.
 *
 * Arguments:
 * - tcb:
 *     Pointer to the task control block structure (tcb_t) that will store
 *     the task’s context — mainly the saved stack pointer and task name.
 *
 * - stack_base:
 *     Pointer to the beginning (lowest address) of the task’s stack array.
 *     This array is statically allocated (e.g., uint32_t stack1[256]).
 *
 * - stack_words:
 *     The size of the stack in 32-bit words (not bytes).
 *     Example: if the stack array has 256 elements, pass 256 here.
 *
 * - entry:
 *     Pointer to the function that implements the task (its entry point).
 *     The OS will “return” into this function when the task is started.
 *     Signature: void entry(void);
 *
 * - name:
 *     A string (const char *) used to label the task — useful for debugging
 *     or identification (e.g., "task1" or "sensorTask").
 */




void os_init_task(tcb_t *tcb, uint32_t *stack_base, uint32_t stack_words, void (*entry)(void), const char *name)
{

     /* 
     * Calculate the initial stack pointer.
     * Start from the end of the stack array because on ARM,
     * the stack grows down (from high memory to low memory).
     */
    uint32_t *sp = stack_base + stack_words;
    /*
     * Align the stack pointer to an 8-byte boundary.
     * The ARM EABI (AAPCS) requires the stack to be 8-byte aligned
     * at function call boundaries for proper data access.
     */
    sp = (uint32_t *)((uintptr_t)sp & ~(uintptr_t)0x7);   /* 8-byte align */

    /*
     * Reserve space for the registers that will be restored
     * by the context switch routine (r4–r11 and LR).
     * That's 9 words total.
     */
    sp -= 9;
    
    /*
     * Initialize the first 8 words (r4–r11) with a known pattern
     * for debugging (0xDEADBEEF).
     * These will be overwritten later when the task runs and saves context.
    */
    
    for (int i = 0; i < 8; ++i) {
        sp[i] = 0xDEADBEEF;
    }
 
    /*
     * Set up the 9th word (LR) to hold the address of the task’s
     * entry function — the function that should execute when
     * the task starts running.
     * The bitwise OR with 1 (| 1u) ensures that the Thumb bit is set,
     * since Cortex-M CPUs always run in Thumb mode.
     *
     * The Thumb bit is bit 0 of an instruction address (the Program Counter or LR) on ARM processors.
     */
 
    sp[8] = ((uint32_t)entry) | 1u;  /* ensure Thumb bit */

    /*
     * Store the prepared stack pointer in the task control block.
     * This value will be used by os_switch() to load the task’s context.
    */

    tcb->sp = sp;

    /*
     * Save the task name (for debugging or identification purposes).
    */

    tcb->name = name;
}

/*
 * Function: os_start
 * ------------------
 * Starts the cooperative scheduler by launching the first task.
 *
 * Arguments:
 * - first:
 *     Pointer to the task control block (tcb_t) of the first task
 *     that should be executed. The OS will perform a context switch
 *     from the current (NULL) context into this task.
 *
 * Description:
 * - Prints a debug message to indicate that the OS is starting.
 * - Calls os_switch() to load the context of the first task and jump
 *   into its execution.
 * - If control ever returns to this function (which should never happen),
 *   it prints an error message and enters an infinite loop.
 */
void os_start(tcb_t *first)
{
    /* Print a message indicating that the OS is starting and 
       will switch to the first task. */
    my_printf("[os] start -> first switch");

    /* Perform the first context switch:
       - &current is a pointer to the current running task (currently NULL)
       - 'first' is the TCB of the task to start.
       The assembly routine os_switch() will load 'first'’s stack and 
       start executing it. */
    os_switch(&current, first);

    /* This line should never be reached, because once os_switch()
       starts the first task, control never returns here.
       If it does, it means something went wrong. */
    my_printf("[os] ERROR: returned to os_start"); /* should never print */

    /* Enter an infinite loop to safely halt the CPU if the scheduler
       somehow returns control here. */
    while (1) { }
}

/*
 * Function: other_task
 * --------------------
 * Determines which task should run next in a two-task cooperative scheduler.
 *
 * Arguments:
 * - None (it uses the global variable 'current' to know which task is active).
 *
 * Returns:
 * - A pointer to the TCB (task control block) of the other task — the one
 *   that is not currently running.
 *
 * Description:
 * - This helper function is used by os_yield() to decide which task to switch to.
 *   Since this simple OS alternates between only two tasks (task1_tcb and task2_tcb),
 *   it simply returns the one that is not equal to 'current'.
 */
static inline tcb_t* other_task(void)
{
    /* If the currently running task is task1_tcb,
       then return a pointer to task2_tcb;
       otherwise, return a pointer to task1_tcb. */
    return (current == &task1_tcb) ? &task2_tcb : &task1_tcb;
}

/*
 * Function: os_yield
 * ------------------
 * Voluntarily yields the CPU to the other task in a cooperative scheduler.
 *
 * Arguments:
 * - None.
 *
 * Description:
 * - This function is called by a running task when it wants to give control
 *   to the other task. In this simple two-task system, os_yield() performs
 *   a context switch between task1_tcb and task2_tcb.
 * - It calls os_switch(), which saves the current CPU context into the
 *   current task’s stack and restores the context of the next task.
 * - Because this is a cooperative OS (no timer interrupts), tasks must call
 *   os_yield() explicitly at suitable points in their code to alternate
 *   execution.
 */
void os_yield(void)
{
    /* Optional trace message for debugging — can be enabled to show
       when a task yields execution. */
    /* my_printf("[os] yield"); */

    /* Perform a context switch:
       - &current: address of the pointer to the currently running task.
       - other_task(): returns the TCB pointer of the next task to run.
       The os_switch() function saves the current task’s state and
       restores the saved state of the next one. */
    os_switch(&current, other_task());
}

/*
 * Function: os_task_exit
 * ----------------------
 * Handles the termination of a task in this simple cooperative OS.
 *
 * Arguments:
 * - None.
 *
 * Description:
 * - This function is called when a task function returns (i.e., finishes execution).
 *   Since this minimal OS does not support dynamic task deletion or cleanup,
 *   a task cannot truly "exit."
 * - Instead, it prints a message and enters an infinite loop where it continually
 *   yields the CPU, allowing the other task to keep running indefinitely.
 * - This ensures the system remains stable even if a task ends unexpectedly.
 */
void os_task_exit(void)
{
    /* Print a message to indicate that the task has finished and will now
       yield forever instead of returning to an invalid context. */
    my_printf("task returned; yielding forever");

    /* Infinite loop: repeatedly yield control to the other task.
       This prevents the finished task from ever resuming execution. */
    while (1) {
        /* Cooperative call to hand over CPU time to the other task. */
        os_yield();
    }
}

