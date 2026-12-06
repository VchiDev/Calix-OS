#ifndef CALIX_MEMORY_HPP
#define CALIX_MEMORY_HPP

#include "calix/types.h"
#include "calix/boot_info.h"

namespace calix::memory {
bool initialize(const CalixBootInfo* boot);
calix_u64 allocate_page();
bool release_page(calix_u64 physical_address);
calix_u64 free_page_count();
}

#endif
