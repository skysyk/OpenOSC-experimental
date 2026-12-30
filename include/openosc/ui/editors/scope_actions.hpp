#pragma once
#include "openosc/generator/waveform.hpp"
#include "openosc/ui/editors/mapped_list.hpp"
#include "openosc/ui/scope/options.hpp"
#include <cstdio>

namespace openosc::ui {
// ANALYZE's rows, flat: panels to open (Display, Measurements, Acquisition, Decoder, Bode), the pages
// that group the rest (Save waveform, Position & reset), actions, and the cursor lines (a choice: Off,
// Time, Level, Time+Level), taken at once. ANAL:ACT names the actions; AnalyzeMenu shows them nested.
class ScopeActions final : public PropertyList {
public:
    // Bode: the frequency response analysis (GitHub #72), with either board's generator (ZT703S DAC, ZT706S module).
    // The waveform saves are the gzip ones only (GitHub #187); ScopeRecorder keeps its plain RAW and CSV formats.
    // Eye: the eye diagram (docs/EYE_DIAGRAM.md), its settings page once the view shows it.
    enum Action { Display, Measurements, Cursors, Acquisition, Decoder, ArmSingle, SaveCsvGz, SaveRawGz, Spectrum,
                  CenterChannels, ResetPan, TriggerMidpoint, Bode, CenterTrigger, ResetZoom, SaveWaveform, PositionReset, Eye, Clone,
                  ScopeDmm, Overlay, Corner, Startup, TextSize, StatusBar, DigitLimit, TextAlign, All };
    static constexpr unsigned Count = All;
    explicit ScopeActions(const plot::Options &options = {}, bool parallel = false, bool restore = false, bool last = false)
        : cursors_(options.cursors), corner_(options.dmmCorner), digits_(options.dmmDigits),
          small_(options.dmmSmall), alignRight_(options.dmmAlignRight), statusBar_(options.dmmStatusBar),
          parallel_(parallel), restore_(restore), last_(last),
          spectrum_(options.showsSpectrum()) {}
    const char *title() const override { return tr(TextId::AnalyzeTitle); }
    unsigned count() const override { return Count; }
    PropertyKind kind(unsigned row) const override {
        switch (row) {
        case Cursors: case Corner: case DigitLimit: case TextSize: case TextAlign: case Startup: return PropertyKind::Choice;
        case Overlay: case StatusBar: return PropertyKind::Toggle;
        case ScopeDmm: return PropertyKind::Page;
        case Display: case Measurements: case Acquisition: case Decoder: case Bode: case SaveWaveform: case PositionReset: case Eye: case Clone: return PropertyKind::Page;
        default: return PropertyKind::Action;
        }
    }
    TextId nameId(unsigned row) const override {
        using T = TextId;
        static constexpr T names[] = {T::AnalyzeDisplay, T::ShortcutMeasurements, T::AnalyzeCursors, T::ShortcutAcquisition,
            T::AnalyzeProtocolDecoder, T::AnalyzeRearmSingle, T::ScopeSaveCsvGz, T::ScopeSaveRawGz, T::AnalyzeSpectrum,
            T::AnalyzeCenterChannels, T::AnalyzeResetPan, T::AnalyzeTriggerMidpoint, T::AnalyzeBode, T::TriggerCenter,
            T::ResetZoomPan, T::ScopeSaveWaveform, T::ScopePositionAndReset, T::EyeSettings, T::AnalyzeWaveformClone,
            T::ScopeDmmMode, T::DmmOverlay, T::OverlayPosition, T::AtStartup, T::OverlayTextSize, T::SettingsStatusBar, T::OverlayDigitLimit,
            T::OverlayTextAlign};
        static_assert(sizeof names / sizeof *names == Count);
        return row == Spectrum && spectrum_ ? T::AnalyzeSpectrumSettings : row < Count ? names[row] : T::Count;
    }
    unsigned options(unsigned row) const override {
        if (row == DigitLimit) return plot::Options::MaxDmmDigits - plot::Options::MinDmmDigits + 1;
        return row == Corner ? unsigned(plot::DmmCorner::Count) : row == Cursors ? 4 : (row == Startup || row == TextSize || row == TextAlign) ? 2 : PropertyList::options(row);
    }
    void value(unsigned row, char *output, size_t capacity) const override {
        if (row == Startup && restore_)
            i18n::format<TextId::RestoreLastState>(output, capacity, tr(last_ ? TextId::On : TextId::Off));
        else PropertyList::value(row, output, capacity);
    }
    unsigned option(unsigned row) const override {
        if (row == Overlay) return parallel_;
        if (row == Corner) return unsigned(corner_);
        if (row == DigitLimit) return plot::Options::MaxDmmDigits - digits_;
        if (row == TextSize) return small_;
        if (row == TextAlign) return alignRight_;
        if (row == StatusBar) return statusBar_;
        if (row == Startup) return restore_;
        return row == Cursors ? unsigned(cursors_.time) | unsigned(cursors_.voltage) << 1 : 0;
    }
    void optionName(unsigned row, unsigned index, char *output, size_t capacity) const override {
        if (row == DigitLimit && index < options(row)) {
            if (!index) i18n::copy(output, capacity, TextId::StatisticMaximum);
            else std::snprintf(output, capacity, "%u", plot::Options::MaxDmmDigits - index);
            return;
        }
        if (row == TextSize) { i18n::copy(output, capacity, index ? TextId::OverlayTextSmall : TextId::OverlayTextNormal); return; }
        if (row == TextAlign) { i18n::copy(output, capacity, index ? TextId::OverlayAlignRight : TextId::OverlayAlignCenter); return; }
        if (row == Startup) { i18n::copy(output, capacity, index ? TextId::RestoreLast : TextId::Off); return; }
        if (row == Corner && index < options(row)) {
            static constexpr TextId corners[] = {TextId::TopLeft, TextId::TopRight, TextId::BottomLeft, TextId::BottomRight};
            i18n::copy(output, capacity, corners[index]); return;
        }
        if (row != Cursors) return PropertyList::optionName(row, index, output, capacity);
        static constexpr TextId names[2][4] = {{TextId::Off, TextId::CursorTime, TextId::CursorLevel, TextId::CursorTimeLevel},
                                               {TextId::Off, TextId::CursorFrequency, TextId::CursorLevel, TextId::CursorFrequencyLevel}};
        i18n::copy(output, capacity, names[spectrum_][index & 3]);
    }
    bool choose(unsigned row, unsigned index) override {
        if (index >= options(row)) return false;
        if (row == Overlay) { parallel_ = index; return true; }
        if (row == Corner) { corner_ = plot::DmmCorner(index); return true; }
        if (row == DigitLimit) { digits_ = plot::Options::MaxDmmDigits - index; return true; }
        if (row == TextSize) { small_ = index; return true; }
        if (row == TextAlign) { alignRight_ = index; return true; }
        if (row == StatusBar) { statusBar_ = index; return true; }
        if (row == Startup) { restore_ = index; return true; }
        if (row != Cursors) return false;
        cursors_.time = index & 1; cursors_.voltage = index & 2;
        return true;
    }
    unsigned digitLimit() const { return digits_; }
    const plot::CursorOptions &cursors() const { return cursors_; }
private:
    plot::CursorOptions cursors_;
    plot::DmmCorner corner_;
    uint8_t digits_;
    bool small_, alignRight_, statusBar_, parallel_, restore_, last_;
    bool spectrum_ = false; // An FFT view: the Spectrum row opens its fields.
};
// ANALYZE as the keys show it (GitHub #201 menu map): the first screen chooses what to capture, how
// to show it and what to measure, then its actions; below a line the analyses (FFT, eye diagram, decoder, waveform clone, Bode) close the list.
class AnalyzeMenu final : public MappedList {
public:
    enum class Page : uint8_t { Root, Save, Position, ScopeDmm, Count };
    AnalyzeMenu(ScopeActions &actions, Page page) : MappedList(actions), page_(unsigned(page) < unsigned(Page::Count) ? page : Page::Root) {}
    // The page and row an action is shown on (the root first); false: none (Root, row 0).
    static bool locate(unsigned action, Page &page, unsigned &row) {
        for (unsigned p = 0; p < unsigned(Page::Count); ++p)
            for (unsigned r = 0; r < size(Page(p)); ++r)
                if (at(Page(p), r) == action) { page = Page(p); row = r; return true; }
        page = Page::Root; row = 0;
        return false;
    }
    // The page a Page row of the root opens (Count: another panel's).
    static Page opens(unsigned action) {
        if (action == ScopeActions::ScopeDmm) return Page::ScopeDmm;
        return action == ScopeActions::SaveWaveform ? Page::Save : action == ScopeActions::PositionReset ? Page::Position : Page::Count;
    }
    // The root's row a page is entered from.
    static unsigned parent(Page page) {
        Page shown; unsigned row = 0;
        locate(page == Page::ScopeDmm ? ScopeActions::ScopeDmm : page == Page::Save ? ScopeActions::SaveWaveform : ScopeActions::PositionReset, shown, row);
        return row;
    }
    Page page() const { return page_; }
    const char *title() const override {
        if (page_ == Page::ScopeDmm) return tr(TextId::ScopeDmmMode);
        return page_ == Page::Root ? source().title() : tr(page_ == Page::Save ? TextId::ScopeSaveWaveform : TextId::ScopePositionAndReset);
    }
    unsigned count() const override { return size(page_); }
    unsigned map(unsigned row) const override { return at(page_, row); }
#if !defined(OPENOSC_LITE)
    bool separatorAbove(unsigned row) const override { return page_ == Page::Root && at(page_, row) == ScopeActions::Spectrum; }
#endif
private:
#if defined(OPENOSC_LITE)
    static unsigned size(Page page) { return page == Page::ScopeDmm ? 7 : page == Page::Root ? 7 : page == Page::Position ? 5 : 0; }
#else
    // PWM-only generators support neither arbitrary tables nor the sine output used by Bode.
    static unsigned size(Page page) { return page == Page::ScopeDmm ? 7 : page == Page::Root ? (generator::PwmOnly ? 11 : 13) : page == Page::Save ? 2 : page == Page::Position ? 5 : 0; }
#endif
    static unsigned at(Page page, unsigned row) {
        using A = ScopeActions;
        // What to capture, show and measure, then the actions; under a line, the analyses.
#if defined(OPENOSC_LITE)
        static constexpr uint8_t root[] = {A::Display, A::Acquisition, A::Measurements, A::ScopeDmm, A::Cursors, A::ArmSingle, A::PositionReset};
#else
        static constexpr uint8_t root[] = {A::Display, A::Acquisition, A::Measurements, A::ScopeDmm, A::Cursors, A::ArmSingle, A::PositionReset,
                                           A::SaveWaveform, A::Spectrum, A::Eye, A::Decoder, A::Clone, A::Bode};
        static constexpr uint8_t save[] = {A::SaveCsvGz, A::SaveRawGz};
#endif
        static constexpr uint8_t scopeDmm[] = {A::Overlay, A::Corner, A::TextSize, A::TextAlign, A::DigitLimit, A::StatusBar, A::Startup};
        static constexpr uint8_t position[] = {A::ResetPan, A::CenterChannels, A::CenterTrigger, A::TriggerMidpoint, A::ResetZoom};
        if (row >= size(page)) return A::Count;
        if (page == Page::ScopeDmm) return scopeDmm[row];
#if defined(OPENOSC_LITE)
        return page == Page::Root ? root[row] : position[row];
#else
        return page == Page::Root ? root[row] : page == Page::Save ? save[row] : position[row];
#endif
    }
    Page page_;
};
} // namespace openosc::ui
