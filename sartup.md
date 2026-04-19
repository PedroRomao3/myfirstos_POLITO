```C
@ Minimal Cortex-M4 startup (no interrupts used@ just reset -> main)


    /* Unified Assembler Language (UAL) is a common syntax for ARM and Thumb instructions. 
     * It supersedes earlier versions of both the ARM and Thumb assembler languages. 
     * Code written using UAL can be assembled for ARM or Thumb for any ARM processor. 
     * The assembler faults the use of unavailable instructions. */

    .syntax unified

    /* Assemble for the Cortex-M4 core (enables the right instruction set/features).*/
    .cpu cortex-m4

    /* Assemble in Thumb mode (Cortex-M cores execute only Thumb). */
    .thumb

    /* Declare that the symbol main exists in another file (the C entry). */
    .extern main

    /* Start the interrupt vector table section; "a" marks it allocatable 
       in the image; %progbits means raw data.
      
       .align 2 — Align the location counter to 2^2 = 4-byte boundary (vectors must be word-aligned).
     */

    .section .isr_vector, "a", %progbits
    .align 2
    .word   _estack                 /* Initial MSP First vector: initial Main Stack Pointer value (address at top of RAM). // o valor vem do linker file */
    .word   Reset_Handler           /* Reset Second vector: initial Program Counter (address of Reset_Handler, Thumb bit set implicitly). // o linker vai substituir a label com o valor exato em memória  */

    //aqui estariam muitas mais entradas caso interrupts fossem ativados tipo: SysTick_Handler 


    .text			/* Switch to the regular code section.*/
    .thumb_func			/* Tell the assembler/linker this label is a Thumb function (sets bit 0 in relocations as needed).*/
    .globl Reset_Handler	/* Export Reset_Handler so the linker can see it as a global symbol (and as the entry point).*/
    //we dont need .globl _estack because the linker is the one who creates it 
Reset_Handler:			/* Label: the CPU jumps here on reset (PC initialized from vector table).*/

    /* Copy .data: start of .data initialization (copy from Flash to RAM). // só .data é que é copiado graças ao linker script*/
    ldr r0, =_sdata		/* r0 ← start address of .data in RAM (destination).*/
    ldr r1, =_edata		/* r1 ← end address of .data in RAM (copy limit).*/
    ldr r2, =_sidata		/* r2 ← source address in Flash where initial .data values are stored.*/
1:  cmp r0, r1			/* Compare dest pointer with end; done when r0 == r1.*/
    ittt lt			/* If (r0 < r1), the next three instructions execute conditionally (Thumb IT block).*/
    ldrlt r3, [r2], #4		/* If (r0 < r1): r3 ← *r2; r2 += 4 (load next word from Flash). */
    strlt r3, [r0], #4		/* If (r0 < r1): *r0 ← r3; r0 += 4 (store word into RAM).*/			
    blt 1b			/* If (r0 < r1): branch back to label 1 (“1b” = nearest previous label ‘1’).*/

    /* Zero .bss begin clearing uninitialized data to zero. */
    ldr r0, =_sbss		/* r0 ← start of .bss in RAM.*/
    ldr r1, =_ebss		/* r1 ← end of .bss in RAM.*/
    movs r2, #0			/* r2 ← 0 (the zero value to store).*/
2:  cmp r0, r1			/* Compare current pointer with end.*/
    it lt			/* If (r0 < r1), next instruction executes conditionally.*/
    strlt r2, [r0], #4		/* If (r0 < r1): store 0 to *r0; r0 += 4 (zero a word).*/
    blt 2b			/* If (r0 < r1): branch back to label 2 (keep zeroing).*

    /* Call C entry: jump to the C main().*/
    bl  main 			/* Branch-and-link to main() (never returns ideally).*/
hang:
    b   hang			/* Branch to hang (tight infinite loop).*/

    .thumb_func			/* Mark the next label as a Thumb function.*/
Default_Handler:		/* Label for all unimplemented interrupts/exceptions.*
    b Default_Handler		/* Infinite loop: branch to itself (helps catch unexpected interrupts). */

```