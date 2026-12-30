#include "openosc/ui/scope/dmm_overlay.hpp"
#include "openosc/ui/components/elements.hpp"
#include "openosc/ui/components/parameter_bar.hpp"
#include "openosc/ui/components/text_fit.hpp"
#include "openosc/ui/fonts.hpp"
#include "openosc/ui/scope/format.hpp"
#include "openosc/ui/text_direction.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace openosc::plot {
namespace {
constexpr uint32_t Blue = 0x67caff, White = 0xe3ecf2, Red = 0xff4b52;
constexpr uint32_t Background = 0x101f2e, Warning = 0xffca42;
using ui::Elements;
using ui::TextFit;
using Symbol = ui::FunctionSymbols::Symbol;

// Pixel-hinted function marks, anchored at the top left. Each bit is one LCD
// pixel. Keep the round signs square and the thermometer upright at both sizes.
// Only the inherently wide symbols (AC/DC and circuit diagrams) span the full width.
constexpr int SignX = 4;
constexpr int signWidth(bool small) { return small ? 9 : 11; }
struct Sign { uint16_t rows[9]; };
Sign compactSign(Symbol s, bool small) {
    switch (s) {
    case Symbol::VoltsDc: case Symbol::MillivoltsDc: case Symbol::AmpsDc: case Symbol::MilliampsDc:
        if (!small) return {{0, 0, 0b11111111111, 0, 0, 0, 0b11101110111}};
        return {{0, 0b111111111, 0, 0, 0b110010011}};
    case Symbol::VoltsAc: case Symbol::MillivoltsAc: case Symbol::AmpsAc: case Symbol::MilliampsAc:
        if (!small) return {{0, 0b00100000000, 0b01010000000, 0b10001000001, 0b10000100001, 0b00000010001, 0b00000001010, 0b00000000100}};
        return {{0b001000000, 0b010100000, 0b100010001, 0b000001010, 0b000000100}};
    case Symbol::Capacitor:
        if (!small) return {{0, 0b00001010000, 0b00001010000, 0b00001010000, 0b11111011111, 0b00001010000, 0b00001010000, 0b00001010000}};
        return {{0b000101000, 0b000101000, 0b111101111, 0b000101000, 0b000101000}};
    case Symbol::Diode: case Symbol::DiodeBeeper:
        if (!small) return {{0, 0b00100001000, 0b00110001000, 0b00111001000, 0b11111111111, 0b00111001000, 0b00110001000, 0b00100001000}};
        return {{0b001000100, 0b001100100, 0b111111111, 0b001100100, 0b001000100}};
    case Symbol::Ohm:
        if (small) return {{0b000111000, 0b001000100, 0b001000100, 0b000101000, 0b001101100}};
        return {{0b00011111000, 0b00100000100, 0b01000000010, 0b01000000010, 0b01000000010, 0b01000000010, 0b00100000100, 0b00010001000, 0b01110001110}};
    case Symbol::Continuity:
        if (small) return {{0b000100000, 0b011101000, 0b011100100, 0b011101000, 0b000100000}};
        return {{0b00001000000, 0b00011001000, 0b00111000100, 0b01111010010, 0b01111010010, 0b01111010010, 0b00111000100, 0b00011001000, 0b00001000000}};
    case Symbol::Temperature:
        if (small) return {{0b000010000, 0b000010000, 0b000010000, 0b000111000, 0b000010000}};
        return {{0b00001110000, 0b00001010000, 0b00001010000, 0b00001010000, 0b00011111000, 0b00111111100, 0b00111111100, 0b00011111000, 0b00001110000}};
    case Symbol::CurrentLoop: case Symbol::CurrentLoopZero: // Percent, as on the meter card.
        if (small) return {{0b001100100, 0b001101000, 0b000010000, 0b000101100, 0b001001100}};
        return {{0b00110000010, 0b01001000100, 0b01001001000, 0b00110010000, 0b00000100000, 0b00001001100, 0b00010010010, 0b00100010010, 0b01000001100}};
    default: return {};
    }
}
void drawSign(lv_layer_t *layer, Symbol symbol, bool small, int x, int y) {
    lv_draw_rect_dsc_t ink;
    lv_draw_rect_dsc_init(&ink);
    ink.bg_color = lv_color_hex(Blue);
    const Sign sign = compactSign(symbol, small);
    const int width = signWidth(small);
    y += small ? 2 : 3;
    for (const auto row : sign.rows) {
        for (int i = 0; i < width;) {
            const auto lit = [&](int col) { return row & (1u << (width - 1 - col)); };
            if (!lit(i)) { ++i; continue; }
            const int start = i++;
            while (i < width && lit(i)) ++i;
            const lv_area_t run{x + start, y, x + i - 1, y};
            lv_draw_rect(layer, &ink, &run);
        }
        ++y;
    }
}

// Round the formatted decimal directly, after prefix, REL and loop conversion. Counting
// display positions includes the zero before a point, never the sign or the point itself.
// Drop only fractional places, even when the whole part already exceeds the budget.
void limitDigits(char *text, unsigned limit) {
    if (limit == Options::MaxDmmDigits) return;
    char *first = text + (*text == '-');
    char *point = first + std::strspn(first, "0123456789");
    if (point == first || *point != '.' || point[1 + std::strspn(point + 1, "0123456789")]) return;
    const unsigned whole = unsigned(point - first);
    const unsigned places = limit > whole ? limit - whole : 0;
    if (std::strlen(point + 1) <= places) return;
    const bool up = point[1 + places] >= '5';
    char *end = places ? point + 1 + places : point;
    *end = 0;
    if (up) {
        while (end != first) {
            --end;
            if (*end == '.') continue;
            if (*end != '9') { ++*end; return; }
            *end = '0';
        }
        // All nines. Reuse a discarded place for the carry (9.999 -> 10.0).
        *first = '1';
        *point = '0';
        if (places > 1) point[1] = '.';
        else point[1] = 0;
    } else if (first != text && !first[std::strspn(first, "0.")]) {
        std::memmove(text, first, std::strlen(first) + 1); // No negative zero.
    }
}

} // namespace

// Baselines stay aligned when the number uses a larger face than the unit.
void DmmOverlay::label(const char *text, int x, int baseline, const lv_font_t *font, uint32_t color, int spacing) {
    if (!*text) return;
    const int y = baseline - font->line_height + font->base_line;
    const int w = TextFit::width(text, font, spacing);
    labels_[count_++] = {text, font, color, int8_t(x), int8_t(y), int8_t(spacing), uint8_t(w)};
}

void DmmOverlay::layout() {
    count_ = 0;
    std::memcpy(digits_, reading_.digits, sizeof digits_);
    limitDigits(digits_, limit_);
    const int w = width(small_, status_, limit_);
    const int pad = w < 96 ? 3 : 5;
    if (status_) header(pad, w - 2 * pad);
    value(pad, w - 2 * pad);
}

// A held reading keeps its own range. A lost link takes the range's place until packets resume.
void DmmOverlay::header(int x, int room) {
    const auto &r = reading_;
    const char *range = *r.link ? r.link : r.range;
    const char *ranging = *r.link ? "" : r.ranging;
    const char *mode = r.mode;
    const int gap = *range && *ranging ? (room < 88 ? 2 : 3) : 0;
    // The 9 px face contains instrument symbols only. Link messages use the localized face.
    const auto *font = small_ ? &openosc_ibm_9 : Elements::font(11);
    const auto *rangeFont = *r.link ? Elements::font(11) : font;
    // Tighten the range first, then AUTO/MAN and the mode only if still needed.
    const int autoWidth = TextFit::width(ranging, font);
    const int rangeWidth = TextFit::width(range, rangeFont);
    int modeWidth = TextFit::width(mode, font);
    const int remaining = room - autoWidth - gap - rangeWidth;
    if (modeWidth + 2 > remaining && !std::strcmp(mode, "AC VFC")) {
        mode = "VFC";
        modeWidth = TextFit::width(mode, font);
    }
    const int rangeSpacing = modeWidth + 2 > remaining && !*r.link ? -1 : 0;
    const int rangeX = x + room - (rangeSpacing ? TextFit::width(range, rangeFont, -1) : rangeWidth);
    const int autoSpacing = x + modeWidth + 2 > rangeX - gap - autoWidth ? -1 : 0;
    const int rangingX = rangeX - gap - (autoSpacing ? TextFit::width(ranging, font, -1) : autoWidth);
    const int baseline = small_ ? 11 : 13;
    const int modeSpacing = x + modeWidth + 2 > rangingX ? -1 : 0;
    if (!modeSpacing || x + TextFit::width(mode, font, -1) + 2 <= rangingX)
        label(mode, x, baseline, font, Blue, modeSpacing);
    label(ranging, rangingX, baseline, font, Blue, autoSpacing);
    label(range, rangeX, baseline, rangeFont, *r.link ? Warning : White, rangeSpacing);
}

// IBM Plex Sans uses tabular digits. Measure the signed form even for positive readings so
// crossing zero keeps the same face and a right-aligned reading keeps its decimal point.
void DmmOverlay::value(int x, int room) {
    const auto &r = reading_;
    // Center the visible capitals and digits in the value row, excluding font descenders.
    const int row = height(small_, false);
    const int top = height(small_, status_) - row;
    const auto centered = [&](const lv_font_t *f) {
        return top + TextFit::capitalsTop(f, row) + f->line_height - f->base_line;
    };
    const auto *meta = Elements::font(small_ ? 11 : 12);
    const bool lost = !status_ && *r.link;
    const char *text = lost ? r.link : digits_;
    const char *unit = lost ? "" : r.unit;
    const bool number = std::strpbrk(text, "0123456789") && std::strspn(text, "-.0123456789") == std::strlen(text);
    const bool rel = r.relative && !lost;
    const char *flag = r.warning ? (rel ? "! REL" : "!") : rel ? "REL" : "";
    const auto *flags = small_ ? &openosc_ibm_9 : meta;
    const int flagWidth = *flag ? TextFit::width(flag, flags) + (small_ ? 1 : 3) : 0;
    const bool icon = showSymbol();
    const int iconEnd = icon ? SignX + signWidth(small_) + 2 : 0;
    const int left = x + flagWidth;
    const bool reserve = number && *text != '-';
    int available = 0;
    const auto fit = [&](bool engineering) {
        const auto *units = Elements::font(small_ ? (flagWidth || engineering ? 11 : 12) : 14);
        const int gap = *unit ? (small_ ? 2 : 4) : 0;
        const int unitX = x + room - TextFit::width(unit, units);
        const int valueRight = unitX - gap;
        for (const int size : {24, 14, 12, 11}) {
            if (small_ && size > 14) continue;
            const auto *font = Elements::font(size);
            const int minusWidth = number ? TextFit::width("-", font) : 0;
            // Choose spacing for a full signed decimal so short readings keep the same pitch.
            const bool tight = icon && small_ && size == 14 && number &&
                TextFit::width("-.", font) + limit_ * TextFit::width("0", font) > valueRight - std::max(left, iconEnd - minusWidth);
            const int spacing = number && (size == 24 || tight || (size == 11 && room < 80)) ? -1 : 0;
            const int minus = number ? minusWidth + spacing : 0;
            // The minus can sit below the icon. Keep the first digit clear in both alignments.
            const int first = std::max(left, iconEnd - minus) + (reserve ? minus : 0);
            available = valueRight - first;
            const int last = valueRight - TextFit::width(text, font, spacing);
            if (last < first) continue;
            const int start = alignRight_ ? last : std::max(first, (left + last) / 2);
            const int baseline = centered(font);
            const int flagBase = icon ? (small_ ? 15 : 22) : baseline;
            label(flag, x, flagBase, flags, r.warning ? Warning : Blue);
            label(text, start, baseline, font, r.color, spacing);
            // Leave the bottom inner row clear even for the tails of µ and p.
            const int lift = small_ && (*unit == 'p' || !std::strncmp(unit, "µ", 2)) ? 2 : 0;
            label(unit, unitX - (last - start), baseline - lift, units, Blue);
            return true;
        }
        return false;
    };
    if (fit(false)) return;
    // A scaled loop span can exceed the width even at the smallest face. Use the
    // original number to avoid double rounding. Keep the unit separate (100k CFM).
    if (number && !lost) {
        char *end;
        const double value = std::strtod(r.digits, &end);
        if (!*end && std::abs(value) >= 1000) {
            for (unsigned precision = limit_; precision >= Options::MinDmmDigits; --precision) {
                if (Format::quantity(value, "", digits_, sizeof digits_, precision) && fit(true)) return;
            }
        }
    }
    // Never crop an unrepresentable value to a shorter, plausible measurement.
    ui::TextDiagnostics::drawn("DMM overlay", text, Elements::font(11), available);
    std::strcpy(digits_, r.warning ? "! ---" : "---");
    const int spare = room - TextFit::width(digits_, meta);
    label(digits_, x + (alignRight_ ? spare : spare / 2), centered(meta), meta, r.warning ? Warning : r.color);
}

void DmmOverlay::update(lv_obj_t *parent, const DmmReadout &reading) {
    if (!object_) {
        object_ = lv_obj_create(parent);
        lv_obj_remove_style_all(object_);
        lv_obj_set_scrollable(object_, false);
        lv_obj_add_event_cb(object_, draw, LV_EVENT_DRAW_MAIN, this);
    }
    reading_ = reading;
    // The warning sign always uses amber. Respect the meter's choice for the
    // digits only when it is legible against the overlay's fixed background.
    if (reading_.warning && ui::ParameterBar::contrast(reading_.color, Background) < ui::ParameterBar::MinimumContrast)
        reading_.color = Warning;
    layout();
    lv_obj_set_hidden(object_, false);
    lv_obj_invalidate(object_);
}
void DmmOverlay::configure(bool small, bool status, unsigned digits, bool alignRight) {
    const bool resized = small_ != small || status_ != status || limit_ != digits;
    const bool changed = resized || alignRight_ != alignRight;
    alignRight_ = alignRight;
    limit_ = digits;
    small_ = small;
    status_ = status;
    const int w = width(small, status, digits), h = height(small, status);
    if (resized || lv_obj_get_style_width(object_, LV_PART_MAIN) != w)
        lv_obj_set_size(object_, w, h);
    if (changed) layout();
}
void DmmOverlay::hide() {
    if (object_) lv_obj_set_hidden(object_, true);
}
void DmmOverlay::draw(lv_event_t *event) {
    const auto &self = *static_cast<DmmOverlay *>(lv_event_get_user_data(event));
    const auto &r = self.reading_;
    auto *layer = lv_event_get_layer(event);
    lv_area_t box;
    lv_obj_get_coords(self.object_, &box);
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = lv_color_hex(Background);
    rect.radius = 6;
    rect.border_width = r.held ? 2 : 1;
    rect.border_color = lv_color_hex(r.held ? Red : 0x7795ad);
    lv_draw_rect(layer, &rect, &box);
    if (self.showSymbol()) drawSign(layer, r.symbol, self.small_, box.x1 + SignX, box.y1);
#if !defined(OPENOSC_LITE)
    const auto progress = r.holdProgress;
    if (progress.remainingPercent || progress.autoHeld) {
        // The inner edge stays visible alongside a held snapshot's red border.
        const int span = lv_area_get_width(&box) - 16;
        const int length = progress.autoHeld ? 12 : (span * progress.remainingPercent + 99) / 100;
        const int x = box.x1 + 8 + (progress.autoHeld ? (span - length) / 2 : 0);
        const lv_area_t line{x, box.y2 - 2, x + length - 1, box.y2 - 2};
        lv_draw_rect_dsc_t ink;
        lv_draw_rect_dsc_init(&ink);
        ink.bg_color = lv_color_hex(progress.autoHeld ? Blue : 0xffbd4d);
        lv_draw_rect(layer, &ink, &line);
    }
#endif
    for (unsigned i = 0; i < self.count_; ++i) {
        const auto &part = self.labels_[i];
        lv_draw_label_dsc_t d;
        ui::TextDirection::init(d);
        d.font = part.font;
        d.text = part.text;
        d.letter_space = part.spacing;
        d.color = lv_color_hex(part.color);
        const int x = box.x1 + part.x, y = box.y1 + part.y;
        const lv_area_t bounds{x, y, x + part.width - 1, y + part.font->line_height - 1};
        lv_draw_label(layer, &d, &bounds);
    }
}
} // namespace openosc::plot
