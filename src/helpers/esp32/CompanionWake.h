#pragma once

#include <stdint.h>

namespace CompanionWake {
void begin();
void signal();
void radioInterrupt();
void wait(uint32_t delayMs);
}
