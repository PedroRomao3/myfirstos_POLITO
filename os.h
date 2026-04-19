#ifndef __OS__
	
	#define __OS__

	#include <stdint.h>

	/* Define a task control block where storing the stack pointer 
	 * of the task and a name
	 */

	typedef struct tcb {
	    uint32_t *sp;     /* Saved stack pointer for the task */
	    const char *name; /* Optional debug name */
	} tcb_t;
	
	/* Expose the pointer to the tcb of the two tasks */

	extern tcb_t task1_tcb;
	extern tcb_t task2_tcb;


	/* Initialize task stack so that a future os_switch will "return" into entry() */
	void os_init_task(tcb_t *tcb, uint32_t *stack_base, uint32_t stack_words, void (*entry)(void), const char *name);

	/* Start first task (calls os_switch with current=NULL -> next=task1) */
	void os_start(tcb_t *first);

	/* Voluntary yield to the other task */
	void os_yield(void);

	/* Called if a task returns; loops yielding forever */
	void os_task_exit(void);
#endif
