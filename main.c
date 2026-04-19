#include <stdint.h>
#include "os.h"
#include "library.h"

/* Stacks (independent) */
static uint32_t stack1[256];
static uint32_t stack2[256];

static void task1(void)
{
    for (int i = 0; ; ++i) {
        my_printf("[task1] iteration\n");
        delay_cycles(150000);
        os_yield(); /* pass control to the other task */
    }
}

static void task2(void)
{
    for (int i = 0; ; ++i) {
        my_printf("[task2] iteration\n");
        delay_cycles(150000);
        os_yield(); /* pass control to the other task */
    }
}

int main(void)
{
    my_printf("MyFirstOS_Simple: hello world");

    os_init_task(&task1_tcb, stack1, sizeof(stack1)/sizeof(stack1[0]), task1, "task1");
    os_init_task(&task2_tcb, stack2, sizeof(stack2)/sizeof(stack2[0]), task2, "task2");

    /* Start the scheduler with task1; tasks will alternate by calling os_yield() */
    os_start(&task1_tcb);

    while (1) { }
}
