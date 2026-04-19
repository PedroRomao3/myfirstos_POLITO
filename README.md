# MyFirstOS — Bare-Metal Cooperative Scheduler (Cortex-M4)

This is a simple example to scheduling on ARM Cortex‑M4 using **no interrupts at all**.
Two tasks each have their **own stack** and **voluntarily yield** at the end of each loop
iteration so execution alternates between them. It was an exercise that was part of a very interesting 8 credits course Embedded Operating Systems I took at the Politecnico di Torino. It was extremelly useful for me to learn what is stictly necessary to run code on a processor and actually develop that code. The most basic Operating System.

## Hardware Target
- **Core:** ARM Cortex-M4 (Netduino Plus 2 target in QEMU).
- **Memory Map:** 512KB Flash (LMA) / 128KB RAM (VMA).
- **Toolchain:** `arm-none-eabi-gcc` with Newlib-nano.

## How it works (high-level)

- **Stack Initialization:** Each task's stack is pre-loaded with a "fake" context (entry point and registers). This allows the first call to `os_switch` to "restore" the task into its entry function as if it had been preempted.
- The OS holds two simple **TCBs** with just a saved **SP** and a debug name.
- The function `os_switch(&current, next)` is a tiny assembly routine that:
  1. Pushes `{r4-r11, lr}` of the **current** task onto its stack and stores the **SP** in its TCB.
  2. Loads the **SP** of the **next** task from its TCB and pops `{r4-r11, lr}`.
  3. `bx lr` returns to where the next task previously yielded (or into its entry function on first run).
- `os_yield()` simply calls `os_switch()` to switch to the other task. No SysTick, no PendSV.

## Build

```bash
make
```

## Run (QEMU)

```bash
make run
# runs: qemu-system-arm -M netduino2 -nographic -kernel myfirstos_simple.elf -semihosting
```

Expected output (repeating alternating lines):

```
MyFirstOS_Simple: hello world
[task1] iteration
[task2] iteration
[task1] iteration
[task2] iteration
...
```

Exit QEMU with **Ctrl + A**, then **X**.

## Files

- `startup.s` — reset/vector table; jumps to `main`
- `context_switch.s` — tiny cooperative context switch (save/restore and swap stacks)
- `context_switch.md/startup.md` — documentation files
- `os.h`, `os.c` — TCB definition and OS API (`os_init_task`, `os_start`, `os_yield`)
- `library.h`, `library.c` —  printf `my_printf` + busy-wait `delay_cycles`
- `main.c` — two tasks with simple loops, yielding each iteration
- `linker.ld` — minimal memory layout
- `Makefile` — build/run with `arm-none-eabi-*` and QEMU

## Notes

- This is **cooperative** scheduling: a task runs until it calls `os_yield()`.
- Each task uses a **separate stack**, and the scheduler switches the **SP** between tasks.
- The design avoids all exception/interrupt machinery to highlight the core idea of scheduling.
