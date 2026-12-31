#pragma once
#include "openosc/board/current.hpp"
#include <cstdint>

namespace openosc {
class ControlLatch {
public:
    static void holdPowerAtBoot();
    // Keep the unmasked frontend word, including the latest ranges and DMM supply.
    // Replaying it switches only the generator, even with a held or paused capture.
    static void write(uint16_t value) {
        requested_ = value;
        apply(effectiveWord(value));
    }
    static void generatorPower(bool on) {
        inhibited_ = on ? 0 : board::Current::GeneratorControlBits;
        apply(effectiveWord(requested_));
    }
    static bool generatorInhibited() { return inhibited_ != 0; }
    static uint16_t effectiveWord(uint16_t value) { return value & ~inhibited_; }

private:
    static void apply(uint16_t value);
    static inline uint16_t requested_ = board::Current::BootPowerControlWord;
    static inline uint16_t inhibited_ = 0;
};
} // namespace openosc
