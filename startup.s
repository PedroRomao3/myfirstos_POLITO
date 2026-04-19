@ Minimal Cortex-M4 startup (no interrupts used@ just reset -> main)

    .syntax unified

    .cpu cortex-m4

    .thumb

    .extern main

    .section .isr_vector, "a", %progbits
    .align 2
    .word   _estack
    .word   Reset_Handler



    .text
    .thumb_func
    .globl Reset_Handler

Reset_Handler:

    ldr r0, =_sdata	
    ldr r1, =_edata	
    ldr r2, =_sidata
1:  cmp r0, r1		
    ittt lt			
    ldrlt r3, [r2], #4
    strlt r3, [r0], #4
    blt 1b

    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
2:  cmp r0, r1		
    it lt	
    strlt r2, [r0], #4	
    blt 2b	

    bl  main 
hang:
    b   hang	

    .thumb_func
Default_Handler:
    b Default_Handler
