// Plan pullteq-m5e-A-T03: parameter table, clamping, unknown IDs, configuration, latency and tail.
// Not applicable: gain reduction, attack and release (no dynamics); aliasing and phase (judged
// with oversampling, a later stage).
#include "common/DeviceHarness.h"
#include "devices/pullteq-m5e/PullteqM5e.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"
#include "devices/pullteq-m5e/PullteqM5eParameters.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

using analog::pullteq_m5e::parameterCount;
using analog::pullteq_m5e::parameterInfo;
using analog::pullteq_m5e::PullteqM5e;
using analog::pullteq_m5e::PullteqM5eConfig;
using analog_test::Buffer;
using analog_test::Channel;
using analog_test::Rng;

namespace {

constexpr double kRate = 48000.0;
constexpr double kHuge = 1.0e9;
constexpr double kNan = std::numeric_limits<double>::quiet_NaN();

struct ExpectedParameter {
    std::string_view id;
    double minimum, maximum, defaultValue;
};

// spec section 3 "Parameters", in the order of the plan's enum.
constexpr ExpectedParameter kExpected[] = {
    {"low_peak_freq", 200.0, 1000.0, 500.0},
    {"low_peak_boost", 0.0, 10.0, 0.0},
    {"dip_freq", 200.0, 7000.0, 1500.0},
    {"dip_atten", 0.0, 10.0, 0.0},
    {"high_peak_freq", 1500.0, 5000.0, 3000.0},
    {"high_peak_boost", 0.0, 10.0, 0.0},
    {"eq_in", 0.0, 1.0, 1.0},
};

// Every parameter audible, so a clamp to the wrong end shows.
constexpr std::array<double, parameterCount> kAudible{500.0, 6.0, 1500.0, 6.0, 3000.0, 6.0, 1.0};

void setAll(PullteqM5e &device, const std::array<double, parameterCount> &values) {
    for (std::size_t i = 0; i < parameterCount; ++i)
        REQUIRE(device.setParameter(kExpected[i].id, values[i]));
}

Buffer noiseInput() {
    Rng rng(0xC1A3);
    return {analog_test::whiteNoise(rng, 24000, 0.1)};
}

Buffer renderPrepared(PullteqM5e &device) {
    const Buffer input = noiseInput();
    return analog_test::render(device, input, analog_test::fixedSchedule(input[0].size(), 64));
}

Buffer renderWith(std::size_t parameter, double value) {
    PullteqM5e device;
    setAll(device, kAudible);
    device.setParameter(kExpected[parameter].id, value);
    device.prepare(kRate, 512, 1);
    Buffer out = renderPrepared(device);
    CHECK(analog_test::allFinite(out));
    CHECK(device.getStageResetCount() == 0u);
    return out;
}

} // namespace

TEST_CASE("pullteq-m5e api: parameter table equals the spec", "[api]") {
    STATIC_REQUIRE(parameterCount == std::size(kExpected));
    for (std::size_t i = 0; i < parameterCount; ++i) {
        INFO("parameter " << i << " " << kExpected[i].id);
        CHECK(parameterInfo[i].id == kExpected[i].id);
        CHECK(parameterInfo[i].minimum == kExpected[i].minimum);
        CHECK(parameterInfo[i].maximum == kExpected[i].maximum);
        CHECK(parameterInfo[i].defaultValue == kExpected[i].defaultValue);
    }
}

TEST_CASE("pullteq-m5e api: a new device runs on the spec defaults", "[api]") {
    PullteqM5e untouched;
    untouched.prepare(kRate, 512, 1);
    PullteqM5e explicitDefaults;
    for (const auto &expected : kExpected)
        REQUIRE(explicitDefaults.setParameter(expected.id, expected.defaultValue));
    explicitDefaults.prepare(kRate, 512, 1);
    CHECK(analog_test::bitIdentical(renderPrepared(untouched), renderPrepared(explicitDefaults)));

    // At amount 0 a default frequency is inaudible: raise the amounts to check the frequencies.
    PullteqM5e raised;
    PullteqM5e raisedExplicit;
    for (PullteqM5e *device : {&raised, &raisedExplicit})
        for (const std::string_view pot : {"low_peak_boost", "dip_atten", "high_peak_boost"})
            REQUIRE(device->setParameter(pot, 6.0));
    for (const std::size_t i : {0u, 2u, 4u, 6u})
        REQUIRE(raisedExplicit.setParameter(kExpected[i].id, kExpected[i].defaultValue));
    raised.prepare(kRate, 512, 1);
    raisedExplicit.prepare(kRate, 512, 1);
    CHECK(analog_test::bitIdentical(renderPrepared(raised), renderPrepared(raisedExplicit)));
}

TEST_CASE("pullteq-m5e api: out-of-range values are clamped to the range ends", "[api]") {
    for (std::size_t i = 0; i < parameterCount; ++i) {
        INFO("parameter " << kExpected[i].id);
        const Buffer atMinimum = renderWith(i, kExpected[i].minimum);
        const Buffer atMaximum = renderWith(i, kExpected[i].maximum);
        REQUIRE_FALSE(analog_test::bitIdentical(atMinimum, atMaximum));
        constexpr double kLargest = std::numeric_limits<double>::max();
        CHECK(analog_test::bitIdentical(renderWith(i, kExpected[i].minimum - kHuge), atMinimum));
        CHECK(analog_test::bitIdentical(renderWith(i, -kLargest), atMinimum));
        CHECK(analog_test::bitIdentical(renderWith(i, kExpected[i].maximum + kHuge), atMaximum));
        CHECK(analog_test::bitIdentical(renderWith(i, kLargest), atMaximum));
    }
}

TEST_CASE("pullteq-m5e api: every panel position is its own setting", "[api]") {
    const auto checkAllDifferent = [](std::size_t parameter, std::initializer_list<double> panel) {
        std::vector<Buffer> outputs;
        for (const double hertz : panel)
            outputs.push_back(renderWith(parameter, hertz));
        for (std::size_t a = 0; a < outputs.size(); ++a)
            for (std::size_t b = a + 1; b < outputs.size(); ++b) {
                INFO(kExpected[parameter].id << " positions " << a << " and " << b);
                CHECK_FALSE(analog_test::bitIdentical(outputs[a], outputs[b]));
            }
    };
    checkAllDifferent(0, {200, 300, 500, 700, 1000});
    checkAllDifferent(2, {200, 300, 500, 700, 1000, 1500, 2000, 3000, 4000, 5000, 7000});
    checkAllDifferent(4, {1500, 2000, 3000, 4000, 5000});
}

TEST_CASE("pullteq-m5e api: NaN and unknown ids change nothing", "[api]") {
    PullteqM5e untouched;
    setAll(untouched, kAudible);
    untouched.prepare(kRate, 512, 1);

    PullteqM5e device;
    setAll(device, kAudible);
    device.prepare(kRate, 512, 1);
    // The return value for NaN is not specified, so only the sound is checked.
    for (const auto &expected : kExpected)
        device.setParameter(expected.id, kNan);
    for (const std::string_view id :
         {"", "x_bypass", "x_mix", "low_peak_boost ", "LOW_PEAK_BOOST", "lf_boost", "low_peak",
          "generatorOhms", "fullScaleVolts", "unknown.id"})
        for (const double value : {0.0, 1.0, -kHuge, kHuge, kNan}) {
            INFO("id '" << id << "', value " << value);
            CHECK_FALSE(device.setParameter(id, value));
        }
    CHECK(analog_test::bitIdentical(renderPrepared(untouched), renderPrepared(device)));
}

TEST_CASE("pullteq-m5e api: reset() goes straight to the latest values", "[api]") {
    PullteqM5e device;
    device.prepare(kRate, 512, 1);
    setAll(device, kAudible);
    device.reset();
    PullteqM5e fresh;
    setAll(fresh, kAudible);
    fresh.prepare(kRate, 512, 1);
    CHECK(analog_test::bitIdentical(renderPrepared(fresh), renderPrepared(device)));
}

// spec section 3 "Code-level settings".
TEST_CASE("pullteq-m5e api: invalid configurations are refused", "[api]") {
    CHECK_NOTHROW(PullteqM5e{});
    PullteqM5eConfig zeroSource;
    zeroSource.generatorOhms = 0.0;
    CHECK_NOTHROW(PullteqM5e(zeroSource));

    using Field = double PullteqM5eConfig::*;
    const auto checkRefused = [](Field field, double value) {
        PullteqM5eConfig config;
        config.*field = value;
        INFO("value " << value);
        CHECK_FALSE(isValid(config));
        CHECK_THROWS_AS(PullteqM5e(config), std::invalid_argument);
    };
    constexpr Field kFields[] = {
        &PullteqM5eConfig::generatorOhms,  &PullteqM5eConfig::lowExtraOhms,
        &PullteqM5eConfig::dipExtraOhms,   &PullteqM5eConfig::highExtraOhms,
        &PullteqM5eConfig::fullScaleVolts, &PullteqM5eConfig::outputInductanceHenries,
        &PullteqM5eConfig::highPoleHz,
    };
    for (std::size_t i = 0; i < std::size(kFields); ++i) {
        INFO("field " << i);
        for (const double value : {-1.0, kNan, std::numeric_limits<double>::infinity()})
            checkRefused(kFields[i], value);
    }
    for (const Field field :
         {&PullteqM5eConfig::fullScaleVolts, &PullteqM5eConfig::outputInductanceHenries,
          &PullteqM5eConfig::highPoleHz})
        checkRefused(field, 0.0);
    checkRefused(&PullteqM5eConfig::generatorOhms, 100001.0);
}

TEST_CASE("pullteq-m5e api: latency is 0 and an impulse leaves at once", "[api]") {
    for (const double rate : analog_test::kSampleRates) {
        INFO("rate " << rate);
        PullteqM5e device;
        setAll(device, kAudible);
        device.prepare(rate, 512, 1);
        CHECK(device.getLatencySamples() == 0);
        Buffer input{analog_test::silence(512)};
        input[0][0] = 0.5f;
        const Buffer out = analog_test::render(device, input, {512});
        CHECK(std::abs(out[0][0]) > 0.0f);
        CHECK(device.getStageResetCount() == 0u);
    }
}

// Plan contract: the tail lasts to -120 dB. 20 Hz, the lowest audio frequency, leaves the most
// energy in the slowest filter; it stops once at a peak and once at a zero crossing.
TEST_CASE("pullteq-m5e api: the reported tail covers the measured decay", "[tail]") {
    struct Case {
        const char *name;
        std::array<double, parameterCount> values;
    };
    const Case cases[] = {
        {"defaults", {500.0, 0.0, 1500.0, 0.0, 3000.0, 0.0, 1.0}},
        {"maximum, low positions", {200.0, 10.0, 200.0, 10.0, 1500.0, 10.0, 1.0}},
        {"maximum, high positions", {1000.0, 10.0, 7000.0, 10.0, 5000.0, 10.0, 1.0}},
        {"key OUT", {200.0, 10.0, 200.0, 10.0, 1500.0, 10.0, 0.0}},
    };
    for (const Case &setting : cases)
        for (const double rate : {44100.0, 48000.0, 192000.0})
            for (const double hertz : {20.0, 200.0})
                for (const double stopPhase : {0.0, 0.5 * std::numbers::pi}) {
                    PullteqM5e device;
                    setAll(device, setting.values);
                    device.prepare(rate, 512, 1);
                    const int tail = device.getTailSamples();
                    REQUIRE(tail > 0);
                    const std::size_t toneLength = analog_test::samplesFor(rate, 2.0);
                    const Channel tone = analog_test::sine(rate, toneLength, hertz, 1.0, stopPhase);
                    const std::size_t quiet =
                        static_cast<std::size_t>(tail) + analog_test::samplesFor(rate, 2.0);
                    const Buffer input{analog_test::concat({tone, analog_test::silence(quiet)})};
                    const Buffer out = analog_test::render(
                        device, input, analog_test::fixedSchedule(input[0].size(), 512));
                    double steadyPeak = 0.0;
                    for (std::size_t i = toneLength / 2; i < toneLength; ++i)
                        steadyPeak = std::max(steadyPeak, std::abs(double{out[0][i]}));
                    const double limit = steadyPeak * analog_test::dbToGain(-120.0);
                    std::size_t decay = 0;
                    for (std::size_t i = toneLength; i < out[0].size(); ++i)
                        if (std::abs(double{out[0][i]}) > limit)
                            decay = i + 1 - toneLength;
                    INFO(setting.name << ", rate " << rate << ", " << hertz << " Hz, stop phase "
                                      << stopPhase << ": decay "
                                      << static_cast<double>(decay) / rate << " s, tail "
                                      << tail / rate << " s");
                    CHECK(decay <= static_cast<std::size_t>(tail));
                    if (hertz == 20.0 && rate == 48000.0)
                        std::cout << "tail [" << setting.name << "] measured "
                                  << static_cast<double>(decay) / rate << " s, reported "
                                  << tail / rate << " s\n";
                }
}

TEST_CASE("pullteq-m5e api: stress with every parameter changing every block", "[api]") {
    constexpr int kBlock = 64;
    for (const double rate : {48000.0, 192000.0})
        for (const int channels : {1, 2}) {
            INFO("rate " << rate << ", channels " << channels);
            PullteqM5e device;
            device.prepare(rate, kBlock, channels);
            Rng rng(0x57E55 + static_cast<std::uint64_t>(rate));
            Buffer input;
            for (int c = 0; c < channels; ++c)
                input.push_back(analog_test::whiteNoise(rng, 200000, 1.0));
            analog_test::BlockRenderer renderer(device, input);
            while (!renderer.finished()) {
                for (const auto &expected : kExpected) {
                    // A little beyond the range, so clamping is exercised too.
                    const double span = expected.maximum - expected.minimum;
                    device.setParameter(expected.id, rng.uniform(expected.minimum - 0.1 * span,
                                                                 expected.maximum + 0.1 * span));
                }
                renderer.step(kBlock);
            }
            CHECK(analog_test::allFinite(renderer.output()));
            CHECK(renderer.allocationEvents() == 0u);
            CHECK(device.getStageResetCount() == 0u);
        }
}
