.text
.p2align 4
.globl calix_isr_common
calix_isr_common:
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq %rsp, %rcx
    andq $-16, %rsp
    subq $32, %rsp
    callq calix_isr_dispatch

.Lisr_halt:
    cli
    hlt
    jmp .Lisr_halt

.macro ISR_NOERR number
.p2align 4
.globl calix_isr_\number
calix_isr_\number:
    pushq $0
    pushq $\number
    jmp calix_isr_common
.endm

.macro ISR_ERR number
.p2align 4
.globl calix_isr_\number
calix_isr_\number:
    pushq $\number
    jmp calix_isr_common
.endm

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR   21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR   29
ISR_ERR   30
ISR_NOERR 31

.p2align 4
.globl calix_isr_unhandled
calix_isr_unhandled:
    pushq $0
    pushq $255
    jmp calix_isr_common

.data
.p2align 3
.globl calix_isr_stub_table
calix_isr_stub_table:
    .quad calix_isr_0,  calix_isr_1,  calix_isr_2,  calix_isr_3
    .quad calix_isr_4,  calix_isr_5,  calix_isr_6,  calix_isr_7
    .quad calix_isr_8,  calix_isr_9,  calix_isr_10, calix_isr_11
    .quad calix_isr_12, calix_isr_13, calix_isr_14, calix_isr_15
    .quad calix_isr_16, calix_isr_17, calix_isr_18, calix_isr_19
    .quad calix_isr_20, calix_isr_21, calix_isr_22, calix_isr_23
    .quad calix_isr_24, calix_isr_25, calix_isr_26, calix_isr_27
    .quad calix_isr_28, calix_isr_29, calix_isr_30, calix_isr_31
