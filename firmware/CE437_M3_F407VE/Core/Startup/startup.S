/* Bố cục vector STM32F407xx: bảng RM0090 cho F405xx/407xx, FPU IRQ 81.
   USART3 IRQ 39 = offset 0xDC; SysTick vector lõi = offset 0x3C.
   Mọi vector không dùng trỏ Default_Handler; M3 poll bxCAN (không dùng ngắt). */
.syntax unified
.cpu cortex-m4
.thumb
.section .isr_vector,"a",%progbits
.balign 512
.global vectors
.type vectors, %object
vectors:
.word _estack, Reset_Handler
.rept 13
.word Default_Handler
.endr
.word SysTick_Handler
.rept 39
.word Default_Handler
.endr
.word USART3_IRQHandler
.rept 42
.word Default_Handler
.endr
.size vectors, .-vectors
.section .text.Reset_Handler,"ax",%progbits
.thumb_func
.global Reset_Handler
Reset_Handler:
  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata
1: cmp r1,r2
  bhs 2f
  ldr r3,[r0],#4
  str r3,[r1],#4
  b 1b
2: ldr r1,=_sbss
  ldr r2,=_ebss
  movs r3,#0
3: cmp r1,r2
  bhs 4f
  str r3,[r1],#4
  b 3b
4: bl main
   b Default_Handler
.section .text.Default_Handler,"ax",%progbits
.thumb_func
.global Default_Handler
Default_Handler: b .
.section .note.GNU-stack,"",%progbits
