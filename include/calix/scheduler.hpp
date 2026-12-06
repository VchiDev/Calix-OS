#ifndef CALIX_SCHEDULER_HPP
#define CALIX_SCHEDULER_HPP

#include "calix/types.h"

namespace calix::scheduler {
using TaskEntry = void (*)(void*);
void initialize();
bool create(const char* name, TaskEntry entry, void* argument);
void yield();
calix_u32 task_count();
}

#endif
