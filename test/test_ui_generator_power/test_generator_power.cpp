#include "openosc/application/generator_startup.hpp"
#include "openosc/platform/control_latch.hpp"
#include "openosc/generator/module_link.hpp"
#include "openosc/settings/preferences_json.hpp"
#include "openosc/settings/setting_paths.hpp"
#include "openosc/ui/settings/properties.hpp"
#include <cstring>
#include <unity.h>

using namespace openosc;

// Stand in for the hardware shift register. The real write path still updates
// the cached word and applies the board mask.
static uint16_t latched;
void openosc::ControlLatch::apply(uint16_t value) { latched = value; }

void setUp() {}
void tearDown() {}

void test_module_power_setting() {
    Preferences prefs;
    const char old[] = R"({"schema":1,"generator":{"startup_output":"restore","last_output":true}})";
    TEST_ASSERT_TRUE(PreferencesJson::parse(old, sizeof old - 1, prefs));
    TEST_ASSERT_TRUE(prefs.generatorModulePower);
    TEST_ASSERT_TRUE(GeneratorStartup::restores(prefs, true));
    const auto *setting = SettingPaths::find("generator.module_power");
    ui::SettingsMenu menu;
    menu.open(ui::SettingsPage::PowerGenerator, ui::SettingsAction::GeneratorModulePower);
    ui::SettingsProperties rows(menu, prefs, prefs.scope.runMode);
    const char off[] = R"({"schema":1,"generator":{"module_power":false}})";
    Preferences decoded;
    TEST_ASSERT_TRUE(PreferencesJson::parse(off, sizeof off - 1, decoded));
#if OPENOSC_BOARD == 706
    TEST_ASSERT_FALSE(decoded.generatorModulePower);
    TEST_ASSERT_NOT_NULL(setting);
    const auto row = menu.selected();
    TEST_ASSERT_EQUAL(int(ui::SettingsAction::GeneratorModulePower), int(menu.entry(row).action));
    TEST_ASSERT_EQUAL(int(ui::PropertyKind::Toggle), int(rows.kind(row)));
    TEST_ASSERT_EQUAL_UINT(1, rows.option(row));
    TEST_ASSERT_TRUE(rows.choose(row, 0));
    TEST_ASSERT_FALSE(rows.preferences().generatorModulePower);
    TEST_ASSERT_FALSE(rows.choose(row, 2));

    Preferences chosen;
    bool changed = false;
    TEST_ASSERT_EQUAL(int(SettingPaths::Status::Ok), int(SettingPaths::choose(prefs, *setting, "OFF", chosen, changed)));
    TEST_ASSERT_TRUE(changed);
    TEST_ASSERT_TRUE(SettingPaths::same(chosen, rows.preferences(), *setting));
    static char json[PreferencesJson::MaxBytes + 1];
    const auto bytes = PreferencesJson::encodeFile(chosen, json, sizeof json);
    TEST_ASSERT_GREATER_THAN_UINT(0, bytes);
    TEST_ASSERT_TRUE(PreferencesJson::parse(json, bytes, decoded));
    TEST_ASSERT_FALSE(decoded.generatorModulePower);
    TEST_ASSERT_TRUE(decoded.generatorReference);
    TEST_ASSERT_TRUE(decoded.generatorLastOutput);
    TEST_ASSERT_FALSE(GeneratorStartup::restores(decoded, true));
    TEST_ASSERT_EQUAL(int(SettingPaths::Status::Ok), int(SettingPaths::choose(decoded, *setting, "ON", chosen, changed)));
    TEST_ASSERT_TRUE(changed);
    TEST_ASSERT_TRUE(GeneratorStartup::restores(chosen, true));
    TEST_ASSERT_GREATER_THAN_UINT(0, PreferencesJson::encodeFile(chosen, json, sizeof json));
    TEST_ASSERT_NULL(std::strstr(json, "module_power"));
    const char bad[] = R"({"schema":1,"generator":{"module_power":"off"}})";
    TEST_ASSERT_FALSE(PreferencesJson::parse(bad, sizeof bad - 1, decoded));
#else
    TEST_ASSERT_TRUE(decoded.generatorModulePower);
    TEST_ASSERT_NULL(setting);
    for (unsigned i = 0; i < rows.count(); ++i)
        TEST_ASSERT_NOT_EQUAL(int(ui::SettingsAction::GeneratorModulePower), int(menu.entry(i).action));
#endif
}

void test_live_power_preserves_the_latest_frontend_word() {
    constexpr uint16_t mask = OPENOSC_BOARD == 706 ? 0x0400 : 0;
    TEST_ASSERT_FALSE(ControlLatch::generatorInhibited());
    for (unsigned word = 0; word <= 0xffff; ++word) {
        ControlLatch::write(word);
        TEST_ASSERT_EQUAL_HEX16(word, latched);
        ControlLatch::generatorPower(false);
        TEST_ASSERT_EQUAL_HEX16(word & ~mask, latched);
        TEST_ASSERT_EQUAL(OPENOSC_BOARD == 706, ControlLatch::generatorInhibited());
        // Range, mode or channel changes while off must survive power restoration.
        const uint16_t changed = word ^ 0xffff;
        ControlLatch::write(changed);
        TEST_ASSERT_EQUAL_HEX16(changed & ~mask, latched);
        ControlLatch::generatorPower(true);
        TEST_ASSERT_EQUAL_HEX16(changed, latched);
    }
}

#if OPENOSC_BOARD == 706
void test_power_loss_discards_frames_and_late_acknowledgements() {
    generator::ModuleLink link;
    generator::ModuleWave::Frame wave{}, zero{};
    wave.acknowledge = 11;
    zero.acknowledge = 22;
    for (unsigned phase = 0; phase < 3; ++phase) {
        link.submit(wave);
        if (phase > 0) link.begin(0);
        if (phase > 1) link.sent(1);
        link.submitOff(zero);
        link.submit(wave);
        link.powerLost();
        TEST_ASSERT_FALSE(link.busy());
        TEST_ASSERT_FALSE(link.offQueued());
        TEST_ASSERT_FALSE(link.received(11));
        TEST_ASSERT_EQUAL_UINT(0, link.attempts());
        link.submitOff(zero);
        TEST_ASSERT_EQUAL_UINT(22, link.begin(5).acknowledge);
        link.sent(600);
        TEST_ASSERT_FALSE(link.received(11));
        TEST_ASSERT_TRUE(link.received(22));
        TEST_ASSERT_FALSE(link.busy());
    }
}
#endif

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_module_power_setting);
    RUN_TEST(test_live_power_preserves_the_latest_frontend_word);
#if OPENOSC_BOARD == 706
    RUN_TEST(test_power_loss_discards_frames_and_late_acknowledgements);
#endif
    return UNITY_END();
}
