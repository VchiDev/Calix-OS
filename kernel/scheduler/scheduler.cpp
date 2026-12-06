#include "calix/scheduler.hpp"
#include "calix/arch/x86_64/context.hpp"
#include "calix/log.hpp"

namespace calix::scheduler {
namespace {
constexpr calix_u32 kMaximumTasks = 8;
constexpr calix_size kStackSize = 16U * 1024U;

enum TaskState : calix_u32 { TaskUnused, TaskReady, TaskRunning, TaskFinished };
struct Task {
    calix::arch::x86_64::CpuContext context;
    alignas(16) calix_u8 stack[kStackSize];
    const char* name;
    TaskEntry entry;
    void* argument;
    TaskState state;
};

Task g_tasks[kMaximumTasks];
Task g_bootstrap_task;
Task* g_current = &g_bootstrap_task;

calix_u32 slot_of(const Task* task) {
    if (task == &g_bootstrap_task) return kMaximumTasks;
    for (calix_u32 i = 0; i < kMaximumTasks; ++i)
        if (task == &g_tasks[i]) return i;
    return kMaximumTasks;
}

void prepare_context(Task* task) {
    calix_uptr end = (calix_uptr)(task->stack + kStackSize);
    calix_uptr entry_rsp = ((end - 40U) & ~(calix_uptr)0xFULL) + 8U;
    calix_u64* frame = (calix_u64*)(entry_rsp - 72U);
    for (unsigned i = 0; i < 8; ++i) frame[i] = 0;
    frame[8] = (calix_u64)(uintptr_t)&calix_task_bootstrap;
    task->context.rsp = (calix_u64)(uintptr_t)frame;
}
}

void initialize() {
    for (calix_u32 i = 0; i < kMaximumTasks; ++i) g_tasks[i].state = TaskUnused;
    g_bootstrap_task.state = TaskRunning;
    g_current = &g_bootstrap_task;
    log::line("[sched] cooperative task scheduler online");
}

bool create(const char* name, TaskEntry entry, void* argument) {
    if (!entry) return false;
    for (calix_u32 i = 0; i < kMaximumTasks; ++i) {
        Task& task = g_tasks[i];
        if (task.state == TaskUnused || task.state == TaskFinished) {
            task.name = name;
            task.entry = entry;
            task.argument = argument;
            task.state = TaskReady;
            for (calix_size n = 0; n < sizeof(task.context); ++n)
                ((calix_u8*)&task.context)[n] = 0;
            prepare_context(&task);
            log::line("[sched] task registered");
            return true;
        }
    }
    return false;
}

void yield() {
    Task* previous = g_current;
    if (previous != &g_bootstrap_task && previous->state == TaskRunning)
        previous->state = TaskReady;
    else if (previous == &g_bootstrap_task)
        previous->state = TaskReady;

    calix_u32 current_slot = slot_of(previous);
    Task* next = nullptr;
    for (calix_u32 step = 1; step <= kMaximumTasks + 1; ++step) {
        calix_u32 candidate_slot = (current_slot + step) % (kMaximumTasks + 1);
        Task* candidate = candidate_slot == kMaximumTasks ? &g_bootstrap_task : &g_tasks[candidate_slot];
        if (candidate != previous && candidate->state == TaskReady) {
            next = candidate;
            break;
        }
    }

    if (!next) {
        previous->state = TaskRunning;
        return;
    }

    next->state = TaskRunning;
    g_current = next;
    calix_context_switch(&previous->context, &next->context);
}

calix_u32 task_count() {
    calix_u32 count = 0;
    for (calix_u32 i = 0; i < kMaximumTasks; ++i)
        if (g_tasks[i].state == TaskReady || g_tasks[i].state == TaskRunning) ++count;
    return count;
}
}

namespace calix::scheduler {
extern "C" void calix_scheduler_get_current(void** entry_out, void** argument_out) {
    if (entry_out) *entry_out = (void*)(uintptr_t)g_current->entry;
    if (argument_out) *argument_out = g_current->argument;
}

extern "C" void calix_scheduler_mark_current_finished() {
    if (g_current != &g_bootstrap_task) g_current->state = TaskFinished;
}
}

extern "C" [[noreturn]] void calix_task_bootstrap() {
    void* raw_entry = nullptr;
    void* argument = nullptr;
    calix::scheduler::calix_scheduler_get_current(&raw_entry, &argument);
    calix::scheduler::TaskEntry entry = (calix::scheduler::TaskEntry)(uintptr_t)raw_entry;
    if (entry) entry(argument);
    calix::scheduler::calix_scheduler_mark_current_finished();
    for (;;) calix::scheduler::yield();
}
