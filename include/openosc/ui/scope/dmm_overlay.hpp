#pragma once
#include "lvgl.h"
#include "openosc/ui/scope/options.hpp"
#include "openosc/measurement/dmm/hold.hpp"
#include "openosc/ui/components/function_symbols.hpp"
#include <cstdint>

namespace openosc::plot {
// Snapshot for the next LVGL draw. The meter can receive another packet before the plot repaints.
struct DmmReadout {
    char digits[48]{}, unit[12]{}, range[32]{}, link[40]{};
    const char *mode = "", *ranging = ""; // Instrument abbreviations with static lifetime.
    uint32_t color = 0;
    bool held = false, relative = false, warning = false;
    ui::FunctionSymbols::Symbol symbol = ui::FunctionSymbols::Symbol::Unknown;
#if !defined(OPENOSC_LITE)
    dmm::HoldProgress holdProgress{};
#endif
};

// The fixed footprint includes a leading sign. Only display preferences change its size.
class DmmOverlay {
public:
    static constexpr int width(bool small, bool status, unsigned digits) {
        const int removed = Options::MaxDmmDigits - digits;
        if (!small) return 120 - 14 * removed;
        // Leave room for the longest range with the header, or a signed REL without it.
        if (status) return 80 - 2 * removed;
        return digits == Options::MinDmmDigits ? 70 : 84 - 8 * removed;
    }
    static constexpr int height(bool small, bool status) { return small ? (status ? 30 : 18) : (status ? 42 : 28); }
    void update(lv_obj_t *parent, const DmmReadout &reading);
    void configure(bool small, bool status, unsigned digits, bool alignRight);
    void hide();
    bool visible() const { return object_ && !lv_obj_is_hidden(object_); }
    lv_obj_t *object() const { return object_; }
    const char *displayDigits() const { return digits_; }
    const DmmReadout &reading() const { return reading_; }
private:
    // Measure once per packet or preference change. A live waveform repaints much more often.
    struct Label {
        const char *text;
        const lv_font_t *font;
        uint32_t color;
        int8_t x, y, spacing;
        uint8_t width;
    };
    Label labels_[6]{}; // Mode, AUTO/MAN, range, warning/REL, digits, unit.
    unsigned count_ = 0;
    void label(const char *text, int x, int baseline, const lv_font_t *font, uint32_t color, int spacing = 0);
    void layout();
    void header(int pad, int room);
    void value(int pad, int room);
    static void draw(lv_event_t *event);
    lv_obj_t *object_ = nullptr;
    DmmReadout reading_;
    char digits_[sizeof(DmmReadout::digits)]{};
    uint8_t limit_ = Options::MaxDmmDigits;
    bool small_ = false, status_ = true, alignRight_ = true;
    bool showSymbol() const { return !status_ && !*reading_.link && reading_.symbol != ui::FunctionSymbols::Symbol::Unknown; }
};
} // namespace openosc::plot
