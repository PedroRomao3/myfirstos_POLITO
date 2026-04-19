```C
/* Minimal linker script for Cortex-M4 (QEMU netduino2) 
 *
 * author: Tzamn Melendez Carmona and Stefano Di Carlo and Pedro Romao
 * version: 3.0
 * 
 * description: This file is the linker script for the netduinoplus2 board, for the qemu-arm
 * emulator. This file is used to define the memory regions of the board, this is a simple linker,
 * it only defines the memory regions for the text, data, bss and stack sections.
 */


/*
 * Use the symbol Reset_Handler as the program entry point.
 *
 * What it actually does
 * ---------------------
 *
 * When the linker (arm-none-eabi-ld) builds your final ELF file (.elf), it needs to know 
 * where the CPU should start executing when the program begins.
 *
 * Normally, on a microcontroller:
 * - The CPU fetches the initial stack pointer and the reset handler address from 
 *   the vector table at address 0x08000000 (for Flash).
 * - But from the linker’s point of view, it still needs to know which symbol to 
 *   treat as the main entry when generating relocation and symbol tables.
 *
 * The line:
 *
 * ENTRY(Reset_Handler)
 *
 * tells the linker that:
 *
 * Reset_Handler (defined in your startup.s) is the entry point of the program.
 * 
 * This symbol is marked as the “start address” in the ELF file header (e_entry field).
 *
 * If you inspect the ELF with:
 *
 * arm-none-eabi-readelf -h myfirstos_simple.elf | grep Entry
 *
 *
 * you’ll see something like:
 *
 * Entry point address: 0x08000041
 *
 *
 * (That’s the address of your Reset_Handler.)
 *
 * Why it matters
 * 
 * Without it, the linker may issue a warning:
 * warning: cannot find entry symbol Reset_Handler; defaulting to 0x8000000
 * It ensures that if you load or run the ELF directly (e.g., in QEMU or a debugger), execution 
 * starts where your startup code begins — not some random address.
 * 
 * It’s purely a linker hint; at runtime, the hardware still jumps to the address stored in the 
 * vector table (which also points to Reset_Handler), so both are consistent.
 */

ENTRY(Reset_Handler)


/*
 * MEMORY layout (from linker script)
 *
 * FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
 * RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
 *
 * Explanation:
 * - Defines the microcontroller's memory regions for the linker.
 * - FLASH is Read + eXecute (rx): program code and constants live here.
 *   Starts at 0x08000000 and is 512 KB long.
 * - RAM is Read + Write + eXecute (rwx): used for variables, stack, and heap.
 *   Starts at 0x20000000 and is 128 KB long.
 * - The linker uses this info to know where to place each section
 *   (.text in FLASH, .data/.bss in RAM).
 */


MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

/*
 * _estack = ORIGIN(RAM) + LENGTH(RAM);
 *
 * Explanation:
 * - Defines the symbol _estack as the address at the very top of RAM.
 * - ORIGIN(RAM) gives the start address of the RAM region (0x20000000).
 * - LENGTH(RAM) is the size of that region (128 KB in this case).
 * - So: _estack = 0x20000000 + 128K = 0x20020000.
 * - The startup code uses _estack as the initial value for the Main Stack Pointer (MSP)
 *   when the CPU starts executing after reset.
 */


_estack = ORIGIN(RAM) + LENGTH(RAM);

/*
 * Linker script section layout
 *
 * This tells the linker how to place the program's various sections
 * into the microcontroller’s memory (Flash and RAM).
 */

SECTIONS
{
  /*------------------------------------------------------------
   * .isr_vector — Interrupt Vector Table
   *------------------------------------------------------------
   * - Contains the initial stack pointer and all interrupt handler addresses.
   * - Placed at the very beginning of Flash so the CPU can find it on reset.
   * - ALIGN(4): ensures 4-byte alignment.
   * - KEEP(): prevents the linker from discarding this section, even if unused.
   */
  .isr_vector : ALIGN(4)
  {
    KEEP(*(.isr_vector))
  } > FLASH


  /*------------------------------------------------------------
   * .text — Program Code and Read-Only Data
   *------------------------------------------------------------
   * - Contains all executable code (.text) and constants (.rodata).
   * - Stored in Flash because it doesn't change at runtime.
   * - ALIGN(4): ensures word alignment for instructions and constants.
   */
  .text : ALIGN(4)
  {
    *(.text*)     /* All code sections */
    *(.rodata*)   /* Read-only data (e.g., const variables, string literals) */
    . = ALIGN(4); /* . is the current address */
  } > FLASH


  /*------------------------------------------------------------
   * .data — Initialized Variables in RAM
   *------------------------------------------------------------
   * - Contains global/static variables with an initial (non-zero) value.
   * - These variables must live in RAM but their initial values are
   *   stored in Flash and copied over by startup code at boot.
   *
   * - _sidata: address in Flash where initialization data begins.
   * - _sdata:  start address of .data section in RAM.
   * - _edata:  end address of .data section in RAM.
   *
   * - "AT > FLASH" means:
   *   The runtime location is in RAM, but the initial data is loaded from Flash.
   */
  .data : ALIGN(4)
  {
    _sidata = LOADADDR(.data); /* Source (Flash) address for copy, the one used in startup.s*/
    _sdata = .;                /* Start of .data in RAM , capture with . (current address)*/
    *(.data*)                  /* All initialized variables */
    . = ALIGN(4);              /* Move cursor (.) to the next multiple of 4 address */ 
    _edata = .;                /* End of .data in RAM , once again captured with . updated current address*/
  } > RAM AT > FLASH


  /*------------------------------------------------------------
   * .bss — Uninitialized Variables
   *------------------------------------------------------------
   * - Contains global/static variables that are initialized to zero,
   *   or don’t have an explicit initializer.
   * - These live in RAM, but do not occupy space in Flash.
   * - The startup code clears this region to zero before main().
   *
   * - NOLOAD: tells the linker not to include this section in the
   *   Flash image (saves space), we dont need to store in flash since we know they are all 0s.
   * - _sbss/_ebss: symbols used by startup code to zero the region.
   */
  .bss (NOLOAD) : ALIGN(4)
  {
    _sbss = .;         /* Start of .bss */
    *(.bss*)           /* All uninitialized variables */
    *(COMMON)          /* Common symbols (uninitialized externs) */
    . = ALIGN(4);
    _ebss = .;         /* End of .bss */
  } > RAM
}

```