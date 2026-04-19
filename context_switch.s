
    .syntax unified           
    .cpu cortex-m4            
    .thumb                   
    .text                     
    .thumb_func               
    .globl os_switch         

os_switch:
   
    ldr r2, [r0]             
    cbz r2, 1f              
    stmdb sp!, {r4-r11, lr}   

    mov  r3, sp      
    str  r3, [r2]        

1:  
    ldr r3, [r1]              
    mov sp, r3              

   
    str r1, [r0]              
    ldmia sp!, {r4-r11, lr}  
    bx lr                    

