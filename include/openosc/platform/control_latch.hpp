#pragma once
#include "openosc/board/current.hpp"
#include <cstdint>

namespace openosc {
class ControlLatch {
public:
    static void holdPowerAtBoot();
    static void write(uint16_t value);
    // One-way for this boot. Mask at the latch so even cached Scope words and DMM
    // watchdog transitions respect the supply setting. The ZT703S mask is zero.
    static void inhibitGeneratorAtBoot() { inhibited_ = board::Current::GeneratorControlBits; }
    static bool generatorInhibited() { return inhibited_ != 0; }
    static uint16_t effectiveWord(uint16_t value) { return value & ~inhibited_; }

private:
    static inline uint16_t inhibited_ = 0;
};
} // namespace openosc
