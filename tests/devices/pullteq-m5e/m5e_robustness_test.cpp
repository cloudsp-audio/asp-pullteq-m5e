// Plan pullteq-m5e-A-T03: harness device_robustness on PullteqM5e.
// Not applicable: gain reduction, attack and release (no dynamics); aliasing and phase (judged
// with oversampling, a later stage).
#include "common/DeviceHarness.h"
#include "devices/pullteq-m5e/PullteqM5e.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <limits>
#include <memory>
#include <type_traits>

using analog::pullteq_m5e::PullteqM5e;
using analog::pullteq_m5e::PullteqM5eConfig;
using analog_test::Buffer;

static_assert(std::is_base_of_v<analog::DeviceProcessor, PullteqM5e>);
static_assert(std::is_final_v<PullteqM5e>);
static_assert(std::is_default_constructible_v<PullteqM5e>);
static_assert(!std::is_convertible_v<PullteqM5eConfig, PullteqM5e>, "constructor must be explicit");

namespace {

enum class Setting { defaults, allMaximum, keyOut };

analog_test::DeviceUnderTest deviceUnderTest(Setting setting) {
    analog_test::DeviceUnderTest dut;
    dut.make = [setting] {
        auto device = std::make_unique<PullteqM5e>();
        if (setting != Setting::defaults)
            for (const char *pot : {"low_peak_boost", "dip_atten", "high_peak_boost"})
                REQUIRE(device->setParameter(pot, 10.0));
        if (setting == Setting::keyOut)
            REQUIRE(device->setParameter("eq_in", 0.0));
        return device;
    };
    dut.numChannels = 2;
    // spec section 5 "Channel differences": two identical, unlinked mono units.
    dut.channelsSymmetric = true;
    // spec section 5 "Noise floor": below -94 dBFS. Used here for what is left after the tail; a
    // fresh instance must give exact zeros (own test case below).
    dut.silenceMaxAbs = static_cast<float>(analog_test::dbToGain(-94.0));
    // spec S6: high-pass corner near 3 Hz, so the slow part of the test noise is cancelled.
    dut.dcFromInversePair = true;
    return dut;
}

} // namespace

TEST_CASE("device_robustness: pullteq-m5e, defaults", "[harness_defaults]") {
    analog_test::runDeviceRobustness(deviceUnderTest(Setting::defaults));
}

TEST_CASE("device_robustness: pullteq-m5e, all amounts 10", "[harness_maximum]") {
    analog_test::runDeviceRobustness(deviceUnderTest(Setting::allMaximum));
}

TEST_CASE("device_robustness: pullteq-m5e, key OUT", "[harness_key_out]") {
    analog_test::runDeviceRobustness(deviceUnderTest(Setting::keyOut));
}

TEST_CASE("device_robustness: pullteq-m5e, silence into a fresh or reset instance is exact zero",
          "[input_checks]") {
    for (const Setting setting : {Setting::defaults, Setting::allMaximum, Setting::keyOut})
        for (const double rate : analog_test::kSampleRates) {
            INFO("setting " << static_cast<int>(setting) << ", rate " << rate);
            const auto device = analog_test::makePrepared(deviceUnderTest(setting), rate, 2);
            const Buffer zeros(2, analog_test::silence(analog_test::samplesFor(rate, 0.5)));
            const auto schedule = analog_test::fixedSchedule(zeros[0].size(), 64);
            CHECK(analog_test::maxAbs(analog_test::render(*device, zeros, schedule)) == 0.0);
            const Buffer program = analog_test::programSignal(rate, 2, 0xA501);
            analog_test::render(*device, program,
                                analog_test::fixedSchedule(program[0].size(), 64));
            device->reset();
            CHECK(analog_test::maxAbs(analog_test::render(*device, zeros, schedule)) == 0.0);
        }
}

// Plan A-T07: "Invalid input becomes silence".
TEST_CASE("device_robustness: pullteq-m5e, NaN and infinite input count as silence",
          "[input_checks]") {
    constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
    constexpr float kInfinity = std::numeric_limits<float>::infinity();
    for (const double rate : {44100.0, 48000.0, 192000.0}) {
        INFO("rate " << rate);
        const auto dut = deviceUnderTest(Setting::allMaximum);
        const Buffer clean = analog_test::programSignal(rate, 2, 0xBAD1);
        Buffer invalid = clean;
        Buffer zeroed = clean;
        const std::size_t from = clean[0].size() / 3;
        const float values[] = {kNan, kInfinity, -kInfinity};
        // Only the left channel is hit: the right one must not notice.
        for (std::size_t i = 0; i < 300; ++i) {
            invalid[0][from + i] = values[i % 3];
            zeroed[0][from + i] = 0.0f;
        }
        const auto schedule = analog_test::fixedSchedule(clean[0].size(), 64);
        const auto run = [&](const Buffer &input) {
            return analog_test::render(*analog_test::makePrepared(dut, rate, 2), input, schedule);
        };
        const Buffer out = run(invalid);
        const Buffer expected = run(zeroed);
        CHECK(analog_test::allFinite(out));
        INFO(analog_test::describeDifference(expected, out));
        CHECK(analog_test::bitIdentical(expected, out));
        CHECK(analog_test::bitIdentical({run(clean)[1]}, {out[1]}));
    }
}
