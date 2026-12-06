#include "calix/memory.hpp"
#include "calix/log.hpp"

namespace calix::memory {
namespace {
struct PageRange {
    calix_u64 base;
    calix_u64 pages;
};

constexpr calix_u32 kMaxRanges = 512;
PageRange g_ranges[kMaxRanges];
calix_u32 g_range_count = 0;
calix_u64 g_free_pages = 0;
volatile calix_u32 g_lock = 0;

void lock() {
    while (__atomic_exchange_n(&g_lock, 1U, __ATOMIC_ACQUIRE)) {
        while (__atomic_load_n(&g_lock, __ATOMIC_RELAXED)) { }
    }
}
void unlock() { __atomic_store_n(&g_lock, 0U, __ATOMIC_RELEASE); }

bool add_range(calix_u64 base, calix_u64 pages) {
    if (!pages || g_range_count >= kMaxRanges) return false;
    base = CALIX_ALIGN_UP(base, CALIX_PAGE_SIZE);
    g_ranges[g_range_count++] = {base, pages};
    g_free_pages += pages;
    return true;
}
}

bool initialize(const CalixBootInfo* boot) {
    if (!boot || boot->magic != CALIX_BOOT_MAGIC ||
        boot->memory_descriptor_size < sizeof(CalixMemoryDescriptor) ||
        !boot->memory_map || !boot->memory_map_size)
        return false;

    g_range_count = 0;
    g_free_pages = 0;
    const calix_u8* cursor = (const calix_u8*)(uintptr_t)boot->memory_map;
    calix_u64 offset = 0;
    while (offset + boot->memory_descriptor_size <= boot->memory_map_size) {
        const CalixMemoryDescriptor* descriptor =
            (const CalixMemoryDescriptor*)(const void*)(cursor + offset);
        const bool reclaimable = descriptor->type == 3U || /* EfiBootServicesCode */
                                 descriptor->type == 4U || /* EfiBootServicesData */
                                 descriptor->type == 7U;   /* EfiConventionalMemory */
        if (reclaimable) {
            calix_u64 base = CALIX_ALIGN_UP(descriptor->physical_start, CALIX_PAGE_SIZE);
            calix_u64 end = descriptor->physical_start + descriptor->number_of_pages * CALIX_PAGE_SIZE;
            if (end > base) add_range(base, (end - base) / CALIX_PAGE_SIZE);
        }
        offset += boot->memory_descriptor_size;
    }

    log::line("[mm] physical page allocator initialized");
    log::decimal("[mm] usable pages: ", g_free_pages);
    return g_range_count != 0;
}

calix_u64 allocate_page() {
    lock();
    if (!g_free_pages || !g_range_count) { unlock(); return 0; }
    PageRange& range = g_ranges[g_range_count - 1];
    calix_u64 address = range.base + (range.pages - 1U) * CALIX_PAGE_SIZE;
    --range.pages;
    --g_free_pages;
    if (!range.pages) --g_range_count;
    unlock();
    return address;
}

bool release_page(calix_u64 physical_address) {
    if (!physical_address || (physical_address & (CALIX_PAGE_SIZE - 1U))) return false;
    lock();

    /* Reject a double-free before merging this page back into a free range. */
    for (calix_u32 i = 0; i < g_range_count; ++i) {
        const calix_u64 range_end = g_ranges[i].base + g_ranges[i].pages * CALIX_PAGE_SIZE;
        if (physical_address >= g_ranges[i].base && physical_address < range_end) {
            unlock();
            return false;
        }
    }

    bool inserted = false;
    for (calix_u32 i = 0; i < g_range_count; ++i) {
        PageRange& range = g_ranges[i];
        const calix_u64 range_end = range.base + range.pages * CALIX_PAGE_SIZE;
        if (physical_address + CALIX_PAGE_SIZE == range.base) {
            range.base = physical_address;
            ++range.pages;
            inserted = true;
            break;
        }
        if (range_end == physical_address) {
            ++range.pages;
            inserted = true;
            break;
        }
    }
    if (!inserted && g_range_count < kMaxRanges) {
        g_ranges[g_range_count++] = {physical_address, 1};
        inserted = true;
    }
    if (inserted) ++g_free_pages;
    unlock();
    return inserted;
}

calix_u64 free_page_count() { return __atomic_load_n(&g_free_pages, __ATOMIC_RELAXED); }
}
