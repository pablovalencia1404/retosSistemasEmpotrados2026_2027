; Inicio minimo de ARM7TDMI en sintaxis ARMASM para el proyecto Keil.
; El startup.S de la raiz usa sintaxis GNU y se conserva para el Makefile.

        PRESERVE8
        ARM

        AREA    RESET, CODE, READONLY
        ENTRY

Vectors
        LDR     PC, Reset_Addr
        LDR     PC, Undef_Addr
        LDR     PC, SWI_Addr
        LDR     PC, PAbt_Addr
        LDR     PC, DAbt_Addr
        NOP
        LDR     PC, IRQ_Addr
        LDR     PC, FIQ_Addr

Reset_Addr     DCD     Reset_Handler
Undef_Addr     DCD     Undef_Handler
SWI_Addr       DCD     SWI_Handler
PAbt_Addr      DCD     PAbt_Handler
DAbt_Addr      DCD     DAbt_Handler
IRQ_Addr       DCD     IRQ_Handler
FIQ_Addr       DCD     FIQ_Handler

        IMPORT  __main
        IMPORT  irq_handler_c
        IMPORT  fiq_handler_c
        EXPORT  Reset_Handler

Reset_Handler
        ; Separar las pilas de excepcion y entrar en SVC con IRQ/FIQ inhibidas.
        MSR     CPSR_c, #0xD7
        LDR     SP, =Stack_ABT_Top
        MSR     CPSR_c, #0xDB
        LDR     SP, =Stack_UND_Top
        MSR     CPSR_c, #0xD1
        LDR     SP, =Stack_FIQ_Top
        MSR     CPSR_c, #0xD2
        LDR     SP, =Stack_IRQ_Top
        MSR     CPSR_c, #0xD3
        LDR     SP, =__initial_sp
        LDR     PC, =__main

Undef_Handler
        B       Undef_Handler
SWI_Handler
        B       SWI_Handler
PAbt_Handler
        B       PAbt_Handler
DAbt_Handler
        B       DAbt_Handler

IRQ_Handler
        SUB     LR, LR, #4
        STMFD   SP!, {R0-R3, R12, LR}
        BL      irq_handler_c
        LDMFD   SP!, {R0-R3, R12, PC}^

FIQ_Handler
        SUB     LR, LR, #4
        STMFD   SP!, {R0-R3, R12, LR}
        BL      fiq_handler_c
        LDMFD   SP!, {R0-R3, R12, PC}^

        AREA    STACK, NOINIT, READWRITE, ALIGN=3
        EXPORT  __initial_sp
Stack_UND_Mem  SPACE   0x100
Stack_UND_Top
Stack_ABT_Mem  SPACE   0x100
Stack_ABT_Top
Stack_FIQ_Mem  SPACE   0x100
Stack_FIQ_Top
Stack_IRQ_Mem  SPACE   0x200
Stack_IRQ_Top
Stack_SVC_Mem  SPACE   0x800
__initial_sp

        END
