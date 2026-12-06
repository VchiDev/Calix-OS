.text
.p2align 4
.globl calix_context_switch
calix_context_switch:
    /* Microsoft x64 ABI: RCX = old context, RDX = new context. */
    pushq %rbx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movdqu %xmm6,  72(%rcx)
    movdqu %xmm7,  88(%rcx)
    movdqu %xmm8, 104(%rcx)
    movdqu %xmm9, 120(%rcx)
    movdqu %xmm10, 136(%rcx)
    movdqu %xmm11, 152(%rcx)
    movdqu %xmm12, 168(%rcx)
    movdqu %xmm13, 184(%rcx)
    movdqu %xmm14, 200(%rcx)
    movdqu %xmm15, 216(%rcx)
    movq %rsp, 0(%rcx)

    movdqu  72(%rdx), %xmm6
    movdqu  88(%rdx), %xmm7
    movdqu 104(%rdx), %xmm8
    movdqu 120(%rdx), %xmm9
    movdqu 136(%rdx), %xmm10
    movdqu 152(%rdx), %xmm11
    movdqu 168(%rdx), %xmm12
    movdqu 184(%rdx), %xmm13
    movdqu 200(%rdx), %xmm14
    movdqu 216(%rdx), %xmm15

    movq 0(%rdx), %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rbx
    retq
