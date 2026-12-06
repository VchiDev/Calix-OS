#ifndef CALIX_DRIVER_HPP
#define CALIX_DRIVER_HPP

#include "calix/types.h"

namespace calix::drivers {
using DriverInit = bool (*)();
struct DriverDescriptor {
    const char* name;
    calix_u32 priority;
    DriverInit initialize;
};

bool register_driver(const DriverDescriptor* driver);
void initialize_all();
}

#endif
