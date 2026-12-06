.text
.p2align 4
.globl calix_x86_load_gdt
calix_x86_load_gdt:
    lgdt (%rcx)
    pushq $0x08
    leaq 1f(%rip), %rax
    pushq %rax
    lretq
1:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    xorw %ax, %ax
    movw %ax, %fs
    movw %ax, %gs
    retq

.p2align 4
.globl calix_x86_load_idt
calix_x86_load_idt:
    lidt (%rcx)
    retq
