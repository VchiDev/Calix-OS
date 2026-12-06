#ifndef CALIX_X86_64_CONTEXT_HPP
#define CALIX_X86_64_CONTEXT_HPP

#include "calix/types.h"

namespace calix::arch::x86_64 {
struct CpuContext {
    calix_u64 rsp;
    calix_u64 rbx;
    calix_u64 rbp;
    calix_u64 rsi;
    calix_u64 rdi;
    calix_u64 r12;
    calix_u64 r13;
    calix_u64 r14;
    calix_u64 r15;
    calix_u8 xmm6_15[10][16];
};
}

extern "C" void calix_context_switch(calix::arch::x86_64::CpuContext* from,
                                      const calix::arch::x86_64::CpuContext* to);
extern "C" [[noreturn]] void calix_task_bootstrap();

#endif
