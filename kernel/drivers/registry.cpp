#include "calix/driver.hpp"
#include "calix/log.hpp"

namespace calix::drivers {
namespace {
constexpr calix_u32 kMaximumDrivers = 64;
const DriverDescriptor* g_drivers[kMaximumDrivers];
calix_u32 g_count = 0;
}

bool register_driver(const DriverDescriptor* driver) {
    if (!driver || !driver->initialize || !driver->name || g_count == kMaximumDrivers)
        return false;
    g_drivers[g_count++] = driver;
    return true;
}

void initialize_all() {
    for (calix_u32 i = 0; i < g_count; ++i) {
        calix_u32 best = i;
        for (calix_u32 j = i + 1; j < g_count; ++j)
            if (g_drivers[j]->priority < g_drivers[best]->priority) best = j;
        const DriverDescriptor* temporary = g_drivers[i];
        g_drivers[i] = g_drivers[best];
        g_drivers[best] = temporary;
        const DriverDescriptor* driver = g_drivers[i];
        log::write("[driver] ");
        log::line(driver->name);
        if (!driver->initialize()) {
            log::write("[driver] initialization failed: ");
            log::line(driver->name);
        }
    }
}
}
