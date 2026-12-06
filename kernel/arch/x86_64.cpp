#include "calix/arch.hpp"
#include "calix/arch/x86_64/io.hpp"
#include "calix/log.hpp"

extern "C" void calix_x86_load_gdt(const void* descriptor);
extern "C" void calix_x86_load_idt(const void* descriptor);
extern "C" void* calix_isr_unhandled;
extern "C" void* calix_isr_stub_table[];
extern "C" [[noreturn]] void calix_isr_dispatch(calix_u64* frame);

namespace {
struct __attribute__((packed)) GdtPointer {
    calix_u16 limit;
    calix_u64 base;
};
struct __attribute__((packed)) IdtGate {
    calix_u16 offset_low;
    calix_u16 selector;
    calix_u8 ist;
    calix_u8 attributes;
    calix_u16 offset_middle;
    calix_u32 offset_high;
    calix_u32 reserved;
};
struct __attribute__((packed)) IdtPointer {
    calix_u16 limit;
    calix_u64 base;
};

calix_u64 g_gdt[3] = {
    0x0000000000000000ULL,
    0x00AF9A000000FFFFULL, /* 64-bit ring-0 code */
    0x00CF92000000FFFFULL  /* ring-0 data */
};
IdtGate g_idt[256];

void set_gate(calix_u32 vector, calix_u64 handler) {
    IdtGate& gate = g_idt[vector];
    gate.offset_low = (calix_u16)(handler & 0xFFFFU);
    gate.selector = 0x08;
    gate.ist = 0;
    gate.attributes = 0x8E;
    gate.offset_middle = (calix_u16)((handler >> 16U) & 0xFFFFU);
    gate.offset_high = (calix_u32)(handler >> 32U);
    gate.reserved = 0;
}

void initialize_descriptor_tables() {
    GdtPointer gdtr = {(calix_u16)(sizeof(g_gdt) - 1U), (calix_u64)(uintptr_t)g_gdt};
    calix_x86_load_gdt(&gdtr);

    calix_u64 unhandled = (calix_u64)(uintptr_t)&calix_isr_unhandled;
    for (calix_u32 i = 0; i < 256; ++i) set_gate(i, unhandled);
    for (calix_u32 i = 0; i < 32; ++i)
        set_gate(i, (calix_u64)(uintptr_t)calix_isr_stub_table[i]);

    IdtPointer idtr = {(calix_u16)(sizeof(g_idt) - 1U), (calix_u64)(uintptr_t)g_idt};
    calix_x86_load_idt(&idtr);
}
}

namespace calix::arch {
void early_initialize() {
    calix::arch::x86_64::disable_interrupts();
    initialize_descriptor_tables();
    /* Keep legacy PIC interrupts masked until the local APIC/IOAPIC layer is online. */
    calix::arch::x86_64::out8(0x21, 0xFF);
    calix::arch::x86_64::out8(0xA1, 0xFF);
    log::line("[arch] x86-64 GDT/IDT installed; interrupts held masked");
}

[[noreturn]] void halt_forever() {
    for (;;) __asm__ volatile ("cli; hlt" ::: "memory");
}
}

extern "C" [[noreturn]] void calix_isr_dispatch(calix_u64* frame) {
    calix_u64 vector = frame ? frame[15] : 255;
    calix_u64 error = frame ? frame[16] : 0;
    calix::log::hex("[fault] vector: ", vector);
    calix::log::hex("[fault] error:  ", error);
    calix::log::line("[fault] CPU exception or unhandled interrupt; system halted");
    calix::arch::halt_forever();
}
